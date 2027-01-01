// SPDX-License-Identifier: MIT
#pragma once
#include "Eprom.h"

#if ONEWIRE_EEPROM_PROFILE_DS2506
namespace onewireeeprom {
extern const EpromMap ds2506Map;
constexpr Profile ds2506 = epromFacts(ProfileId::Ds2506, 0, 0x0f, 8192, 2800, FrameCrc::Split16, ds2506Map);
} // namespace onewireeeprom
#endif
