// SPDX-License-Identifier: MIT
#pragma once

/// @file
/// Caller declarations for one physical target.

#include "OneWireEEPROM/Memory.h"

namespace onewireeeprom {

/// Copied at bind. Retire the binding on a change of identity evidence.
struct Config {
    RomId rom{};            ///< Complete ordinary ROM in wire order, including CRC.
    Identity identity{};    ///< Exact profile, DS2431 marking class and provenance.
    OperatingWindow window{}; ///< Conditions reviewed for this target and route.
    bool unique{};          ///< Owner assures physical uniqueness or isolation. Also required live.
    std::uint32_t offlineThreshold{3}; ///< Nonzero consecutive transport faults before lockout.
    ProfileSelection selection{}; ///< Driver client's expectation, even on an already bound Bus.
};

} // namespace onewireeeprom
