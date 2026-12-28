// SPDX-License-Identifier: MIT
#include "MasterConformance.h"
#include "TestLine.h"

#include <cstdio>

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::test;

int failures{};
#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); ++failures; \
} } while (false)

// Each substitution isolates one observed edge. All other slots,
// including command writes on read paths, start with a passing control.
void waveforms() {
    const Line route{&failures, 0, 1};
    using Edge = std::uint32_t Waveform::*;
    const auto fits = [&](unsigned first, unsigned peer, Edge edge, std::uint32_t ns,
                          std::uint32_t error = 0, std::uint32_t mv = 3300,
                          std::uint32_t recovery = 5000) {
        const auto line = validateWorksheet(syntheticWorksheet(route, first, peer, mv, error, recovery));
        CHECK(line);
        auto w = nominal;
        w.resetHighNs = 500000;
        w.*edge = ns;
        return line && deriveEnvelope(*line, w, {ds2431, ds24b33, ds28e04}).has_value();
    };

    // RMT 1.1.2 uses the same symbol for write-one and a read clock.
    // DS2431 Rev 16 and original DS24B33 Rev 6, pp. 2–3.
    for (unsigned part : {1u, 2u}) {
        CHECK(fits(part, 0, &Waveform::readLowNs, 5000));
        CHECK(!fits(part, 0, &Waveform::readLowNs, 2000));
        CHECK(!fits(part, 0, &Waveform::readLowNs, 5000, 1));
        CHECK(fits(part, 0, &Waveform::readSampleNs, 14000, 450));
        CHECK(!fits(part, 0, &Waveform::readSampleNs, 14000, 451));
        CHECK(!fits(part, 0, &Waveform::readSampleNs, 15000)); // AN126 and DS2482 latest.
        CHECK(fits(part, 0, &Waveform::resetLowNs, 480000));
        CHECK(!fits(part, 0, &Waveform::resetLowNs, 480000, 1));
        CHECK(!fits(part, 0, &Waveform::slotNs, 60000)); // DS2480B Fig. 6b.
    }
    CHECK(fits(1, 0, &Waveform::writeOneNs, 2000));
    CHECK(!fits(2, 0, &Waveform::writeOneNs, 2000));
    CHECK(!fits(1, 2, &Waveform::writeOneNs, 2000));
    CHECK(fits(1, 2, &Waveform::writeOneNs, 5000));
    CHECK(!fits(1, 2, &Waveform::writeOneNs, 5000, 1));
    // AN126 command zero at 60 us. A single ns of early error
    // distinguishes the DS2431-only case from original DS24B33.
    CHECK(fits(1, 0, &Waveform::writeZeroNs, 60000, 1));
    CHECK(!fits(2, 0, &Waveform::writeZeroNs, 60000, 1));
    CHECK(fits(2, 0, &Waveform::resetLowNs, 960000, 0, 3300, 10000));
    CHECK(!fits(2, 0, &Waveform::resetLowNs, 960000, 0, 3300, 9999));
    CHECK(!fits(2, 1, &Waveform::resetLowNs, 960000, 0, 3300, 10000));

    // DS28E04-100 Rev 12/11 p. 3, including a silent participant.
    CHECK(fits(1, 3, &Waveform::resetLowNs, 500000, 0, 4501));
    CHECK(!fits(1, 3, &Waveform::resetLowNs, 500000, 0, 4500));
    CHECK(fits(1, 3, &Waveform::resetLowNs, 504000, 0, 4500));
    CHECK(!fits(1, 3, &Waveform::resetLowNs, 504000, 1, 4500));

    // DS2484 Rev 3 Table 7. Isolate the rounded endpoints after ±5%.
    CHECK(fits(1, 2, &Waveform::resetLowNs, 500000));
    CHECK(!fits(1, 2, &Waveform::resetLowNs, 475000));
    CHECK(fits(1, 2, &Waveform::writeZeroNs, 60000));
    CHECK(!fits(1, 2, &Waveform::writeZeroNs, 57000));
}

void sampleUncertainty() {
    for (unsigned part : {1u, 2u}) {
        for (auto edge : {&Waveform::readSampleNs, &Waveform::presenceSampleNs}) {
            auto w = nominal;
            w.*edge = edge == &Waveform::readSampleNs ? 14000u : 74000u;
            const auto admitted = [&](Quantity guard) {
                auto sheet = syntheticWorksheet({&failures, 0, 1}, part);
                sheet.sampleMarginNs = guard;
                const auto line = validateWorksheet(sheet);
                CHECK(line);
                return line && deriveEnvelope(*line, w, {ds2431, ds24b33}).has_value();
            };
            // Both samples leave 1000 ns, of which propagation uses 50.
            CHECK(admitted({900, 900, 20, 30, 800, 1200, 4, 5}));
            CHECK(!admitted({900, 900, 20, 31, 800, 1200, 4, 5}));
            CHECK(!admitted({1000, 1000, 0, 0, 800, 1200, 4, 5}));
            CHECK(!admitted({1000, 1000, 0, 100, 800, 1200, 4, 5}));
        }
    }
}

// Substitute guaranteed endpoints into a passing standard envelope. This
// isolates each candidate's limiting edge from the other reasons to refuse
// its waveform or SDK path. Durations are rounded outwards to nanoseconds.
void candidateEdges() {
    const Line route{&failures, 0, 1};
    for (const auto& part : {ds2431, ds24b33}) {
        const auto line = validateWorksheet(syntheticWorksheet(route, part.id));
        CHECK(line);
        if (!line) continue;
        const auto control = deriveEnvelope(*line, nominal, {part});
        CHECK(control);
        if (!control) continue;
        const auto fits = [&](TimingWindow LineEnvelope::*edge, TimingWindow extrema) {
            auto tested = *control;
            tested.*edge = extrema;
            return tested.valid() && accepts(part, *line, tested);
        };
        // ADI UART Figs. 1–10. Ideal 8N1 frames, before baud, echo and
        // threshold uncertainty. A late sampling guard can reject them.
        auto uart = *control;
        uart.resetLow = {520833, 520834};
        uart.resetHighNs = 520833;
        uart.writeZero = {78125, 78125};
        uart.writeOne = uart.readLow = {8680, 8681};
        uart.readSample = {13020, 13021};
        uart.slot = {86805, 86806};
        CHECK(uart.valid() && accepts(part, *line, uart));
        // The F0 reset echo can miss the latest, shortest allowed pulse.
        const auto firstCentre = TimingWindow{52083, 52084};
        const auto nextCentre = TimingWindow{156250, 156250};
        const auto presenceStart = part.presenceDelay.maxNs;
        const auto presenceEnd = presenceStart + part.presenceWidth.minNs;
        CHECK(firstCentre.maxNs < presenceStart && presenceEnd < nextCentre.minNs);
        CHECK(!fits(&LineEnvelope::presenceSample, firstCentre));
        CHECK(!fits(&LineEnvelope::presenceSample, nextCentre));
        auto late = *line;
        late.sampleMarginNs = 15000 - uart.readSample.maxNs - line->propagationNs;
        CHECK(accepts(part, late, uart));
        ++late.sampleMarginNs;
        CHECK(!accepts(part, late, uart));
        // The zero frame leaves one stop bit. With 5 us recovery,
        // the conservative independent endpoints leave 3680 ns to rise.
        uart.riseNs = 3680;
        CHECK(uart.valid() && accepts(part, *line, uart));
        ++uart.riseNs;
        CHECK(!uart.valid());

        // DS2482-100 Rev 11 and -800 Rev 6, standard AC limits.
        CHECK(fits(&LineEnvelope::resetLow, {570000, 630000}));
        CHECK(fits(&LineEnvelope::presenceSample, {66500, 73500}));
        CHECK(fits(&LineEnvelope::writeZero, {60000, 68000}));
        CHECK(fits(&LineEnvelope::writeOne, {7600, 8400}));
        CHECK(fits(&LineEnvelope::readLow, {7600, 8400}));
        CHECK(!fits(&LineEnvelope::readSample, {13300, 15000}));
        // Independent extrema cannot guarantee the full low + rise +
        // recovery in a tight block, even with a corrected sample.
        auto fixed = *control;
        fixed.writeZero = {60000, 68000};
        fixed.slot = {65800, 72800};
        CHECK(!fixed.valid());

        // DS2484 Rev 3 Table 7. Codes 7, 6, 6, A at +/-5%, including
        // independent slot bounds and the worst remaining reset high.
        auto adjusted = *control;
        adjusted.resetLow = {551000, 609000};
        adjusted.resetHighNs = 493000;
        adjusted.presenceSample = {64600, 71400};
        adjusted.writeOne = adjusted.readLow = {7600, 8400};
        adjusted.writeZero = {60800, 67200};
        adjusted.slot = {75287, 83213};
        adjusted.readSample = {11400, 12600};
        CHECK(adjusted.valid() && accepts(part, *line, adjusted));
        // Code 8 samples presence at 72 us nominal, as late as 75.6.
        CHECK(!fits(&LineEnvelope::presenceSample, {68400, 75600}));
        // Isolate the early read limit under a synthetic longer low,
        // a 1 us rise and 550 ns total receiver guard.
        adjusted.readLow = {6000, 9850};
        CHECK(adjusted.valid() && accepts(part, *line, adjusted));
        ++adjusted.readLow.maxNs;
        CHECK(adjusted.valid() && !accepts(part, *line, adjusted));
        CHECK(!fits(&LineEnvelope::resetLow, {475000, 525000}));
        CHECK(fits(&LineEnvelope::writeZero, {57000, 63000}) == (part.id == ds2431.id));

        // DS2480B Figs. 6a-c. Flexible mode shares data sample offset
        // and write-zero recovery. Even the shortest read low is 8 us.
        CHECK(fits(&LineEnvelope::resetLow, {512000, 512000}));
        CHECK(fits(&LineEnvelope::presenceSample, {72000, 72000}));
        CHECK(fits(&LineEnvelope::readSample, {11000, 11000}));
        CHECK(fits(&LineEnvelope::writeZero, {57000, 57000}) == (part.id == ds2431.id));
        CHECK(!fits(&LineEnvelope::slot, {60000, 60000}));
        for (unsigned offset = 3000; offset <= 10000; offset += 1000) {
            auto flex = *control;
            flex.readLow = {8000, 8000};
            flex.readSample = {8000 + offset, 8000 + offset};
            const bool sampleFits = flex.valid() && accepts(part, *line, flex);
            CHECK(sampleFits == (offset <= 6000)); // Includes the 550 ns guard.
            CHECK(!sampleFits || 57000 + offset < part.minimumSlotNs);
        }
        for (auto idle : {4987u, 3000u}) {
            auto shortRecovery = *control;
            shortRecovery.recoveryNs = idle;
            CHECK(!accepts(part, *line, shortRecovery));
        }
    }
}

// Synthetic budgets for the wait sites in the pinned SDKs. One tick
// is 1 ms in the Arduino S2/S3 configurations. These are hypothetical
// independent maxima, never a guarantee from passing a timeout to an API.
void sdkWaits() {
    const Dispatch reset{{}, nullptr, ProtocolPhase::Reset, 1100, 1100};
    // GPIO mixed-line reset, 520 low and 480 high. Delayed return.
    CHECK(fitsCallback(reset, {{520}, {480}, {100}}));
    CHECK(!fitsCallback(reset, {{520}, {480}, {101}}));
    // Raw UART reset takes ceil(10e6 / 9600) us. Include the baud
    // transition and drain even if the frame itself completed.
    CHECK(fitsCallback(reset, {{1042}, {38}, {20}}));
    CHECK(!fitsCallback(reset, {{1042}, {39}, {20}}));
    CHECK(!fitsCallback(reset, {{1042}, {std::nullopt}, {20}}));

    const Dispatch read{{}, nullptr, ProtocolPhase::Read, 4200, 6200};
    const WaitBound tick{1000, 1000};
    const WaitBound exit{200};
    // RMT wait-all applies its timeout to each outstanding transaction.
    CHECK(fitsCallback(read, {{1000, 1000, 4}, exit}));
    CHECK(!fitsCallback(read, {{1000, 1000, 5}, exit}));
    CHECK(!fitsCallback(read, {{std::nullopt}, tick, exit})); // Blocking submit.
    // Pinned RMT RX on S2: eight bytes per chunk, another full 1 s
    // queue wait for byte nine. Isolate this cost with a bounded exit.
    const Dispatch chunk{{}, nullptr, ProtocolPhase::Read, 1000200, 2000200};
    CHECK(fitsCallback(chunk, {{1000000, 1000, 1}, exit}));
    CHECK(!fitsCallback(chunk, {{1000000, 1000, 2}, exit}));
    CHECK(!fitsCallback(read, {{50000, 1000, 4}, exit}));
    // Raw UART and DS2480B host RX take the mutex, then wait per fragment.
    CHECK(fitsCallback(read, {tick, {1000, 1000, 3}, exit}));
    CHECK(!fitsCallback(read, {tick, {1000, 1000, 4}, exit}));
    // I2C lock, two command semaphore takes and completion event.
    // Even one more tick for busy after NACK exceeds the job remainder.
    CHECK(fitsCallback(read, {tick, {1000, 1000, 2}, tick, exit}));
    CHECK(!fitsCallback(read, {tick, {1000, 1000, 2}, tick, tick, exit}));
}

void waitBounds() {
    // Microseconds. Lock, two queued entries, TX, RX, hold, abort,
    // drain and release. A 2 us timer rounds 3 us up twice in the queue.
    const Dispatch d{{}, nullptr, ProtocolPhase::Read, 5032, 5032};
    const auto path = [](Dispatch call, WaitBound lock, WaitBound tx, WaitBound rx) {
        return fitsCallback(call, {lock, {3, 2, 2}, tx, rx, {5000}, {2}, {4}, {2}});
    };
    CHECK(path(d, {2}, {5, 2}, {7, 2}));
    CHECK(!path(d, {std::nullopt}, {5, 2}, {7, 2}));
    CHECK(!path(d, {2}, {50000}, {7, 2}));
    CHECK(!path(d, {2}, {5, 2}, {1000000}));
    CHECK(!path(d, {2}, {5, 2}, {9, 2})); // One tick late.
    CHECK(!path(d, {2}, {5, 0}, {7, 2}));
    CHECK(!path(d, {2}, {UINT32_MAX, 2, UINT32_MAX}, {7, 2}));
    auto shortCall = d;
    --shortCall.limitUs;
    CHECK(!path(shortCall, {2}, {5, 2}, {7, 2}));
    shortCall = d;
    --shortCall.remainingUs;
    CHECK(!path(shortCall, {2}, {5, 2}, {7, 2}));
}

void returnedStorage() {
    const Dispatch d{{}, nullptr, ProtocolPhase::Read, 32, 32};
    // Both bounds must be meaningful on the same wrapping clock. A
    // backwards tick must never look like an in-budget return.
    const Activity stopped{1, 9, 9};
    for (auto bound : {0u, 0x80000000u, UINT32_MAX}) {
        const Dispatch invalid{{}, nullptr, ProtocolPhase::Read, bound, bound};
        CHECK(!fitsCallback(invalid, {{1}}));
        CHECK(!quiescent(invalid, {1, 9, 9, stopped, stopped, stopped}));
        CHECK(!quiescent(invalid, {1, 10, 9, stopped, stopped, stopped}));
    }
    // Synthetic observers use request IDs even when two requests use
    // exactly the same address. No invalid memory is ever dereferenced.
    for (auto start : {0u, UINT32_MAX - 15}) {
        const ReturnTrace done{1, start, start + 32, {1, start + 23, start + 25},
                               {1, start + 24, start + 28}, {1, start + 28, start + 32}};
        CHECK(quiescent(d, done));
        for (auto member : {&ReturnTrace::peripheral, &ReturnTrace::dma, &ReturnTrace::callback}) {
            auto trace = done;
            (trace.*member).stoppedUs.reset(); // Busy after abort.
            CHECK(!quiescent(d, trace));
            trace = done;
            (trace.*member).stoppedUs = start + 33;
            CHECK(!quiescent(d, trace));
            trace = done;
            (trace.*member).lastUseUs = start + 33;
            CHECK(!quiescent(d, trace));
            trace = done;
            trace.request = trace.peripheral.request = trace.dma.request = trace.callback.request = 2;
            CHECK(quiescent(d, trace));
            (trace.*member).request = 1;
            CHECK(!quiescent(d, trace));
        }
    }
}
} // namespace

int main() {
    waveforms();
    sampleUncertainty();
    candidateEdges();
    sdkWaits();
    waitBounds();
    returnedStorage();
    return failures ? 1 : 0;
}
