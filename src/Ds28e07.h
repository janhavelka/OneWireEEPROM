// SPDX-License-Identifier: MIT
#pragma once
#include "OneWireEEPROM/Profile.h"

#if defined(ONEWIRE_EEPROM_PROFILE_DS28E07) && ONEWIRE_EEPROM_PROFILE_DS28E07
namespace onewireeeprom {
// ADI 19-7674 Rev 7, pp. 2-4, 7-13. Only Fig. 5's eight administrative
// bytes are accessible beyond data. Q013 excludes 00FFh, even as a probe.
constexpr Profile ds28e07Facts() noexcept {
    Profile p{ProfileId::Ds28e07, Manufacturer::AnalogDevices, 7, 0x2d,
              128, 32, 8, 8, 8, true,
              {ReadEffect::Preserve, CopyOrigin::LastEsRisePlusReh, FrameCrc::Inverted16, 7, 0x58}};
    p.minimumMv = 3000;
    p.ratedSinkMa = 10; // p. 2, absolute maximum. Other parts allow 20 mA or have a 4 mA limit.
    p.readImplemented = true;
    p.copyLockBytes = 16;
    p.protectedRefresh = true;
    // Q021: no standard tREHMAX for note 20. Leave copy empty. The
    // overdrive zero offset gives no standard-speed or switched authority.
    p.idleNa = 6700;
    p.multidropRecovery = MultidropRecovery::ExtendPassive; // p. 18
    return p;
}

constexpr Profile ds28e07 = ds28e07Facts();
bool fitsDs28e07(const LineEnvelope& envelope) noexcept;
} // namespace onewireeeprom
#endif
