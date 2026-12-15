
#include "catalog.hpp"
#include "game.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>

using namespace std::chrono;

using ExpectedPuzzles =
    std::unordered_map<std::string, std::string>;

using PuzzleIds = std::unordered_set<std::string>;

std::size_t passed = 0;


void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }

    ++passed;
}


template <typename Exception, typename Function>
void expectException(Function function,
                     const std::string& message) {
    try {
        function();
    }
    catch (const Exception&) {
        ++passed;
        return;
    }

    throw std::runtime_error(message);
}


ExpectedPuzzles loadExpected(
    const std::filesystem::path& path
) {
    std::ifstream file(path);

    require(
        file.is_open(),
        "Cannot open reference file"
    );

    ExpectedPuzzles expected;

    std::string id;
    std::string cells;

    while (file >> id >> cells) {
        require(
            id.size() == 12 && cells.size() == 81,
            "Invalid reference record"
        );

        require(
            expected.emplace(id, cells).second,
            "Duplicate reference ID"
        );
    }

    return expected;
}


void checkPuzzle(
    const Puzzle& puzzle,
    Difficulty difficulty,
    const ExpectedPuzzles& expected
) {
    require(
        puzzle.difficulty == difficulty,
        "Incorrect difficulty"
    );

    require(
        expected.contains(puzzle.id),
        "Unknown puzzle ID"
    );

    const auto& cells = expected.at(puzzle.id);

    for (std::size_t i = 0; i < cells.size(); ++i) {
        require(
            puzzle.cells[i] == cells[i] - '0',
            "Incorrect cell value"
        );
    }
}


void checkGame(const Puzzle& puzzle) {
    Game game(puzzle.cells);

    require(
        !game.isSolved(),
        "New game is already solved"
    );

    require(
        game.getBoard().getConflicts().none(),
        "Initial game contains conflicts"
    );

    for (std::size_t i = 0; i < puzzle.cells.size(); ++i) {
        const int index = static_cast<int>(i);

        require(
            game.getBoard().get(index) == puzzle.cells[i],
            "Incorrect initial game value"
        );

        require(
            game.isFixed(index) == (puzzle.cells[i] != 0),
            "Incorrect fixed cell"
        );
    }
}


void testDifficulty(
    Catalog& catalog,
    Difficulty difficulty,
    const ExpectedPuzzles& expected
) {
    require(
        catalog.count(difficulty) == 1000,
        "Incorrect catalog count"
    );

    require(
        expected.size() == 1000,
        "Incorrect reference count"
    );

    // Normal selection.
    auto puzzle = catalog.select(difficulty);

    require(
        puzzle.has_value(),
        "Expected an available puzzle"
    );

    checkPuzzle(*puzzle, difficulty, expected);
    checkGame(*puzzle);

    // Build exclusion sets.
    PuzzleIds all;
    PuzzleIds partial;

    for (const auto& entry : expected) {
        all.insert(entry.first);

        if (partial.size() < 500) {
            partial.insert(entry.first);
        }
    }

    // Partial exclusions.
    for (int i = 0; i < 10; ++i) {
        puzzle = catalog.select(difficulty, partial);

        require(
            puzzle.has_value(),
            "Partial selection failed"
        );

        require(
            !partial.contains(puzzle->id),
            "Excluded puzzle was selected"
        );

        checkPuzzle(*puzzle, difficulty, expected);
    }

    // Exactly one puzzle remains.
    const std::string remaining = expected.begin()->first;

    PuzzleIds almostAll = all;
    almostAll.erase(remaining);

    puzzle = catalog.select(difficulty, almostAll);

    require(
        puzzle.has_value(),
        "Last available puzzle was not found"
    );

    require(
        puzzle->id == remaining,
        "Incorrect last puzzle"
    );

    checkPuzzle(*puzzle, difficulty, expected);

    // No available puzzles.
    puzzle = catalog.select(difficulty, all);

    require(
        !puzzle.has_value(),
        "Expected an exhausted catalog"
    );
}


void writeFixture(
    const std::filesystem::path& path,
    const std::string& content
) {
    std::ofstream file(
        path,
        std::ios::binary | std::ios::trunc
    );

    file.write(
        content.data(),
        static_cast<std::streamsize>(content.size())
    );

    file.close();

    require(
        static_cast<bool>(file),
        "Cannot write test fixture"
    );
}


struct TempDirectory {
    std::filesystem::path path;

    TempDirectory() {
        const auto stamp =
            steady_clock::now().time_since_epoch().count();

        path = std::filesystem::temp_directory_path()
            / ("sudoku-catalog-test-" + std::to_string(stamp));

        if (!std::filesystem::create_directory(path)) {
            throw std::runtime_error(
                "Cannot create temporary directory"
            );
        }
    }

    ~TempDirectory() {
        std::error_code error;
        std::filesystem::remove_all(path, error);
    }
};


void testErrors(const ExpectedPuzzles& expected) {
    TempDirectory temp;

    Catalog catalog(temp.path);

    expectException<std::invalid_argument>(
        [&] {
            catalog.count(static_cast<Difficulty>(99));
        },
        "Invalid difficulty was accepted"
    );

    expectException<std::runtime_error>(
        [&] {
            catalog.select(Difficulty::Easy);
        },
        "Missing file was accepted"
    );

    const auto path = temp.path / "easy.txt";

    const auto& entry = *expected.begin();

    const std::string validRecord =
        entry.first + " " + entry.second + "\n";

    // Verify that count is not hardcoded to 1000.
    writeFixture(path, validRecord);

    require(
        catalog.count(Difficulty::Easy) == 1,
        "Incorrect dynamic record count"
    );

    // Invalid file size.
    writeFixture(path, validRecord.substr(0, 94));

    expectException<std::runtime_error>(
        [&] {
            catalog.count(Difficulty::Easy);
        },
        "Truncated record was accepted"
    );

    // Invalid characters and separators.
    const std::array<std::pair<std::size_t, char>, 4>
        corruptions{{
            {0, 'z'},
            {12, '|'},
            {13, 'x'},
            {94, 'x'}
        }};

    for (const auto& [position, value] : corruptions) {
        std::string corrupted = validRecord;
        corrupted[position] = value;

        writeFixture(path, corrupted);

        expectException<std::runtime_error>(
            [&] {
                catalog.select(Difficulty::Easy);
            },
            "Corrupted record was accepted"
        );
    }

    // Conflicting clues in the same row.
    std::string conflicting = validRecord;

    conflicting[13] = '1';
    conflicting[14] = '1';

    writeFixture(path, conflicting);

    expectException<std::runtime_error>(
        [&] {
            catalog.select(Difficulty::Easy);
        },
        "Conflicting puzzle was accepted"
    );
}


void measureSelection(
    Catalog& catalog,
    const std::string& label,
    const PuzzleIds& excluded,
    bool expectAvailable
) {
    constexpr int RUNS = 30;

    double total = 0.0;
    double maximum = 0.0;

    for (int i = 0; i < RUNS; ++i) {
        const auto start = steady_clock::now();

        const auto puzzle = catalog.select(
            Difficulty::Easy,
            excluded
        );

        const auto end = steady_clock::now();

        const double elapsed =
            duration<double, std::micro>(end - start).count();

        require(
            puzzle.has_value() == expectAvailable,
            "Unexpected benchmark result"
        );

        total += elapsed;
        maximum = std::max(maximum, elapsed);
    }

    std::cout
        << std::left << std::setw(20) << label
        << " | Average: " << total / RUNS << " us"
        << " | Max: " << maximum << " us\n";
}


void benchmarkSelection(
    Catalog& catalog,
    const ExpectedPuzzles& expected
) {
    PuzzleIds all;

    for (const auto& entry : expected) {
        all.insert(entry.first);
    }

    PuzzleIds almostAll = all;
    almostAll.erase(expected.begin()->first);

    std::cout << "\nSELECTION PERFORMANCE (30 runs)\n";

    std::cout << std::fixed << std::setprecision(3);

    measureSelection(catalog, "0 excluded", {}, true);

    measureSelection(
        catalog,
        "999 excluded",
        almostAll,
        true
    );

    measureSelection(
        catalog,
        "1000 excluded",
        all,
        false
    );
}


int main(int argc, char* argv[]) {
    try {
        if (argc != 2) {
            throw std::runtime_error(
                "Usage: catalog-tests <catalog-directory>"
            );
        }

        const std::filesystem::path directory = argv[1];

        Catalog catalog(directory);

        const std::array difficulties{
            std::pair{Difficulty::Easy, "easy.txt"},
            std::pair{Difficulty::Medium, "medium.txt"},
            std::pair{Difficulty::Hard, "hard.txt"},
            std::pair{Difficulty::Expert, "diabolical.txt"}
        };

        std::cout << "CATALOG FUNCTIONAL TESTS\n";

        for (const auto& [difficulty, filename] : difficulties) {
            const auto expected = loadExpected(
                directory / filename
            );

            testDifficulty(
                catalog,
                difficulty,
                expected
            );

            std::cout << filename << ": PASS\n";
        }

        const auto easy = loadExpected(
            directory / "easy.txt"
        );

        testErrors(easy);

        std::cout << "Error handling: PASS\n";

        benchmarkSelection(catalog, easy);

        std::cout
            << "\nPassed checks: " << passed
            << "\nSUCCESS\n";

        return 0;
    }
    catch (const std::exception& error) {
        std::cerr
            << "\nFAILURE: " << error.what()
            << '\n';

        return 1;
    }
}
