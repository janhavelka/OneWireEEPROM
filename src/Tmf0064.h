// SPDX-License-Identifier: MIT
#pragma once
#include "OneWireEEPROM/Profile.h"

#if defined(ONEWIRE_EEPROM_PROFILE_TMF0064) && ONEWIRE_EEPROM_PROFILE_TMF0064
namespace onewireeeprom {
// TI SLVSJQ6A pp. 5-6, 8-12, 15-21. Nominal startup is only a policy
// minimum. The idle current is not a bound for programming.
constexpr Profile tmf0064 = [] {
    Profile p{ProfileId::Tmf0064, Manufacturer::TexasInstruments, 1, 0xc3,
              8096, 32, 32, 1, 32, true,
              {ReadEffect::InvalidateCopy, CopyOrigin::AuthorizationEnd, FrameCrc::Inverted16, 0x1f, 0x40}};
    p.commands.memoryCrc = FrameCrc::Inverted16;
    p.minimumMv = 3130;
    p.minimumC = -10;
    p.startupUs = 10000;
    p.readImplemented = true;
    return p;
}();
} // namespace onewireeeprom
#endif
