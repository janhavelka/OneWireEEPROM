// SPDX-License-Identifier: MIT
#pragma once

/// @file
/// Incremental CRCs for 1-Wire frames.

#include <cstddef>
#include <cstdint>

namespace onewireeeprom {

/// Compute reflected 1-Wire CRC-8 (x^8 + x^5 + x^4 + 1).
/// @param data Borrowed readable bytes for this call. May be null only for size zero.
/// @param size Number of bytes to process.
/// @param seed Previous accumulator, normally zero at frame start.
/// @return Raw accumulator without final XOR, unchanged for empty input.
std::uint8_t crc8(const std::uint8_t* data, std::size_t size,
                  std::uint8_t seed = 0) noexcept;

/// Compute reflected CRC-16 (x^16 + x^15 + x^2 + 1).
/// The command determines framing, seed, inversion and wire byte order.
/// @param data Borrowed readable bytes for this call. May be null only for size zero.
/// @param size Number of bytes to process.
/// @param seed Previous accumulator, normally zero at frame start.
/// @return Raw accumulator before complementation, unchanged for empty input.
std::uint16_t crc16(const std::uint8_t* data, std::size_t size,
                    std::uint16_t seed = 0) noexcept;

} // namespace onewireeeprom
