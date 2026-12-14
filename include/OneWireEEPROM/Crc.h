// SPDX-License-Identifier: MIT
#pragma once

#include <cstddef>
#include <cstdint>

namespace onewireeeprom {

// Reflected 1-Wire CRC-8: x^8 + x^5 + x^4 + 1, initial value normally zero.
// No final XOR. The seed supports incremental calls over one frame.
// data must address size readable bytes; nullptr is permitted only for size == 0.
std::uint8_t crc8(const std::uint8_t* data, std::size_t size,
                  std::uint8_t seed = 0) noexcept;

// Reflected CRC-16: x^16 + x^15 + x^2 + 1, initial value normally zero.
// Returns the raw accumulator, not its complemented on-wire representation.
// Framing, seeds, inversion and byte order are determined by the exact command.
// data has the same lifetime and bounds requirements as crc8.
std::uint16_t crc16(const std::uint8_t* data, std::size_t size,
                    std::uint16_t seed = 0) noexcept;

} // namespace onewireeeprom
