// SPDX-License-Identifier: MIT
#pragma once
#include "OneWireEEPROM/Profile.h"

namespace onewireeeprom {
// Only the native simulation executable sees this record. Independent
// Rev 7 Fig. 5-7 geometry, notes 19-20 load and hold. The 6 us offset
// is a synthetic test input, NOT an ADI limit or a supported mode.
constexpr Profile ds28e07 = [] {
    Profile p{ProfileId::Ds28e07, Manufacturer::AnalogDevices, 7, 0x2d,
              128, 32, 8, 8, 8, true,
              {ReadEffect::Preserve, CopyOrigin::LastEsRisePlusReh, FrameCrc::Inverted16, 7, 0x58},
              CopyRequirement{1200, 3000, 5250, 6, 12000}};
    p.minimumMv = 3000;
    p.idleNa = 6700;
    p.readImplemented = p.writeImplemented = p.pageProvisioning = true;
    p.copyLockBytes = 16;
    p.userByteEdit = true;
    p.protectedRefresh = true;
    return p;
}();
bool fitsDs28e07(const LineEnvelope& envelope) noexcept;
} // namespace onewireeeprom
