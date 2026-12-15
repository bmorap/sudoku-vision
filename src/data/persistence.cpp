
#include "persistence.hpp"

#include <charconv>
#include <cstdlib>
#include <fstream>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <system_error>

namespace fs = std::filesystem;

namespace {

constexpr char COMPLETED_VERSION[] = "SUDOKU_COMPLETED_V1";
constexpr char ACTIVE_VERSION[] = "SUDOKU_ACTIVE_V2";

void validateId(const std::string& id) {
    if (!Catalog::isValidId(id)) {
        throw std::runtime_error("Invalid puzzle ID");
    }
}

std::ifstream openSavedFile(const fs::path& path) {
    std::ifstream input;

    if (fs::exists(path)) {
        input.open(path);
        input.imbue(std::locale::classic());

        if (!input) {
            throw std::runtime_error("Cannot open: " + path.string());
        }
    }

    return input;
}

} // namespace

// Storage directory

fs::path Persistence::defaultDirectory() {
    const char* xdg = std::getenv("XDG_DATA_HOME");

    if (xdg && fs::path(xdg).is_absolute()) {
        return fs::path(xdg) / "sudoku-vision";
    }

    const char* home = std::getenv("HOME");

    if (home && fs::path(home).is_absolute()) {
        return fs::path(home) / ".local/share/sudoku-vision";
    }

    throw std::runtime_error("Cannot determine data directory");
}

Persistence::Persistence(const fs::path& directory)
    : directory_(directory) {
    if (directory_.empty()) {
        throw std::invalid_argument("Empty persistence directory");
    }
}

// Atomic writing

void Persistence::atomicWrite(
    const fs::path& path,
    const std::string& content
) {
    fs::create_directories(path.parent_path());

    fs::path temporary = path;
    temporary += ".tmp";

    try {
        std::ofstream output(temporary, std::ios::binary);

        output << content;
        output.close();

        if (!output) {
            throw std::runtime_error("Cannot write: " + temporary.string());
        }

        fs::rename(temporary, path);
    } catch (...) {
        std::error_code error;
        fs::remove(temporary, error);
        throw;
    }
}

// Completed puzzles

void Persistence::saveCompleted(
    const std::unordered_set<std::string>& completed
) const {
    std::string content = std::string(COMPLETED_VERSION) + '\n';

    for (const auto& id : completed) {
        validateId(id);
        content += id + '\n';
    }

    atomicWrite(directory_ / "completed.txt", content);
}

std::unordered_set<std::string>
Persistence::loadCompleted() const {
    auto input = openSavedFile(directory_ / "completed.txt");

    if (!input.is_open()) {
        return {};
    }

    std::string version;
    input >> version;

    if (version != COMPLETED_VERSION) {
        throw std::runtime_error("Invalid completed file version");
    }

    std::unordered_set<std::string> completed;
    std::string id;

    while (input >> id) {
        validateId(id);

        if (!completed.insert(id).second) {
            throw std::runtime_error("Duplicate puzzle ID");
        }
    }

    if (input.bad() || !input.eof()) {
        throw std::runtime_error("Cannot read completed puzzles");
    }

    return completed;
}


namespace {

using Grid = std::array<std::uint8_t, 81>;

std::string encodeGrid(const Grid& grid) {
    std::string text;

    for (auto value : grid) {
        text += static_cast<char>('0' + value);
    }

    return text;
}

Grid readGrid(std::istream& input) {
    std::string text;

    if (!(input >> text) || text.size() != 81) {
        throw std::runtime_error("Invalid saved grid");
    }

    Grid grid{};

    for (std::size_t i = 0; i < grid.size(); ++i) {
        if (text[i] < '0' || text[i] > '9') {
            throw std::runtime_error("Invalid saved digit");
        }

        grid[i] = static_cast<std::uint8_t>(text[i] - '0');
    }

    return grid;
}

std::uint64_t readNumber(std::istream& input) {
    std::string text;

    if (!(input >> text)) {
        throw std::runtime_error("Missing saved number");
    }

    std::uint64_t value = 0;

    const auto end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, value);

    if (result.ec != std::errc{} || result.ptr != end) {
        throw std::runtime_error("Invalid saved number");
    }

    return value;
}

Difficulty parseDifficulty(const std::string& name) {
    for (auto difficulty : {
        Difficulty::Easy,
        Difficulty::Medium,
        Difficulty::Hard,
        Difficulty::Expert
    }) {
        if (name == Catalog::difficultyName(difficulty)) {
            return difficulty;
        }
    }

    throw std::runtime_error("Invalid saved difficulty");
}

} // namespace

// Active game

void Persistence::saveActiveGame(const SavedGame& saved) const {
    validateId(saved.puzzleId);

    Game::State state{};
    state.original = saved.gameState.original;
    state.current = saved.gameState.current;

    // Validate only the state we will actually save.
    Game::fromState(state);

    std::ostringstream output;
    output.imbue(std::locale::classic());

    output << ACTIVE_VERSION << '\n'
           << saved.puzzleId << '\n'
           << Catalog::difficultyName(saved.difficulty) << '\n'
           << saved.elapsedSeconds << '\n'
           << encodeGrid(state.original) << '\n'
           << encodeGrid(state.current.cells) << '\n';

    for (const auto& notes : state.current.notes) {
        output << notes.to_ulong() << ' ';
    }

    output << '\n';

    if (!output) {
        throw std::runtime_error("Cannot serialize active game");
    }

    atomicWrite(directory_ / "active_game.txt", output.str());
}

std::optional<SavedGame> Persistence::loadActiveGame() const {
    auto input = openSavedFile(directory_ / "active_game.txt");

    if (!input.is_open()) {
        return std::nullopt;
    }

    SavedGame saved{};
    std::string version, difficulty;

    if (!(input >> version >> saved.puzzleId >> difficulty) ||
        version != ACTIVE_VERSION) {
        throw std::runtime_error("Invalid active game format");
    }

    validateId(saved.puzzleId);

    saved.difficulty = parseDifficulty(difficulty);
    saved.elapsedSeconds = readNumber(input);

    auto& state = saved.gameState;

    state.original = readGrid(input);
    state.current.cells = readGrid(input);

    for (auto& notes : state.current.notes) {
        const auto mask = readNumber(input);

        if (mask > 511) {
            throw std::runtime_error("Invalid note mask");
        }

        notes = std::bitset<9>(mask);
    }

    input >> std::ws;

    if (input.bad() || !input.eof()) {
        throw std::runtime_error("Unexpected saved data");
    }

    // History remains empty.
    Game::fromState(state);

    return saved;
}

void Persistence::clearActiveGame() const {
    fs::remove(directory_ / "active_game.txt");
}
