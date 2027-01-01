// SPDX-License-Identifier: MIT
#pragma once
#include "OneWireEEPROM/Memory.h"

#if defined(ONEWIRE_EEPROM_PROFILE_DS2430A) && ONEWIRE_EEPROM_PROFILE_DS2430A
#define OWE_DS2430A
namespace onewireeeprom {
constexpr std::uint8_t ds2430aKey = 0xa5;
constexpr std::uint8_t ds2430aCopy = 0x55;
constexpr std::uint8_t ds2430aCopyAndLock = 0x5a;
constexpr Region ds2430aLock{RegionKind::Lock, {0, 1}};
constexpr Region ds2430aRegister{RegionKind::Otp, {0, 8}};
Status verifyKeyedCopy(UnitResult& record, const std::uint8_t* intended,
                       const std::uint8_t* actual, bool persistent) noexcept;
Status applicationFootprint(const MemoryRequest& request, MemoryPlan& plan) noexcept;
Status checkApplicationScope(const MemoryRequest& request, const MemoryPlan& plan,
                             const MemoryGrant& grant, const MemoryGrant* eeprom) noexcept;

// ADI 19-5236 Rev 3/26 pp. 2, 5-8, 16-17. Fig. 6 has neither
// TA/E/S nor CRC nor completion reply. Both copies use note 19.
constexpr Profile ds2430a = [] {
    Profile p{ProfileId::Ds2430a, Manufacturer::AnalogDevices, 26, 0x14,
              32, 32, 32, 32, 32, false,
              {ReadEffect::ReloadScratchpad, CopyOrigin::LastKeyRisePlusReh,
               FrameCrc::None, 0, 0, AddressOrder::Single, FrameCrc::None, FrameCrc::None, 0},
              CopyRequirement{500, 2800, 5250, 5, 10000}};
    p.startupUs = 0; // No numeric startup claim. Require the reviewed line's settling interval.
    p.readImplemented = p.writeImplemented = true;
    p.idleNa = 5000;
    p.multidropRecovery = MultidropRecovery::ExtendPassive; // p. 14
    return p;
}();

bool fitsDs2430a(const LineEnvelope& envelope) noexcept;
} // namespace onewireeeprom
#endif
