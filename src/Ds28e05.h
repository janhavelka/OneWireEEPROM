// SPDX-License-Identifier: MIT
#pragma once
#include "OneWireEEPROM/Memory.h"

namespace onewireeeprom {

constexpr bool segmentRelease(const Profile& p) noexcept {
#if ONEWIRE_EEPROM_PROFILE_DS28E05
    return p.commands.origin == CopyOrigin::ReleaseRise;
#else
    (void)p;
    return false;
#endif
}

#if ONEWIRE_EEPROM_PROFILE_DS28E05
bool fitsSegmentTiming(const LineEnvelope& e) noexcept;
Status checkSegmentControls(const MemoryPlan& plan, const std::uint8_t* bytes) noexcept;
Status planSegmentControl(const MemoryRequest& request, MemoryPlan& plan) noexcept;
Status mergeProtection(const MemoryPlan& plan, const ControlCheck& history,
                       std::uint8_t* raw, std::uint8_t& code) noexcept;

// Maxim 19-6568 Rev 3 pp. 2-3, 5-11, 15. No scratchpad, no E/S.
inline constexpr Profile ds28e05 = [] {
    Profile p{ProfileId::Ds28e05, Manufacturer::MaximIntegrated, 3, 0x0d,
              112, 16, 0, 2, 2, true,
              {ReadEffect::Preserve, CopyOrigin::ReleaseRise, FrameCrc::None, 0, 0},
              CopyRequirement{400, 1690, 3630, 0, 16000, WireSpeed::Overdrive}};
    p.minimumMv = 1710;
    p.maximumMv = 3630;
    p.idleNa = 20000;
    p.sinkMa = 4;
    p.maximumPullupOhm = 1500;
    p.minimumSlotNs = 13000;
    p.requiresPopulation = true;
    p.multidropRecovery = MultidropRecovery::ExtendAlways;
    p.timing = fitsSegmentTiming;
    p.protectionBlockBytes = 16;
    p.copyLockBytes = 4;
    p.checkRegisters = checkSegmentControls;
    p.readImplemented = p.writeImplemented = true;
    return p;
}();
#endif
} // namespace onewireeeprom
