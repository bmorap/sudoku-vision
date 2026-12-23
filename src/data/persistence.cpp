#include "persistence.hpp"
#include "crc32.hpp"

#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <fstream>
#include <iterator>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <system_error>

namespace fs = std::filesystem;

namespace {

constexpr char COMPLETED_VERSION[] = "SUDOKU_COMPLETED_V2";
constexpr char ACTIVE_VERSION[] = "SUDOKU_ACTIVE_V3";

using Grid = std::array<std::uint8_t, 81>;
using Ids = std::unordered_set<std::string>;

// --------------------------------------------------
// Checksum: last line of every file, "CRC32 xxxxxxxx"
// --------------------------------------------------

constexpr std::size_t FOOTER_SIZE = 15;

std::string makeFooter(const std::string& payload) {
    char footer[FOOTER_SIZE + 1];

    std::snprintf(
        footer, sizeof(footer), "CRC32 %08x\n",
        static_cast<unsigned int>(crc32(payload))
    );

    return footer;
}

// Returns the content without the footer, or throws if damaged.
std::string verify(const std::string& text) {
    if (text.size() < FOOTER_SIZE) {
        throw std::runtime_error("Incomplete saved file");
    }

    const auto payload = text.substr(0, text.size() - FOOTER_SIZE);

    if (text != payload + makeFooter(payload)) {
        throw std::runtime_error("Incorrect checksum");
    }

    return payload;
}

// --------------------------------------------------
// Files
// --------------------------------------------------

fs::path withSuffix(fs::path path, const char* suffix) {
    path += suffix;
    return path;
}

std::string readFile(const fs::path& path) {
    std::ifstream input(path, std::ios::binary);

    std::string text(
        (std::istreambuf_iterator<char>(input)),
        std::istreambuf_iterator<char>()
    );

    if (!input.is_open() || input.bad()) {
        throw std::runtime_error("Cannot read: " + path.string());
    }

    return text;
}

void atomicWrite(const fs::path& path, const std::string& content) {
    const auto temporary = withSuffix(path, ".tmp");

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

// The previous version becomes the backup, but only if it is
// healthy: a damaged file must never replace a good backup.
void saveWithBackup(const fs::path& path, const std::string& payload) {
    fs::create_directories(path.parent_path());

    std::string previous;

    try {
        previous = readFile(path);
        verify(previous);
    } catch (const std::runtime_error&) {
        previous.clear();
    }

    if (!previous.empty()) {
        atomicWrite(withSuffix(path, ".bak"), previous);
    }

    atomicWrite(path, payload + makeFooter(payload));
}

// Tries the main file and then the backup.
// Parser converts the text into data and throws if it is invalid.
template <typename Parser>
auto loadWithBackup(
    const fs::path& path,
    Parser parse,
    LoadStatus* status
) -> std::optional<decltype(parse(std::string{}))> {
    const auto backup = withSuffix(path, ".bak");

    LoadStatus ignored;
    LoadStatus& result = status ? *status : ignored;

    result = LoadStatus::Ok;

    if (!fs::exists(path) && !fs::exists(backup)) {
        return std::nullopt;
    }

    try {
        return parse(verify(readFile(path)));
    } catch (const std::exception&) {
        // Damaged or missing: try the backup.
    }

    try {
        auto data = parse(verify(readFile(backup)));
        result = LoadStatus::Recovered;
        return data;
    } catch (const std::exception&) {
        // No valid copy.
    }

    // Set the damaged file aside, so it is never overwritten.
    // If this fails, the exception reaches the caller.
    fs::rename(
        fs::exists(path) ? path : backup,
        withSuffix(path, ".corrupt")
    );
    fs::remove(backup);

    result = LoadStatus::Lost;
    return std::nullopt;
}

// --------------------------------------------------
// Text conversion
// --------------------------------------------------

void validateId(const std::string& id) {
    if (!Catalog::isValidId(id)) {
        throw std::runtime_error("Invalid puzzle ID");
    }
}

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

// --------------------------------------------------
// Parsers
// --------------------------------------------------

Ids parseCompleted(const std::string& text) {
    std::istringstream input(text);
    input.imbue(std::locale::classic());

    std::string version;
    input >> version;

    if (version != COMPLETED_VERSION) {
        throw std::runtime_error("Invalid completed file version");
    }

    Ids completed;
    std::string id;

    while (input >> id) {
        validateId(id);

        if (!completed.insert(id).second) {
            throw std::runtime_error("Duplicate puzzle ID");
        }
    }

    return completed;
}

SavedGame parseActiveGame(const std::string& text) {
    std::istringstream input(text);
    input.imbue(std::locale::classic());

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

    if (!input.eof()) {
        throw std::runtime_error("Unexpected saved data");
    }

    // History remains empty.
    Game::fromState(state);

    return saved;
}

} // namespace

// --------------------------------------------------
// Storage directory
// --------------------------------------------------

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

// --------------------------------------------------
// Completed puzzles
// --------------------------------------------------

void Persistence::saveCompleted(const Ids& completed) const {
    std::string content = std::string(COMPLETED_VERSION) + '\n';

    for (const auto& id : completed) {
        validateId(id);
        content += id + '\n';
    }

    saveWithBackup(directory_ / "completed.txt", content);
}

Ids Persistence::loadCompleted(LoadStatus* status) const {
    return loadWithBackup(
        directory_ / "completed.txt", parseCompleted, status
    ).value_or(Ids{});
}

// --------------------------------------------------
// Active game
// --------------------------------------------------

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

    saveWithBackup(directory_ / "active_game.txt", output.str());
}

std::optional<SavedGame> Persistence::loadActiveGame(
    LoadStatus* status
) const {
    return loadWithBackup(
        directory_ / "active_game.txt", parseActiveGame, status
    );
}

void Persistence::clearActiveGame() const {
    const auto path = directory_ / "active_game.txt";

    // Backup first: if this is interrupted, an old
    // backup cannot bring back a finished game.
    fs::remove(withSuffix(path, ".bak"));
    fs::remove(path);
}