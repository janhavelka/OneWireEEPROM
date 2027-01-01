// SPDX-License-Identifier: MIT
#pragma once
#include "OneWireEEPROM/Profile.h"

#if ONEWIRE_EEPROM_PROFILE_TMF0008 || ONEWIRE_EEPROM_PROFILE_TMF0020 || ONEWIRE_EEPROM_PROFILE_TMF0064
namespace onewireeeprom {
bool fitsTmf(const LineEnvelope&) noexcept;
bool fitsTmfWindow(const OperatingWindow&) noexcept;
// Common TI SDQ geometry and command evidence, pp. 5-6, 8-12 and 15-21.
// Nominal startup is a policy minimum. No programming current bound.
constexpr Profile tmfFacts(ProfileId id, std::uint8_t revision,
                           std::uint8_t family, std::size_t capacity) noexcept {
    Profile p{id, Manufacturer::TexasInstruments, revision, family,
              capacity, 32, 32, 1, 32, true,
              {ReadEffect::InvalidateCopy, CopyOrigin::AuthorizationEnd, FrameCrc::Inverted16, 0x1f, 0x40}};
    p.commands.memoryCrc = FrameCrc::Inverted16;
    p.idleNa = 14000; // TI p. 5, idle only.
    p.timing = fitsTmf;
    p.supplyTable = fitsTmfWindow;
    p.minimumMv = 3130;
    p.minimumC = -10;
    p.startupUs = 10000;
    p.readImplemented = true;
    return p;
}
} // namespace onewireeeprom
#endif
