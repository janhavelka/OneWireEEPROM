// SPDX-License-Identifier: MIT
#pragma once

#include "LineTiming.h"

namespace onewireeeprom::test {

// Standard-speed test vectors only. DS2431 Rev 16 pp. 2–3, DS24B33
// Rev 6 pp. 2–4 and DS28E04-100 Dec 2011 p. 3. Use full-range rows.
constexpr ParticipantTiming ds2431{
    1, 2800, 5250, 5000, 2000, 0, true,
    {15000, 60000}, {60000, 240000}, {52100, 120000}, {1000, 15000}, {5000, 15000},
    15000, 65000, {{{2800, 5250, 5000, UINT32_MAX, {480000, 640000}, {60000, 75000}}}}, 1};
constexpr ParticipantTiming ds24b33{
    2, 2800, 5250, 5000, 2000, 0, true,
    {15000, 60000}, {60000, 240000}, {60000, 120000}, {5000, 15000}, {5000, 15000},
    15000, 65000, {{{2800, 5250, 5000, 9999, {480000, 640000}, {60000, 75000}},
                    {2800, 5250, 10000, UINT32_MAX, {480000, 960000}, {60000, 75000}}}}, 2};
constexpr ParticipantTiming ds28e04{
    3, 2800, 5250, 5000, 0, 0, false,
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
inline LineEnvelope searchLine(const Transport& port) {
    auto sheet = syntheticWorksheet(port.line, 1, 2);
    sheet.maxPeers = sheet.branches[0]->maxPeers = 8;
    sheet.resistorOhm.peers = sheet.recoveryNs.peers = 8;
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

} // namespace onewireeeprom::test
