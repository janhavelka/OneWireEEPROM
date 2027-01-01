// SPDX-License-Identifier: MIT
#pragma once
#include "OneWireEEPROM/Profile.h"

#if ONEWIRE_EEPROM_PROFILE_GXE00
namespace onewireeeprom {
bool fitsGxe00(const LineEnvelope& e) noexcept;

// GXCAS V2.0 April 2023 pp. 1, 3, 5-9, 21-23. F0 reloads all
// 32 bytes before reading. No data CRC. No validated copy timing origin.
constexpr Profile gxe00 = [] {
    Profile p{ProfileId::Gxe00, Manufacturer::Gxcas, 2, 0x14,
              32, 32, 32, 32, 32, false,
              {ReadEffect::ReloadScratchpad, CopyOrigin::None,
               FrameCrc::None, 0, 0, AddressOrder::Single, FrameCrc::None, FrameCrc::None, 0}};
    p.readImplemented = true;
    p.timing = fitsGxe00;
    p.minimumSlotNs = 65360; // Round up at 15.3 kbit/s, also meets the 65 us minimum.
    p.startupUs = 0; // No numeric startup claim. Require reviewed settling before reset.
    p.requiresPopulation = true;
    p.multidropRecovery = MultidropRecovery::ExtendPassive; // p. 19, single-device tREC.
    p.idleNa = 15000;
    p.sinkMa = 4;
    return p;
}();
} // namespace onewireeeprom
#endif
