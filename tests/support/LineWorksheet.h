// SPDX-License-Identifier: MIT
#pragma once

#include <OneWireEEPROM/Transport.h>

#include <algorithm>
#include <array>
#include <optional>

namespace onewireeeprom::test {

// Host owner records for SILICON.md, Line envelope. Nonzero identifiers
// resolve in the owner's evidence register, including explicit "none" entries.
// Each exact choice uses the source and qualification of the complete setup.
struct Choice {
    std::uint32_t actual{}, approved{};
    bool covered() const { return actual && actual == approved; }
};

struct Quantity {
    std::uint32_t minimum{}, maximum{}; // Declared corners before error.
    std::uint32_t tolerance{}, uncertainty{};
    std::uint32_t floor{}, ceiling{};   // Independently reviewed interval.
    std::uint32_t source{}, qualification{};

    bool covered() const {
        const auto margin = std::uint64_t{tolerance} + uncertainty;
        return source && qualification && minimum <= maximum &&
               minimum >= floor + margin && maximum + margin <= ceiling;
    }
    // Only after covered() has excluded underflow and overflow.
    std::uint32_t low() const { return minimum - tolerance - uncertainty; }
    std::uint32_t high() const { return maximum + tolerance + uncertainty; }
};

struct Branch {
    Quantity cableMm{}, stubMm{}; // Segment length excluding its stub.
    std::uint32_t maxPeers{};
};

struct PeerGroup {
    Choice part{}, power{}, branch{}, count{}; // Exact revision ID, branch is one-based.
    Quantity riseNs{}; // Worst to this group's high threshold.
};

// Keep the supported load attached when a review row is copied.
struct LoadBound {
    Quantity range{};
    std::uint32_t peers{}, startupUa{}, otherUa{};
};

struct LineWorksheet {
    Line line{}, approved{};
    std::uint64_t id{};
    std::uint32_t source{}, qualification{};
    Choice masterModel{}, revision{}, backend{}, switches{}, board{}, mode{};
    WireSpeed speed{};
    bool apu{};
    std::optional<WireSpeed> approvedSpeed{};
    std::optional<bool> approvedApu{};
    Quantity clockHz{}, tickUs{}, errorNs{}, temperatureMilliKelvin{}, supplyMv{};
    Choice insertion{}, isolation{}, otherLoads{}, topology{};
    Quantity startupUa{}, otherUa{};
    std::array<std::optional<Branch>, 8> branches{};
    std::array<std::optional<PeerGroup>, 8> groups{}; // Include silent peers.
    std::uint32_t approvedBranches{}, approvedGroups{}, maxPeers{};
    Quantity totalMm{}, longestMm{}, pfPerM{}, cablePf{}, pinsPf{}, fixturePf{}; // Include startup.
    Quantity probesPf{}, loadedPf{}, loopMilliOhm{};
    Choice pullup{}, activeBehavior{}, programmingCircuit{};
    Quantity voltageMv{}, sinkMv{}, releaseNs{}, currentLimitUa{};
    Quantity masterRiseNs{}, fallNs{}, sampleMarginNs{}, propagationNs{};
    Quantity slotIdleNs{}, resetIdleNs{}, startupUs{};
    LoadBound resistorOhm{}, recoveryNs{};
};

struct Participant {
    std::uint32_t id{}, count{};
};

struct ElectricalLimits {
    std::uint32_t minimumMv{}, maximumMv{}, maximumLowMv{};
    std::uint32_t minimumOhm{}, maximumOhm{};
    std::uint32_t minimumMilliKelvin{}, maximumMilliKelvin{};

    bool covers(const ElectricalLimits& actual) const {
        return minimumMv && maximumLowMv && minimumOhm && minimumMilliKelvin &&
               actual.minimumMv >= minimumMv && actual.maximumMv <= maximumMv &&
               actual.maximumLowMv <= maximumLowMv &&
               actual.minimumOhm >= minimumOhm && actual.maximumOhm <= maximumOhm &&
               actual.minimumMilliKelvin >= minimumMilliKelvin &&
               actual.maximumMilliKelvin <= maximumMilliKelvin;
    }
};

struct ReviewedLine {
    Line line{};
    std::uint64_t id{};
    bool apu{};
    ElectricalLimits electrical{};
    std::uint32_t tickUs{}, riseNs{}, recoveryNs{};
    std::uint32_t startupUs{}, population{}, errorNs{}, beforeResetNs{};
    std::uint32_t sampleMarginNs{}, propagationNs{};
    std::array<Participant, 8> participants{};
};

inline bool sameRoute(Line a, Line b) {
    return a.master && a.master == b.master && a.channel == b.channel &&
           a.configuration && a.configuration == b.configuration;
}

// One route and operating mode per review. Check all fields together before
// handing the small result to the participant and waveform intersection.
inline std::optional<ReviewedLine> validateWorksheet(const LineWorksheet& w,
                                                     WireSpeed required = WireSpeed::Standard) {
#if !defined(OWE_OVERDRIVE_TRACE) && !ONEWIRE_EEPROM_CONFIG_DS28E05
    if (required != WireSpeed::Standard) return {};
#endif
    if (!sameRoute(w.line, w.approved) || !w.id || !w.source || !w.qualification ||
        w.speed != required || w.speed != w.approvedSpeed || w.apu != w.approvedApu)
        return {};
    for (const auto& field : {w.masterModel, w.revision, w.backend, w.switches, w.board, w.mode,
                              w.insertion, w.isolation, w.otherLoads, w.topology, w.pullup,
                              w.activeBehavior, w.programmingCircuit})
        if (!field.covered()) return {};
    for (const auto& q : {w.clockHz, w.tickUs, w.errorNs, w.temperatureMilliKelvin, w.supplyMv,
                          w.startupUa, w.otherUa, w.totalMm, w.longestMm, w.pfPerM, w.cablePf,
                          w.pinsPf, w.fixturePf, w.probesPf, w.loadedPf, w.loopMilliOhm,
                          w.voltageMv, w.resistorOhm.range, w.sinkMv, w.releaseNs, w.currentLimitUa,
                          w.masterRiseNs, w.fallNs, w.sampleMarginNs, w.propagationNs,
                          w.slotIdleNs, w.resetIdleNs, w.recoveryNs.range, w.startupUs})
        if (!q.covered()) return {};
    if (!w.clockHz.low() || !w.tickUs.low() || w.tickUs.low() != w.tickUs.high() ||
        !w.supplyMv.low() || !w.voltageMv.low() || !w.resistorOhm.range.low() ||
        !w.temperatureMilliKelvin.low() || w.sinkMv.high() >= w.voltageMv.low() ||
        !w.fallNs.high() || !w.releaseNs.high() || !w.startupUs.high() ||
        !w.masterRiseNs.high() || !w.recoveryNs.range.high() || !w.loadedPf.high() ||
        !w.sampleMarginNs.low() || w.approvedBranches > w.branches.size() ||
        w.approvedGroups > w.groups.size()) return {};

    ReviewedLine out{w.line, w.id, w.apu,
                     {w.voltageMv.low(), w.voltageMv.high(), w.sinkMv.high(),
                      w.resistorOhm.range.low(), w.resistorOhm.range.high(),
                      w.temperatureMilliKelvin.low(), w.temperatureMilliKelvin.high()},
                     w.tickUs.high(), w.masterRiseNs.high(), w.recoveryNs.range.high(),
                     w.startupUs.high(), 0, w.errorNs.high()};
    // Reserve the largest required receiver margin on both sides of
    // a sample. Additional uncertainty must never widen its window.
    out.sampleMarginNs = w.sampleMarginNs.high();
    out.propagationNs = w.propagationNs.high();
    std::array<std::uint32_t, 8> counts{};
    for (std::size_t i = 0; i < w.groups.size(); ++i) {
        if (w.groups[i].has_value() != (i < w.approvedGroups)) return {};
        if (!w.groups[i]) continue;
        const auto& g = *w.groups[i];
        if (!g.part.covered() || !g.power.covered() || !g.branch.covered() ||
            !g.count.covered() || !g.riseNs.covered() || !g.riseNs.high() ||
            g.branch.actual > w.branches.size() || g.count.actual > w.maxPeers - out.population)
            return {};
        out.participants[i] = {g.part.actual, g.count.actual};
        counts[g.branch.actual - 1] += g.count.actual;
        out.population += g.count.actual;
        out.riseNs = std::max(out.riseNs, g.riseNs.high());
    }
    if (!out.population) return {};
    for (const auto& bound : {w.resistorOhm, w.recoveryNs})
        if (bound.peers < out.population || bound.startupUa < w.startupUa.high() ||
            bound.otherUa < w.otherUa.high()) return {};
    std::uint64_t cableMm{};
    for (std::size_t i = 0; i < w.branches.size(); ++i) {
        if (w.branches[i].has_value() != (i < w.approvedBranches)) return {};
        if (!w.branches[i]) {
            if (counts[i]) return {};
            continue;
        }
        const auto& b = *w.branches[i];
        if (!b.cableMm.covered() || !b.stubMm.covered() || counts[i] > b.maxPeers) return {};
        const auto path = std::uint64_t{b.cableMm.high()} + b.stubMm.high();
        if (path > w.longestMm.high()) return {};
        cableMm += path;
    }
    const auto cable = std::uint64_t{w.totalMm.high()} * w.pfPerM.high();
    const auto load = std::uint64_t{w.cablePf.high()} + w.pinsPf.high() +
                      w.fixturePf.high() + w.probesPf.high();
    if (cableMm > w.totalMm.high() || w.longestMm.high() > w.totalMm.high() ||
        (w.totalMm.high() && !w.pfPerM.low()) || cable > 1000ULL * w.cablePf.high() ||
        load > w.loadedPf.high()) return {};

    const auto idle = std::uint64_t{out.riseNs} + out.errorNs + out.recoveryNs;
    if (w.slotIdleNs.low() < idle || w.resetIdleNs.low() < idle) return {};
    out.beforeResetNs = w.resetIdleNs.low() - out.riseNs - out.errorNs;
    return out;
}

// Synthetic test data only. Private reference numbers, operating limits
// and cable values below establish no rating or physical qualification.
inline LineWorksheet syntheticWorksheet(Line line, std::uint32_t first = 1,
                                        std::uint32_t second = 0, std::uint32_t supplyMv = 3300,
                                        std::uint32_t errorNs = 0, std::uint32_t beforeResetNs = 5000) {
    const auto exact = [](std::uint32_t value) { return Choice{value, value}; };
    const auto fixed = [](std::uint32_t value) { return Quantity{value, value, 0, 0, value, value, 4, 5}; };
    LineWorksheet w{};
    w.line = w.approved = line;
    w.id = 7;
    w.source = 4;
    w.qualification = 5;
    w.approvedSpeed = WireSpeed::Standard;
    w.approvedApu = false;
    w.masterModel = w.revision = w.backend = w.switches = w.board = w.mode = exact(1);
    w.clockHz = fixed(1000000);
    w.tickUs = fixed(1);
    w.errorNs = fixed(errorNs);
    w.temperatureMilliKelvin = fixed(298150);
    w.supplyMv = w.voltageMv = fixed(supplyMv);
    w.insertion = w.isolation = w.otherLoads = w.topology = exact(1);
    w.startupUa = fixed(500);
    w.otherUa = fixed(0);
    w.approvedGroups = w.maxPeers = second ? 2u : 1u;
    w.approvedBranches = 1;
    w.branches[0] = Branch{fixed(900), fixed(100), w.maxPeers};
    w.groups[0] = PeerGroup{exact(first), exact(1), exact(1), exact(1), fixed(1000)};
    if (second) w.groups[1] = PeerGroup{exact(second), exact(1), exact(1), exact(1), fixed(1000)};
    w.totalMm = w.longestMm = fixed(1000);
    w.pfPerM = w.cablePf = fixed(50);
    w.pinsPf = fixed(second ? 100u : 50u);
    w.fixturePf = fixed(20);
    w.probesPf = fixed(10);
    w.loadedPf = fixed(second ? 180u : 130u);
    w.loopMilliOhm = fixed(200);
    w.pullup = w.activeBehavior = w.programmingCircuit = exact(1);
    w.resistorOhm = {{1000, 1000, 10, 1, 980, 1020, 4, 5}, w.maxPeers, 500, 0};
    w.sinkMv = fixed(200);
    w.releaseNs = fixed(100);
    w.currentLimitUa = fixed(0);
    w.masterRiseNs = fixed(1000);
    w.fallNs = fixed(100);
    w.sampleMarginNs = fixed(500);
    w.propagationNs = fixed(50);
    w.recoveryNs = {fixed(5000), w.maxPeers, 500, 0};
    w.slotIdleNs = fixed(6000 + errorNs);
    w.resetIdleNs = fixed(beforeResetNs + 1000 + errorNs);
    w.startupUs = fixed(2000);
    return w;
}

} // namespace onewireeeprom::test
