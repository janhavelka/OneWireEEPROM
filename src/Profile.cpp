// SPDX-License-Identifier: MIT
#include "OneWireEEPROM/Profile.h"
#include "OneWireEEPROM/Memory.h"
#include <iterator>
#include "Tmf.h"
#include "Ds28ec20.h"
#if defined(ONEWIRE_EEPROM_PROFILE_DS28E07) && ONEWIRE_EEPROM_PROFILE_DS28E07
#include "Ds28e07.h"
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_DS2433) && ONEWIRE_EEPROM_PROFILE_DS2433
#include "Ds2433.h"
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_DS24B33A) && ONEWIRE_EEPROM_PROFILE_DS24B33A
#include "Ds24b33A.h"
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_DS2430A) && ONEWIRE_EEPROM_PROFILE_DS2430A
#include "Ds2430a.h"
#endif

namespace onewireeeprom {
namespace {
// DS2431 Rev 16 pp. 2-4 (notes 15, 19-21), 6-12, 19-22.
// The ordinary data region ends before the two register/reserved rows.
constexpr Profile ds2431(ProfileId id, std::optional<CopyRequirement> copy) noexcept {
    Profile profile{id, Manufacturer::MaximIntegrated, 16, 0x2d,
            128, 32, 8, 8, 8, true,
            {ReadEffect::Preserve, CopyOrigin::LastEsRisePlusReh, FrameCrc::Inverted16, 0x07, 0x58},
            copy};
    profile.readImplemented = true;
    profile.writeImplemented = copy.has_value();
    return profile;
}

constexpr Profile ds24b33() noexcept {
    // Original DS24B33 Rev 6 pp. 2-4 (notes 15, 18-19), 7-13, 20-22.
    // Silicon can copy one byte. D026 still requires the whole page.
    Profile profile{ProfileId::Ds24b33, Manufacturer::AnalogDevices, 6, 0x23,
            512, 32, 32, 1, 32, false,
            {ReadEffect::OverwriteTargetAndScratchpad, CopyOrigin::LastEsRise, FrameCrc::None, 0x1f, 0x40},
            CopyRequirement{2000, 2800, 5250, 0, 5000}};
    profile.readImplemented = true;
    profile.writeImplemented = true;
    return profile;
}

constexpr Profile rows[]{
    ds2431(ProfileId::Ds2431A1, CopyRequirement{800, 2800, 5250, 5, 12500}),
    ds2431(ProfileId::Ds2431A2Plus, CopyRequirement{800, 2800, 5250, 5, 10000}),
    ds2431(ProfileId::Ds2431Unmarked, std::nullopt)
};
constexpr Profile pages[]{ds24b33()};
#if defined(ONEWIRE_EEPROM_PROFILE_DS28EC20) && ONEWIRE_EEPROM_PROFILE_DS28EC20
constexpr Profile ec20 = ecFacts(ProfileId::Ds28ec20);
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_DS28EC20A) && ONEWIRE_EEPROM_PROFILE_DS28EC20A
constexpr Profile ec20A = ecFacts(ProfileId::Ds28ec20A);
#endif
constexpr CompiledPart parts[]{
    {rows, std::size(rows), WireSpeed::Standard},
    {pages, std::size(pages), WireSpeed::Standard},
#if defined(ONEWIRE_EEPROM_PROFILE_DS28E07) && ONEWIRE_EEPROM_PROFILE_DS28E07
    {&ds28e07, 1, WireSpeed::Standard},
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_DS2433) && ONEWIRE_EEPROM_PROFILE_DS2433
    {&ds2433, 1, WireSpeed::Standard},
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_DS24B33A) && ONEWIRE_EEPROM_PROFILE_DS24B33A
    {&ds24b33a, 1, WireSpeed::Standard},
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_DS2430A) && ONEWIRE_EEPROM_PROFILE_DS2430A
    {&ds2430a, 1, WireSpeed::Standard},
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_DS28EC20) && ONEWIRE_EEPROM_PROFILE_DS28EC20
    {&ec20, 1, WireSpeed::Standard},
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_DS28EC20A) && ONEWIRE_EEPROM_PROFILE_DS28EC20A
    {&ec20A, 1, WireSpeed::Standard},
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_TMF0008) && ONEWIRE_EEPROM_PROFILE_TMF0008
    {&tmf0008, 1, WireSpeed::Standard},
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_TMF0020) && ONEWIRE_EEPROM_PROFILE_TMF0020
    {&tmf0020, 1, WireSpeed::Standard},
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_TMF0064) && ONEWIRE_EEPROM_PROFILE_TMF0064
    {&tmf0064, 1, WireSpeed::Standard},
#endif
};

constexpr const Profile* lookup(ProfileId id) noexcept {
    for (const auto& part : parts)
        for (std::size_t i = 0; i < part.count; ++i)
            if (part.variants[i].id == id) return &part.variants[i];
    return nullptr;
}

template<std::size_t N>
constexpr bool uniqueIds(const CompiledPart (&registry)[N]) noexcept {
    bool seen[256]{};
    for (const auto& part : registry)
        for (std::size_t i = 0; i < part.count; ++i) {
            const auto id = static_cast<std::uint8_t>(part.variants[i].id);
            if (!id || seen[id]) return false;
            seen[id] = true;
        }
    return true;
}
// Check the public default against the actual registry, including optional IDs.
constexpr bool selectionAgrees() noexcept {
    constexpr auto selection = clientSelection;
    std::uint32_t mask{};
    std::size_t n{};
    for (const auto& part : parts) {
        if (part.mode != selection.mode) return false;
        for (std::size_t i = 0; i < part.count; ++i, ++n) {
            const auto id = part.variants[i].id;
            // Keep the shared read paths in Memory.cpp available to any new
            // profile that requires them, even when it is selected alone.
#ifndef OWE_DS2430A
            if (part.variants[i].commands.addressOrder == AddressOrder::Single) return false;
#endif
#if !defined(OWE_TMF) && !OWE_DS28EC20
            if (part.variants[i].commands.memoryCrc == FrameCrc::Inverted16) return false;
#endif
            if (n < selection.ids.size()) {
                if (id != selection.ids[n]) return false;
            } else {
                const auto bit = id == ProfileId::Ds24b33A ? 31u : static_cast<unsigned>(id) - 8u;
                if (id != ProfileId::Ds24b33A && bit >= 31) return false;
                mask |= std::uint32_t{1} << bit;
            }
        }
    }
    return n >= selection.ids.size() && mask == selection.optional;
}
static_assert(selectionAgrees(), "Profile selection or read framing differs from registry");
static_assert(uniqueIds(parts), "Missing or duplicate exact profile ID");
// Even repeating a reference to the same static array must fail.
static_assert(!uniqueIds<2>({parts[0], parts[0]}));
} // namespace

const CompiledPart* compiledPart(std::size_t index) noexcept {
    return index < std::size(parts) ? &parts[index] : nullptr;
}

bool ProfileSelection::matches() const noexcept {
    return mode == clientSelection.mode && ids == clientSelection.ids && optional == clientSelection.optional;
}

bool matchesSelection(const ProfileId* ids, std::size_t count, WireSpeed mode) noexcept {
    std::size_t pos{};
    for (const auto& part : parts) {
        if (!ids || mode != part.mode || part.count > count - pos) return false;
        for (std::size_t i = 0; i < part.count; ++i)
            if (ids[pos++] != part.variants[i].id) return false;
    }
    return pos == count;
}

const Profile* resolveProfile(Identity identity, const RomId& rom) noexcept {
    if (!identity.provenance || !romCrcValid(rom)) return nullptr;
    const auto* p = lookup(identity.profile);
    return p && p->family == familyCode(rom) ? p : nullptr;
}

bool knownProfile(const Profile& profile) noexcept {
    return lookup(profile.id) == &profile;
}

bool fitsProfile(const Profile& profile, const LineEnvelope& e) noexcept {
    // Standard full-range limits, DS2431 pp. 2-4, 16-18 and original
    // DS24B33 pp. 2-4, 14, 18-19. No legacy timing shortcuts (Q022).
    // valid() already checks rise, sample, recovery and reset-high ordering.
    if (!knownProfile(profile) || !e.valid() || e.startupUs < profile.startupUs || e.recoveryNs < 5000 ||
        e.slot.minNs < 65000 || e.readLow.minNs < 5000 || e.readSample.maxNs > 15000 ||
        e.writeZero.maxNs > 120000 || e.writeOne.maxNs > 15000) return false;

    // The aggregate presence windows must include a response from this
    // part alone. Overlapping pulses can make the observed low longer.
    if (e.presenceDelay.minNs > 15000 || e.presenceDelay.maxNs < 60000 ||
        e.presenceWidth.minNs > 60000 || e.presenceWidth.maxNs < 240000 ||
        e.presenceEndNs < 300000) return false;

#ifdef OWE_TMF
    if (profile.manufacturer == Manufacturer::TexasInstruments) return fitsTmf(e);
#endif
#if OWE_DS28EC20
    if (blockControls(profile)) return fitsEcTiming(e);
#endif
    switch (profile.id) {
#if defined(ONEWIRE_EEPROM_PROFILE_DS28E07) && ONEWIRE_EEPROM_PROFILE_DS28E07
    case ProfileId::Ds28e07: return fitsDs28e07(e);
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_DS2433) && ONEWIRE_EEPROM_PROFILE_DS2433
    case ProfileId::Ds2433: return fitsDs2433(e);
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_DS24B33A) && ONEWIRE_EEPROM_PROFILE_DS24B33A
    case ProfileId::Ds24b33A: return fitsDs24b33A(e);
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_DS2430A) && ONEWIRE_EEPROM_PROFILE_DS2430A
    case ProfileId::Ds2430a: return fitsDs2430a(e);
#endif
    case ProfileId::Ds2431A1:
    case ProfileId::Ds2431A2Plus:
    case ProfileId::Ds2431Unmarked:
        return e.resetLow.maxNs <= 640000 && e.writeZero.minNs >= 52100 && e.writeOne.minNs >= 1000;
    case ProfileId::Ds24b33: {
        const auto resetLimit = e.beforeResetNs >= 10000 ? 960000u : 640000u;
        return e.resetLow.maxNs <= resetLimit && e.writeZero.minNs >= 60000 &&
               e.writeOne.minNs >= 5000;
    }
    default: return false;
    }
}

std::optional<ScratchpadFrame> scratchpadFrame(const Profile& profile, Range physical) noexcept {
    Unit unit{};
    const Region data{RegionKind::Ordinary, {0, profile.capacity}};
    if (blockControls(profile) && physical.offset == ecRegisters.offset && physical.length == ecRegisters.length)
        return knownProfile(profile) ? std::optional<ScratchpadFrame>{{31, FrameCrc::Inverted16, true}} : std::nullopt;
    if (!nextUnit(profile, data, physical.offset, physical.length, Boundary::Scratchpad, unit).ok() ||
        unit.slice.length != physical.length || physical.length < profile.minimumCopyBytes)
        return {};
    // D admits only aligned complete rows. B offers the write CRC whenever
    // the last byte reaches offset 31, even on a shorter transfer.
    const auto end = unit.slice.offset - unit.physical.offset + unit.slice.length - 1;
    const auto crc = end == profile.commands.endingMask ? FrameCrc::Inverted16 : FrameCrc::None;
    return ScratchpadFrame{static_cast<std::uint8_t>(end), crc, physical.length == profile.unitBytes};
}

} // namespace onewireeeprom
