// SPDX-License-Identifier: MIT
#pragma once
#include "OneWireEEPROM/Profile.h"

#if defined(ONEWIRE_EEPROM_PROFILE_DS24B33A) && ONEWIRE_EEPROM_PROFILE_DS24B33A
namespace onewireeeprom {
// ADI 19-5759 Rev 6 pp. 2-4, 9-13, 20. Use a complete aligned page
// for write CRC coverage and corroborate every preserved neighbor.
constexpr Profile ds24b33a = [] {
    Profile p{ProfileId::Ds24b33A, Manufacturer::AnalogDevices, 6, 0x23,
              512, 32, 32, 1, 32, false,
              {ReadEffect::OverwriteTargetAndScratchpad, CopyOrigin::LastEsRise, FrameCrc::None, 0x1f, 0x40},
              CopyRequirement{2000, 2800, 5250, 0, 6000}};
    p.startupUs = 2000; // Note 25, after VPUP reaches 2.8 V at the new participant.
    p.readImplemented = p.writeImplemented = true;
    p.idleNa = 30000;
    p.multidropRecovery = MultidropRecovery::ExtendPassive; // p. 20
    return p;
}();
bool fitsDs24b33A(const LineEnvelope& envelope) noexcept;
} // namespace onewireeeprom
#endif
