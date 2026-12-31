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
    std::uint32_t id{};
    ElectricalLimits electrical{};
    std::uint32_t recoveryNs{};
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
    const auto margin = std::uint64_t{line.sampleMarginNs} + line.propagationNs;
    const auto& actual = line.electrical;
    if (!p.count || p.count > p.conditions.size() || !p.electrical.covers(actual) ||
        !p.recoveryNs || e.recoveryNs < p.recoveryNs ||
        e.startupUs < std::max(p.powerUpPulseUs, p.oscillatorUs) ||
        !fitsWindow(e.writeZero, p.writeZero) || !fitsWindow(e.writeOne, p.writeOne) ||
        !fitsWindow(e.readLow, p.readLow) || !p.minimumSlotNs || e.slot.minNs < p.minimumSlotNs ||
        // DS28EC20 Rev 10 p.3 has a later sample than the read-low
        // limit. Allow the full rise before the independent tRL ceiling.
        (e.speed == WireSpeed::Overdrive &&
         std::uint64_t{e.readLow.maxNs} + e.riseNs > p.readLow.maxNs) ||
        e.readSample.minNs < margin + e.riseNs + e.readLow.maxNs ||
        e.readSample.maxNs + margin > p.latestReadNs) return false;
    std::uint64_t next = actual.minimumMv;
    for (std::size_t i = 0; i < p.count; ++i) {
        const auto& c = p.conditions[i]; // Sorted by lower supply bound.
        if (c.minimumMv > c.maximumMv || c.recoveryFromNs > c.recoveryThroughNs) return false;
        if (line.beforeResetNs < c.recoveryFromNs || line.beforeResetNs > c.recoveryThroughNs ||
            actual.maximumMv < c.minimumMv || actual.minimumMv > c.maximumMv) continue;
        if (next < c.minimumMv || !fitsWindow(e.resetLow, c.resetLow) ||
            !c.presenceSample.minNs || e.presenceSample.minNs < margin + e.riseNs + c.presenceSample.minNs ||
            e.presenceSample.maxNs + margin > c.presenceSample.maxNs) return false;
        next = std::max(next, std::uint64_t{c.maximumMv} + 1);
    }
    return next > actual.maximumMv;
}

inline std::optional<LineEnvelope> deriveEnvelope(const ReviewedLine& line, const Waveform& w,
                                                   std::initializer_list<ParticipantTiming> profiles,
                                                   WireSpeed speed = WireSpeed::Standard,
                                                   std::uint32_t edgeTickNs = 0) {
    if (!line.tickUs || !line.population || w.mode != Waveform::Mode::Standard) return {};
    // Standard-only fixtures without a separate sequencer use the microsecond timer.
    const auto tick = edgeTickNs || speed != WireSpeed::Standard ? edgeTickNs : 1000ULL * line.tickUs;
    if (!tick) return {};
    const auto expand = [&](std::uint32_t ns) -> TimingWindow {
        if (ns % tick || ns <= line.errorNs || ns > UINT32_MAX - line.errorNs)
            return {};
        return {ns - line.errorNs, ns + line.errorNs};
    };
    LineEnvelope e{line.line, line.id, speed, line.apu, line.tickUs,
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
            if (covered || !accepts(p, line, e)) return {};
            covered = true;
            e.singleTiming = line.population == 1 && p.shortHighAllowed;
            if (speed == WireSpeed::Overdrive && !p.presenceDelay.minNs && !p.presenceWidth.minNs) {
                if (line.population != group.count) return {};
                e.presenceDelay = e.presenceWidth = {};
                continue;
            }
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
            if (p.presenceDelay.maxNs > UINT32_MAX - p.presenceWidth.maxNs) return {};
            e.presenceEndNs = std::max(e.presenceEndNs, p.presenceDelay.maxNs + p.presenceWidth.maxNs);
        }
        if (!covered) return {};
    }
    // On a wired AND the first falling edge and last release can belong
    // to different devices. Their common sampling window ensures overlap.
    if (!e.presenceEndNs) return e.valid() ? std::optional<LineEnvelope>{e} : std::nullopt;
    if (line.population > 1) e.presenceWidth.maxNs = e.presenceEndNs - e.presenceDelay.minNs;
    const auto margin = std::uint64_t{line.sampleMarginNs} + line.propagationNs;
    if (!e.valid() || e.presenceSample.minNs < margin + e.riseNs + e.presenceDelay.maxNs ||
        e.presenceSample.maxNs + margin > std::uint64_t{e.presenceDelay.minNs} + e.presenceWidth.minNs) return {};
    return e;
}

// One stationary owner per route. End all borrowers before any update.
// Even an in-range change or a failed review retires the previous result.
class WorksheetOwner {
public:
    bool update(const LineWorksheet& sheet, Waveform waveform,
                std::initializer_list<ParticipantTiming> profiles) {
        limits_.reset();
        if (sheet.line.configuration <= record_.line.configuration) return false;
        record_ = sheet;
        waveform_ = waveform;
        const auto reviewed = validateWorksheet(record_);
        if (reviewed) limits_ = deriveEnvelope(*reviewed, waveform_, profiles);
        return limits_.has_value();
    }

    const LineEnvelope* current(Line line) const {
        return limits_ && sameRoute(line, limits_->line) ? &*limits_ : nullptr;
    }

private:
    LineWorksheet record_{};
    Waveform waveform_{};
    std::optional<LineEnvelope> limits_{};
};

} // namespace onewireeeprom::test
