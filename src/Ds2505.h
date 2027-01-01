// SPDX-License-Identifier: MIT
#pragma once
#include "Eprom.h"

#if ONEWIRE_EEPROM_PROFILE_DS2505
namespace onewireeeprom {
extern const EpromMap ds2505Map;
constexpr Profile ds2505 = epromFacts(ProfileId::Ds2505, 7, 0x0b, 2048, 3000, FrameCrc::Split16, ds2505Map);
} // namespace onewireeeprom
#endif
