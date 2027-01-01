// SPDX-License-Identifier: MIT
#pragma once
#include "TmfProfile.h"

// Test registry only. 100 uA is a simulated load, never a TI rating.
#define OWE_TMF
namespace onewireeeprom {
bool fitsTmf(const LineEnvelope&) noexcept;
constexpr Profile simulatedTmf(Profile p) noexcept {
    p.copy = std::optional<CopyRequirement>{{100, 3130, 5250, 0, 1000}};
    p.writeImplemented = true;
    return p;
}
#if defined(ONEWIRE_EEPROM_PROFILE_TMF0008) && ONEWIRE_EEPROM_PROFILE_TMF0008
constexpr Profile tmf0008 = simulatedTmf(tmfFacts(ProfileId::Tmf0008, 0, 0x23, 960));
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_TMF0020) && ONEWIRE_EEPROM_PROFILE_TMF0020
constexpr Profile tmf0020 = simulatedTmf(tmfFacts(ProfileId::Tmf0020, 0, 0x43, 2560));
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_TMF0064) && ONEWIRE_EEPROM_PROFILE_TMF0064
constexpr Profile tmf0064 = simulatedTmf(tmfFacts(ProfileId::Tmf0064, 1, 0xc3, 8096));
#endif
} // namespace onewireeeprom
