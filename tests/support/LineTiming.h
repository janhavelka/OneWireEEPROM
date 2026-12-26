// SPDX-License-Identifier: MIT
#pragma once

#include "LineWorksheet.h"

#include <initializer_list>

namespace onewireeeprom::test {

// Predicted edges at the receivers, after compensation for fall and rise.
// The review covers the whole route and all callback paths, including blocks.
struct Waveform {
    std::uint32_t resetLowNs{}, resetHighNs{}, presenceSampleNs{};
    std::uint32_t writeZeroNs{}, writeOneNs{}, readLowNs{}, readSampleNs{}, slotNs{};
    enum class Mode { Standard, Legacy, HardReset } mode{};
};

// Supply corners and guaranteed preceding recovery choose additional
// constraints. Supply ranges that cross a boundary must meet both rows.
struct Constraint {
    std::uint32_t minimumMv{}, maximumMv{};
    std::uint32_t recoveryFromNs{}, recoveryThroughNs{};
    TimingWindow resetLow{}, presenceSample{};
};

struct ParticipantTiming {
    std::uint32_t id{}, minimumMv{}, maximumMv{}, recoveryNs{};
    std::uint32_t powerUpPulseUs{}, oscillatorUs{};
    bool shortHighAllowed{};
    TimingWindow presenceDelay{}, presenceWidth{}, writeZero{}, writeOne{}, readLow{};
    std::uint32_t latestReadNs{}, minimumSlotNs{};
    std::array<Constraint, 4> conditions{};
    std::size_t count{};
};

inline bool fitsWindow(TimingWindow actual, TimingWindow permitted) {
    return permitted.minNs && actual.minNs >= permitted.minNs && actual.maxNs <= permitted.maxNs;
}

// Call once after electrical review. Reject an uncovered millivolt, even
// when another row for this participant happens to fit the waveform.
inline bool accepts(const ParticipantTiming& p, const ReviewedLine& line, const LineEnvelope& e) {
    if (!p.count || p.count > p.conditions.size() || !p.minimumMv ||
        line.minimumMv < p.minimumMv || line.maximumMv > p.maximumMv ||
        !p.recoveryNs || e.recoveryNs < p.recoveryNs ||
        e.startupUs < std::max(p.powerUpPulseUs, p.oscillatorUs) ||
        !fitsWindow(e.writeZero, p.writeZero) || !fitsWindow(e.writeOne, p.writeOne) ||
        !fitsWindow(e.readLow, p.readLow) || !p.minimumSlotNs || e.slot.minNs < p.minimumSlotNs ||
        e.readSample.maxNs + std::uint64_t{line.sampleMarginNs} > p.latestReadNs) return false;
    std::uint64_t next = line.minimumMv;
    for (std::size_t i = 0; i < p.count; ++i) {
        const auto& c = p.conditions[i]; // Sorted by lower supply bound.
        if (c.minimumMv > c.maximumMv || c.recoveryFromNs > c.recoveryThroughNs) return false;
        if (line.beforeResetNs < c.recoveryFromNs || line.beforeResetNs > c.recoveryThroughNs ||
            line.maximumMv < c.minimumMv || line.minimumMv > c.maximumMv) continue;
        if (next < c.minimumMv || !fitsWindow(e.resetLow, c.resetLow) ||
            !fitsWindow(e.presenceSample, c.presenceSample)) return false;
        next = std::max(next, std::uint64_t{c.maximumMv} + 1);
    }
    return next > line.maximumMv;
}

inline std::optional<LineEnvelope> deriveEnvelope(const ReviewedLine& line, const Waveform& w,
                                                   std::initializer_list<ParticipantTiming> profiles) {
    if (!line.tickUs || !line.population || w.mode != Waveform::Mode::Standard) return {};
    const auto expand = [&](std::uint32_t ns) -> TimingWindow {
        if (ns % (1000ULL * line.tickUs) || ns <= line.errorNs || ns > UINT32_MAX - line.errorNs)
            return {};
        return {ns - line.errorNs, ns + line.errorNs};
    };
    LineEnvelope e{line.line, line.id, WireSpeed::Standard, line.apu, line.tickUs,
                   line.startupUs, line.riseNs, line.recoveryNs, line.beforeResetNs,
                   expand(w.resetHighNs).minNs, false, expand(w.resetLowNs),
                   {UINT32_MAX, 0}, {UINT32_MAX, 0}, expand(w.presenceSampleNs),
                   expand(w.writeZeroNs), expand(w.writeOneNs), expand(w.readLowNs),
                   expand(w.readSampleNs), expand(w.slotNs)};
    for (const auto& group : line.participants) {
        if (!group.count) continue;
        bool covered = false;
        for (const auto& p : profiles) {
            if (group.id != p.id) continue;
            if (!accepts(p, line, e)) return {};
            covered = true;
            e.singleTiming = line.population == 1 && p.shortHighAllowed;
            // Any participant can respond alone. Cover all possible pulse
            // edges, but require a common master sampling window.
            const auto include = [](TimingWindow& all, TimingWindow part) {
                if (!part.minNs || part.minNs > part.maxNs) return false;
                all.minNs = std::min(all.minNs, part.minNs);
                all.maxNs = std::max(all.maxNs, part.maxNs);
                return true;
            };
            if (!include(e.presenceDelay, p.presenceDelay) ||
                !include(e.presenceWidth, p.presenceWidth)) return {};
        }
        if (!covered) return {};
    }
    const auto margin = std::uint64_t{line.sampleMarginNs} + line.propagationNs;
    if (!e.valid() || e.presenceSample.minNs < margin + e.riseNs + e.presenceDelay.maxNs ||
        e.presenceSample.maxNs + margin > std::uint64_t{e.presenceDelay.minNs} + e.presenceWidth.minNs ||
        e.readSample.minNs < margin + e.riseNs + e.readLow.maxNs) return {};
    return e;
}

} // namespace onewireeeprom::test
