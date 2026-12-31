// SPDX-License-Identifier: MIT
#include "TestSession.h"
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

// Synthetic last bytes and physical extents from the stage 3 vectors.
// This timer fixture leaves the fake's scratchpad and copy scripts disabled.
struct Vector {
    RomId rom;
    CopyRequirement need;
    std::uint8_t authorization;
    const char* bits;
    std::uint32_t interval;
    std::size_t extent;
};
constexpr Vector row{{0x2d, 1, 2, 3, 4, 5, 6, 0x57}, {800, 2800, 5250, 5, 10000},
                     0x07, "11100000", 10007, 8};
constexpr Vector page{{0x23, 1, 2, 3, 4, 5, 6, 0x28}, {2000, 2800, 5250, 0, 5000},
                      0x1f, "11111000", 5004, 32};

struct Fixture {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream, Power::ExternalCutoff};
    Wire& wire{bridge.wires[0]};
    Trace& trace{bridge.trace};
    Transport port{bridge.port(0)};
    LineEnvelope line{}, second{testLine(bridge.port(1))};
    CopyCircuit circuit{};
    Bus bus, sibling;
    Session session;
    Selection token{};
    const Vector& v;
    TransportPlan plan{};
    TransportBounds bounds{};
    BusRequest request{};
    char key{};

    Fixture(const Vector& vector, bool borrowed) : v(vector) {
        wire.devices[0] = {v.rom, true};
        wire.owner.exclusiveRom = v.rom;
        wire.unit = 0x20;
        port.callbackUs = 50000;
        port.envelope = &line;
        circuit.line = port.line;
        circuit.envelopeId = wire.owner.envelopeId;
        circuit.guaranteed = circuit.switched = true;
        circuit.sourceMinMv = circuit.sourceMaxMv = 3300;
        circuit.sourceUa = 3000;
        circuit.pullupMilliOhm = 300000;
        circuit.switchMilliOhm = 150;
        circuit.floorMv = 2800;
        circuit.ceilingMv = 5250;
        circuit.edge = {500, 1000};
        circuit.armUs = 100;
        circuit.timerErrorUs = 1;
        circuit.releaseUs = v.interval + 6; // Late cutoff + 5 us recovery.
        if (!v.need.offsetUs) BusTest::syntheticHandoff(circuit, 3);
        port.supply = CopySupply{3000, 2800, 5250, v.need.offsetUs ? 5u : 3u, v.interval};
        port.circuit = &circuit;
        line = copyLine(circuit, v.need.loadUa == 2000);
        CHECK(bus.bind({port, nullptr, 0, false, clientSelection}).ok());
        auto other = bridge.port(1);
        other.envelope = &second;
        other.callbackUs = port.callbackUs;
        CHECK(sibling.bind({other, nullptr, 0, false, clientSelection}).ok());
        // Target pass, full Match, seven ordinary slots and a later read.
        plan = {1, 0, 66 + 2 + 7 + 1, 0, v.need, borrowed};
        CHECK(estimate(port, plan, bounds).ok());
        time.caller = UINT32_MAX - 100;
        if (borrowed) {
            const Dispatch take{port.line, &key, ProtocolPhase::Select, 50, 10};
            CHECK(port.acquire(port.context, take).status.ok());
            CHECK(port.select(port.context, take).status.ok());
        }
        renew();
    }

    void renew() {
        request = {bus.binding(), wire.owner.connection, {time.caller, bounds.jobUs}, bounds};
        if (plan.borrowed)
            request.lease = BorrowedLease{&key, request.binding, request.connection, 1, request.deadline};
    }

    void select() {
        CHECK(session.openSession(bus, request, plan).ok());
        CHECK(session.checkTarget(v.rom).ok());
        CHECK(session.selectRom(v.rom, token).ok() && session.selected(token));
        CHECK(trace.total == 70);
    }

    MasterState state() const { return port.master(port.context); }

    PoweredSlot send() { return session.finishPoweredSlot(token, v.authorization); }

    void checkBits(bool sent) {
        for (unsigned i = 0; i < 7; ++i)
            CHECK(trace.bit(70 + i, v.bits[i] == '1') == Difference::Match);
        const auto& arm = trace.events[77];
        CHECK(arm.op == Op::Arm && arm.unit == wire.unit && !arm.argument);
        CHECK(arm.duration == v.interval && arm.reply.armId && arm.after == Assist::Armed);
        const auto& last = trace.events[78];
        CHECK(last.op == Op::Final && last.armId == arm.reply.armId && last.unit == wire.unit);
        CHECK(last.before == Assist::Armed && last.transferred == unsigned(sent));
        if (sent) {
            CHECK(last.data[0] == 0 && last.lowNs == 61000 && last.duration == 61);
            const auto& complete = trace.events[79];
            CHECK(complete.op == Op::Complete && complete.armId == last.armId);
            CHECK(complete.end >= bridge.safeAt() && !bridge.powered());
            CHECK(complete.leaseBefore == arm.leaseBefore && complete.leaseAfter == arm.leaseBefore);
            CHECK(bridge.safeAt() == bridge.cutoff() + 5);
            if (last.fault != Fault::LateReturn) CHECK(bridge.cutoff() == last.end + v.interval);
        } else {
            CHECK(trace.events[79].op == Op::Disarm && !bridge.powered());
        }
    }

    void recover() {
        const auto lease = state().lease;
        CHECK(lease && state().assist == Assist::Uncertain);
        const auto before = trace.total;
        CHECK(!bus.end().ok() && !sibling.end().ok() && !bus.bind({port, nullptr, 0, false, clientSelection}).ok());
        renew();
        Session blocked;
        CHECK(!blocked.openSession(bus, request, {}).ok() && !blocked.finishSession().status().ok());
        auto other = request;
        other.binding = sibling.binding();
        other.lease.reset();
        CHECK(!sibling.recover(other).status().ok() && trace.total == before);
        CHECK(bus.recover(request).status().ok());
        CHECK(trace.events[before].op == Op::Recover && trace.events[before].leaseBefore == lease);
        CHECK(trace.events[before + 1].op == Op::Select && trace.events[before + 2].op == Op::Reset);
        CHECK(state().assist == Assist::Off);
    }

    ~Fixture() {
        if (plan.borrowed) {
            CHECK(state().lease == &key);
            const Dispatch drop{port.line, &key, ProtocolPhase::Cleanup, 5, 5};
            CHECK(port.unlock(port.context, drop).status.ok());
        }
        CHECK(!state().lease && !upstream.lease && state().assist == Assist::Off);
        CHECK(!bridge.powered() && trace.total == trace.size && bus.end().ok() && sibling.end().ok());
    }
};

// Feed the slot evidence into one pre-staged unit, never count a later
// transport failure or release attempt as another authorization.
void account(const Vector& v, PoweredSlot slot, Transfer transfer, bool debit) {
    UnitResult unit{{0x20, v.extent}, Status::Ok(), false, v.extent};
    CHECK(unit.recordAttempt(AttemptKind::Ordinary, CopyState::Unsent).ok());
    CHECK(unit.recordAttempt(AttemptKind::Ordinary, slot.effect).ok());
    if (!slot.status.ok()) unit.write = slot.status;
    transfer.addBytes(v.extent, v.extent); // Synthetic preimage and staged image.
    const auto report = summarizeWrite({0x27, 1}, unit.physical, &unit, 1, transfer);
    CHECK(report.wear() == unsigned(debit) && !report.confirmedCopies && !report.verified);
    CHECK(report.uncertain.has_value() == debit);
    if (report.uncertain)
        CHECK(report.uncertain->offset == 0x20 && report.uncertain->length == v.extent);
}

void success(const Vector& v, bool borrowed) {
    Fixture f{v, borrowed};
    f.select();
    const auto slot = f.send();
    CHECK(slot.status.ok() && slot.effect == CopyState::Possible && slot.sent);
    CHECK(slot.release && slot.release->ok() && f.trace.total == 80);
    f.checkBits(true);
    std::uint8_t sample{};
    CHECK(f.session.transferSelected(f.token, nullptr, &sample, 1).ok());
    const auto& read = f.trace.events[80];
    CHECK(read.op == Op::Read && read.start >= f.bridge.safeAt() && read.before == Assist::Off);
    const auto transfer = f.session.finishSession();
    CHECK(transfer.status().ok() && transfer.txBytes == 11 && transfer.rxBytes == 1);
    account(v, slot, transfer, true);
}

void authorizationBudget(bool borrowed) {
    for (unsigned shortfall : {0u, 1u}) {
        Fixture f{row, borrowed};
        f.select();
        // Seven ordinary bits, the complete powered interval and one exit.
        const auto required = 8 * f.port.callbackUs + f.bounds.power.longestUs;
        const auto left = remaining(f.request.deadline, f.time.caller);
        CHECK(left >= required);
        f.time.advance(left - required + shortfall);
        const auto slot = f.send();
        if (shortfall) {
            CHECK(slot.status.is(Err::Timeout) && slot.effect == CopyState::Unsent);
            CHECK(!slot.sent && !slot.release && f.trace.total == 70);
        } else {
            CHECK(slot.status.ok() && slot.sent);
            f.checkBits(true);
        }
        const auto result = f.session.finishSession();
        CHECK(result.txBytes == (shortfall ? 10u : 11u));
        account(row, slot, result, !shortfall);
    }
}

void lostPowerRoute(bool borrowed) {
    for (auto event : {78u, 79u}) {
        Fixture f{row, borrowed};
        f.select();
        f.bridge.faults[0] = {event, Fault::WrongChannel};
        const auto slot = f.send();
        CHECK(slot.status.is(Err::StaleBinding) && slot.sent && slot.effect == CopyState::Possible);
        CHECK(slot.release && !slot.release->ok());
        f.checkBits(true);
        const auto result = f.session.finishSession();
        CHECK(result.cleanup && !result.cleanup->ok() && result.txBytes == 11);
        account(row, slot, result, true);
        f.recover();
    }
}

void dispatch(bool borrowed) {
    for (auto fault : {Fault::Fail, Fault::ExpiredArm, Fault::ExpiryRace, Fault::LostTrigger,
                       Fault::Cancel, Fault::Replace, Fault::WithdrawAssurance,
                       Fault::Stall, Fault::BridgeReset, Fault::LateReturn,
                       Fault::BackendFull, Fault::ShortFinalClock, Fault::MissingFinal}) {
        Fixture f{page, borrowed};
        f.select();
        f.bridge.faults[0] = {78, fault};
        const auto slot = f.send();
        const bool triggered = fault != Fault::Fail && fault != Fault::ExpiredArm;
        const bool lost = fault == Fault::ExpiryRace || fault == Fault::LostTrigger ||
                          fault == Fault::MissingFinal;
        CHECK(!slot.status.ok() && slot.effect == (triggered ? CopyState::Possible : CopyState::Unsent));
        CHECK(slot.sent == (triggered && !lost));
        f.checkBits(triggered);
        const auto before = f.trace.total;
        bool present{};
        CHECK(!f.session.resetLine(present).ok() && before == f.trace.total);
        const auto result = f.session.finishSession();
        CHECK(result.primary.is(slot.status.code) && result.txBytes == (slot.sent ? 11u : 10u));
        if (fault == Fault::MissingFinal) CHECK(result.primary.is(Err::Protocol));
        else if (lost) CHECK(result.primary.is(Err::Transport) && result.primary.detail == -7);
        if (fault == Fault::BackendFull) CHECK(result.primary.is(Err::BufferTooSmall));
        if (fault == Fault::Cancel) CHECK(result.primary.is(Err::Cancelled));
        if (fault == Fault::Replace) CHECK(result.primary.is(Err::StaleBinding));
        if (fault == Fault::ExpiredArm || fault == Fault::LateReturn) CHECK(result.primary.is(Err::Timeout));
        account(page, slot, result, triggered);
        if (fault == Fault::Stall || fault == Fault::BridgeReset || fault == Fault::LateReturn ||
            fault == Fault::ShortFinalClock) {
            CHECK(slot.release && !slot.release->ok());
            f.recover();
        } else CHECK(slot.release && slot.release->ok());
    }
}

void releaseFailures(bool borrowed) {
    for (auto fault : {Fault::Cancel, Fault::LateActivation, Fault::Interrupted, Fault::EarlyRelease,
                       Fault::LateRelease, Fault::StaleCompletion, Fault::LostRelease, Fault::Stall,
                       Fault::UnexpectedFloor, Fault::CancelAtCutoff, Fault::ReleaseTimeout}) {
        Fixture f{row, borrowed};
        f.select();
        f.bridge.faults[0] = {79, fault};
        const auto slot = f.send();
        CHECK(!slot.status.ok() && slot.effect == CopyState::Possible && slot.sent);
        f.checkBits(true);
        CHECK(!f.session.selected(f.token));
        const auto result = f.session.finishSession();
        CHECK(result.txBytes == 11 && slot.release && result.cleanup);
        account(row, slot, result, true);
        if (fault == Fault::Cancel || fault == Fault::CancelAtCutoff) {
            CHECK(result.primary.is(Err::Cancelled) && result.cleanup->ok());
            if (fault == Fault::CancelAtCutoff)
                CHECK(f.trace.events[79].cancelledAt == f.bridge.cutoff());
        } else {
            CHECK(!slot.release->ok() && !result.cleanup->ok());
            if (fault == Fault::ReleaseTimeout) {
                CHECK(!remaining(f.request.deadline, f.time.caller));
                CHECK(result.cleanup->is(Err::Transport));
            }
            f.recover();
        }
    }
    for (auto fault : {Fault::StaleCompletion, Fault::LateActivation, Fault::LateRelease,
                       Fault::UnexpectedFloor}) {
        Fixture f{row, borrowed};
        f.select();
        f.bridge.faults[0] = {78, Fault::ShortFinalClock};
        f.bridge.faults[1] = {79, fault};
        const auto slot = f.send();
        const auto result = f.session.finishSession();
        const auto expected = fault == Fault::StaleCompletion ? Err::Protocol : Err::PowerUnavailable;
        CHECK(result.primary.is(Err::Timeout) && slot.sent);
        CHECK(slot.release && slot.release->is(expected));
        CHECK(result.cleanup && result.cleanup->is(expected));
        account(row, slot, result, true);
        f.recover();
    }
    for (auto fault : {Fault::LateReturn, Fault::LostTrigger, Fault::ShortFinalClock, Fault::Stall}) {
        Fixture f{page, borrowed};
        f.select();
        f.bridge.faults[0] = {78, fault};
        f.bridge.faults[1] = {79, Fault::LostRelease};
        const auto slot = f.send();
        f.checkBits(true);
        const auto result = f.session.finishSession();
        CHECK(result.primary.is(fault == Fault::LostTrigger ? Err::Transport : Err::Timeout));
        CHECK(slot.release && slot.release->is(Err::Transport) && slot.release->detail == -7);
        CHECK(result.cleanup && result.cleanup->detail == -7 && f.trace.total == 80);
        CHECK(result.txBytes == (fault == Fault::LostTrigger ? 10u : 11u));
        account(page, slot, result, true);
        f.recover();
    }
}

void beforeTrigger(bool borrowed) {
    {
        Fixture f{page, borrowed};
        f.select();
        f.bridge.faults[0] = {78, Fault::ExpiredArm};
        f.bridge.faults[1] = {79, Fault::UnexpectedFloor};
        const auto slot = f.send();
        CHECK(slot.effect == CopyState::Possible && slot.release && slot.release->is(Err::Protocol));
        CHECK(f.trace.events[80].op == Op::Complete && !slot.sent);
        account(page, slot, f.session.finishSession(), true);
        f.recover();
    }
    for (unsigned i = 0; i < 7; ++i) {
        Fixture f{row, borrowed};
        f.select();
        f.bridge.faults[0] = {70 + i, Fault::Cancel};
        const auto slot = f.send();
        CHECK(slot.status.is(Err::Cancelled) && !slot.release && f.trace.total == 71 + i);
        const auto result = f.session.finishSession();
        CHECK(result.txBytes == 10 && result.phase == ProtocolPhase::Copy);
        account(row, slot, result, false);
    }
    for (auto fault : {Fault::Cancel, Fault::Replace, Fault::WithdrawAssurance}) {
        Fixture f{row, borrowed};
        f.select();
        f.bridge.faults[0] = {77, fault};
        const auto slot = f.send();
        CHECK(!slot.status.ok() && slot.release && slot.release->ok());
        CHECK(f.trace.total == 79 && f.trace.events[78].op == Op::Disarm);
        CHECK(f.trace.events[78].after == Assist::Off);
        account(row, slot, f.session.finishSession(), false);
    }
    Fixture f{page, borrowed};
    f.select();
    f.bridge.faults[0] = {78, Fault::ExpiredArm};
    f.bridge.faults[1] = {79, Fault::Fail};
    const auto slot = f.send();
    const auto result = f.session.finishSession();
    CHECK(result.primary.is(Err::Timeout) && result.cleanup && result.cleanup->is(Err::Transport));
    CHECK(slot.effect == CopyState::Unsent && !f.bridge.powered());
    f.recover();
}

void refusals(bool borrowed) {
    {
        Fixture f{row, borrowed};
        // A caller stall can consume the entire unused arm lifetime
        // before the independent backend accepts the authorization.
        f.circuit.armUs = 10000000;
        TransportBounds enlarged{};
        CHECK(estimate(f.port, f.plan, enlarged).ok());
        CHECK(enlarged.power.longestUs == f.circuit.armUs + f.circuit.releaseUs + 4 * f.port.callbackUs);
        CHECK(enlarged.jobUs == f.bounds.jobUs + 9999900);
        CHECK(f.session.openSession(f.bus, f.request, f.plan).is(Err::Timeout));
        CHECK(f.session.finishSession().primary.is(Err::Timeout));
        CHECK(f.trace.total == (borrowed ? 2u : 0u));
    }
    Fixture shortJob{page, borrowed};
    --shortJob.request.deadline.budgetUs;
    if (borrowed) shortJob.request.lease->deadline = shortJob.request.deadline;
    CHECK(shortJob.session.openSession(shortJob.bus, shortJob.request, shortJob.plan).is(Err::Timeout));
    CHECK(shortJob.session.finishSession().primary.is(Err::Timeout));
    CHECK(shortJob.trace.total == (borrowed ? 2u : 0u));

    for (unsigned i = 0; i < 4; ++i) {
        Fixture f{page, borrowed};
        f.select();
        if (i == 0) ++f.wire.owner.envelopeId;
        if (i == 1) f.token = {};
        if (i == 2) f.time.advance(f.bounds.jobUs);
        if (i == 3) f.wire.owner.exclusiveRom.reset();
        const auto slot = f.send();
        CHECK(!slot.status.ok() && !slot.release && f.trace.total == 70);
        CHECK(!slot.sent && slot.effect == CopyState::Unsent);
        const auto result = f.session.finishSession();
        CHECK(!result.status().ok());
        if (i == 2 && !borrowed) {
            CHECK(result.cleanup && result.cleanup->is(Err::Timeout));
            // No arm was issued. Unlock succeeded after the deadline,
            // so explicit recovery must acquire a new reservation.
            CHECK(!f.state().lease && f.state().assist == Assist::Uncertain);
            f.renew();
            CHECK(f.bus.recover(f.request).status().ok());
        }
    }

    Fixture f{row, borrowed};
    f.select();
    CHECK(f.send().status.ok());
    CHECK(f.send().status.is(Err::InvalidArgument) && f.trace.total == 80);
    CHECK(f.session.finishSession().primary.is(Err::InvalidArgument));
}
} // namespace

int main() {
    for (bool borrowed : {false, true}) {
        success(row, borrowed);
        success(page, borrowed);
        authorizationBudget(borrowed);
        lostPowerRoute(borrowed);
        dispatch(borrowed);
        releaseFailures(borrowed);
        beforeTrigger(borrowed);
        refusals(borrowed);
    }
    return failures ? 1 : 0;
}
