// SPDX-License-Identifier: MIT
#pragma once
#include "OneWireEEPROM/Memory.h"

#if (defined(ONEWIRE_EEPROM_PROFILE_DS28EC20) && ONEWIRE_EEPROM_PROFILE_DS28EC20) || \
    (defined(ONEWIRE_EEPROM_PROFILE_DS28EC20A) && ONEWIRE_EEPROM_PROFILE_DS28EC20A)
#define OWE_DS28EC20 1
#else
#define OWE_DS28EC20 0
#endif

namespace onewireeeprom {

constexpr bool blockControls(const Profile& p) noexcept {
    return OWE_DS28EC20 && (p.id == ProfileId::Ds28ec20 || p.id == ProfileId::Ds28ec20A);
}

constexpr Range ecRegisters{0x0a00, 32};

#if OWE_DS28EC20
bool fitsEcTiming(const LineEnvelope& e) noexcept;
bool fitsEcWindow(const OperatingWindow& w) noexcept;
bool fitsEcPower(const CopyCircuit& circuit) noexcept;
constexpr std::size_t ecBlockBytes = 256; // Rev 10 Fig. 5, eight pages per control.

// ADI 19-6067 Rev 10 pp. 3-6, 9-17, 25-27. No numeric programming
// floor is specified. Zero requires the separate table proof in planMemory.
Status checkEcControls(const MemoryPlan& plan, const std::uint8_t* bytes) noexcept;
constexpr Profile ecFacts(ProfileId id) noexcept {
    Profile p{id, Manufacturer::AnalogDevices, 10, 0x43, 2560, 32, 32, 1, 32, true,
              {ReadEffect::BadSequence, CopyOrigin::LastEsRisePlusReh, FrameCrc::Inverted16, 0x1f, 0x40},
              CopyRequirement{900, 0, 5250, 5, 10000}};
    p.commands.memoryCrc = FrameCrc::Inverted16;
    p.idleNa = id == ProfileId::Ds28ec20 ? 3500u : 30000u;
    p.timing = fitsEcTiming;
    p.multidropRecovery = MultidropRecovery::ExtendPassive; // p. 24
    p.supplyTable = fitsEcWindow;
    p.residual = fitsEcPower;
    p.minimumMv = 3135;
    p.checkRegisters = checkEcControls;
    p.protectionBlockBytes = ecBlockBytes;
    p.protectedRefresh = true; // pp. 9-10, identical data until the block is locked.
    p.readImplemented = p.writeImplemented = true;
    return p;
}

#endif
} // namespace onewireeeprom
