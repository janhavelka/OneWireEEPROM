// SPDX-License-Identifier: MIT
#pragma once
#include "Eprom.h"

#if ONEWIRE_EEPROM_PROFILE_GX2505
namespace onewireeeprom {
extern const EpromMap gx2505Map;

// GXCAS July 2022 V2.0 pp. 4-12, 21-24. Separate first-pass A5
// header+link and payload CRCs. Exclude the low-voltage TA2 workaround.
constexpr Profile gx2505 = epromFacts(ProfileId::Gx2505, 2, 0x0b, 2048, 3000,
                                     FrameCrc::Split16, gx2505Map, Manufacturer::Gxcas);
} // namespace onewireeeprom
#endif
