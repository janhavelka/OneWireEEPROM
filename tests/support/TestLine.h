// SPDX-License-Identifier: MIT
#pragma once

#include "LineTiming.h"

namespace onewireeeprom::test {

// Standard-speed test vectors only. DS2431 Rev 16 pp. 2–3, DS24B33
// Rev 6 pp. 2–4 and DS28E04-100 Dec 2011 pp. 2–3. Use full-range rows.
// The pull-up still needs separate approval for the entire load.
constexpr ElectricalLimits originals{2800, 5250, 500, 300, 2200, 233150, 358150};
constexpr ParticipantTiming ds2431{
    1, originals, 5000, 2000, 0, true,
    {15000, 60000}, {60000, 240000}, {52100, 120000}, {1000, 15000}, {5000, 15000},
    15000, 65000, {{{2800, 5250, 5000, UINT32_MAX, {480000, 640000}, {60000, 75000}}}}, 1};
constexpr ParticipantTiming ds24b33{
    2, originals, 5000, 2000, 0, true,
    {15000, 60000}, {60000, 240000}, {60000, 120000}, {5000, 15000}, {5000, 15000},
    15000, 65000, {{{2800, 5250, 5000, 9999, {480000, 640000}, {60000, 75000}},
                    {2800, 5250, 10000, UINT32_MAX, {480000, 960000}, {60000, 75000}}}}, 2};
constexpr ParticipantTiming ds28e04{
    3, {2800, 5250, 300, 300, 2200, 233150, 358150}, 5000, 0, 0, false,
    {15000, 60000}, {60000, 240000}, {60000, 120000}, {5000, 15000}, {5000, 15000},
    15000, 65000, {{{2800, 4500, 5000, UINT32_MAX, {504000, 640000}, {67000, 75000}},
                    {4501, 5250, 5000, UINT32_MAX, {480000, 640000}, {64000, 75000}}}}, 2};

// Synthetic effective timings. No cable or hardware rating.
constexpr Waveform nominal{520000, 305000, 70000, 62000, 7000, 6000, 12000, 75000};

inline LineEnvelope testLine(const Transport& port) {
    const auto reviewed = validateWorksheet(syntheticWorksheet(port.line));
    if (!reviewed) return {};
    return deriveEnvelope(*reviewed, nominal, {ds2431}).value_or(LineEnvelope{});
}

// Charge all eight fixture positions, including any silent peers.
// Two bound drivers need more than the single-device 5000 ns recovery.
inline LineEnvelope searchLine(const Transport& port, std::uint32_t recovery = 5000) {
    const auto fixed = [](std::uint32_t n) { return Quantity{n, n, 0, 0, n, n, 4, 5}; };
    auto sheet = syntheticWorksheet(port.line, 1, 2);
    sheet.maxPeers = sheet.branches[0]->maxPeers = 8;
    sheet.resistorOhm.peers = sheet.recoveryNs.peers = 8;
    sheet.recoveryNs.range = fixed(recovery);
    sheet.slotIdleNs = sheet.resetIdleNs = fixed(1000 + recovery);
    for (auto& group : sheet.groups)
        if (group) group->count = {4, 4};
    sheet.pinsPf = {400, 400, 0, 0, 400, 400, 4, 5};
    sheet.loadedPf = {480, 480, 0, 0, 480, 480, 4, 5};
    auto waveform = nominal;
    waveform.resetHighNs = 480000;
    const auto reviewed = validateWorksheet(sheet);
    if (!reviewed) return {};
    return deriveEnvelope(*reviewed, waveform, {ds2431, ds24b33}).value_or(LineEnvelope{});
}

// Ideal edge and cutoff for callback-only tests without a wire model.
inline CopyCircuit syntheticCircuit(Line line) {
    CopyCircuit c{};
    c.line = line;
    c.envelopeId = 7;
    c.guaranteed = c.switched = true;
    c.sourceMinMv = c.sourceMaxMv = 3300;
    c.sourceUa = 800;
    c.pullupMilliOhm = 300000;
    c.floorMv = 2800;
    c.ceilingMv = 5250;
    c.armUs = 10;
    c.releaseUs = 10005;
    return c;
}

// One reviewed standard route for the declared population. Include a
// silent peer with the other timing row on the aggregate-load fixture.
inline LineEnvelope copyLine(const CopyCircuit& c, bool page, std::uint32_t rise = 1000,
                             std::uint32_t recovery = 5000) {
    const auto fixed = [](std::uint32_t n) { return Quantity{n, n, 0, 0, n, n, 4, 5}; };
    const bool mixed = c.peerUa != 0;
    auto sheet = syntheticWorksheet(c.line, page ? 2u : 1u, mixed ? (page ? 1u : 2u) : 0u);
    sheet.supplyMv = {c.sourceMinMv, c.sourceMaxMv, 0, 0, 2800, 5250, 4, 5};
    sheet.voltageMv = {2800, 5250, 0, 0, 2800, 5250, 4, 5};
    sheet.currentLimitUa = fixed(c.sourceUa);
    sheet.loopMilliOhm = fixed(c.loopMilliOhm);
    // Round outwards so conversion cannot hide a limit violation.
    const auto low = c.pullupMilliOhm / 1000;
    const auto high = low + (c.pullupMilliOhm % 1000 ? 1u : 0u);
    sheet.resistorOhm.range = {low, high, 0, 0, low, high, 4, 5};
    const auto other = std::uint64_t{c.peerUa} + c.boardUa + c.chargingUa;
    if (other > UINT32_MAX) return {};
    sheet.otherUa = fixed(static_cast<std::uint32_t>(other));
    sheet.resistorOhm.otherUa = sheet.recoveryNs.otherUa = sheet.otherUa.high();
    sheet.masterRiseNs = fixed(rise);
    sheet.recoveryNs.range = fixed(recovery);
    sheet.slotIdleNs = sheet.resetIdleNs = fixed(rise + recovery);
    auto waveform = nominal;
    // Both 5000 and 5001 ns recovery cases fit this whole-tick waveform.
    waveform.resetHighNs = mixed ? 480000u : 306000u;
    const auto reviewed = validateWorksheet(sheet);
    if (!reviewed) return {};
    return deriveEnvelope(*reviewed, waveform, {ds2431, ds24b33}).value_or(LineEnvelope{});
}

} // namespace onewireeeprom::test
