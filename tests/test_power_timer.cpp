// SPDX-License-Identifier: MIT
#include "FakeBus.h"
#include "TestLine.h"

#include <cstdio>

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::test;

int failures{};
#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); ++failures; \
} } while (false)

// Synthetic DS2431 A2 row. From release, allow 1 us for the rising edge,
// 5 us offset, 10 ms programming and 2 us timer error. Round 5001 ns
// recovery up to 6 us, and allow another 2 us on the latest cutoff.
constexpr std::uint32_t interval = 10008, safe = 10014;
constexpr int key = 1, other = 2;

// Drive callbacks directly so the host can disappear between them.
struct Fixture {
    Time time;
    Upstream upstream;
    FakeBus bus;
    Transport port;
    LineEnvelope line{};
    CopyCircuit circuit{};
    Dispatch request{port.line, &key, ProtocolPhase::Select, 20000, 20000};

    explicit Fixture(Power power = Power::ExternalCutoff, std::uint32_t channel = 0)
        : bus(time, upstream, power), port(bus.port(channel)) {
        circuit.line = port.line;
        circuit.envelopeId = bus.wires[channel].owner.envelopeId;
        circuit.guaranteed = true;
        circuit.switched = port.switched;
        circuit.sourceMinMv = circuit.sourceMaxMv = 3300;
        circuit.sourceUa = 800;
        circuit.pullupMilliOhm = 300000;
        circuit.floorMv = 2800;
        circuit.ceilingMv = 5250;
        circuit.edge = {1000, 1000};
        circuit.armUs = 20;
        circuit.timerErrorUs = 2;
        circuit.releaseUs = 10016;
        line = copyLine(circuit, false, 1000, 5001);
        CHECK(line.valid());
        port.supply->capacityUs = interval;
        request.envelope = &line;
        request.circuit = &circuit;
        request.supply = &*port.supply;
        CHECK(port.acquire(port.context, request).status.ok());
        CHECK(port.select(port.context, request).status.ok());
    }

    MasterState state() const { return port.master(port.context); }

    void arm(bool bit = false) {
        request.phase = ProtocolPhase::Copy;
        request.armId = 0;
        const auto r = port.arm(port.context, request, bit, interval);
        CHECK(r.status.ok() && r.armId && bus.armed() && !bus.powered());
        request.armId = r.armId;
        CHECK(bus.armExpiry() == time.us + 20 && !upstream.lease);
    }

    Reply cleanup(Control callback) const {
        auto d = request;
        d.phase = ProtocolPhase::Cleanup;
        d.remainingUs = 0;
        return callback(port.context, d);
    }

    void recover() {
        auto d = request;
        d.phase = ProtocolPhase::Select;
        CHECK(state().assist == Assist::Uncertain && state().lease == &key);
        CHECK(port.recover(port.context, d).status.ok());
        CHECK(port.select(port.context, d).status.ok());
        CHECK(cleanup(port.unlock).status.ok() && !state().lease);
    }
};

void blocked(Fixture& f, Assist expected) {
    const auto start = f.time.us;
    const auto first = f.bus.trace.total;
    for (auto channel : {0u, 1u}) {
        const auto t = f.bus.port(channel);
        auto d = f.request;
        d.line = t.line;
        auto* p = t.context;
        CHECK(t.master(p).assist == expected);
        d.phase = ProtocolPhase::Select;
        d.lease = &other;
        CHECK(t.acquire(p, d).status.is(Err::Busy));
        d.lease = &key;
        CHECK(!t.select(p, d).status.ok());
        if (expected != Assist::Uncertain || f.bus.powered()) CHECK(!t.recover(p, d).status.ok());
        CHECK(!t.speed(p, d, WireSpeed::Overdrive).status.ok());
        CHECK(!t.apu(p, d, true).status.ok());
        CHECK(!t.readBit(p, d).status.ok());
        CHECK(!t.writeBit(p, d, false).status.ok());
        CHECK(!t.search(p, d, false).status.ok());
        d.phase = ProtocolPhase::Reset;
        CHECK(!t.reset(p, d).status.ok());
        std::uint8_t byte = 0x55;
        d.phase = ProtocolPhase::Stage;
        CHECK(!t.writeBlock(p, d, &byte, 1).status.ok());
        d.phase = ProtocolPhase::Read;
        CHECK(!t.readBlock(p, d, &byte, 1).status.ok() && byte == 0x55);
        d.phase = ProtocolPhase::None;
        CHECK(!t.wait(p, d, 1).status.ok());
        d.phase = ProtocolPhase::Copy;
        d.armId = 0;
        CHECK(!t.arm(p, d, true, interval).status.ok());
        CHECK(!t.finalSlot(p, d).status.ok());
        d.phase = ProtocolPhase::Cleanup;
        CHECK(!t.complete(p, d).status.ok());
        CHECK(!t.disarm(p, d).status.ok());
        CHECK(!t.unlock(p, d).status.ok());
        d.armId = f.request.armId;
        if (expected == Assist::Armed) CHECK(!t.complete(p, d).status.ok());
        else CHECK(!t.disarm(p, d).status.ok());
    }
    const auto& trace = f.bus.trace;
    CHECK(f.time.us == start && !f.upstream.lease && trace.size == trace.total);
    for (auto i = first; i < trace.size; ++i) {
        const auto& e = trace.events[i];
        CHECK(e.sequence == i && !e.transferred && !e.upstreamUs && e.after == expected);
        CHECK(e.start == start && e.end == start && e.leaseBefore == &key && e.leaseAfter == &key);
    }
}

void expired() {
    for (bool lost : {false, true}) {
        Fixture f;
        f.time.us = UINT64_MAX - 10;
        f.time.frozen = true;
        const auto caller = f.time.caller;
        f.arm();
        blocked(f, Assist::Armed);
        f.time.advance(19);
        CHECK(f.bus.armed());
        f.time.advance(1);
        CHECK(!f.bus.armed() && f.time.us == f.bus.armExpiry());
        const auto r = f.port.finalSlot(f.port.context, f.request);
        CHECK(r.status.is(Err::Timeout) && r.copy == CopyState::Unsent && !r.count);
        CHECK(r.armId == f.request.armId && !f.bus.powered() && f.bus.cutoff() == 0);
        // Expiry alone cannot authorize an abort or reuse.
        blocked(f, Assist::Armed);
        if (lost) f.bus.faults[0] = {f.bus.trace.total, Fault::LostRelease};
        const auto stop = f.cleanup(f.port.disarm);
        CHECK(stop.status.ok() != lost && stop.armId == r.armId && f.time.caller == caller);
        if (lost) {
            blocked(f, Assist::Uncertain);
            f.recover();
        } else {
            CHECK(f.cleanup(f.port.unlock).status.ok() && !f.state().lease);
        }
    }
}

void lostHost(Power power, Fault fault) {
    Fixture f(power, 1);
    f.time.us = UINT64_MAX - 500;
    f.time.frozen = true;
    const auto caller = f.time.caller;
    f.bus.wires[1].unit = 7;
    f.arm();
    f.bus.wires[1].unit = 8;
    auto& t = f.port;
    f.bus.faults[0] = {3, fault};
    const auto r = t.finalSlot(t.context, f.request);
    const bool reset = fault == Fault::BridgeReset;
    const bool lost = fault == Fault::ExpiryRace || fault == Fault::LostTrigger;
    CHECK(r.status.ok() != lost && r.count == (lost ? 0u : 1u));
    CHECK(r.armId == f.request.armId && r.copy == CopyState::Possible);
    const auto& trace = f.bus.trace;
    CHECK(trace.compare({Op::Acquire, Op::Select, Op::Arm, Op::Final}) == Difference::Match);
    const auto& e = trace.events[3];
    CHECK(e.armId == trace.events[2].reply.armId && e.unit == 7 && e.channel == 1);
    CHECK(e.transferred == 1 && e.data[0] == 0 && e.lowNs == 61000);
    CHECK(e.duration == 61 && e.end - e.start == 63);
    if (fault == Fault::ExpiryRace) CHECK(e.start + 1 == f.bus.armExpiry());
    CHECK(!f.upstream.lease && !f.bus.armed() && f.bus.powered());
    CHECK(f.bus.cutoff() == e.end + interval && f.bus.safeAt() == e.end + safe);
    if (reset) CHECK(f.state().generation == 2 && !f.state().route);
    blocked(f, reset ? Assist::Uncertain : Assist::Active);
    const auto before = trace.total;
    f.time.advance(interval - 1);
    CHECK(f.bus.powered());
    f.time.advance(1);
    CHECK(!f.bus.powered() && f.time.us == f.bus.cutoff());
    f.time.advance(5);
    CHECK(trace.total == before && f.state().lease == &key && f.time.caller == caller);
    auto recovery = f.request;
    recovery.phase = ProtocolPhase::Select;
    CHECK(!t.recover(t.context, recovery).status.ok());
    f.time.advance(1);
    CHECK(f.time.us == f.bus.safeAt() && !f.bus.powered());
    blocked(f, reset ? Assist::Uncertain : Assist::Active);
    const auto proof = f.cleanup(t.complete);
    CHECK(f.time.caller == caller && proof.armId == r.armId);
    CHECK(f.time.us == f.bus.safeAt() + 2 && proof.status.ok() != reset);
    if (reset) {
        CHECK(!proof.heldUs && !proof.floorUs && !proof.safeUs);
        f.recover();
    } else {
        CHECK(proof.heldUs == interval && proof.floorUs == (t.switched ? 5u : 0u));
        CHECK(proof.safeUs == safe && f.state().assist == Assist::Off);
        CHECK(f.cleanup(t.unlock).status.ok());
    }
}

void replayAndLimits() {
    Fixture f;
    auto& t = f.port;
    f.arm();
    auto old = f.request;
    CHECK(f.cleanup(t.disarm).status.ok());
    f.arm(true);
    CHECK(old.armId != f.request.armId);
    CHECK(t.finalSlot(t.context, old).status.is(Err::StaleBinding));
    old.phase = ProtocolPhase::Cleanup;
    CHECK(t.disarm(t.context, old).status.is(Err::StaleBinding) && f.bus.armed());
    const auto start = f.time.us;
    // Two command ticks plus 6 us to release. The 1 us rise completes
    // the receiver's 7 us write-one low.
    f.request.limitUs = 7;
    CHECK(t.finalSlot(t.context, f.request).status.is(Err::Timeout) && f.time.us == start);
    f.request.limitUs = 8;
    CHECK(t.finalSlot(t.context, f.request).status.ok() && f.time.us == start + 8);
    CHECK(t.complete(t.context, old).status.is(Err::StaleBinding) && f.bus.powered());
    CHECK(!t.finalSlot(t.context, f.request).status.ok());
    f.request.limitUs = safe + 1;
    CHECK(f.cleanup(t.complete).status.is(Err::Timeout) && f.bus.powered());
    f.request.limitUs = safe + 2;
    const auto proof = f.cleanup(t.complete);
    CHECK(proof.status.ok() && proof.safeUs == safe && f.time.us - start == 8 + safe + 2);
    CHECK(f.cleanup(t.unlock).status.ok());
}

void lateReturn() {
    Fixture f;
    f.arm();
    const auto start = f.time.us;
    auto& t = f.port;
    f.bus.faults[0] = {3, Fault::LateReturn};
    const auto final = t.finalSlot(t.context, f.request);
    CHECK(final.status.ok() && final.copy == CopyState::Possible);
    CHECK(f.time.us == start + 63 + 20001 && f.time.us == f.time.caller);
    CHECK(f.bus.cutoff() == start + 63 + interval && !f.bus.powered());
    blocked(f, Assist::Active);
    const auto proof = f.cleanup(t.complete);
    CHECK(proof.heldUs == interval && proof.safeUs == safe && proof.status.ok());
    CHECK(f.cleanup(t.unlock).status.ok());
}

void releaseFault(Fault fault) {
    Fixture f;
    auto& t = f.port;
    if (fault == Fault::StaleCompletion) {
        f.arm();
        CHECK(f.cleanup(t.disarm).status.ok());
    }
    f.arm();
    CHECK(t.finalSlot(t.context, f.request).status.ok());
    if (fault == Fault::None) {
        // Even a transient low observed by a refused callback loses the guarantee.
        f.bus.wires[0].shorted = true;
        CHECK(!f.cleanup(t.unlock).status.ok() && f.bus.powered());
        f.bus.wires[0].shorted = false;
        blocked(f, Assist::Uncertain);
    }
    f.bus.faults[0] = {f.bus.trace.total, fault};
    const auto r = f.cleanup(t.complete);
    CHECK(f.time.us == f.bus.safeAt() + 2 && !f.bus.powered());
    switch (fault) {
    case Fault::LateActivation: CHECK(r.floorUs == 6); break;
    case Fault::EarlyRelease: CHECK(r.heldUs == 10005); break;
    case Fault::LateRelease: CHECK(r.safeUs == 10017); break;
    case Fault::StaleCompletion: CHECK(r.armId && r.armId != f.request.armId); break;
    default: CHECK(!r.status.ok() && !r.heldUs && !r.safeUs && !r.floorUs); break;
    }
    blocked(f, Assist::Uncertain);
    f.recover();
}
} // namespace

int main() {
    expired();
    replayAndLimits();
    lateReturn();
    for (auto power : {Power::ExternalCutoff, Power::Continuous})
        for (auto fault : {Fault::None, Fault::LostTrigger, Fault::ExpiryRace, Fault::BridgeReset})
            lostHost(power, fault);
    for (auto fault : {Fault::None, Fault::LateActivation, Fault::EarlyRelease, Fault::LateRelease,
                       Fault::StaleCompletion, Fault::Interrupted, Fault::LostRelease})
        releaseFault(fault);
    return failures ? 1 : 0;
}
