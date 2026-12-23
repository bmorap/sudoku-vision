#include "application.hpp"
#include "solver.hpp"

#include <array>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;

int passed = 0;

void check(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }

    ++passed;
}

template <typename Function>
void checkThrows(Function function, const std::string& message) {
    bool thrown = false;

    try {
        function();
    } catch (const std::exception&) {
        thrown = true;
    }

    check(thrown, message);
}

// --------------------------------------------------
// Small catalog: two easy puzzles with two empty cells
// --------------------------------------------------

const std::string SOLUTION =
    "534678912672195348198342567"
    "859761423426853791713924856"
    "961537284287419635345286179";

const std::string FIRST_ID = "aaaaaaaaaaaa";
const std::string SECOND_ID = "bbbbbbbbbbbb";

struct Environment {
    fs::path catalog;
    fs::path data;

    explicit Environment(const fs::path& root)
        : catalog(root / "catalog"), data(root / "data") {
        fs::create_directories(catalog);

        std::string first = SOLUTION;
        std::string second = SOLUTION;

        first[0] = first[1] = '0';
        second[2] = second[3] = '0';

        std::ofstream(catalog / "easy.txt", std::ios::binary)
            << FIRST_ID << ' ' << first << '\n'
            << SECOND_ID << ' ' << second << '\n';
    }

    Application open() const {
        return Application(catalog, data);
    }

    // A non-empty directory in place of the temporary
    // file makes every save fail.
    void blockSaves(const std::string& file) const {
        fs::create_directories(data / (file + ".tmp"));
        std::ofstream(data / (file + ".tmp") / "blocker") << "x";
    }

    void allowSaves(const std::string& file) const {
        fs::remove_all(data / (file + ".tmp"));
    }
};

SessionState stateOf(const Application& app) {
    check(app.session() != nullptr, "There is no session");
    return app.session()->state();
}

int findEmpty(const Application& app) {
    for (int index = 0; index < 81; ++index) {
        if (app.session()->game.getBoard().get(index) == 0) {
            return index;
        }
    }

    return -1;
}

void playCorrect(Application& app) {
    const int index = findEmpty(app);

    check(app.setValue(index, SOLUTION[index] - '0'),
          "Correct move was rejected");
}

void win(Application& app) {
    playCorrect(app);
    playCorrect(app);

    check(stateOf(app) == SessionState::Finished,
          "Game should be finished");
}

// --------------------------------------------------
// Tests
// --------------------------------------------------

void testWithoutSession(const Environment& env) {
    Application app = env.open();

    check(app.session() == nullptr, "Unexpected session");
    check(app.activeGameStatus() == LoadStatus::Ok &&
          app.completedStatus() == LoadStatus::Ok,
          "Unexpected startup problem");

    check(!app.resume() && !app.restart() && !app.abandon() &&
          !app.setValue(0, 1) && !app.undo(),
          "Operation accepted without a session");

    app.returnToMenu();
    app.close();
}

void testLifecycle(const Environment& env) {
    Application app = env.open();

    app.newGame(Difficulty::Easy);
    check(stateOf(app) == SessionState::Playing,
          "New game should be playing");

    const int index = findEmpty(app);

    check(app.toggleNote(index, 9), "Note was rejected");
    check(app.setValue(index, 9), "Move was rejected");
    check(!app.setValue(index, 9), "Repeated move was accepted");

    app.returnToMenu();
    check(stateOf(app) == SessionState::Paused,
          "Menu should pause the session");
    check(!app.setValue(index, 1), "Paused game accepted a move");

    check(app.resume(), "Cannot resume");
    check(app.undo(), "Undo history was lost in the menu");
    check(app.session()->game.getNotes(index).test(8),
          "Undo did not restore the note");

    check(app.erase(index), "Erase was rejected");
    check(app.setValue(index, 9), "Move after erase was rejected");
    check(app.restart(), "Cannot restart");
    check(app.session()->game.getBoard().get(index) == 0 &&
          app.session()->timer.elapsedSeconds() == 0 &&
          stateOf(app) == SessionState::Playing,
          "Incorrect restart");

    check(app.abandon(), "Cannot abandon");
    check(app.session() == nullptr, "Abandoned session remains");
    check(env.open().session() == nullptr,
          "Abandoned game came back");
    check(Persistence(env.data).loadCompleted().empty(),
          "Abandoned game was completed");
}

// The application disappears without closing.
void testAutosave(const Environment& env) {
    int index = 0;
    std::string id;

    {
        Application app = env.open();
        app.newGame(Difficulty::Easy);

        index = findEmpty(app);
        id = app.session()->puzzleId;
        app.setValue(index, 9);
    }

    Application app = env.open();

    check(stateOf(app) == SessionState::Paused,
          "Recovered game should be paused");
    check(app.session()->puzzleId == id &&
          app.session()->game.getBoard().get(index) == 9,
          "Last move was not saved");
}

void testSaveErrors(const Environment& env) {
    Application app = env.open();
    int notices = 0;

    app.setSaveErrorHandler([&](const std::string&) { ++notices; });
    app.newGame(Difficulty::Easy);

    const int index = findEmpty(app);

    env.blockSaves("active_game.txt");

    check(app.setValue(index, 7) && app.setValue(index, 8) &&
          app.setValue(index, 9),
          "Move was rejected because of a save error");
    check(app.session()->game.getBoard().get(index) == 9,
          "Move was lost because of a save error");
    check(notices == 1, "Save error should be notified once");

    checkThrows([&] { app.close(); },
                "Closing did not report the error");

    // A failed new game must keep the current one.
    const std::string id = app.session()->puzzleId;

    checkThrows([&] { app.newGame(Difficulty::Easy); },
                "New game ignored the error");
    check(app.session()->puzzleId == id &&
          app.session()->game.getBoard().get(index) == 9,
          "Failed new game replaced the session");

    // The next change saves everything.
    env.allowSaves("active_game.txt");
    app.resume();
    app.toggleNote(findEmpty(app), 1);

    check(env.open().session()->game.getBoard().get(index) == 9,
          "Pending move was not saved");

    // A new problem is notified again.
    env.blockSaves("active_game.txt");
    app.setValue(index, 7);
    check(notices == 2, "Second problem was not notified");

    env.allowSaves("active_game.txt");
    app.close();
}

void testVictoryAndRepeats(const Environment& env) {
    Application app = env.open();

    app.newGame(Difficulty::Easy);
    const std::string first = app.session()->puzzleId;
    win(app);

    check(!app.session()->timer.isRunning(),
          "Timer continued after the victory");
    check(!app.difficultyCompleted(),
          "Difficulty is not completed yet");
    check(!app.undo() && !app.restart() && !app.resume(),
          "Finished game accepted an operation");
    check(Persistence(env.data).loadCompleted().contains(first),
          "Victory was not registered");
    check(env.open().session() == nullptr,
          "Finished game is still active");

    app.returnToMenu();
    check(app.session() == nullptr, "Finished session remains");

    // Last puzzle.
    app.newGame(Difficulty::Easy);
    check(app.session()->puzzleId != first, "Puzzle was repeated");
    win(app);
    check(app.difficultyCompleted(),
          "Completed difficulty was not reported");

    // Repeated puzzles are allowed, without a second celebration.
    app.newGame(Difficulty::Easy);
    check(!app.difficultyCompleted(), "Celebration remains active");
    win(app);
    check(!app.difficultyCompleted(), "Celebration was repeated");
    check(Persistence(env.data).loadCompleted().size() == 2,
          "Incorrect number of completed puzzles");
}

// The solved board is saved, but the victory is not registered.
void testInterruptedVictory(const Environment& env) {
    {
        Application app = env.open();
        app.newGame(Difficulty::Easy);

        env.blockSaves("completed.txt");
        win(app);

        app.returnToMenu();
        check(stateOf(app) == SessionState::Finished,
              "Unsaved victory was discarded");
        checkThrows([&] { app.newGame(Difficulty::Easy); },
                    "Unsaved victory was replaced");
    }

    // It still fails when opening: the handler receives it.
    {
        Application app = env.open();
        int notices = 0;

        app.setSaveErrorHandler(
            [&](const std::string&) { ++notices; });
        check(notices == 1, "Startup error was not notified");
    }

    env.allowSaves("completed.txt");

    Application app = env.open();

    check(stateOf(app) == SessionState::Finished,
          "Victory was not recovered");
    check(Persistence(env.data).loadCompleted().size() == 1,
          "Recovered victory was not registered");
    check(env.open().session() == nullptr,
          "Recovered victory is still active");
}

void testDamagedFiles(const Environment& env) {
    {
        Application app = env.open();
        app.newGame(Difficulty::Easy);
        playCorrect(app);
    }

    const auto active = env.data / "active_game.txt";

    std::ofstream(active) << "damaged";

    {
        Application app = env.open();
        check(app.activeGameStatus() == LoadStatus::Recovered &&
              stateOf(app) == SessionState::Paused,
              "Backup was not used");
    }

    std::ofstream(active) << "damaged";
    std::ofstream(env.data / "active_game.txt.bak") << "damaged";

    Application app = env.open();

    check(app.activeGameStatus() == LoadStatus::Lost &&
          app.session() == nullptr,
          "Lost game was not reported");

    app.newGame(Difficulty::Easy);
    check(stateOf(app) == SessionState::Playing,
          "Cannot play after losing a file");
}

void testMissingCatalog(const Environment& env) {
    Application app = env.open();

    app.newGame(Difficulty::Easy);
    const std::string id = app.session()->puzzleId;

    // The small catalog does not have hard puzzles.
    checkThrows([&] { app.newGame(Difficulty::Hard); },
                "Missing catalog was ignored");
    check(app.session()->puzzleId == id,
          "Missing catalog replaced the session");
}

// Complete games with the real catalog.
void testRealCatalog(const fs::path& catalog, const fs::path& data) {
    Application app(catalog, data);

    for (const auto difficulty : {
        Difficulty::Easy,
        Difficulty::Medium,
        Difficulty::Hard,
        Difficulty::Expert
    }) {
        app.newGame(difficulty);

        const auto solution =
            Solver::solve(app.session()->game.getBoard());

        for (int index = 0; index < 81; ++index) {
            if (!app.session()->game.isFixed(index)) {
                app.setValue(index, solution[index]);
            }
        }

        check(stateOf(app) == SessionState::Finished &&
              !app.difficultyCompleted(),
              "Real game was not completed");
        app.returnToMenu();
    }

    check(Persistence(data).loadCompleted().size() == 4,
          "Real victories were not registered");
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: application-tests <catalog>\n";
        return 1;
    }

    const auto stamp =
        std::chrono::steady_clock::now()
            .time_since_epoch().count();

    const auto root = fs::temp_directory_path() /
        ("sudoku-application-" + std::to_string(stamp));

    int result = 0;

    try {
        testWithoutSession(Environment(root / "empty"));
        testLifecycle(Environment(root / "lifecycle"));
        std::cout << "Lifecycle: PASS\n";

        testAutosave(Environment(root / "autosave"));
        testSaveErrors(Environment(root / "errors"));
        std::cout << "Autosave: PASS\n";

        testVictoryAndRepeats(Environment(root / "victory"));
        testInterruptedVictory(Environment(root / "interrupted"));
        std::cout << "Victory: PASS\n";

        testDamagedFiles(Environment(root / "damaged"));
        testMissingCatalog(Environment(root / "missing"));
        std::cout << "Damaged and missing files: PASS\n";

        testRealCatalog(argv[1], root / "real");
        std::cout << "Real catalog: PASS\n";

        std::cout << "Passed checks: " << passed << '\n';
        std::cout << "SUCCESS\n";
    } catch (const std::exception& error) {
        std::cerr << "FAILURE: " << error.what() << '\n';
        result = 1;
    }

    fs::remove_all(root);

    return result;
}