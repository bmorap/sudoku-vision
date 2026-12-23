#pragma once

#include "catalog.hpp"
#include "game_session.hpp"
#include "persistence.hpp"

#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <unordered_set>

// Coordinates the playing mode. The UI changes the game only through
// this class. It can read the session, but not modify it.
//
// Player actions return true if something changed. If a save fails,
// the action is kept and the save error handler is called once.
// Other operations throw if they could not be completed.
class Application {
public:
    using SaveErrorHandler =
        std::function<void(const std::string& message)>;

    Application(
        const std::filesystem::path& catalogDirectory,
        const std::filesystem::path& dataDirectory
    );

    // Notifications
    void setSaveErrorHandler(SaveErrorHandler handler);

    LoadStatus activeGameStatus() const;
    LoadStatus completedStatus() const;

    // Queries
    const GameSession* session() const;  // nullptr if there is none
    bool difficultyCompleted() const;    // This victory was the last one

    // Session
    void newGame(Difficulty difficulty);
    bool resume();
    void returnToMenu();
    bool restart();
    bool abandon();
    void close();

    // Player actions
    bool setValue(int index, int value);
    bool toggleNote(int index, int value);
    bool erase(int index);
    bool undo();

private:
    Catalog catalog_;
    Persistence persistence_;

    std::unordered_set<std::string> completed_;
    std::optional<GameSession> session_;

    LoadStatus activeGameStatus_ = LoadStatus::Ok;
    LoadStatus completedStatus_ = LoadStatus::Ok;

    bool completedPending_ = false;  // completed_ is not on disk yet
    bool victorySaved_ = false;      // Nothing left to save
    bool difficultyCompleted_ = false;

    std::string saveError_;          // Empty if saving works
    SaveErrorHandler saveErrorHandler_;

    bool isPlaying() const;
    bool isFinished() const;

    template <typename Action>
    bool play(Action action);

    Puzzle selectPuzzle(Difficulty difficulty);

    void registerVictory();
    void saveCompletedIfPending();
    void save();     // Throws if it fails
    void autosave(); // Notifies if it fails
};