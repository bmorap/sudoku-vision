#include "catalog.hpp"
#include "board.hpp"

#include <algorithm>
#include <fstream>
#include <numeric>
#include <stdexcept>
#include <vector>

Catalog::Catalog(const std::filesystem::path& directory)
    : directory_(directory),
      rng_(std::random_device{}())
{
}

// Shared validation and naming

bool Catalog::isValidId(std::string_view id) noexcept {
    if (id.size() != ID_SIZE) {
        return false;
    }

    for (char c : id) {
        if (!(c >= '0' && c <= '9') &&
            !(c >= 'a' && c <= 'f')) {
            return false;
        }
    }

    return true;
}

const char* Catalog::difficultyName(Difficulty difficulty) {
    switch (difficulty) {
        case Difficulty::Easy:   return "easy";
        case Difficulty::Medium: return "medium";
        case Difficulty::Hard:   return "hard";
        case Difficulty::Expert: return "diabolical";
    }

    throw std::invalid_argument("Invalid difficulty");
}

// File operations

std::filesystem::path Catalog::filePath(Difficulty difficulty) const {
    return directory_ /
        (std::string(difficultyName(difficulty)) + ".txt");
}

std::ifstream Catalog::openFile(Difficulty difficulty) const {
    const auto path = filePath(difficulty);
    std::ifstream file(path, std::ios::binary);

    if (!file) {
        throw std::runtime_error(
            "Cannot open catalog file: " + path.string()
        );
    }

    return file;
}

std::size_t Catalog::countRecords(std::ifstream& file) {
    file.seekg(0, std::ios::end);

    const std::streamoff size = file.tellg();

    if (size <= 0) {
        throw std::runtime_error("Empty or unreadable catalog file");
    }

    if (size % RECORD_SIZE != 0) {
        throw std::runtime_error("Invalid catalog file size");
    }

    return static_cast<std::size_t>(size) / RECORD_SIZE;
}

std::size_t Catalog::count(Difficulty difficulty) const {
    auto file = openFile(difficulty);
    return countRecords(file);
}

// Record reading and validation

Puzzle Catalog::readRecord(
    std::ifstream& file,
    Difficulty difficulty,
    std::size_t index
) {
    const auto offset =
        static_cast<std::streamoff>(index * RECORD_SIZE);

    file.seekg(offset, std::ios::beg);

    if (!file) {
        throw std::runtime_error("Cannot seek to puzzle record");
    }

    std::array<char, RECORD_SIZE> record{};

    file.read(
        record.data(),
        static_cast<std::streamsize>(record.size())
    );

    if (!file) {
        throw std::runtime_error("Cannot read complete puzzle record");
    }

    if (record[ID_SIZE] != ' ' ||
        record[RECORD_SIZE - 1] != '\n') {
        throw std::runtime_error("Invalid puzzle record format");
    }

    Puzzle puzzle{};

    puzzle.id.assign(record.data(), ID_SIZE);
    puzzle.difficulty = difficulty;

    if (!isValidId(puzzle.id)) {
        throw std::runtime_error("Invalid puzzle identifier");
    }

    Board board;
    std::size_t emptyCells = 0;

    for (std::size_t i = 0; i < PUZZLE_SIZE; ++i) {
        const char c = record[ID_SIZE + 1 + i];

        if (c < '0' || c > '9') {
            throw std::runtime_error(
                "Invalid puzzle digit: " + puzzle.id
            );
        }

        const auto value = static_cast<std::uint8_t>(c - '0');

        puzzle.cells[i] = value;
        board.set(static_cast<int>(i), value);

        if (value == 0) {
            ++emptyCells;
        }
    }

    if (emptyCells == 0 || emptyCells == PUZZLE_SIZE) {
        throw std::runtime_error(
            "Invalid initial puzzle: " + puzzle.id
        );
    }

    if (board.getConflicts().any()) {
        throw std::runtime_error(
            "Conflicting puzzle clues: " + puzzle.id
        );
    }

    return puzzle;
}

// Random selection without replacement

std::optional<Puzzle> Catalog::select(
    Difficulty difficulty,
    const std::unordered_set<std::string>& excluded
) {
    auto file = openFile(difficulty);
    const std::size_t total = countRecords(file);

    std::vector<std::size_t> indices(total);

    std::iota(indices.begin(), indices.end(), std::size_t{0});
    std::shuffle(indices.begin(), indices.end(), rng_);

    for (const std::size_t index : indices) {
        Puzzle puzzle = readRecord(file, difficulty, index);

        if (!excluded.contains(puzzle.id)) {
            return puzzle;
        }
    }

    return std::nullopt;
}
