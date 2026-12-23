#pragma once

#include "catalog.hpp"
#include "game.hpp"
#include "persistence.hpp"

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>

// Measures played time. It never runs on its own:
// the total is calculated when requested.
class SessionTimer {
public:
    using Clock = std::chrono::steady_clock;

    explicit SessionTimer(std::uint64_t initialSeconds = 0);

    void start(Clock::time_point now = Clock::now());
    void stop(Clock::time_point now = Clock::now());

    bool isRunning() const;

    std::uint64_t elapsedSeconds(
        Clock::time_point now = Clock::now()
    ) const;

private:
    Clock::duration accumulated_{};
    std::optional<Clock::time_point> startedAt_;
};

enum class SessionState {
    Playing,
    Paused,
    Finished
};

struct GameSession {
    Game game;
    std::string puzzleId;
    Difficulty difficulty;
    SessionTimer timer;

    // Both start with the timer stopped.
    static GameSession fromPuzzle(const Puzzle& puzzle);
    static GameSession fromSaved(const SavedGame& saved);

    SavedGame toSaved(
        SessionTimer::Clock::time_point now =
            SessionTimer::Clock::now()
    ) const;

    SessionState state() const;
};