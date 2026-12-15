#pragma once

#include "catalog.hpp"
#include "game.hpp"

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <unordered_set>

struct SavedGame {
    std::string puzzleId;
    Difficulty difficulty = Difficulty::Easy;
    std::uint64_t elapsedSeconds = 0;
    Game::State gameState{};
};

class Persistence {
public:
    static std::filesystem::path defaultDirectory();

    explicit Persistence(
        const std::filesystem::path& directory = defaultDirectory()
    );

    // Completed puzzles
    void saveCompleted(
        const std::unordered_set<std::string>& completed
    ) const;

    std::unordered_set<std::string> loadCompleted() const;

    // Active game
    void saveActiveGame(const SavedGame& saved) const;
    std::optional<SavedGame> loadActiveGame() const;
    void clearActiveGame() const;

private:
    std::filesystem::path directory_;

    static void atomicWrite(
        const std::filesystem::path& path,
        const std::string& content
    );
};
