// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/OneWireEEPROM.h>
#include "FakeBus.h"
#include "TestLine.h"
#include "TestSession.h"

#include <cstdio>

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::test;

int failures{};
#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); ++failures; \
} } while (false)

// Stage 3 multidrop vectors. The peer takes the other branch at bit two.
constexpr RomId target{0x2d, 1, 2, 3, 4, 5, 6, 0x57};
constexpr RomId peer{0x23, 1, 2, 3, 4, 5, 6, 0x28};
constexpr auto part = ProfileId::Ds2431A2Plus;
constexpr Config config{target, {part, 19}, {7, part, 2800, 5250, -40, 85}, true, 3, clientSelection};

struct Fixture {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream, Power::ExternalCutoff};
    Wire& wire{bridge.wires[0]};
    Trace& trace{bridge.trace};
    Transport port{bridge.port(0)};
    CopyCircuit circuit{};
    LineEnvelope line{};
    ClaimSlot slot{};
    Bus bus;
    Driver driver;
    char key{};

    Fixture() {
        wire.devices[0] = {target, true};
        wire.devices[1] = {peer, true};
        wire.owner.exclusiveRom = target;
        circuit.line = port.line;
        circuit.envelopeId = wire.owner.envelopeId;
        circuit.guaranteed = circuit.switched = true;
        circuit.sourceMinMv = circuit.sourceMaxMv = 3300;
        circuit.sourceUa = 3000;
        circuit.peerUa = 100;
        circuit.pullupMilliOhm = 300000;
        circuit.switchMilliOhm = 150;
        circuit.floorMv = 2800;
        circuit.ceilingMv = 5250;
        circuit.armUs = 100;
        circuit.releaseUs = 10010;
        line = copyLine(circuit, false);
        port.callbackUs = 50000;
        port.supply = CopySupply{3000, 2800, 5250, 5, 10005};
        port.circuit = &circuit;
        port.envelope = &line;
        CHECK(bus.bind({port, &slot, 1, false, clientSelection}).ok());
        CHECK(driver.bind(bus, config).ok());
        time.caller = UINT32_MAX - 100;
    }

    MasterState state() const { return port.master(port.context); }

    BusRequest request(bool borrowed = false, std::uint32_t copyUs = 0) {
        TransportBounds bounds{};
        CHECK(driver.estimateCheck(true, borrowed, bounds).ok());
        // Opening and closing checks, safe release, route, reset, F0, 64 triplets.
        CHECK(bounds.jobUs == 70 * port.callbackUs);
        // A copy scenario reserves two explicit recoveries before the owner takes the lease.
        auto budget = copyUs ? copyUs + 2 * bounds.jobUs : bounds.jobUs;
        if (borrowed) budget += 3 * port.callbackUs; // Owner acquire, select and release.
        BusRequest job{bus.binding(), wire.owner.connection, {time.caller, budget}, bounds};
        if (borrowed) {
            const Dispatch take{port.line, &key, ProtocolPhase::Select, 50, 10};
            CHECK(port.acquire(port.context, take).status.ok());
            CHECK(port.select(port.context, take).status.ok());
            job.lease = BorrowedLease{&key, job.binding, job.connection, state().generation, job.deadline};
        }
        return job;
    }

    // The full trace excludes an intervening route change, an extra reset
    // or a replay of the preceding trigger. The acquirer alone unlocks.
    void recover(BusRequest job) {
        auto i = trace.total;
        auto lease = state().lease;
        const auto result = driver.recover(job);
        CHECK(result.status().ok() && result.txBytes == 1 && !result.rxBytes);
        CHECK(driver.state() == DriverState::Ready && driver.isInitialized());
        if (!result.status().ok()) return;
        const auto snapshot = driver.getSettings();
        CHECK(snapshot.connection == wire.owner.connection && snapshot.generation == state().generation);
        if (!lease) {
            CHECK(trace.events[i].op == Op::Acquire && !trace.events[i].leaseBefore);
            lease = trace.events[i++].leaseAfter;
        }
        CHECK(lease && trace.events[i].op == Op::Recover && trace.events[i].after == Assist::Off);
        CHECK(trace.events[i + 1].op == Op::Select);
        CHECK(trace.events[i + 2].op == Op::Reset && trace.events[i + 2].reply.sample == true);
        const auto& command = trace.events[i + 3];
        CHECK(command.op == Op::Write && command.transferred == 1 && command.data[0] == 0xf0);
        for (unsigned bit = 0; bit < 64; ++bit) {
            const auto& e = trace.events[i + 4 + bit];
            CHECK(e.op == Op::Triplet && e.transferred == 3);
            CHECK(e.data[2] == ((unsigned(target[bit / 8]) >> (bit % 8)) & 1u));
        }
        for (auto j = i; j < i + 68; ++j) {
            const auto& e = trace.events[j];
            CHECK(e.channel == 0 && e.leaseBefore == lease && e.leaseAfter == lease);
        }
        if (job.lease) {
            CHECK(trace.total == i + 68 && state().lease == &key && !result.cleanup);
            const Dispatch drop{port.line, &key, ProtocolPhase::Cleanup, 5, 5};
            CHECK(port.unlock(port.context, drop).status.ok());
        } else CHECK(result.cleanup && result.cleanup->ok());
        const auto& last = trace.events[i + 68];
        CHECK(trace.total == i + 69 && last.op == Op::Unlock && last.leaseBefore == lease);
        CHECK(!last.leaseAfter && last.before == Assist::Off && !state().lease);
    }

    ~Fixture() {
        CHECK(trace.total == trace.size && !upstream.lease && !state().lease);
        CHECK(driver.end().ok() && bus.end().ok());
    }
};

void admission(bool borrowed) {
    Fixture f;
    const auto job = f.request(borrowed);
    auto shortJob = job;
    if (borrowed) --shortJob.limits.wire.totalUs;
    else --shortJob.deadline.budgetUs;
    CHECK(f.driver.recover(shortJob).status().is(Err::Timeout));
    CHECK(f.trace.total == (borrowed ? 2u : 0u));
    f.recover(job);
}

void missing() {
    Fixture f;
    f.recover(f.request());
    CHECK(f.wire.devices[0].participating && !f.wire.devices[1].participating);
    const auto old = f.request();
    ++f.wire.owner.connection;
    f.wire.devices[0].present = false;
    const auto i = f.trace.total;
    CHECK(f.driver.recover(old).status().is(Err::StaleBinding) && f.trace.total == i);
    CHECK(f.driver.recover(f.request()).status().is(Err::NoDevice));
    CHECK(f.trace.events[i + 3].op == Op::Reset && f.trace.events[i + 3].reply.sample == true);
    CHECK(f.trace.events[i + 6].op == Op::Triplet && f.trace.events[i + 6].data[2] == 1);
    CHECK(f.trace.events[i + 7].op == Op::Unlock && f.trace.total == i + 8);
    CHECK(!f.wire.devices[0].participating && f.wire.devices[1].participating);
    CHECK(f.driver.state() == DriverState::Offline && f.driver.isBound());
    const auto absent = f.driver.getSettings();
    CHECK(absent.present == false && absent.config.rom == target && absent.config.identity.profile == part);
    ++f.wire.owner.connection;
    f.wire.devices[0].present = true;
    f.recover(f.request());
    CHECK(f.driver.getSettings().present == true && !f.wire.devices[1].participating);
}

void borrowedQuarantine() {
    // Refusing a lease that is already quarantined transfers nothing
    // and must not charge the same fault to this driver again.
    {
        Fixture f;
        f.recover(f.request());
        const auto loan = f.request(true);
        f.port.quarantine(f.port.context);
        const auto before = f.trace.total;
        CHECK(f.driver.initialize(loan).status().is(Err::PowerUnavailable));
        CHECK(f.trace.total == before && f.state().assist == Assist::Uncertain);
        CHECK(f.driver.isInitialized() && !f.driver.getSettings().totalFailures);
        f.recover(loan);
    }

    for (auto fault : {Fault::Cancel, Fault::Revoke, Fault::Fail}) {
        Fixture f;
        f.recover(f.request());
        const auto loan = f.request(true);
        const auto before = f.trace.total;
        f.bridge.faults[0] = {before, fault};
        const auto result = f.driver.recover(loan);
        CHECK(!result.status().ok() && !result.cleanup);
        CHECK(f.trace.total == before + 2 && f.trace.events[before].op == Op::Recover);
        CHECK(f.trace.events[before + 1].op == Op::Quarantine);
        CHECK(f.state().assist == Assist::Uncertain && f.state().lease == &f.key);
        const auto health = f.driver.getSettings();
        CHECK(health.state == DriverState::Offline && !health.initialized && !health.present);
        CHECK(health.totalFailures == 1 && health.lastError.code == result.primary.code);
        f.wire.owner.authorized = true;
        f.wire.owner.cancelled = false;
        f.recover(loan);
    }
}

void ownerQueries() {
    Fixture f;
    TransportBounds bounds{};
    CHECK(f.driver.estimateCheck(false, false, bounds).ok());
    BusRequest job{f.bus.binding(), 1, {f.time.caller, bounds.jobUs}, bounds};
    const auto start = f.trace.owners;
    CHECK(f.driver.probe(job).status().ok());
    const auto queries = f.trace.owners - start;
    // Each callback may use its entire allowance. An extra owner query
    // between Search and finish can overrun the original deadline.
    job.deadline.startUs = f.time.caller;
    CHECK(f.driver.initialize(job).status().ok());
    CHECK(f.trace.owners == start + 2 * queries);
    const auto before = f.trace.owners;
    f.recover(f.request());
    CHECK(f.trace.owners == before + queries + 1); // One recovery checkpoint.
}

void closing() {
    // Change the target or reset the bridge at the final direction slot.
    // Even after the whole pass, connection loss or unlock failure bars READY.
    for (auto fault : {Injection{68, Fault::Replace}, Injection{68, Fault::BridgeReset},
                       Injection{69, Fault::Replace}, Injection{69, Fault::Fail}}) {
        Fixture f;
        f.recover(f.request());
        const auto start = f.trace.total;
        fault.event += start;
        f.bridge.faults[0] = fault;
        const auto result = f.driver.recover(f.request());
        const auto& last = f.trace.events[start + 68];
        CHECK(last.op == Op::Triplet && last.transferred == 3);
        CHECK(f.driver.state() != DriverState::Ready && !f.driver.isInitialized());
        CHECK(f.driver.getSettings().totalSuccess == 1);
        if (fault.fault == Fault::Fail) {
            CHECK(result.primary.ok() && result.cleanup && result.cleanup->is(Err::Transport));
            CHECK(f.driver.getSettings().totalFailures == 1 && f.state().lease);
        } else CHECK(result.status().is(Err::StaleBinding));
        f.recover(f.request());
    }
}

void lostRelease(bool borrowed) {
    Fixture f;
    const TransportPlan plan{1, 0, 66 + 2 + 7, 0, CopyRequirement{800, 2800, 5250, 5, 10000}, borrowed};
    TransportBounds bounds{};
    CHECK(estimate(f.port, plan, bounds).ok());
    const auto recovery = f.request(borrowed, bounds.jobUs);
    auto copy = recovery;
    copy.limits = bounds;
    Session session;
    Selection token{};
    CHECK(session.openSession(f.bus, copy, plan).ok());
    CHECK(session.checkTarget(target).ok() && session.selectRom(target, token).ok());
    UnitResult unit{{0, 8}, Status::Ok(), false, 8};
    CHECK(unit.recordAttempt(AttemptKind::Ordinary, CopyState::Unsent).ok());
    f.bridge.faults[0] = {79, Fault::LostRelease};
    const auto slot = session.finishPoweredSlot(token, 0x07);
    CHECK(slot.sent && slot.release && slot.release->is(Err::Transport));
    CHECK(unit.recordAttempt(AttemptKind::Ordinary, slot.effect).ok());
    unit.write = slot.status;
    auto transfer = session.finishSession();
    transfer.addBytes(8, 8); // Synthetic preimage and staged image, as in test_power.
    const auto write = summarizeWrite({2, 1}, unit.physical, &unit, 1, transfer);
    const auto lease = f.state().lease;
    CHECK(write.uncertain && write.wear() == 1 && lease && f.state().assist == Assist::Uncertain);
    CHECK(f.trace.events[79].op == Op::Complete && f.trace.total == 80 && !f.bridge.powered());
    f.bridge.faults[1] = {80, Fault::Fail};
    CHECK(f.driver.recover(recovery).status().is(Err::Transport));
    CHECK(f.trace.total == 81 && f.trace.events[80].op == Op::Recover);
    CHECK(f.driver.state() != DriverState::Ready && f.state().lease == lease);
    CHECK(f.state().assist == Assist::Uncertain);
    f.recover(recovery);
    CHECK(unit.copy == CopyState::Possible && write.possibleCopies == 1 && !write.verified);
    CHECK(write.uncertain && write.uncertain->offset == 0 && write.uncertain->length == 8);
    CHECK(write.transfer.cleanup && write.transfer.cleanup->is(Err::Transport));
}
} // namespace

int main() {
    for (bool borrowed : {false, true}) {
        admission(borrowed);
        lostRelease(borrowed);
    }
    ownerQueries();
    borrowedQuarantine();
    missing();
    closing();
    return failures ? 1 : 0;
}
