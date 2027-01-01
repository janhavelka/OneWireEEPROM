// SPDX-License-Identifier: MIT
#pragma once
#include "OneWireEEPROM/Profile.h"

#if defined(ONEWIRE_EEPROM_PROFILE_DS28E54) && ONEWIRE_EEPROM_PROFILE_DS28E54
namespace onewireeeprom {
bool fitsDs28e54(const LineEnvelope& envelope) noexcept;
// ADI 19-101573 Rev 2, Tables 1, 3 and 5-16. Only pages 0-3
// and the first eight bytes of page 4 have public driver routes.
constexpr Profile ds28e54 = [] {
    Profile p{ProfileId::Ds28e54, Manufacturer::AnalogDevices, 2, 0x2d,
              128, 32, 8, 8, 8, true,
              {ReadEffect::InvalidateCopy, CopyOrigin::AuthorizationEnd, FrameCrc::Inverted16, 7, 0x58},
              CopyRequirement{1200, 1710, 5250, 0, 10000}};
    // Retire staging on F0 by policy. No promise about internal state.
    p.readImplemented = p.writeImplemented = p.pairedReads = true;
    p.userByteEdit = true; // Tables 3, 9 and 13 allow the user fields in page 4.
    p.copyLockBytes = 16;
    p.multidropRecovery = MultidropRecovery::ExtendPassive; // Rev 2 pp. 5, 13.
    // Page 11 also caps standard operation at 11.7 kbit/s.
    p.minimumSlotNs = 85471; // ceil(1e9 / 11700)
    p.idleNa = 20000;
    p.timing = fitsDs28e54;
    p.requiresPopulation = true;
    return p;
}();
} // namespace onewireeeprom
#endif
