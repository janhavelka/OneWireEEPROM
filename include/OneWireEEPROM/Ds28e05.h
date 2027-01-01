// SPDX-License-Identifier: MIT
#pragma once

/// @file
/// DS28E05 administrative page, Rev 3 p. 7.

#include "OneWireEEPROM/Memory.h"

namespace onewireeeprom {

/// Corroborated read-only view. Discard all fields on failed read.status().
struct Ds28e05Admin {
    MemoryRead read{}; ///< Source and evidence for the entire page.
    std::array<std::uint8_t, 16> raw{}; ///< Bytes 70h-7Fh in address order.
    std::array<Protection, 7> pages{}; ///< Non-open nibbles are permanent.
    bool copyLocked{}; ///< Freezes all seven page permissions.
    UserField field{}; ///< Interpretation of raw[4..5] by the factory word at raw[6..7].
    RomId rom{}; ///< Alternate readout, checked against the selected ROM.
};

} // namespace onewireeeprom
