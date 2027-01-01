// SPDX-License-Identifier: MIT
#pragma once
#include "OneWireEEPROM/Profile.h"

// Test registry only. 100 uA is a simulated load, never a TI rating.
#define OWE_TMF
namespace onewireeeprom {
bool fitsTmf(const LineEnvelope&) noexcept;
#if defined(ONEWIRE_EEPROM_PROFILE_TMF0008) && ONEWIRE_EEPROM_PROFILE_TMF0008
constexpr Profile tmf0008 = [] {
    Profile p{ProfileId::Tmf0008, Manufacturer::TexasInstruments, 0, 0x23,
              960, 32, 32, 1, 32, true,
              {ReadEffect::InvalidateCopy, CopyOrigin::AuthorizationEnd, FrameCrc::Inverted16, 0x1f, 0x40},
              CopyRequirement{100, 3130, 5250, 0, 1000}};
    p.commands.memoryCrc = FrameCrc::Inverted16;
    p.minimumMv = 3130;
    p.minimumC = -10;
    p.startupUs = 10000;
    p.readImplemented = true;
    p.writeImplemented = true;
    return p;
}();
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_TMF0020) && ONEWIRE_EEPROM_PROFILE_TMF0020
constexpr Profile tmf0020 = [] {
    Profile p{ProfileId::Tmf0020, Manufacturer::TexasInstruments, 0, 0x43,
              2560, 32, 32, 1, 32, true,
              {ReadEffect::InvalidateCopy, CopyOrigin::AuthorizationEnd, FrameCrc::Inverted16, 0x1f, 0x40},
              CopyRequirement{100, 3130, 5250, 0, 1000}};
    p.commands.memoryCrc = FrameCrc::Inverted16;
    p.minimumMv = 3130;
    p.minimumC = -10;
    p.startupUs = 10000;
    p.readImplemented = true;
    p.writeImplemented = true;
    return p;
}();
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_TMF0064) && ONEWIRE_EEPROM_PROFILE_TMF0064
constexpr Profile tmf0064 = [] {
    Profile p{ProfileId::Tmf0064, Manufacturer::TexasInstruments, 1, 0xc3,
              8096, 32, 32, 1, 32, true,
              {ReadEffect::InvalidateCopy, CopyOrigin::AuthorizationEnd, FrameCrc::Inverted16, 0x1f, 0x40},
              CopyRequirement{100, 3130, 5250, 0, 1000}};
    p.commands.memoryCrc = FrameCrc::Inverted16;
    p.minimumMv = 3130;
    p.minimumC = -10;
    p.startupUs = 10000;
    p.readImplemented = true;
    p.writeImplemented = true;
    return p;
}();
#endif
} // namespace onewireeeprom
