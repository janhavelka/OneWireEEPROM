// SPDX-License-Identifier: MIT
#pragma once

#include "Transition.h"
#include "TestLine.h"

namespace onewireeeprom::test::od {

// Local timing-vector IDs only. 1..3 reuse TestLine.h. Supply and time
// fields are mV and ns. Use full-range timings, never the Q022 rows.
constexpr ElectricalLimits e07{3000, 5250, 500, 300, 2200, 233150, 358150};
constexpr ElectricalLimits ec20{4000, 5250, 500, 300, 2200, 233150, 358150};
// DS28E05 Rev 3 pp.2-3. Use only a 3.3 V fixture, no 1.8 V assumptions.
constexpr ElectricalLimits e05{3300, 3300, 500, 300, 1500, 233150, 358150};
constexpr ParticipantTiming direct{
    7, e05, 5000, 2000, 0, false, {}, {}, {8000, 16000}, {250, 2000}, {250, 2000},
    2000, 13000, {{{3300, 3300, 5000, UINT32_MAX, {48000, 80000}, {8000, 10000}}}}, 1};

// DS28E07 Rev 7 pp.2-4, original DS28EC20 Rev 10 pp.3-4 (5 V table),
// DS28E54 Rev 2 pp.3-5. A conservative 500 mV low fits 0.18 VPUP.
constexpr ParticipantTiming standardTiming(std::uint32_t id, ElectricalLimits limits) {
    return {id, limits, 5000, 2000, id == 6 ? 2000u : 0u, false,
            {15000, 60000}, {60000, 240000}, {60000, 120000}, {1000, 15000}, {5000, 15000},
            15000, 65000, {{{limits.minimumMv, 5250, 5000, UINT32_MAX,
                             {480000, 640000}, {60000, 75000}}}}, 1};
}

// DS2431 Rev 16 pp.2-4 and original DS24B33 Rev 6 pp.2-4 also
// distinguish ordinary slot recovery from the idle before reset.
constexpr ParticipantTiming fastTiming(std::uint32_t id, ElectricalLimits limits,
                                        std::uint32_t recovery, std::uint32_t slot,
                                        std::uint32_t zeroMax, std::uint32_t oneMin,
                                        std::uint32_t readMin, std::uint32_t sampleMax) {
    return {id, limits, recovery, 2000, id == 6 ? 2000u : 0u, false,
            {2000, 6000}, {8000, 24000}, {6000, zeroMax}, {oneMin, 2000}, {readMin, 2000},
            sampleMax, slot, {{{limits.minimumMv, 5250, 5000, UINT32_MAX,
                                {48000, 80000}, {6000, 10000}}}}, 1};
}

// DS28E04-100 Dec 2011 pp.2-3. At exactly 4.5 V the longer lows
// apply. Include the complete possible pulse on the low-voltage row.
constexpr ParticipantTiming fastE04(bool high) {
    return {3, ds28e04.electrical, 2000, 0, 0, false,
            {2000, 7000}, {8000, high ? 24000u : 26000u}, {7000, 16000}, {1000, 2000}, {1000, 2000},
            2000, 9000, {{{2800, 4500, 5000, UINT32_MAX, {53000, 80000}, {8100, 10000}},
                          {4501, 5250, 5000, UINT32_MAX, {48000, 80000}, {8100, 10000}}}}, 2};
}

inline std::optional<LineEnvelope> timing(const LineWorksheet& sheet, Waveform wave, WireSpeed speed) {
    const auto line = validateWorksheet(sheet, speed);
    if (!line) return {};
    // One edge sequencer drives both waveforms. tickUs bounds deadlines.
    const auto hz = sheet.clockHz.low();
    if (hz != sheet.clockHz.high() || 1000000000u % hz) return {};
    const auto edgeTickNs = 1000000000u / hz;
    if (speed == WireSpeed::Standard)
        return deriveEnvelope(*line, wave, {ds2431, ds24b33, ds28e04,
                standardTiming(4, e07), standardTiming(5, ec20), standardTiming(6, originals)},
                speed, edgeTickNs);

    return deriveEnvelope(*line, wave, {
        fastTiming(1, originals, 2000, 8000, 15500, 1000, 1000, 2000),
        fastTiming(2, originals, 2000, 8000, 16000, 1000, 1000, 2000),
        fastE04(line->electrical.minimumMv > 4500),
        fastTiming(4, e07, 3000, 9000, 15500, 250, 250, 2000),
        fastTiming(5, ec20, 5000, 11000, 15500, 1000, 800, 2270),
        fastTiming(6, originals, 3000, 9000, 15500, 250, 250, 2000),
        direct}, speed, edgeTickNs);
}

inline Quantity fixed(std::uint32_t n) { return {n, n, 0, 0, n, n, 4, 5}; }

// Synthetic engineering inputs, not a master rating. One physical
// population and configuration for the whole round trip. Qualify the
// two waveforms independently, including silent load and tolerances.
struct Review {
    LineWorksheet sheet;
    Waveform standard{520000, 490000, 70000, 62000, 7000, 6000, 12000, 75000};
    Waveform fast{60000, 50000, 9000, 9000, 1300, 1100, 1700, 16000};
    WireSpeed approvedFast{WireSpeed::Overdrive};
    std::uint32_t fastQualification{6};

    Review(Line route, std::uint32_t first, std::uint32_t peer = 0, std::uint32_t mv = 3300)
        : sheet(syntheticWorksheet(route, first, peer, mv, 50)) {
        sheet.clockHz = fixed(10000000);
        sheet.masterRiseNs = fixed(100);
        for (auto& group : sheet.groups)
            if (group) group->riseNs = fixed(100);
        sheet.sampleMarginNs = fixed(50);
    }

    std::optional<OverdriveLine> evaluate(RomId approvedTarget = {}) const {
        if (!sheet.groups[0] || !fastQualification || fastQualification == sheet.qualification)
            return {};
        const bool only = sheet.groups[0]->part.actual == direct.id;
        OverdriveLine result{};
        result.approvedTarget = approvedTarget;
        result.capability = only ? Capability::FastOnly : Capability::Dual;
        for (const auto& group : sheet.groups) {
            if (!group) continue;
            if ((group->part.actual == direct.id) != only) return {};
            result.population += group->count.actual;
        }
        if (!only) {
            result.standard = timing(sheet, standard, WireSpeed::Standard);
            if (!result.standard) return {};
        }
        auto active = sheet;
        active.qualification = fastQualification;
        active.speed = WireSpeed::Overdrive;
        active.approvedSpeed = approvedFast;
        const auto qualified = timing(active, fast, WireSpeed::Overdrive);
        if (!qualified) return {};
        result.fast = *qualified;
        return result;
    }
};

} // namespace onewireeeprom::test::od
