// SPDX-License-Identifier: MIT
#pragma once
#include "TmfProfile.h"

#if defined(ONEWIRE_EEPROM_PROFILE_TMF0020) && ONEWIRE_EEPROM_PROFILE_TMF0020
namespace onewireeeprom {
// TI SLVSJQ4 pp. 5-6, 8-12, 15-21.
constexpr Profile tmf0020 = tmfFacts(ProfileId::Tmf0020, 0, 0x43, 2560);
} // namespace onewireeeprom
#endif
