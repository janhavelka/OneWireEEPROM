// SPDX-License-Identifier: MIT
#pragma once
#include "TmfProfile.h"

#if defined(ONEWIRE_EEPROM_PROFILE_TMF0008) && ONEWIRE_EEPROM_PROFILE_TMF0008
namespace onewireeeprom {
// TI SLVSIV3 pp. 5-6, 8-12, 15-21.
constexpr Profile tmf0008 = tmfFacts(ProfileId::Tmf0008, 0, 0x23, 960);
} // namespace onewireeeprom
#endif
