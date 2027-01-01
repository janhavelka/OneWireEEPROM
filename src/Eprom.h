// SPDX-License-Identifier: MIT
#pragma once
#include "OneWireEEPROM/Profile.h"

#if ONEWIRE_EEPROM_PROFILE_DS2502 || ONEWIRE_EEPROM_PROFILE_DS2505 || ONEWIRE_EEPROM_PROFILE_DS2506 || ONEWIRE_EEPROM_PROFILE_GX2505
#define OWE_EPROM 1
namespace onewireeeprom {

inline bool fitsEprom(const LineEnvelope& e) noexcept;

// No EEPROM scratchpad, copy authorization, alternating completion or power path.
// The byte programming buffer is outside this read-only interface.
constexpr Profile epromFacts(ProfileId id, std::uint8_t revision, std::uint8_t family,
                             std::size_t capacity, std::uint32_t minimumMv,
                             FrameCrc crc, const EpromMap& map,
                             Manufacturer maker = Manufacturer::MaximIntegrated) noexcept {
    Profile p{id, maker, revision, family,
              capacity, 32, 0, 0, 32, true, {ReadEffect::Preserve, CopyOrigin::None}};
    p.commands.memoryCrc = crc;
    p.commands.completion = 0;
    p.minimumMv = minimumMv;
    p.maximumMv = 6000;
    // Unprogrammed data (DS2502 p. 11, DS2505/6 p. 12). AA has a separate map.
    p.erasedByte = std::optional<std::uint8_t>{0xff};
    p.readImplemented = true;
    p.eprom = &map;
    // IL is typical only (DC table pp. 21, 23 and 24). Require an owner bound.
    p.timing = fitsEprom;
    p.requiresPopulation = true;
    p.sinkMa = 4; // VOL at 0.4 V in the DC table.
    p.maximumPullupOhm = 5000; // Short-line worksheet policy, note 9.
    return p;
}

inline bool fitsEprom(const LineEnvelope& e) noexcept {
    // Standard AC tables pp. 21, 23 and 24. Use the tighter reset
    // window for all, including rise before the next high interval.
    // The write figures exclude both maxima: DS2502 p. 19, DS2505 p. 19,
    // DS2506 p. 20, GX2505 pp. 19-20.
    return e.speed == WireSpeed::Standard && e.resetHighNs >= 480000 &&
           e.resetLow.minNs >= 480000 && std::uint64_t{e.resetLow.maxNs} + e.riseNs < 960000 &&
           e.slot.maxNs < 120000 && e.writeZero.minNs >= 60000 && e.writeOne.minNs >= 1000 &&
           e.writeOne.maxNs < 15000;
}

inline Range epromStatusSpace(const EpromMap& map, std::size_t address) noexcept {
    // The small format has one complete status frame, including factory bytes.
    if (!map.redirectLocks.length) return {0, 8};
    for (auto span : {map.pageLocks, map.redirectLocks, map.usage, map.redirects})
        if (address >= span.offset && address - span.offset < span.length) return span;
    return {};
}

} // namespace onewireeeprom
#endif

namespace onewireeeprom {
inline constexpr bool isEprom(const Profile& p) noexcept {
#if OWE_EPROM
    return p.eprom != nullptr;
#else
    (void)p;
    return false;
#endif
}
} // namespace onewireeeprom
