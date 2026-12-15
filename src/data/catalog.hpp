#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <iosfwd>
#include <optional>
#include <random>
#include <string>
#include <string_view>
#include <unordered_set>

enum class Difficulty {
    Easy,
    Medium,
    Hard,
    Expert
};

struct Puzzle {
    std::string id;
    Difficulty difficulty;
    std::array<std::uint8_t, 81> cells;
};

class Catalog {
public:
    explicit Catalog(const std::filesystem::path& directory);

    std::size_t count(Difficulty difficulty) const;

    std::optional<Puzzle> select(
        Difficulty difficulty,
        const std::unordered_set<std::string>& excluded = {}
    );

    // Shared validation and naming
    static bool isValidId(std::string_view id) noexcept;
    static const char* difficultyName(Difficulty difficulty);

private:
    static constexpr std::size_t ID_SIZE = 12;
    static constexpr std::size_t PUZZLE_SIZE = 81;
    static constexpr std::size_t RECORD_SIZE =
        ID_SIZE + 1 + PUZZLE_SIZE + 1;

    std::filesystem::path directory_;
    std::mt19937 rng_;

    std::filesystem::path filePath(Difficulty difficulty) const;
    std::ifstream openFile(Difficulty difficulty) const;

    static std::size_t countRecords(std::ifstream& file);

    static Puzzle readRecord(
        std::ifstream& file,
        Difficulty difficulty,
        std::size_t index
    );
};
