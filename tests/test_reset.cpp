// SPDX-License-Identifier: MIT
#include "FakeBus.h"
#include "TestSession.h"
#include "TestLine.h"

#include <cstdio>

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::test;
int failures{};
#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); ++failures; \
} } while (false)

constexpr std::uint8_t command = 0xf0;
constexpr Occupancy full{100000, 100000};
constexpr TransportBounds limits{100000, 100000, full, full, full, full, full};

struct Fixture {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream};
    Wire& wire{bridge.wires[0]};
    Trace& trace{bridge.trace};
    Transport port{bridge.port(0)};
    LineEnvelope envelope{testLine(port)};
    Bus bus;
    BusTest session;
    bool present{};

    Fixture() {
        wire.devices[0].present = true;
        port.callbackUs = 2000;
        port.maxRxBytes = port.maxTxBytes = 2;
        port.envelope = &envelope;
    }
    BusRequest job() const { return {bus.binding(), 1, {time.caller, 100000}, limits}; }
    void start() {
        CHECK(bus.bind({port, nullptr, 0, false, clientSelection}).ok());
        CHECK(session.openSession(bus, job(), {1, 0, 20}).ok());
        CHECK(!session.speed());
    }
    Status send() { return session.transferBlock(&command, nullptr, 1); }
    void blocked(Err error) {
        const auto count = trace.total;
        CHECK(send().is(error));
        CHECK(session.resetLine(present).is(error));
        CHECK(trace.total == count && !session.speed());
        CHECK(session.finishSession().primary.is(error));
    }
};

void admission() {
    for (unsigned i = 0; i < 11; ++i) {
        Fixture f;
        if (!i) f.port.envelope = nullptr;
        if (i == 1) ++f.envelope.line.configuration;
        if (i == 2) ++f.envelope.line.channel;
        if (i == 3) f.envelope.line.master = &failures;
        if (i == 4) ++f.envelope.tickUs;
        if (i == 5) f.envelope.speed = WireSpeed::Overdrive;
        if (i == 6) f.envelope.apu = true;
        if (i == 7) {
            f.port.callbackUs = 10000;
            f.envelope.resetLow = {5001000, 5001000};
        }
        if (i == 8) f.envelope.resetLow = {479000, 481000};
        if (i == 9) f.envelope.resetLow = {641000, 640000};
        if (i == 10) {
            f.envelope.presenceEndNs = 255000;
            f.envelope.resetHighNs = 260000;
            f.wire.measurePulses = false;
        }
        if (f.bus.bind({f.port, nullptr, 0, false, clientSelection}).ok()) CHECK(!f.bus.recover(f.job()).status().ok());
        CHECK(!f.trace.total);
    }
    Fixture f;
    WorksheetOwner owner;
    CHECK(owner.update(syntheticWorksheet(f.port.line), nominal, {ds2431}));
    f.port.envelope = owner.current(f.port.line);
    CHECK(f.bus.bind({f.port, nullptr, 0, false, clientSelection}).ok());
    // Spontaneous low before startup ends must never be sampled as a reply.
    f.wire.owner.poweredUs = 1999;
    f.wire.shorted = true;
    CHECK(f.bus.recover(f.job()).status().is(Err::Busy) && !f.trace.total);
    f.wire.shorted = false;
    f.wire.owner.poweredUs = 2000;
    f.wire.owner.envelopeId = 0;
    CHECK(f.bus.recover(f.job()).status().is(Err::StaleBinding) && !f.trace.total);
    f.wire.owner.envelopeId = f.envelope.id;
    CHECK(f.session.openSession(f.bus, f.job(), {1, 0, 3}).ok());
    CHECK(f.session.resetLine(f.present).ok() && f.present);
    ++f.wire.owner.envelopeId; // Changed qualification under the same reservation.
    CHECK(f.send().is(Err::StaleBinding));
    CHECK(f.session.finishSession().primary.is(Err::StaleBinding));
    CHECK(f.trace.compare({Op::Acquire, Op::Select, Op::Reset, Op::Unlock}) == Difference::Match);
    CHECK(f.bus.end().ok());
}

void observations() {
    // RMT 1.1.2 lines 49-52 and 206-221 use strict thresholds. The
    // originals include both endpoints. A short pulse can still cover
    // the sample, so check the measured width independently.
    for (const auto& part : {ds2431, ds24b33}) {
        for (auto delay : {15000u, 16000u, 60000u}) {
            for (auto width : {59000u, 60000u, 61000u}) {
                Fixture f;
                const auto line = validateWorksheet(syntheticWorksheet(f.port.line, part.id));
                CHECK(line);
                if (!line) continue;
                f.envelope = deriveEnvelope(*line, nominal, {part}).value_or(LineEnvelope{});
                f.wire.delay = {delay, delay};
                f.wire.width = {width, width};
                f.start();
                const bool valid = width >= 60000;
                CHECK(f.session.resetLine(f.present).is(valid ? Err::Ok : Err::LineFault));
                CHECK(f.present == valid);
                CHECK(f.session.finishSession().status().ok() == valid);
                CHECK(f.trace.compare({Op::Acquire, Op::Select, Op::Reset, Op::Unlock}) == Difference::Match);
            }
        }
    }
    for (bool valid : {false, true}) {
        Fixture f;
        const auto line = validateWorksheet(syntheticWorksheet(f.port.line, 1, 2));
        auto w = nominal;
        w.resetHighNs = 480000;
        CHECK(line);
        if (line) f.envelope = deriveEnvelope(*line, w, {ds2431, ds24b33}).value_or(LineEnvelope{});
        f.wire.devices[1].present = true;
        // [15,75] and [60,300] overlap. A line falling at 60 cannot stay low until 345.
        if (valid) f.wire.delay = {15000, 15000};
        f.wire.width = {285000, 285000};
        f.start();
        CHECK(f.session.resetLine(f.present).is(valid ? Err::Ok : Err::LineFault));
        CHECK(f.session.finishSession().status().ok() == valid);
    }
    for (bool measured : {false, true}) {
        Fixture f;
        f.wire.measurePulses = measured;
        f.start();
        const auto before = f.session.stamp();
        CHECK(f.session.resetLine(f.present).ok() && f.present);
        CHECK(f.session.speed() == WireSpeed::Standard);
        CHECK(!f.session.current(before, true) && f.session.current(before, false));
        const auto& r = f.trace.events[2].reply;
        CHECK(bool(r.resetLow) == measured && bool(r.presenceDelay) == measured &&
              bool(r.presenceWidth) == measured && r.sample == true);
        CHECK(f.send().ok() && f.session.finishSession().status().ok());
        CHECK(f.trace.compare({Op::Acquire, Op::Select, Op::Reset, Op::Write, Op::Unlock}) ==
              Difference::Match);
    }
    Fixture absent;
    absent.wire.devices[0].present = false;
    absent.start();
    absent.present = true;
    CHECK(absent.session.resetLine(absent.present).ok() && !absent.present);
    CHECK(absent.session.speed() == WireSpeed::Standard);
    CHECK(!absent.trace.events[2].reply.presenceWidth);
    CHECK(absent.send().is(Err::NoDevice));
    CHECK(absent.session.finishSession().primary.is(Err::NoDevice));
    CHECK(absent.trace.compare({Op::Acquire, Op::Select, Op::Reset, Op::Unlock}) == Difference::Match);
    CHECK(absent.bus.recover(absent.job()).status().ok()); // Safe idle does not require presence.
}

void failedReset() {
    for (auto fault : {Fault::Interrupted, Fault::LostRelease}) {
        Fixture f;
        f.start();
        f.bridge.faults[0] = {2, fault};
        CHECK(f.session.resetLine(f.present).is(Err::Transport));
        CHECK(!f.trace.events[2].reply.presenceWidth);
        f.blocked(Err::Transport);
    }
    for (unsigned i = 0; i < 7; ++i) {
        Fixture f;
        f.start();
        if (!i) f.wire.shorted = true;
        if (i == 1) f.wire.width = {239000, 241000};
        if (i == 2) f.wire.delay = {14000, 15000};
        if (i == 3) f.bridge.faults[0] = {2, Fault::Fail};
        if (i == 4) f.bridge.faults[0] = {2, Fault::StuckBusy};
        if (i == 5) f.bridge.faults[0] = {2, Fault::ShortRecovery};
        if (i == 6) f.bridge.faults[0] = {2, Fault::Stall};
        const auto error = i == 3 ? Err::Transport : i == 4 || i == 6 ? Err::Timeout : Err::LineFault;
        const auto before = f.session.stamp();
        CHECK(f.session.resetLine(f.present).is(error) && !f.present);
        CHECK(!f.session.current(before, true));
        f.blocked(error);
        CHECK(f.trace.events[2].op == Op::Reset);
        if (i == 4) {
            // Stuck busy already latched the interlock inside the callback.
            CHECK(f.trace.total == 3 && f.trace.events[2].after == Assist::Uncertain);
        } else {
            CHECK(f.trace.total == 4);
            CHECK(f.trace.events[3].op == (i == 0 || i == 6 ? Op::Quarantine : Op::Unlock));
        }
        CHECK(f.session.finishSession().phase == ProtocolPhase::Reset);
    }
    for (bool capable : {true, false}) {
        Fixture f;
        f.port.overdrive = capable;
        if (!capable) f.port.speed = nullptr;
        f.start();
        CHECK(f.session.resetLine(f.present).ok());
        const auto selected = f.session.stamp();
        CHECK(f.session.resetLine(f.present, WireSpeed::Overdrive).is(Err::UnsupportedProfile));
        CHECK(!f.session.current(selected, true));
        f.blocked(Err::UnsupportedProfile);
        CHECK(f.trace.compare({Op::Acquire, Op::Select, Op::Reset, Op::Unlock}) == Difference::Match);
    }
}

void speedRecovery() {
    for (auto us : {81u, 137u, 330u, 479u, 480u, 641u}) {
        Fixture f;
        f.envelope.resetLow = {480000, 480000};
        f.start();
        CHECK(f.session.resetLine(f.present).ok());
        const auto before = f.session.stamp();
        f.wire.resetPulse = TimingWindow{us * 1000, us * 1000};
        const auto status = f.session.resetLine(f.present);
        CHECK(!f.session.current(before, true));
        if (us == 480) {
            CHECK(status.ok() && f.session.speed() == WireSpeed::Standard && f.send().ok());
            CHECK(f.session.finishSession().status().ok());
            continue;
        }
        CHECK(status.is(Err::LineFault));
        f.blocked(Err::LineFault);
        f.wire.resetPulse.reset();
        CHECK(f.bus.recover(f.job()).status().ok());
        CHECK(f.trace.compare({Op::Acquire, Op::Select, Op::Reset, Op::Reset, Op::Unlock,
                               Op::Acquire, Op::Recover, Op::Select, Op::Reset, Op::Unlock}) == Difference::Match);
        CHECK(f.wire.owner.connection == before.connection);
    }
    Fixture lost;
    lost.start();
    lost.wire.measurePulses = false;
    lost.wire.resetPulse = TimingWindow{81000, 479000};
    CHECK(lost.session.resetLine(lost.present).is(Err::LineFault));
    CHECK(!lost.trace.events[2].reply.resetLow);
    lost.blocked(Err::LineFault);
    ++lost.wire.owner.configuration; // A new population needs a new review.
    CHECK(lost.bus.recover(lost.job()).status().is(Err::StaleBinding) && lost.trace.total == 4);
}

void highInterval() {
    for (bool mixed : {false, true}) {
        for (bool early : {false, true}) {
            Fixture f;
            if (mixed) {
                const auto line = validateWorksheet(syntheticWorksheet(f.port.line, 1, 2));
                auto w = nominal;
                w.resetHighNs = 480000;
                CHECK(line);
                if (line) f.envelope = deriveEnvelope(*line, w, {ds2431, ds24b33}).value_or(LineEnvelope{});
            }
            f.start();
            if (early) f.bridge.faults[0] = {2, Fault::EarlyReturn};
            const auto status = f.session.resetLine(f.present);
            const auto& e = f.trace.events[2];
            const auto required = mixed ? 480000u : 305000u;
            CHECK(e.reply.presenceWidth && e.reply.presenceWidth->maxNs == 240000);
            CHECK(e.reply.resetHighNs == required - (early ? 1000u : 0u));
            if (early) {
                CHECK(status.is(Err::LineFault));
                f.blocked(Err::LineFault);
                CHECK(f.trace.events[3].op == Op::Quarantine);
                CHECK(f.bus.recover(f.job()).status().ok());
            } else {
                CHECK(status.ok() && f.send().ok());
                CHECK(f.trace.events[3].start >= e.start + 520 + required / 1000);
                CHECK(f.session.resetLine(f.present).ok() && f.session.finishSession().status().ok());
            }
        }
    }
}

void interruptedSlot() {
    for (auto fault : {Fault::Interrupted, Fault::LostRelease}) {
        Fixture f;
        f.bridge.faults[0] = {2, fault};
        TransportCall raw;
        Triplet bits{};
        CHECK(raw.open(f.port, {1, 0, 1}, limits, {0, 100000}, 1, &raw).ok());
        CHECK(raw.triplet(true, bits).is(Err::Transport));
        CHECK(!f.trace.events[2].reply.bits);
        CHECK(raw.finish().primary.is(Err::Transport));
    }
    for (auto fault : {Fault::Interrupted, Fault::LostRelease, Fault::EarlyReturn}) {
        Fixture f;
        f.port.maxTxBytes = 0;
        f.port.writeBlock = nullptr;
        f.start();
        CHECK(f.session.resetLine(f.present).ok());
        f.bridge.faults[0] = {3, fault};
        const auto error = fault == Fault::EarlyReturn ? Err::LineFault : Err::Transport;
        CHECK(f.send().is(error));
        f.blocked(error);
        const auto failed = f.session.finishSession();
        CHECK(!failed.txBytes && failed.cleanup);
        const auto& slot = f.trace.events[3];
        CHECK(slot.op == Op::WriteBit && slot.end >= slot.start + 75);
        if (fault == Fault::Interrupted) {
            CHECK(failed.cleanup && failed.cleanup->ok() && slot.reply.idleNs == 5000);
            CHECK(f.trace.events[4].op == Op::Unlock);
        } else {
            CHECK(failed.cleanup && !failed.cleanup->ok() && !slot.reply.idleNs);
            CHECK(f.trace.events[4].op == Op::Quarantine && !f.bus.end().ok());
        }
        if (fault == Fault::LostRelease) {
            CHECK(f.bus.recover(f.job()).primary.is(Err::LineFault));
            CHECK(f.trace.events[5].op == Op::Recover && f.trace.total == 6);
            f.wire.shorted = false;
        }
        CHECK(f.bus.recover(f.job()).status().ok());
    }
}
} // namespace

int main() {
    admission();
    observations();
    failedReset();
    speedRecovery();
    highInterval();
    interruptedSlot();
    return failures ? 1 : 0;
}
