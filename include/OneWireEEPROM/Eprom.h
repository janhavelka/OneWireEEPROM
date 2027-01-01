// SPDX-License-Identifier: MIT
#pragma once

/// @file
/// Physical add-only status ranges and caller-owned TMEX diagnostics.

#include "OneWireEEPROM/Types.h"
#include <array>

namespace onewireeeprom {

/// Byte ranges in the separate AA address space. Empty fields are absent.
struct EpromMap {
    Range pageLocks{};     ///< Active-low data page protection bits.
    Range redirectLocks{}; ///< Active-low redirection protection bits, where implemented.
    Range usage{};         ///< Software bitmap, never a hardware permission.
    Range redirects{};     ///< One complemented destination per physical page.
};

/// One fully checked physical page in a TMEX traversal.
struct TmexHop {
    std::uint8_t logical{};    ///< Original logical page number.
    std::uint8_t physical{};   ///< Addressed data page number.
    std::uint8_t redirect{};   ///< Raw status byte. FFh terminates this chain.
    bool writeProtected{};     ///< Positive redirection lock evidence only. False permits change.
    std::uint16_t dataSum{};   ///< Sum of all 32 bytes. Any add-only programming lowers it.
    std::uint16_t dataCrc{};   ///< CRC-16 of all 32 bytes, for changes that keep the sum.
};

/// Exclusive caller storage through return. Inspect only the first count entries.
/// On admission failure the trace can be unchanged. Discard failed snapshots.
struct TmexTrace {
    std::array<TmexHop, 256> hops{}; ///< Maximum pages addressable by an eight-bit link.
    std::size_t count{};             ///< Checked hops across all requested pages.
    std::size_t page{};              ///< Current physical page, including a failed visit.
    std::size_t address{};           ///< Physical data or status address under examination.
    bool statusSpace{};              ///< Address refers to AA status storage.
    std::array<std::uint8_t, 256> links{}; ///< Scratch for observed AA redirect frames.
    std::array<std::uint8_t, 32> locks{};  ///< Scratch for observed AA lock frames.
};

} // namespace onewireeeprom
