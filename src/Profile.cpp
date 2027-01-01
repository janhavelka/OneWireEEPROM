// SPDX-License-Identifier: MIT
#include "OneWireEEPROM/Profile.h"
#include "OneWireEEPROM/Memory.h"
#include <iterator>
#include "Session.h"
#include "Ds2502.h"
#include "Ds2505.h"
#include "Ds2506.h"
#include "Tmf.h"
#include "Ds28e04.h"
#include "Ds28e05.h"
#include "Ds28e54.h"
#include "Ds2432.h"
#include "Gx2431.h"
#include "Gxe00.h"
#include "Gx2505.h"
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
    profile.idleNa = 6700;
    profile.multidropRecovery = MultidropRecovery::ExtendPassive; // Rev 16 p. 17
    profile.writeImplemented = copy.has_value();
    profile.copyLockBytes = 16;
    profile.pageProvisioning = profile.userByteEdit = profile.writeImplemented;
    profile.protectedRefresh = true;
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
    profile.idleNa = 5000;
    profile.multidropRecovery = MultidropRecovery::ExtendPassive; // Rev 6 p. 20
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
#if defined(ONEWIRE_EEPROM_PROFILE_DS24B33A) && ONEWIRE_EEPROM_PROFILE_DS24B33A
    {&ds24b33a, 1, WireSpeed::Standard},
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_DS28E07) && ONEWIRE_EEPROM_PROFILE_DS28E07
    {&ds28e07, 1, WireSpeed::Standard},
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_DS2433) && ONEWIRE_EEPROM_PROFILE_DS2433
    {&ds2433, 1, WireSpeed::Standard},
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
#if OWE_DS28E04
    {&e04, 1, WireSpeed::Standard},
#endif
#if ONEWIRE_EEPROM_PROFILE_DS28E05
    {&ds28e05, 1, WireSpeed::Overdrive},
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
#if ONEWIRE_EEPROM_PROFILE_DS2502
    {&ds2502, 1, WireSpeed::Standard},
#endif
#if ONEWIRE_EEPROM_PROFILE_DS2505
    {&ds2505, 1, WireSpeed::Standard},
#endif
#if ONEWIRE_EEPROM_PROFILE_DS2506
    {&ds2506, 1, WireSpeed::Standard},
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_DS28E54) && ONEWIRE_EEPROM_PROFILE_DS28E54
    {&ds28e54, 1, WireSpeed::Standard},
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_DS2432) && ONEWIRE_EEPROM_PROFILE_DS2432
    {&ds2432, 1, WireSpeed::Standard},
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_GX2431) && ONEWIRE_EEPROM_PROFILE_GX2431
    {&gx2431, 1, WireSpeed::Standard},
#endif
#if ONEWIRE_EEPROM_PROFILE_GXE00
    {&gxe00, 1, WireSpeed::Standard},
#endif
#if ONEWIRE_EEPROM_PROFILE_GX2505
    {&gx2505, 1, WireSpeed::Standard},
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
        if (part.mode != (segmentRelease(*part.variants) ? WireSpeed::Overdrive : selection.mode)) return false;
        for (std::size_t i = 0; i < part.count; ++i, ++n) {
            const auto id = part.variants[i].id;
            // Keep the shared read paths in Memory.cpp available to any new
            // profile that requires them, even when it is selected alone.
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
#if ONEWIRE_EEPROM_PROFILE_DS28E05
        // The baseline mode and the optional IDs together determine all modes.
        if (!ids || mode != clientSelection.mode || part.count > count - pos) return false;
#else
        if (!ids || mode != part.mode || part.count > count - pos) return false;
#endif
        for (std::size_t i = 0; i < part.count; ++i)
            if (ids[pos++] != part.variants[i].id) return false;
    }
    return pos == count;
}

const Profile* resolveProfile(Identity identity, const RomId& rom) noexcept {
#if OWE_DS28E04
    const auto* p = lookup(identity.profile);
    if (!identity.provenance || !p || p->family != familyCode(rom)) return nullptr;
    return (p->externalAddress ? validExternalRom(*p, rom) : romCrcValid(rom)) ? p : nullptr;
#else
    if (!identity.provenance || !romCrcValid(rom)) return nullptr;
    const auto* p = lookup(identity.profile);
    return p && p->family == familyCode(rom) ? p : nullptr;
#endif
}

bool knownProfile(const Profile& profile) noexcept {
    return lookup(profile.id) == &profile;
}

namespace {
bool fitsTiming(const Profile& profile, const LineEnvelope& e) noexcept {
#if ONEWIRE_EEPROM_PROFILE_DS28E05
    if (segmentRelease(profile))
        return e.speed == WireSpeed::Overdrive && e.population && e.startupUs >= profile.startupUs &&
               fitsRecovery(profile, e) && e.slot.minNs >= profile.minimumSlotNs && profile.timing(e);
    if (e.speed != WireSpeed::Standard) return false;
#endif
    // Standard full-range limits, DS2431 pp. 2-4, 16-18 and original
    // DS24B33 pp. 2-4, 14, 18-19. No legacy timing shortcuts (Q022).
    // valid() already checks rise, sample, recovery and reset-high ordering.
    if (e.startupUs < profile.startupUs || !fitsRecovery(profile, e) ||
        e.slot.minNs < profile.minimumSlotNs || e.readLow.minNs < 5000 || e.readSample.maxNs > 15000 ||
        e.writeZero.maxNs > 120000 || e.writeOne.maxNs > 15000) return false;

    // The aggregate presence windows must include a response from this
    // part alone. Overlapping pulses can make the observed low longer.
    if (e.presenceDelay.minNs > 15000 || e.presenceDelay.maxNs < 60000 ||
        e.presenceWidth.minNs > 60000 || e.presenceWidth.maxNs < 240000 ||
        e.presenceEndNs < 300000) return false;

    if (profile.timing) return profile.timing(e);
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

bool fitsWindow(const Profile& p, const OperatingWindow& w) noexcept {
    return w.minimumC <= w.maximumC && w.minimumC >= p.minimumC && w.maximumC <= p.maximumC &&
           w.minimumMv <= w.maximumMv && w.minimumMv >= p.minimumMv && w.maximumMv <= p.maximumMv &&
           (!p.supplyTable || p.supplyTable(w));
}

std::uint32_t inputNa(const Profile& p, const LinePart& part) noexcept {
    if (part.external && !p.externalAddress) return 0;
    if (!p.idleNa) return std::uint32_t{1000} * part.idleUa;
    return part.idleUa ? 0 : p.idleNa; // Never override a published maximum.
}

std::uint64_t maximumPullup(const LinePopulation& line) noexcept {
    return (std::uint64_t{line.pullupOhm} * (1000000u + line.tolerancePpm) + 999) / 1000;
}
} // namespace

bool fitsProfile(const Profile& profile, const LineEnvelope& e) noexcept {
    return knownProfile(profile) && e.valid() && fitsTiming(profile, e);
}

bool fitsPopulation(const LineEnvelope& e) noexcept {
    const auto& line = *e.population;
    if (!line.parts || !line.size || line.size > 255 || !line.startupVerified ||
#if ONEWIRE_EEPROM_PROFILE_DS28E05
        (e.speed != WireSpeed::Standard && e.speed != WireSpeed::Overdrive) ||
#else
        e.speed != WireSpeed::Standard ||
#endif
        line.tolerancePpm >= 1000000 ||
        std::uint64_t{line.pullupOhm} * (1000000 - line.tolerancePpm) < 300000000 ||
        maximumPullup(line) > UINT32_MAX) return false;
    if (e.speed == WireSpeed::Standard && (line.size > 1 || line.parts[0].count > 1) &&
        !fitsSharedReset(e, line.size > 1)) return false;

    std::uint64_t idleNa{};
    for (std::size_t i = 0; i < line.size; ++i) {
        const auto part = line.parts[i];
        const auto* p = lookup(part.id);
        if (!p || !part.count || !inputNa(*p, part) || !fitsTiming(*p, e) ||
            !fitsWindow(*p, {e.id, part.id, line.minimumMv, line.maximumMv, line.minimumC, line.maximumC}))
            return false;
        // At the highest rail and smallest resistor, stay within the
        // guaranteed sink current at VOL. Do not extrapolate the DC curve.
        const auto low = std::uint64_t{line.pullupOhm} * (1000000 - line.tolerancePpm);
        if (maximumPullup(line) > 1000ULL * p->maximumPullupOhm ||
            (p->sinkMa && (line.maximumMv - 400) * 1000000ULL > low * p->sinkMa) ||
            (p->ratedSinkMa && line.maximumMv * 1000000ULL > low * p->ratedSinkMa)) return false;
        for (std::size_t j = 0; j < i; ++j)
            if (line.parts[j].id == part.id) return false;
        idleNa += std::uint64_t{inputNa(*p, part)} * part.count;
    }
    return idleNa <= 1000ULL * line.availableUa;
}

bool admitsTarget(const Profile& p, const LineEnvelope& e, const OperatingWindow& w) noexcept {
    if (w.participant != p.id || !fitsProfile(p, e) || !fitsWindow(p, w)) return false;
    if (!e.population) return p.idleNa && !p.requiresPopulation && !p.supplyTable;
    const auto& line = *e.population;
    if (line.minimumMv < w.minimumMv || line.maximumMv > w.maximumMv ||
        line.minimumC < w.minimumC || line.maximumC > w.maximumC) return false;
    for (std::size_t i = 0; i < line.size; ++i)
        if (line.parts[i].id == p.id) return true;
    return false;
}

// Called after envelope validation. Even discovery must reject contradictory
// declarations about the same resistor, source or simultaneous loads.
bool linePower(const Transport& port, const Profile* copying, const CopyRequirement* raw) noexcept {
    if (!consistentActivation(port)) return false;
    if (!port.envelope || !port.envelope->population) return true;
    const auto& line = *port.envelope->population;
    const auto& supply = port.supply;
    if (supply && (supply->speed != port.envelope->speed || supply->maximumMv > line.maximumMv ||
                   supply->minimumMv > supply->maximumMv))
        return false;
    if (!port.circuit && !supply) return !copying && !raw;

    // A circuit must cover at least one possible programmer and all
    // remaining inputs. A raw copy lacking an exact target must cover
    // the worst peer set. Round up once, after subtracting one input.
    std::uint64_t idleNa{};
    std::uint32_t largest{}, smallest{UINT32_MAX};
    std::uint32_t selected{};
    for (std::size_t i = 0; i < line.size; ++i) {
        const auto part = line.parts[i];
        const auto& p = *lookup(part.id);
        const auto current = inputNa(p, part);
        idleNa += std::uint64_t{current} * part.count;
        if (&p == copying) selected = current;
        if (!p.copy) continue;
        if (current > largest) largest = current;
        if (current < smallest) smallest = current;
    }
    const auto idleUa = (idleNa + 999) / 1000;
    if (!port.circuit) return !copying && !raw && idleUa <= supply->availableUa;

    const auto& c = *port.circuit;
    const auto peak = std::uint64_t{c.sourceMaxMv} + c.overshootMv;
    if (!matches(c.line, port.line) || c.envelopeId != port.envelope->id || c.speed != port.envelope->speed ||
        c.switched != port.switched || c.pullupMilliOhm != maximumPullup(line) ||
        c.sourceMinMv > c.sourceMaxMv || c.sourceMinMv < std::uint64_t{line.minimumMv} + c.droopMv ||
        peak > line.maximumMv || peak > c.ceilingMv || c.floorMv > c.sourceMaxMv ||
        (supply && (supply->minimumMv > c.sourceMaxMv || supply->minimumMv < c.floorMv ||
                    supply->maximumMv > c.ceilingMv))) return false;

    const auto target = copying ? selected : (raw ? smallest : largest);
    if (largest && c.peerUa < (idleNa - target + 999) / 1000) return false;
    const auto* need = copying ? &*copying->copy : raw;
    if (need && (!line.insertionControlled || !largest)) return false;
    const auto activeUa = std::uint64_t{c.peerUa} + (need ? need->loadUa : 0u);
    const auto load = std::uint64_t{c.chargingUa} + c.boardUa + (idleUa > activeUa ? idleUa : activeUa);
    return load <= line.availableUa && load <= c.sourceUa && (!port.supply || load <= port.supply->availableUa);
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
