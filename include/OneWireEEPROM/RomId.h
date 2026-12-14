// SPDX-License-Identifier: MIT
#pragma once

#include <array>
#include <cstdint>

namespace onewireeeprom {

// Bus byte order: family, six serial bytes (least significant first), CRC.
using RomId = std::array<std::uint8_t, 8>;

constexpr std::uint8_t familyCode(const RomId& rom) noexcept {
    return rom[0];
}

// Checks only the mathematical CRC. It does not prove presence, authenticity,
// an exact part, a supported command set or valid TEDS. All-zero data has CRC 0.
bool romCrcValid(const RomId& rom) noexcept;

} // namespace onewireeeprom
