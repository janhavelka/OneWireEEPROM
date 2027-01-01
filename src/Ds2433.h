// SPDX-License-Identifier: MIT
#pragma once
#include "OneWireEEPROM/Profile.h"

#if defined(ONEWIRE_EEPROM_PROFILE_DS2433) && ONEWIRE_EEPROM_PROFILE_DS2433
namespace onewireeeprom {
// Maxim 19-5581 10/10 pp. 6-10, 19-21. The date is not a revision number.
// ILPROG has no maximum. Neither a switched nor an idle-high supply
// can pass D033 from the typical 500 uA value.
constexpr Profile ds2433Facts() noexcept {
    Profile p{ProfileId::Ds2433, Manufacturer::MaximIntegrated, 0, 0x23,
              512, 32, 32, 1, 32, false,
              {ReadEffect::OverwriteTarget, CopyOrigin::LastLowZero, FrameCrc::None, 0x1f, 0x40}};
    p.startupUs = 5; // Note 6 at 5 kohm. Require owner-reviewed charging and presence exclusion too.
    p.maximumMv = 6000;
    p.sinkMa = 4; // VOL at 0.4 V, p. 20.
    p.readImplemented = true;
    // IL is typical only (DC table p. 20). Require an owner bound.
    return p;
}
constexpr Profile ds2433 = ds2433Facts();
bool fitsDs2433(const LineEnvelope& envelope) noexcept;
} // namespace onewireeeprom
#endif
