#include "game_controller.hpp"

#include <QDebug>

#include <algorithm>
#include <exception>

GameController::GameController(
    Application& application,
    QObject* parent
)
    : QObject(parent),
      application_(application)
{
    // It only asks for the time. SessionTimer does the measuring.
    clock_.setInterval(200);
    connect(&clock_, &QTimer::timeout,
            this, &GameController::updateTime);

    updateView();
}

// --------------------------------------------------
// Data for the screen
// --------------------------------------------------

BoardModel* GameController::board() {
    return &board_;
}

bool GameController::hasState(SessionState state) const {
    const GameSession* session = application_.session();
    return session && session->state() == state;
}

bool GameController::playing() const {
    return hasState(SessionState::Playing);
}

bool GameController::finished() const {
    return hasState(SessionState::Finished);
}

bool GameController::canContinue() const {
    return hasState(SessionState::Paused);
}

bool GameController::canUndo() const {
    return playing() && application_.session()->game.canUndo();
}

bool GameController::difficultyCompleted() const {
    return application_.difficultyCompleted();
}

int GameController::difficulty() const {
    const GameSession* session = application_.session();
    return session ? static_cast<int>(session->difficulty) : NONE;
}

qint64 GameController::elapsedSeconds() const {
    const GameSession* session = application_.session();

    return session
        ? static_cast<qint64>(session->timer.elapsedSeconds())
        : 0;
}

// --------------------------------------------------
// Selection and notes mode
// --------------------------------------------------

int GameController::selected() const {
    return selected_;
}

void GameController::setSelected(int index) {
    if (index < NONE || index >= board_.rowCount() ||
        index == selected_) {
        return;
    }

    selected_ = index;
    emit selectedChanged();
}

void GameController::moveSelection(int rows, int columns) {
    if (selected_ == NONE) {
        setSelected(40);  // Center of the board
        return;
    }

    // The selection stops at the edges.
    const int row = std::clamp(selected_ / 9 + rows, 0, 8);
    const int column = std::clamp(selected_ % 9 + columns, 0, 8);

    setSelected(row * 9 + column);
}

bool GameController::notesMode() const {
    return notesMode_;
}

void GameController::setNotesMode(bool enabled) {
    if (enabled == notesMode_) {
        return;
    }

    notesMode_ = enabled;
    emit notesModeChanged();
}

// --------------------------------------------------
// Actions
// --------------------------------------------------

bool GameController::newGame(int difficulty) {
    if (difficulty < static_cast<int>(Difficulty::Easy) ||
        difficulty > static_cast<int>(Difficulty::Expert)) {
        return false;
    }

    // An exception must not reach QML.
    try {
        application_.newGame(static_cast<Difficulty>(difficulty));
    } catch (const std::exception& error) {
        qWarning() << "Cannot start a new game:" << error.what();
        return false;
    }

    setSelected(NONE);
    setNotesMode(false);
    updateView();

    return true;
}

void GameController::resume() {
    application_.resume();
    updateView();
}

void GameController::returnToMenu() {
    application_.returnToMenu();
    updateView();
}

void GameController::enterDigit(int digit) {
    if (selected_ == NONE || digit < 1 || digit > 9) {
        return;
    }

    if (notesMode_) {
        application_.toggleNote(selected_, digit);
    } else {
        application_.setValue(selected_, digit);
    }

    updateView();
}

void GameController::erase() {
    if (selected_ == NONE) {
        return;
    }

    application_.erase(selected_);
    updateView();
}

void GameController::undo() {
    application_.undo();
    updateView();
}

// --------------------------------------------------
// Update
// --------------------------------------------------

void GameController::updateView() {
    // The session may have been replaced: always ask for it again.
    const GameSession* session = application_.session();

    board_.refresh(session ? &session->game : nullptr);

    if (!playing()) {
        clock_.stop();
    } else if (!clock_.isActive()) {
        clock_.start();
    }

    updateTime();
    emit gameChanged();
}

void GameController::updateTime() {
    const qint64 seconds = elapsedSeconds();

    if (seconds != shownSeconds_) {
        shownSeconds_ = seconds;
        emit timeChanged();
    }
}