#pragma once

#include <cstdint>
#include <string_view>

// Standard CRC-32 (the same used by Ethernet, PNG and gzip).
// Detects accidental damage. It is not a security mechanism.
constexpr std::uint32_t crc32(std::string_view data) noexcept {
    std::uint32_t crc = 0xFFFFFFFF;

    for (const char c : data) {
        crc ^= static_cast<std::uint8_t>(c);

        for (int bit = 0; bit < 8; ++bit) {
            const bool lowBit = (crc & 1) != 0;

            crc >>= 1;

            if (lowBit) {
                crc ^= 0xEDB88320;
            }
        }
    }

    return ~crc;
}