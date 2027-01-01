// SPDX-License-Identifier: MIT
#pragma once
#include "Tmf0008.h"
#include "Tmf0020.h"
#include "Tmf0064.h"

namespace onewireeeprom {
inline constexpr bool isTmf(const Profile& profile) noexcept {
#if ONEWIRE_EEPROM_PROFILE_TMF0008 || ONEWIRE_EEPROM_PROFILE_TMF0020 || ONEWIRE_EEPROM_PROFILE_TMF0064
    return profile.manufacturer == Manufacturer::TexasInstruments;
#else
    (void)profile;
    return false;
#endif
}
} // namespace onewireeeprom

#if ONEWIRE_EEPROM_PROFILE_TMF0008 || ONEWIRE_EEPROM_PROFILE_TMF0020 || ONEWIRE_EEPROM_PROFILE_TMF0064
#define OWE_TMF
#include "OneWireEEPROM/Memory.h"

namespace onewireeeprom {
struct Session;
struct TmfMap {
    std::size_t blockBytes;
    Range controls;
    std::size_t lock; // First of block lock, register lock, factory lock and two ID bytes.
};

TmfMap mapTmf0008() noexcept;
TmfMap mapTmf0020() noexcept;
TmfMap mapTmf0064() noexcept;
TmfMap tmfMap(ProfileId id) noexcept;
bool fitsTmf(const LineEnvelope& e) noexcept;
Range tmfStatusSpace(ProfileId id, std::size_t address) noexcept;
Status planTmfEdit(const MemoryRequest& request, MemoryPlan& plan) noexcept;
Status checkTmfControls(const MemoryPlan& plan, const MemorySource& source,
                        Session& session, std::uint8_t* scratch) noexcept;
} // namespace onewireeeprom
#endif
