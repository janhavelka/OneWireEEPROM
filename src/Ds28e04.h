// SPDX-License-Identifier: MIT
#pragma once
#include "OneWireEEPROM/Memory.h"

#if defined(ONEWIRE_EEPROM_PROFILE_DS28E04) && ONEWIRE_EEPROM_PROFILE_DS28E04
#define OWE_DS28E04 1
#else
#define OWE_DS28E04 0
#endif

namespace onewireeeprom {
#if OWE_DS28E04
// Maxim 19-6134 Rev 12/11 pp. 2-4, 6-8, 12-16, 20, 30.
// F0 preserves staging and has no payload CRC. A5 drives outputs.
bool fitsExternalLine(const LineEnvelope& e) noexcept;
Status checkPageControls(const MemoryPlan& plan, const std::uint8_t* bytes) noexcept;
constexpr Profile e04 = [] {
    Profile p{ProfileId::Ds28e04, Manufacturer::MaximIntegrated, 11, 0x1c,
              512, 32, 32, 1, 32, true,
              {ReadEffect::Preserve, CopyOrigin::LastEsRisePlusReh, FrameCrc::Inverted16, 0x1f, 0x40},
              CopyRequirement{1000, 2800, 5250, 5, 10000}};
    p.readImplemented = p.writeImplemented = p.externalAddress = true;
    p.protectedRefresh = true;
    p.checkRegisters = checkPageControls;
    p.protectionBlockBytes = 32;
    p.timing = fitsExternalLine;
    p.multidropRecovery = MultidropRecovery::ExtendPassive; // p. 29
    // p. 2 gives IL only with open address pins. Require the wired bound.
    p.requiresPopulation = true;
    return p;
}();

bool fitsExternalTiming(const LineEnvelope& e, std::uint32_t minimumMv) noexcept;
bool validExternalRom(const Profile& profile, RomId rom) noexcept;
Status checkExternalList(const LineEnvelope* line) noexcept;
Status checkExternal(BusBinding binding, Identity identity, const RomId& rom,
                     OperatingWindow window, bool program = false) noexcept;
constexpr bool pioFields(Range range) noexcept {
    return ((range.offset == 0x221 || range.offset == 0x222) && range.length == 1) ||
           (range.offset == 0x223 && range.length == 3) ||
           (range.offset == 0x225 && range.length == 1);
}
#endif
} // namespace onewireeeprom
