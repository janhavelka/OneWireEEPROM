// SPDX-License-Identifier: MIT
#pragma once
#include "OneWireEEPROM/Profile.h"

#if defined(ONEWIRE_EEPROM_PROFILE_GX2431) && ONEWIRE_EEPROM_PROFILE_GX2431
namespace onewireeeprom {
bool fitsGx2431(const LineEnvelope&) noexcept;

// GXCAS V7.3 pp. 7-13. Select the common eight-byte control decoder:
// 80-83 page modes, 84 copy lock, 85 immutable selector for 86-87.
// Neither protected refresh (Q016) nor a timed copy (Q017) is admitted.
constexpr Profile gx2431 = [] {
    Profile p{ProfileId::Gx2431, Manufacturer::Gxcas, 73, 0x2d,
              128, 32, 8, 8, 8, true,
              {ReadEffect::Preserve, CopyOrigin::None, FrameCrc::Inverted16, 7, 0x58}};
    p.readImplemented = p.pairedReads = true;
    p.lastUserByteLocks = true; // Table 1 marks 0087h, but not 0086h, with an asterisk.
    // pp. 22-23: tSLOT 60 us excludes tREC 5 us. The default floor covers their sum.
    p.timing = fitsGx2431;
    p.minimumC = -55;
    p.maximumC = 125;
    p.minimumMv = 2500;
    p.maximumMv = 5500;
    p.sinkMa = 4;
    // p. 21 notes 6-7 restrict IDDS to 70 C and near-rail operation.
    // Require an owner bound and verified startup (retain the 2 ms policy).
    p.requiresPopulation = true;
    return p;
}();
} // namespace onewireeeprom
#endif
