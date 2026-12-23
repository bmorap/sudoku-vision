#include "application.hpp"

#include <exception>
#include <stdexcept>
#include <utility>

// --------------------------------------------------
// Startup
// --------------------------------------------------

Application::Application(
    const std::filesystem::path& catalogDirectory,
    const std::filesystem::path& dataDirectory
)
    : catalog_(catalogDirectory),
      persistence_(dataDirectory)
{
    completed_ = persistence_.loadCompleted(&completedStatus_);

    const auto saved =
        persistence_.loadActiveGame(&activeGameStatus_);

    if (!saved) {
        return;
    }

    try {
        session_ = GameSession::fromSaved(*saved);
    } catch (const std::invalid_argument&) {
        // Correct checksum but impossible time.
        activeGameStatus_ = LoadStatus::Lost;
        return;
    }

    // The application closed before registering a victory.
    if (isFinished()) {
        registerVictory();
        autosave();
    }
}

// --------------------------------------------------
// Notifications and queries
// --------------------------------------------------

void Application::setSaveErrorHandler(SaveErrorHandler handler) {
    saveErrorHandler_ = std::move(handler);

    // An error may have happened during startup.
    if (saveErrorHandler_ && !saveError_.empty()) {
        saveErrorHandler_(saveError_);
    }
}

LoadStatus Application::activeGameStatus() const {
    return activeGameStatus_;
}

LoadStatus Application::completedStatus() const {
    return completedStatus_;
}

const GameSession* Application::session() const {
    return session_ ? &*session_ : nullptr;
}

bool Application::difficultyCompleted() const {
    return difficultyCompleted_;
}

bool Application::isPlaying() const {
    return session_ && session_->state() == SessionState::Playing;
}

bool Application::isFinished() const {
    return session_ && session_->state() == SessionState::Finished;
}

// --------------------------------------------------
// Session
// --------------------------------------------------

Puzzle Application::selectPuzzle(Difficulty difficulty) {
    std::unordered_set<std::string> current;

    if (session_) {
        current.insert(session_->puzzleId);
    }

    auto excluded = completed_;
    excluded.insert(current.begin(), current.end());

    auto puzzle = catalog_.select(difficulty, excluded);

    // Everything is completed: allow repeated puzzles.
    if (!puzzle) {
        puzzle = catalog_.select(difficulty, current);
    }

    if (!puzzle) {
        throw std::runtime_error("No puzzles available");
    }

    return *puzzle;
}

void Application::newGame(Difficulty difficulty) {
    auto next = GameSession::fromPuzzle(selectPuzzle(difficulty));

    // The previous session is only replaced if both saves work.
    saveCompletedIfPending();
    persistence_.saveActiveGame(next.toSaved());

    session_ = std::move(next);
    victorySaved_ = false;
    difficultyCompleted_ = false;
    saveError_.clear();

    session_->timer.start();
}

bool Application::resume() {
    if (!session_ || isFinished()) {
        return false;
    }

    session_->timer.start();
    return true;
}

void Application::returnToMenu() {
    if (!session_) {
        return;
    }

    session_->timer.stop();
    autosave();

    // A victory that could not be saved is kept to try again.
    if (victorySaved_) {
        session_.reset();
    }
}

bool Application::restart() {
    if (!isPlaying()) {
        return false;
    }

    session_->game.reset();
    session_->timer = SessionTimer();
    session_->timer.start();

    autosave();
    return true;
}

bool Application::abandon() {
    if (!session_ || isFinished()) {
        return false;
    }

    persistence_.clearActiveGame();
    session_.reset();

    return true;
}

void Application::close() {
    if (session_) {
        session_->timer.stop();
    }

    save();
}

// --------------------------------------------------
// Player actions
// --------------------------------------------------

template <typename Action>
bool Application::play(Action action) {
    if (!isPlaying() || !action(session_->game)) {
        return false;
    }

    if (isFinished()) {
        registerVictory();
    }

    autosave();
    return true;
}

bool Application::setValue(int index, int value) {
    return play([&](Game& game) {
        return game.setValue(index, value);
    });
}

bool Application::toggleNote(int index, int value) {
    return play([&](Game& game) {
        return game.toggleNote(index, value);
    });
}

bool Application::erase(int index) {
    return play([&](Game& game) {
        return game.erase(index);
    });
}

bool Application::undo() {
    return play([](Game& game) {
        return game.undo();
    });
}

// --------------------------------------------------
// Victory and saving
// --------------------------------------------------

void Application::registerVictory() {
    session_->timer.stop();

    // A repeated puzzle was already registered.
    if (!completed_.insert(session_->puzzleId).second) {
        return;
    }

    completedPending_ = true;

    try {
        difficultyCompleted_ = !catalog_.select(
            session_->difficulty, completed_
        ).has_value();
    } catch (const std::exception&) {
        // A catalog problem must not spoil the victory.
        difficultyCompleted_ = false;
    }
}

void Application::saveCompletedIfPending() {
    if (completedPending_) {
        persistence_.saveCompleted(completed_);
        completedPending_ = false;
    }
}

// Every step can be repeated safely if a later one fails.
void Application::save() {
    if (session_ && !victorySaved_) {
        persistence_.saveActiveGame(session_->toSaved());
    }

    saveCompletedIfPending();

    if (isFinished() && !victorySaved_) {
        persistence_.clearActiveGame();
        victorySaved_ = true;
    }

    saveError_.clear();
}

void Application::autosave() {
    try {
        save();
    } catch (const std::exception& error) {
        const bool firstFailure = saveError_.empty();

        saveError_ = error.what();

        if (firstFailure && saveErrorHandler_) {
            saveErrorHandler_(saveError_);
        }
    }
}