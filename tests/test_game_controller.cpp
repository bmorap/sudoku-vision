#include "game_controller.hpp"

#include <QCoreApplication>
#include <QSignalSpy>
#include <QTemporaryDir>

#include <exception>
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

const std::string SOLUTION =
    "534678912672195348198342567"
    "859761423426853791713924856"
    "961537284287419635345286179";

// One easy puzzle where only cells 0, 1 and 2 are empty (5, 3, 4).
struct Fixture {
    QTemporaryDir directory;
    fs::path root{directory.path().toStdString()};
    Application application{prepareCatalog(root), root / "data"};
    GameController controller{application};

    static fs::path prepareCatalog(const fs::path& root) {
        const fs::path catalog = root / "catalog";
        fs::create_directories(catalog);

        std::ofstream(catalog / "easy.txt", std::ios::binary)
            << "aaaaaaaaaaaa 000" << SOLUTION.substr(3) << '\n';

        return catalog;
    }

    int read(int cell, BoardModel::Role role) {
        BoardModel* board = controller.board();
        return board->data(board->index(cell), role).toInt();
    }

    // The screen must be identical to the real game.
    void checkSynchronized(const std::string& operation) {
        const GameSession* session = application.session();

        for (int i = 0; i < 81; ++i) {
            int value = 0, fixed = 0, notes = 0, conflict = 0;

            if (session) {
                const Game& game = session->game;

                value = game.getBoard().get(i);
                fixed = game.isFixed(i);
                notes = static_cast<int>(game.getNotes(i).to_ulong());
                conflict = !game.getBoard().isCellValid(i);
            }

            if (read(i, BoardModel::ValueRole) != value ||
                read(i, BoardModel::FixedRole) != fixed ||
                read(i, BoardModel::NotesRole) != notes ||
                read(i, BoardModel::ConflictRole) != conflict) {
                throw std::runtime_error(
                    "Old screen after: " + operation
                );
            }
        }

        ++passed;
    }

    void play(int cell, int digit) {
        controller.setSelected(cell);
        controller.enterDigit(digit);
        checkSynchronized("play");
    }
};

void testWithoutGame() {
    Fixture f;
    GameController& c = f.controller;

    f.checkSynchronized("start");
    check(!c.playing() && !c.finished() && !c.canUndo() &&
          c.difficulty() == GameController::NONE &&
          c.elapsedSeconds() == 0,
          "Unexpected game");

    c.setSelected(0);
    c.enterDigit(5);
    c.erase();
    c.undo();
    c.resume();
    f.checkSynchronized("actions without a game");
}

void testSelection() {
    Fixture f;
    GameController& c = f.controller;
    QSignalSpy spy(&c, &GameController::selectedChanged);

    c.moveSelection(0, 1);
    check(c.selected() == 40, "First selection is not the center");

    c.moveSelection(-1, 0);
    check(c.selected() == 31, "Incorrect move up");
    c.moveSelection(0, 1);
    check(c.selected() == 32, "Incorrect move right");

    c.setSelected(8);
    c.moveSelection(0, 1);
    c.moveSelection(-1, 0);
    check(c.selected() == 8, "Selection left the board");

    c.setSelected(81);
    c.setSelected(-2);
    check(c.selected() == 8, "Invalid selection was accepted");
    check(spy.count() == 4, "Incorrect number of notices");
}

void testActions() {
    Fixture f;
    GameController& c = f.controller;

    check(c.newGame(0), "Cannot start a game");
    f.checkSynchronized("new game");
    check(c.playing() && c.difficulty() == 0 && !c.canUndo(),
          "Incorrect new game");

    c.enterDigit(5);
    check(!c.canUndo(), "Played without a selected cell");

    c.setNotesMode(true);
    f.play(0, 7);
    check(f.read(0, BoardModel::NotesRole) == 0b1000000,
          "Note was not shown");
    check(c.canUndo(), "Undo should be available");

    c.setNotesMode(false);
    f.play(0, 6);
    check(f.read(0, BoardModel::ValueRole) == 6 &&
          f.read(0, BoardModel::ConflictRole) == 1,
          "Conflicting move was not shown");

    c.undo();
    f.checkSynchronized("undo");
    check(f.read(0, BoardModel::NotesRole) == 0b1000000,
          "Undo was not shown");

    c.erase();
    f.checkSynchronized("erase");
    check(f.read(0, BoardModel::NotesRole) == 0,
          "Erase was not shown");

    f.play(3, 1);
    check(f.read(3, BoardModel::ValueRole) == 6,
          "A clue was modified");

    c.enterDigit(0);
    c.enterDigit(10);
    f.checkSynchronized("invalid digits");
}

void testFailedNewGame() {
    Fixture f;
    GameController& c = f.controller;

    c.newGame(0);
    f.play(0, 5);

    // There is no file for the medium difficulty.
    check(!c.newGame(1), "Missing catalog was ignored");
    check(!c.newGame(4) && !c.newGame(-1),
          "Invalid difficulty was accepted");

    f.checkSynchronized("failed new game");
    check(c.playing() && f.read(0, BoardModel::ValueRole) == 5,
          "Current game was lost");
}

void testRecoveredGame() {
    Fixture f;

    f.controller.newGame(0);
    f.play(0, 5);

    // The program opens again with the same data.
    Application application(f.root / "catalog", f.root / "data");
    GameController controller(application);
    BoardModel* board = controller.board();

    check(!controller.playing() &&
          board->data(board->index(0), BoardModel::ValueRole) == 5,
          "Saved game was not shown");

    controller.resume();
    check(controller.playing(), "Cannot resume");
}

void testMenu() {
    Fixture f;
    GameController& c = f.controller;

    check(!c.canContinue(), "There is nothing to continue");

    c.newGame(0);
    f.play(0, 5);
    check(!c.canContinue(), "The game is not paused");

    c.returnToMenu();
    f.checkSynchronized("return to menu");
    check(c.canContinue() && !c.playing(), "Menu did not pause");

    c.resume();
    check(c.playing() && c.canUndo(), "Game was not continued");

    f.play(1, 3);
    f.play(2, 4);
    c.returnToMenu();
    f.checkSynchronized("menu after the victory");
    check(!c.canContinue() && !c.finished(),
          "A finished game can be continued");
}

void testClockAndVictory() {
    Fixture f;
    GameController& c = f.controller;
    QSignalSpy time(&c, &GameController::timeChanged);

    c.newGame(0);

    check(time.wait(3000) && c.elapsedSeconds() == 1,
          "Clock does not advance");

    f.play(0, 5);
    f.play(1, 3);
    f.play(2, 4);
    check(c.finished() && !c.playing() && !c.canUndo(),
          "Victory was not shown");

    check(c.difficultyCompleted(), "Last puzzle was not reported");

    const auto final = c.elapsedSeconds();
    time.clear();

    check(!time.wait(1200) && c.elapsedSeconds() == final,
          "Clock continued after the victory");
}

int main(int argc, char* argv[]) {
    // QTimer needs the event loop.
    QCoreApplication app(argc, argv);

    try {
        testWithoutGame();
        testSelection();
        testActions();
        testFailedNewGame();
        testRecoveredGame();
        testMenu();
        testClockAndVictory();
    } catch (const std::exception& error) {
        std::cerr << "FAILED: " << error.what() << '\n';
        return 1;
    }

    std::cout << "Game controller tests passed: " << passed << '\n';
    return 0;
}