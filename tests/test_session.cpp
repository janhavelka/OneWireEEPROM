// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/OneWireEEPROM.h>
#include "FakeBus.h"
#include "TestSession.h"
#include "TestLine.h"

#include <cstdio>
#include <type_traits>

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::test;

static_assert(!std::is_copy_constructible_v<Bus> && !std::is_move_constructible_v<Bus>);
static_assert(!std::is_copy_assignable_v<Bus> && !std::is_move_assignable_v<Bus>);
static_assert(!std::is_move_constructible_v<Session> && !std::is_copy_constructible_v<Session>);

int failures{};
#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); ++failures; \
} } while (false)

constexpr int alice = 1, bob = 2, carol = 3;
constexpr RomId a{2, 1, 0, 0, 0, 0, 0, 0x4d}, b{2, 2, 0, 0, 0, 0, 0, 0x14};
constexpr RomId c{2, 3, 0, 0, 0, 0, 0, 0x23};
constexpr TransportPlan copy{1, 0, 0, 0, CopyRequirement{800, 2800, 5250, 5, 10000}};
constexpr Occupancy full{20000, 20000};
constexpr TransportBounds limits{20000, 20000, full, full, full, full, full};

Transport timed(Transport port, const LineEnvelope& envelope) {
    port.envelope = &envelope;
    port.callbackUs = 1000;
    port.maxTxBytes = port.maxRxBytes = 1;
    return port;
}

struct Fixture {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream, Power::ExternalCutoff};
    LineEnvelope line{}, second{testLine(bridge.port(1))};
    CopyCircuit circuit{};
    Transport port{timed(bridge.port(0), line)};
    Trace& trace{bridge.trace};
    ClaimSlot slots[2]{}, other[1]{};
    Bus bus, sibling;

    Fixture() {
        circuit.line = port.line;
        circuit.envelopeId = bridge.wires[0].owner.envelopeId;
        circuit.guaranteed = circuit.switched = true;
        circuit.sourceMinMv = circuit.sourceMaxMv = 3300;
        circuit.sourceUa = 800;
        circuit.pullupMilliOhm = 1000000;
        circuit.switchMilliOhm = 100;
        circuit.floorMv = 2800;
        circuit.ceilingMv = 5250;
        circuit.armUs = 1000;
        circuit.releaseUs = 10010;
        line = copyLine(circuit, false);
        port.circuit = &circuit;
        CHECK(bus.bind({port, slots, 2, false, clientSelection}).ok());
        CHECK(sibling.bind({timed(bridge.port(1), second), other, 1, false, clientSelection}).ok());
    }
    BusRequest job(const Bus& line) const {
        return {line.binding(), 1, {time.caller, 20000}, limits};
    }
    MasterState state() const { return port.master(port.context); }
    BusRequest borrow() {
        auto request = job(bus);
        const Dispatch d{port.line, &alice, ProtocolPhase::Select, 20, 5};
        CHECK(port.acquire(port.context, d).status.ok());
        CHECK(port.select(port.context, d).status.ok());
        request.lease = BorrowedLease{&alice, request.binding, 1, state().generation, request.deadline};
        return request;
    }
    void unlock() {
        const Dispatch d{port.line, &alice, ProtocolPhase::Cleanup, 5, 5};
        CHECK(port.unlock(port.context, d).status.ok());
    }
};

void claims() {
    Fixture f;
    const auto owners = f.trace.owners;
    Claim one, two, three, remote;
    CHECK(Session::claim(f.bus, &alice, a, one).ok());
    CHECK(Session::claim(f.bus, &bob, a, two).is(Err::Busy));
    CHECK(Session::claim(f.bus, &bob, b, two).ok());
    CHECK(Session::claim(f.bus, &carol, c, three).is(Err::BufferTooSmall));
    CHECK(Session::claim(f.sibling, &carol, a, remote).ok());
    CHECK(Session::claim(f.sibling, &alice, a, one).is(Err::Busy));
    CHECK(Session::claim(f.sibling, &alice, b, one).is(Err::BufferTooSmall));
    CHECK(Session::claim(f.bus, &alice, b, one).is(Err::Busy));
    auto bad = a;
    bad.back() ^= 1;
    CHECK(Session::claim(f.bus, &alice, bad, one).is(Err::Crc));
    CHECK(Session::owns(one, &alice) && Session::owns(two, &bob));
    CHECK(Session::release(one, &bob).is(Err::StaleBinding));
    CHECK(f.bus.end().is(Err::Busy));
    const auto old = one;
    CHECK(Session::release(one, &alice).ok());
    one = {};
    CHECK(Session::claim(f.bus, &alice, a, one).ok() && old.index == one.index);
    CHECK(Session::release(old, &alice).is(Err::StaleBinding));
    CHECK(Session::claim(f.bus, &carol, a, three).is(Err::Busy));
    CHECK(Session::claim(f.bus, &alice, c, one).ok());
    CHECK(Session::release(two, &bob).ok());
    two = {};
    CHECK(Session::claim(f.bus, &bob, a, two).ok());
    CHECK(Session::release(remote, &carol).ok());
    CHECK(Session::claim(f.sibling, &alice, c, one).ok());
    CHECK(Session::claim(f.bus, &carol, c, three).ok());
    CHECK(f.bus.bind({f.port, f.other, 1, false, clientSelection}).is(Err::Busy));
    CHECK(Session::owns(one, &alice) && Session::owns(three, &carol));
    CHECK(!f.trace.total && f.trace.owners == owners && !f.trace.clocks);
    CHECK(f.bus.recover(f.job(f.bus)).status().ok());
    CHECK(Session::owns(three, &carol) && Session::owns(two, &bob));
    CHECK(Session::release(three, &carol).ok());
    CHECK(Session::release(two, &bob).ok() && f.bus.end().ok());
    CHECK(Session::release(one, &alice).ok() && f.sibling.end().ok());
}

void binding() {
    Fixture f;
    Claim first;
    CHECK(Session::claim(f.bus, &alice, a, first).ok());
    const auto original = f.job(f.bus);
    auto bad = f.port;
    bad.reset = nullptr;
    CHECK(f.bus.bind({bad, nullptr, 0, false, clientSelection}).is(Err::InvalidArgument));
    CHECK(f.bus.bind({f.port, nullptr, 1, false, clientSelection}).is(Err::InvalidArgument));
    bad = f.port;
    bad.line.master = &bob;
    CHECK(f.bus.bind({bad, nullptr, 0, false, clientSelection}).is(Err::StaleBinding));
    bad = f.port;
    ++bad.line.configuration;
    CHECK(f.bus.bind({bad, f.slots, 2, false, clientSelection}).is(Err::StaleBinding));
    CHECK(f.bus.binding().epoch == original.binding.epoch && Session::owns(first, &alice));
    ++f.bridge.wires[0].owner.configuration; // Retiring a superseded binding remains legal.
    FakeBus replacement(f.time, f.upstream);
    const BusConfig next{replacement.port(0), f.slots, 2, false, clientSelection};
    CHECK(f.bus.bind(next).ok());
    Claim again;
    CHECK(Session::claim(f.bus, &alice, a, again).ok());
    CHECK(Session::release(first, &alice).is(Err::StaleBinding) && Session::owns(again, &alice));
    CHECK(f.bus.recover(original).status().is(Err::StaleBinding));
    CHECK(Session::release(again, &alice).ok());
    const auto prior = f.job(f.bus);
    CHECK(f.bus.end().ok() && !f.bus.binding().bus);
    BusTest::exhaust(f.bus);
    CHECK(f.bus.bind(next).ok() && f.bus.binding().epoch == UINT64_MAX);
    CHECK(f.bus.bind(next).is(Err::StaleBinding));
    CHECK(f.bus.recover(prior).status().is(Err::StaleBinding));
    CHECK(f.bus.end().ok() && f.bus.bind(next).is(Err::StaleBinding));
    CHECK(!f.trace.total && !replacement.trace.total);
}

void checkpoints() {
    for (bool borrowed : {false, true}) {
        Fixture f;
        Session use;
        struct Probe {
            Session& session;
            Time& time;
            bool reenter{}, tick{};
        } probe{use, f.time};
        auto port = f.port;
        port.ownerContext = &probe;
        port.owner = [](void* context) {
            auto& p = *static_cast<Probe*>(context);
            if (p.reenter) {
                p.reenter = false;
                bool present{};
                CHECK(p.session.resetLine(present).is(Err::Busy));
                CHECK(p.session.finishSession().status().is(Err::Busy));
            }
            if (p.tick) {
                p.tick = false;
                p.time.advance(1);
            }
            return OwnerState{1, 1, false, true, 7, UINT32_MAX};
        };
        CHECK(f.bus.bind({port, nullptr, 0, false, clientSelection}).ok());
        const auto request = borrowed ? f.borrow() : f.job(f.bus);
        CHECK(use.openSession(f.bus, request, {1, 0, 1}).ok());
        const auto saved = use.stamp();
        probe.reenter = true;
        CHECK(use.current(saved, true) && !probe.reenter);
        CHECK(use.stamp().selection == saved.selection && f.trace.total == 2);
        --f.time.caller;
        probe.tick = true; // The owner query would mask the reversal without an entry sample.
        CHECK(!use.current(saved, true));
        bool present{};
        CHECK(use.resetLine(present).is(Err::Timeout));
        CHECK(use.finishSession().status().is(Err::Timeout));
        if (borrowed) f.unlock();
        CHECK(f.trace.compare({Op::Acquire, Op::Select, Op::Unlock}) == Difference::Match);
        CHECK(f.bus.end().ok());
    }
}

void admission() {
    for (auto index : {0u, 1u, 2u, 3u}) {
        Fixture f;
        f.bridge.faults[0] = {index, Fault::Fail};
        const auto result = f.bus.recover(f.job(f.bus));
        CHECK(result.primary.is(Err::Transport) && result.primary.detail == -7);
        if (!index) CHECK(f.trace.compare({Op::Acquire}) == Difference::Match);
        if (index == 1) {
            CHECK(f.trace.compare({Op::Acquire, Op::Recover, Op::Quarantine}) == Difference::Match);
            CHECK(f.state().lease && !f.bus.end().ok());
            CHECK(f.bus.recover(f.job(f.bus)).status().ok());
            CHECK(f.trace.events[3].op == Op::Recover);
        }
        if (index == 2)
            CHECK(f.trace.compare({Op::Acquire, Op::Recover, Op::Select, Op::Unlock}) == Difference::Match);
        if (index == 3)
            CHECK(f.trace.compare({Op::Acquire, Op::Recover, Op::Select, Op::Reset, Op::Unlock}) == Difference::Match);
        CHECK(!f.state().lease && f.bus.end().ok());
    }
    Fixture f;
    auto request = f.job(f.bus);
    request.deadline.budgetUs = 4999;
    CHECK(f.bus.recover(request).status().is(Err::Timeout) && !f.trace.total);
    request.deadline.budgetUs = 5000;
    CHECK(f.bus.recover(request).status().ok());
    CHECK(f.trace.compare({Op::Acquire, Op::Recover, Op::Select, Op::Reset, Op::Unlock}) == Difference::Match);
}

void borrowing() {
    Fixture f;
    f.time.caller = 0xfffffff0u;
    Claim first, second;
    CHECK(Session::claim(f.bus, &alice, a, first).ok());
    CHECK(Session::claim(f.bus, &bob, b, second).ok());
    const auto loan = f.borrow();
    CHECK(f.bus.end().is(Err::Busy) && f.bus.bind({f.port, nullptr, 0, false, clientSelection}).is(Err::Busy));
    for (unsigned i = 0; i < 7; ++i) {
        auto wrong = loan;
        if (!i) wrong.lease->key = &bob;
        if (i == 1) wrong.lease->binding = f.sibling.binding();
        if (i == 2) ++wrong.deadline.startUs;
        if (i == 3) ++wrong.lease->connection;
        if (i == 4) ++wrong.lease->generation;
        if (i == 5) wrong.lease.reset();
        if (i == 6) ++wrong.lease->binding.epoch;
        Session rejected;
        CHECK(!rejected.openSession(f.bus, wrong, {}).ok());
        CHECK(!rejected.finishSession().status().ok() && f.trace.total == 2);
    }
    WireStamp previous;
    for (const auto* owner : {&alice, &bob}) {
        Session use, nested;
        CHECK(Session::owns(owner == &alice ? first : second, owner));
        CHECK(use.openSession(f.bus, loan, {1, 0, 1}).ok());
        CHECK(nested.openSession(f.bus, loan, {}).is(Err::Busy));
        CHECK(nested.finishSession().status().is(Err::Busy));
        CHECK(f.bus.end().is(Err::Busy) && f.bus.bind({f.port, nullptr, 0, false, clientSelection}).is(Err::Busy));
        CHECK(Session::release(first, &alice).is(Err::Busy));
        CHECK(!use.current(previous, true));
        const auto before = use.stamp();
        CHECK(use.current(before, true));
        bool present{};
        CHECK(use.resetLine(present).ok());
        CHECK(!use.current(before, true) && use.current(before, false));
        previous = use.stamp();
        CHECK(use.finishSession().status().ok() && f.state().lease == &alice);
        CHECK(!use.current(previous, true));
    }
    f.time.advance(remaining(loan.deadline, f.time.caller) - 2999); // One short of open + reset + finish.
    Session late;
    CHECK(late.openSession(f.bus, loan, {1, 0, 1}).is(Err::Timeout));
    CHECK(late.finishSession().status().is(Err::Timeout));
    f.unlock();
    CHECK(f.trace.compare({Op::Acquire, Op::Select, Op::Reset, Op::Reset, Op::Unlock}) == Difference::Match);
}

void exclusion() {
    Fixture f;
    FakeBus independent(f.time, f.upstream);
    Bus separate;
    const auto line = testLine(independent.port(0));
    CHECK(separate.bind({timed(independent.port(0), line), nullptr, 0, false, clientSelection}).ok());
    Session outer;
    CHECK(outer.openSession(f.bus, f.job(f.bus), {1, 0, 4, 10}).ok());
    CHECK(BusTest::transport(outer).writeBit(true).ok() && !f.upstream.lease);
    const auto held = f.state().lease;
    CHECK(held && f.sibling.recover(f.job(f.sibling)).status().is(Err::Busy));
    CHECK(f.sibling.bind({f.bridge.port(1), nullptr, 0, false, clientSelection}).is(Err::Busy));
    CHECK(f.trace.total == 3 && separate.recover(f.job(separate)).status().ok());
    CHECK(f.state().lease == held && !f.upstream.lease);
    CHECK(BusTest::transport(outer).writeBit(false).ok());
    CHECK(independent.trace.events[3].start >= f.trace.events[2].end);
    CHECK(independent.trace.events[4].end <= f.trace.events[3].start);
    CHECK(outer.wait(&f.bridge).is(Err::Busy));
    CHECK(outer.finishSession().status().is(Err::Busy));
    CHECK(outer.finishSession().status().is(Err::Busy));
    CHECK(f.trace.compare({Op::Acquire, Op::Select, Op::WriteBit, Op::WriteBit, Op::Unlock}) == Difference::Match);
    CHECK(f.sibling.recover(f.job(f.sibling)).status().ok());
}

void releaseFaults() {
    {
        Fixture f;
        f.bridge.faults[0] = {2, Fault::Fail};
        Session use;
        CHECK(use.openSession(f.bus, f.job(f.bus), {}).ok());
        const auto key = f.state().lease;
        const auto failed = use.finishSession();
        CHECK(failed.primary.ok() && failed.cleanup && failed.cleanup->is(Err::Transport));
        CHECK(key && f.state().lease == key && f.state().assist == Assist::Uncertain);
        CHECK(f.bus.recover(f.job(f.bus)).status().ok());
        CHECK(use.finishSession().status().is(Err::Transport) && !f.state().lease);
        CHECK(f.trace.compare({Op::Acquire, Op::Select, Op::Unlock, Op::Quarantine,
                               Op::Recover, Op::Select, Op::Reset, Op::Unlock}) == Difference::Match);
    }
    for (bool borrowed : {false, true}) {
        Fixture f;
        auto request = borrowed ? f.borrow() : f.job(f.bus);
        f.bridge.faults[0] = {4, Fault::LostRelease};
        Session use;
        CHECK(use.openSession(f.bus, request, copy).ok());
        CHECK(!BusTest::transport(use).poweredBit(true).ok());
        const auto failed = use.finishSession();
        CHECK(failed.cleanup && failed.cleanup->is(Err::Transport));
        const auto key = f.state().lease;
        CHECK(key && f.state().assist == Assist::Uncertain && !f.bridge.powered());
        CHECK(!f.bus.end().ok() && !f.bus.bind({f.port, nullptr, 0, false, clientSelection}).ok());
        CHECK(!f.sibling.recover(f.job(f.sibling)).status().ok());
        Session blocked;
        CHECK(!blocked.openSession(f.bus, request, {}).ok());
        CHECK(!blocked.finishSession().status().ok() && f.trace.total == 5);
        if (borrowed) CHECK(f.bus.recover(f.job(f.bus)).status().is(Err::Busy));
        if (!borrowed) {
            auto forged = request;
            forged.lease = BorrowedLease{key, request.binding, 1, 1, request.deadline};
            CHECK(!f.bus.recover(forged).status().ok());
        }
        CHECK(f.bus.recover(request).status().ok());
        CHECK(f.trace.events[5].leaseBefore == key && f.trace.events[7].leaseAfter == key);
        if (borrowed) {
            CHECK(f.state().lease == &alice);
            f.unlock();
        }
        CHECK(BusTest::transport(use).effect() == CopyState::Possible);
        CHECK(!use.finishSession().status().ok() && !f.state().lease);
        CHECK(f.trace.compare({Op::Acquire, Op::Select, Op::Arm, Op::Final, Op::Complete,
                               Op::Recover, Op::Select, Op::Reset, Op::Unlock}) == Difference::Match);
    }
    Fixture f;
    f.bridge.faults[0] = {3, Fault::Configure};
    f.bridge.faults[1] = {4, Fault::LostRelease};
    Session use;
    CHECK(use.openSession(f.bus, f.job(f.bus), copy).ok());
    CHECK(BusTest::transport(use).poweredBit(true).is(Err::StaleBinding));
    const auto failed = use.finishSession();
    CHECK(failed.primary.is(Err::StaleBinding) && failed.cleanup && failed.cleanup->is(Err::Transport));
    CHECK(f.bus.recover(f.job(f.bus)).status().is(Err::StaleBinding));
    CHECK(!f.bus.bind({f.bridge.port(0), nullptr, 0, false, clientSelection}).ok() && !f.bus.end().ok());
    CHECK(f.state().lease && f.trace.total == 5 && BusTest::transport(use).effect() == CopyState::Possible);
}

void generations() {
    Fixture f;
    Session peer, active;
    CHECK(peer.openSession(f.sibling, f.job(f.sibling), {}).ok());
    const auto other = peer.stamp();
    CHECK(peer.finishSession().status().ok());
    CHECK(active.openSession(f.bus, f.job(f.bus), {1, 0, 2}).ok());
    const auto before = active.stamp();
    CHECK(BusTest::transport(active).setApu(false).ok());
    f.bridge.faults[0] = {6, Fault::BridgeReset};
    CHECK(BusTest::transport(active).writeBit(true).is(Err::StaleBinding));
    CHECK(!active.current(before, false) && !active.finishSession().status().ok());
    const auto lost = f.state();
    CHECK(lost.generation == 2 && !lost.route && !lost.speed && !lost.apu &&
          lost.assist == Assist::Uncertain && lost.lease);
    CHECK(f.sibling.recover(f.job(f.sibling)).status().is(Err::Busy));
    f.bridge.faults[1] = {8, Fault::WrongChannel};
    CHECK(!f.bus.recover(f.job(f.bus)).status().ok());
    CHECK(f.trace.total == 10 && f.trace.events[9].op == Op::Quarantine);
    CHECK(f.state().lease == lost.lease);
    CHECK(f.bus.recover(f.job(f.bus)).status().ok());
    CHECK(f.state().route && f.state().route->channel == 0 &&
          f.state().speed == WireSpeed::Standard && f.state().apu == false && !f.state().lease);
    Session resumed, sibling;
    CHECK(resumed.openSession(f.bus, f.job(f.bus), {}).ok());
    CHECK(!resumed.current(before, false) && !resumed.current(before, true));
    CHECK(resumed.finishSession().status().ok());
    CHECK(sibling.openSession(f.sibling, f.job(f.sibling), {}).ok());
    CHECK(!sibling.current(other, false) && !sibling.current(other, true));
    CHECK(sibling.current(sibling.stamp(), false));
    CHECK(f.state().route && f.state().route->channel == 1 && f.state().apu == false);
    CHECK(sibling.finishSession().status().ok());
}
} // namespace

int main() {
    claims();
    binding();
    checkpoints();
    admission();
    borrowing();
    exclusion();
    releaseFaults();
    generations();
    return failures ? 1 : 0;
}
