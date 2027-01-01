// SPDX-License-Identifier: MIT
#pragma once
#include "Eprom.h"

#if ONEWIRE_EEPROM_PROFILE_DS2502
namespace onewireeeprom {
extern const EpromMap ds2502Map;
constexpr Profile ds2502 = epromFacts(ProfileId::Ds2502, 15, 0x09, 128, 2800, FrameCrc::Split8, ds2502Map);
} // namespace onewireeeprom
#endif
