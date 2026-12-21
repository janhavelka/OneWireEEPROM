// SPDX-License-Identifier: MIT
#pragma once

/// @file
/// Offline interpretation of a 64-bit 1-Wire ROM.

#include <array>
#include <cstdint>

namespace onewireeeprom {

/// Bus byte order is family, six serial bytes (least significant first), then CRC.
using RomId = std::array<std::uint8_t, 8>;

/// Read the family without checking the CRC or selecting a device profile.
/// @param rom ROM borrowed for this call.
/// @return First byte in bus order. Several parts can share this code.
constexpr std::uint8_t familyCode(const RomId& rom) noexcept {
    return rom[0];
}

/// Check only the mathematical CRC. All-zero data passes. This establishes
/// neither presence nor authenticity, exact part, command support or TEDS validity.
/// @param rom ROM borrowed for this call.
/// @return True if the eighth byte matches the CRC-8 of the first seven.
bool romCrcValid(const RomId& rom) noexcept;

} // namespace onewireeeprom
