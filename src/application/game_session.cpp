#include "game_session.hpp"

#include <stdexcept>

namespace {

// About 114 years. Protects against overflow
// if a saved file contains an absurd number.
constexpr std::uint64_t MAX_INITIAL_SECONDS = 3'600'000'000;

} // namespace

// --------------------------------------------------
// Timer
// --------------------------------------------------

SessionTimer::SessionTimer(std::uint64_t initialSeconds) {
    if (initialSeconds > MAX_INITIAL_SECONDS) {
        throw std::invalid_argument("Invalid elapsed time");
    }

    accumulated_ = std::chrono::seconds(initialSeconds);
}

void SessionTimer::start(Clock::time_point now) {
    if (!isRunning()) {
        startedAt_ = now;
    }
}

void SessionTimer::stop(Clock::time_point now) {
    if (isRunning()) {
        accumulated_ += now - *startedAt_;
        startedAt_.reset();
    }
}

bool SessionTimer::isRunning() const {
    return startedAt_.has_value();
}

std::uint64_t SessionTimer::elapsedSeconds(
    Clock::time_point now
) const {
    Clock::duration total = accumulated_;

    if (isRunning()) {
        total += now - *startedAt_;
    }

    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::seconds>(
            total
        ).count()
    );
}

// --------------------------------------------------
// Session
// --------------------------------------------------

GameSession GameSession::fromPuzzle(const Puzzle& puzzle) {
    return GameSession{
        Game(puzzle.cells),
        puzzle.id,
        puzzle.difficulty,
        SessionTimer()
    };
}

GameSession GameSession::fromSaved(const SavedGame& saved) {
    return GameSession{
        Game::fromState(saved.gameState),
        saved.puzzleId,
        saved.difficulty,
        SessionTimer(saved.elapsedSeconds)
    };
}

SavedGame GameSession::toSaved(
    SessionTimer::Clock::time_point now
) const {
    return SavedGame{
        puzzleId,
        difficulty,
        timer.elapsedSeconds(now),
        game.exportState()
    };
}

SessionState GameSession::state() const {
    if (game.isSolved()) {
        return SessionState::Finished;
    }

    if (timer.isRunning()) {
        return SessionState::Playing;
    }

    return SessionState::Paused;
}