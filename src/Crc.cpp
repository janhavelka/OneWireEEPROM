// SPDX-License-Identifier: MIT
#include "OneWireEEPROM/Crc.h"

namespace onewireeeprom {

std::uint8_t crc8(const std::uint8_t* data, std::size_t size,
                  std::uint8_t seed) noexcept {
    auto value = seed;
    for (std::size_t i = 0; i < size; ++i) {
        value = static_cast<std::uint8_t>(value ^ data[i]);
        for (unsigned bit = 0; bit < 8; ++bit) {
            const bool feedback = (value & 1u) != 0;
            value = static_cast<std::uint8_t>(value >> 1u);
            if (feedback) {
                value = static_cast<std::uint8_t>(value ^ 0x8Cu);
            }
        }
    }
    return value;
}

std::uint16_t crc16(const std::uint8_t* data, std::size_t size,
                    std::uint16_t seed) noexcept {
    auto value = seed;
    for (std::size_t i = 0; i < size; ++i) {
        value = static_cast<std::uint16_t>(value ^ data[i]);
        for (unsigned bit = 0; bit < 8; ++bit) {
            const bool feedback = (value & 1u) != 0;
            value = static_cast<std::uint16_t>(value >> 1u);
            if (feedback) {
                value = static_cast<std::uint16_t>(value ^ 0xA001u);
            }
        }
    }
    return value;
}

} // namespace onewireeeprom
