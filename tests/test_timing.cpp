// SPDX-License-Identifier: MIT
#include "TestLine.h"

#include <cstdio>

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::test;
int failures{};
#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); ++failures; \
} } while (false)

const Line route{&failures, 1, 5};

bool admitted(const LineWorksheet& sheet, Waveform w) {
    const auto line = validateWorksheet(sheet);
    return line && deriveEnvelope(*line, w, {ds2431, ds24b33, ds28e04}).has_value();
}

void electricalLimits() {
    // The owner accepts every substitution. The participant limits still
    // apply to both ends of each range, including the last unit of error.
    auto w = nominal;
    w.resetHighNs = 480000;
    for (unsigned part : {1u, 2u, 3u}) {
        const auto limit = part == 3 ? 300u : 500u;
        auto sheet = syntheticWorksheet(route, part);
        const auto check = [&](Quantity& field, unsigned low, unsigned high) {
            const auto saved = field;
            field = {low + 1, high - 1, 0, 1, 0, UINT32_MAX, 4, 5};
            CHECK(admitted(sheet, w));
            --field.minimum;
            CHECK(validateWorksheet(sheet) && !admitted(sheet, w));
            ++field.minimum;
            ++field.maximum;
            CHECK(validateWorksheet(sheet) && !admitted(sheet, w));
            field = saved;
        };
        check(sheet.resistorOhm.range, 300, 2200);
        check(sheet.temperatureMilliKelvin, 233150, 358150);
        sheet.sinkMv = {200, limit - 1, 0, 1, 0, 600, 4, 5};
        CHECK(admitted(sheet, w));
        ++sheet.sinkMv.uncertainty;
        CHECK(validateWorksheet(sheet) && !admitted(sheet, w));
    }
    auto mixed = syntheticWorksheet(route, 1, 3);
    mixed.sinkMv = {300, 300, 0, 0, 0, 500, 4, 5};
    CHECK(admitted(mixed, w));
    ++mixed.sinkMv.maximum;
    CHECK(!admitted(mixed, w)); // Silent peer has the stricter VIL.

    // The circuit fixture uses milliohms. Preserve fractional endpoints
    // when passing the pull-up to the whole-ohm worksheet.
    CopyCircuit circuit{};
    circuit.line = route;
    circuit.sourceMinMv = circuit.sourceMaxMv = 3300;
    const auto fits = [&](std::uint32_t milliOhm) {
        circuit.pullupMilliOhm = milliOhm;
        return copyLine(circuit, false).valid();
    };
    CHECK(!fits(299999) && fits(300000) && fits(300001));
    CHECK(fits(2199999) && fits(2200000) && !fits(2200001));
}

void resetLimits() {
    auto w = nominal;
    w.resetHighNs = 480000;
    const auto shortRecovery = syntheticWorksheet(route, 2, 0, 3300, 1000, 5000);
    const auto longRecovery = syntheticWorksheet(route, 2, 0, 3300, 0, 10000);
    w.resetLowNs = 640000;
    CHECK(!admitted(shortRecovery, w));
    w.resetLowNs = 639000;
    CHECK(admitted(shortRecovery, w));
    w.resetLowNs = 641000;
    CHECK(!admitted(syntheticWorksheet(route, 2, 0, 3300, 0, 9999), w));
    CHECK(admitted(longRecovery, w));
    CHECK(!admitted(syntheticWorksheet(route, 2, 1, 3300, 0, 10000), w));
    w.resetLowNs = 960000;
    CHECK(admitted(longRecovery, w));
    w.resetLowNs = 961000;
    CHECK(!admitted(longRecovery, w));
    w.resetLowNs = 480000;
    CHECK(!admitted(shortRecovery, w)); // Includes 479.
    CHECK(admitted(longRecovery, w));
    CHECK(admitted(syntheticWorksheet(route, 3, 0, 4501), w));
    const auto boundary = syntheticWorksheet(route, 3, 0, 4500);
    CHECK(!admitted(boundary, w));
    auto cross = boundary;
    cross.voltageMv.maximum = cross.voltageMv.ceiling = 4501;
    CHECK(!admitted(cross, w));
    w.resetLowNs = 500000;
    CHECK(!admitted(boundary, w));
    w.resetLowNs = 504000;
    CHECK(admitted(boundary, w) && admitted(cross, w));
    w.presenceSampleNs = 68000; // 60 delay + 7 fall + 1 rise leaves no margin.
    CHECK(!admitted(boundary, w));
    w.presenceSampleNs = 69000;
    CHECK(admitted(boundary, w));
    w.resetHighNs = 479000;
    CHECK(!admitted(boundary, w)); // No evidence for shorter reset high.
    CHECK(!admitted(syntheticWorksheet(route, 1, 2), w));
    w.resetHighNs = 480000;
    CHECK(admitted(syntheticWorksheet(route, 1, 2), w));
    CHECK(!admitted(syntheticWorksheet(route, 1, 4), w)); // Silent, uncharacterized peer.
    const auto two = validateWorksheet(syntheticWorksheet(route, 1, 2));
    auto conflict = ds24b33;
    conflict.conditions[0].resetLow = {700000, 960000};
    CHECK(two && !deriveEnvelope(*two, w, {ds2431, conflict}));
}

void slotsAndStartup() {
    const auto d = syntheticWorksheet(route);
    const auto b = syntheticWorksheet(route, 2, 0, 4500);
    auto w = nominal;
    CHECK(admitted(d, w) && admitted(b, w));
    w.writeOneNs = 2000;
    CHECK(admitted(d, w) && !admitted(b, w));
    w.readLowNs = 2000;
    CHECK(!admitted(d, w));
    w = nominal;
    w.writeOneNs = 5000;
    CHECK(admitted(b, w));
    w.resetHighNs += 1000;
    CHECK(!admitted(syntheticWorksheet(route, 2, 0, 4500, 1000), w));
    w.writeOneNs = 6000;
    CHECK(admitted(syntheticWorksheet(route, 2, 0, 4500, 1000), w));
    w = nominal;
    w.slotNs = 67000;
    CHECK(!admitted(d, w)); // 62 low + 1 rise leaves only 4 high.
    w.slotNs = 68000;
    CHECK(admitted(d, w));
    w.readSampleNs = 7000;
    CHECK(!admitted(d, w)); // No margin after rise.
    w = nominal;
    w.presenceSampleNs = 60000;
    CHECK(!admitted(b, w));
    w = nominal;
    w.resetHighNs = 304000;
    CHECK(!admitted(b, w));
    w = nominal;
    w.mode = Waveform::Mode::Legacy;
    CHECK(!admitted(b, w));
    // Q022 also excludes the accelerated rows under a standard mode label.
    auto legacy = b;
    legacy.recoveryNs.range = {1000, 1000, 0, 0, 1000, 1000, 4, 5};
    CHECK(validateWorksheet(legacy) && !admitted(legacy, nominal));
    w = nominal;
    w.slotNs = 61000;
    CHECK(!admitted(b, w));
    w = nominal;
    w.mode = Waveform::Mode::HardReset;
    w.resetLowNs = 5001000;
    CHECK(!admitted(b, w));
    auto slow = d;
    slow.masterRiseNs.maximum = slow.masterRiseNs.ceiling = 6000;
    slow.slotIdleNs.minimum = slow.slotIdleNs.maximum = slow.slotIdleNs.ceiling = 11000;
    slow.resetIdleNs = slow.slotIdleNs;
    CHECK(validateWorksheet(slow) && !admitted(slow, nominal));
    auto early = d;
    early.startupUs = {1999, 1999, 0, 0, 1999, 1999, 4, 5};
    CHECK(!admitted(early, nominal));
    auto oscillator = ds2431;
    oscillator.powerUpPulseUs = 0;
    oscillator.oscillatorUs = 2000;
    const auto line = validateWorksheet(early);
    CHECK(line && !deriveEnvelope(*line, nominal, {oscillator}));
    auto coarse = b;
    coarse.tickUs = {2, 2, 0, 0, 2, 2, 4, 5};
    CHECK(!admitted(coarse, nominal));
    auto distance = d;
    distance.propagationNs = {1000, 1000, 0, 0, 1000, 1000, 4, 5};
    w = nominal;
    w.readSampleNs = 14000;
    CHECK(!admitted(distance, w)); // 14 + 1 propagation + 0.5 margin exceeds 15.
    const auto reviewed = validateWorksheet(d);
    auto conflicting = ds2431;
    conflicting.shortHighAllowed = false;
    CHECK(reviewed && !deriveEnvelope(*reviewed, nominal, {conflicting, ds2431}));
    CHECK(reviewed && !deriveEnvelope(*reviewed, nominal, {ds2431, conflicting}));
}
} // namespace

int main() {
    electricalLimits();
    resetLimits();
    slotsAndStartup();
    return failures ? 1 : 0;
}
