// SPDX-License-Identifier: MIT
#pragma once
#include "TmfProfile.h"

#if defined(ONEWIRE_EEPROM_PROFILE_TMF0064) && ONEWIRE_EEPROM_PROFILE_TMF0064
namespace onewireeeprom {
// TI SLVSJQ6A pp. 5-6, 8-12, 15-21.
constexpr Profile tmf0064 = tmfFacts(ProfileId::Tmf0064, 1, 0xc3, 8096);
} // namespace onewireeeprom
#endif
