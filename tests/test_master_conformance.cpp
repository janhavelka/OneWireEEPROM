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
    waitBounds();
    returnedStorage();
    return failures ? 1 : 0;
}
