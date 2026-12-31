// SPDX-License-Identifier: MIT
#include "Session.h"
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

// Same family, last serial bit differs. Match includes all eight CRC bits.
constexpr RomId a{0x2d, 1, 2, 3, 4, 5, 6, 0x57};
constexpr RomId b{0x2d, 1, 2, 3, 4, 5, 0x86, 0xdb};
constexpr std::uint8_t writeScratchpad = 0x0f;

struct Fixture {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream};
    Trace& trace{bridge.trace};
    Wire& wire{bridge.wires[0]};
    Transport port{bridge.port(0)};
    LineEnvelope envelope{searchLine(port)};
    ClaimSlot slots[2]{};
    Bus bus;
    Session session;
    char key{};

    explicit Fixture(bool block = true) {
        wire.devices[0] = {a, true};
        wire.devices[1] = {b, true};
        port.callbackUs = 50000;
        if (!block) {
            port.maxTxBytes = 1; // One F0 byte fits, Match requires slots.
            port.maxRxBytes = 0;
            port.readBlock = nullptr;
        }
        port.envelope = &envelope;
        CHECK(bus.bind({port, slots, 2, false, clientSelection}).ok());
    }

    void open(Session& s, bool borrowed = false) {
        TransportPlan plan{1, 0, 420};
        plan.borrowed = borrowed;
        TransportBounds bounds{};
        CHECK(estimate(port, plan, bounds).ok());
        BusRequest req{bus.binding(), wire.owner.connection, {time.caller, bounds.jobUs}, bounds};
        if (borrowed) {
            const Dispatch take{port.line, &key, ProtocolPhase::Select, 50, 10};
            CHECK(port.acquire(port.context, take).status.ok());
            CHECK(port.select(port.context, take).status.ok());
            req.deadline.startUs = time.caller;
            req.lease = BorrowedLease{&key, req.binding, req.connection,
                                     port.master(port.context).generation, req.deadline};
        }
        CHECK(s.openSession(bus, req, plan).ok());
    }

    Selection match(RomId rom = a) {
        Selection token{};
        CHECK(session.checkTarget(rom).ok());
        CHECK(session.selectRom(rom, token).ok());
        CHECK(session.selected(token));
        return token;
    }

    ~Fixture() {
        CHECK(!upstream.lease && !port.master(port.context).lease && bus.end().ok());
        CHECK(trace.size == trace.total);
    }
};

void alternate(bool block) {
    Fixture f{block};
    auto& t = f.trace;
    auto& s = f.session;
    f.open(s, true);
    CHECK(t.compare({Op::Acquire, Op::Select}) == Difference::Match);
    Selection previous{};
    for (auto rom : {a, b, a}) {
        t.total = t.size = 0;
        const auto token = f.match(rom);
        CHECK(!s.selected(previous));
        previous = token;
        CHECK(t.total == (block ? 68u : 139u));
        CHECK(t.events[0].op == Op::Reset && t.events[1].op == Op::Write && t.events[1].data[0] == 0xf0);
        for (unsigned i = 0; i < 64; ++i) {
            const auto& triplet = t.events[i + 2];
            const bool bit = (unsigned(rom[i / 8]) >> (i % 8)) & 1u;
            CHECK(triplet.op == Op::Triplet && triplet.data[2] == bit);
            CHECK(triplet.data[0] == (i != 55 && bit) && triplet.data[1] == (i != 55 && !bit));
        }
        CHECK(t.events[66].op == Op::Reset && t.events[66].reply.sample == true);
        if (block) {
            const auto& frame = t.events[67];
            CHECK(frame.op == Op::Write && frame.transferred == 9 && frame.data[0] == 0x55);
            for (unsigned i = 0; i < 8; ++i) CHECK(frame.data[i + 1] == rom[i]);
        } else {
            for (unsigned i = 0; i < 72; ++i) {
                const auto byte = i < 8 ? 0x55u : rom[i / 8 - 1];
                CHECK(t.bit(67 + i, ((byte >> (i % 8)) & 1u) != 0) == Difference::Match);
            }
        }
        CHECK(f.wire.devices[0].participating == (rom == a));
        CHECK(f.wire.devices[1].participating == (rom == b));
    }
    const auto result = s.finishSession();
    CHECK(result.status().ok() && result.txBytes == 30 && !result.rxBytes && !result.cleanup);
    CHECK(!s.selected(previous) && f.port.master(f.port.context).lease == &f.key);
    const Dispatch release{f.port.line, &f.key, ProtocolPhase::Cleanup, 5, 5};
    CHECK(f.port.unlock(f.port.context, release).status.ok());
}

void sharedReset() {
    Fixture f, other;
    Claim first{}, second{};
    CHECK(Session::claim(f.bus, &first, a, first).ok());
    CHECK(Session::claim(f.bus, &second, b, second).ok());
    f.open(f.session);
    other.open(other.session);
    const auto independent = other.match();
    auto& s = f.session;
    const auto old = f.match();
    bool present{};
    CHECK(s.resetLine(present).ok() && present && !s.selected(old));
    const auto live = f.match(b);
    f.bridge.faults[0] = {f.trace.total, Fault::Fail};
    CHECK(s.resetLine(present).is(Err::Transport));
    CHECK(!s.selected(old) && !s.selected(live));
    CHECK(s.finishSession().primary.is(Err::Transport));
    CHECK(Session::owns(first, &first) && Session::owns(second, &second));
    CHECK(Session::release(first, &first).ok() && Session::release(second, &second).ok());
    CHECK(other.session.selected(independent));
    other.wire.owner.exclusiveRom = a;
    CHECK(other.session.confirmTarget(independent).ok());
    CHECK(other.session.finishSession().status().ok());
}

void failedMatch(bool block) {
    Fixture f{block};
    auto& s = f.session;
    f.open(s);
    auto token = f.match();
    const auto old = token;
    const auto fault = f.trace.total + 1 + (block ? 0 : 36);
    f.bridge.faults[0] = {fault, block ? Fault::Partial : Fault::Fail, 4};
    CHECK(s.selectRom(b, token).is(Err::Transport));
    CHECK(!s.selected(old) && !s.selected(token));
    CHECK(!s.transferSelected(old, &writeScratchpad, nullptr, 1).ok());
    CHECK(f.trace.total == fault + 1);
    const auto result = s.finishSession();
    CHECK(result.primary.is(Err::Transport) && result.phase == ProtocolPhase::Select);
    CHECK(result.txBytes == 14 && result.index == 4 && result.cleanup && result.cleanup->ok());
}

void rejectedCommands() {
    for (auto command : {RomCommand::Resume, RomCommand::Read, RomCommand::Skip,
                         static_cast<RomCommand>(0x3c), RomCommand::Match}) {
        Fixture f;
        auto& s = f.session;
        f.open(s);
        const auto first = f.match();
        auto token = f.match(b);
        const auto second = token;
        f.wire.owner.exclusiveRom = a;
        const auto before = f.trace.total;
        auto rom = a;
        if (command == RomCommand::Match) rom.back() ^= 1;
        const auto error = command == RomCommand::Match ? Err::Crc : Err::UnsupportedProfile;
        CHECK(s.selectRom(rom, token, command).is(error));
        CHECK(!s.selected(first) && !s.selected(second) && !s.selected(token));
        CHECK(s.transferSelected(token, &writeScratchpad, nullptr, 1).is(error));
        CHECK(f.trace.total == before && s.finishSession().primary.is(error));
    }
}

void unobserved() {
    for (bool peerOnly : {false, true}) {
        Fixture f;
        auto& s = f.session;
        f.wire.devices[0].present = !peerOnly;
        f.wire.owner.exclusiveRom = a;
        f.open(s);
        if (!peerOnly) CHECK(s.checkTarget(b).ok());
        Selection token{};
        CHECK(s.selectRom(a, token).ok() && !s.selected(token));
        CHECK(f.wire.devices[0].participating == !peerOnly);
        const auto before = f.trace.total;
        CHECK(s.transferSelected(token, &writeScratchpad, nullptr, 1).is(Err::StaleBinding));
        CHECK(f.trace.total == before && s.finishSession().primary.is(Err::StaleBinding));
    }
    Fixture f;
    f.open(f.session);
    const auto token = f.match();
    CHECK(f.session.finishSession().status().ok());
    Session next;
    f.open(next);
    f.wire.owner.exclusiveRom = a;
    CHECK(!next.selected(token));
    CHECK(next.confirmTarget(token).is(Err::StaleBinding));
    CHECK(next.finishSession().primary.is(Err::StaleBinding));
}

void duplicates() {
    for (bool read : {false, true}) {
        Fixture f;
        f.wire.devices[0].storage = 0xa5;
        f.wire.devices[1] = {a, true, false, 0, 0x5a};
        Claim claim{};
        CHECK(Session::claim(f.bus, &claim, a, claim).ok());
        TransportBounds bounds{};
        CHECK(f.bus.estimateSearch(1, false, bounds).ok());
        SearchCursor cursor{};
        RomObservation observation{};
        const auto result = f.bus.search({f.bus.binding(), 1, {0, bounds.jobUs}, bounds},
                                         cursor, &observation, 1);
        CHECK(result.complete && result.valid == 1 && observation.rom == a);
        auto& s = f.session;
        f.open(s);
        const auto token = f.match();
        CHECK(f.wire.devices[0].participating && f.wire.devices[1].participating);
        if (!read) f.wire.owner.exclusiveRom = b; // Wrong target.
        const auto before = f.trace.total;
        std::uint8_t byte{};
        CHECK(s.transferSelected(token, read ? nullptr : &writeScratchpad,
                                 read ? &byte : nullptr, 1).is(Err::Protected));
        CHECK(f.trace.total == before && !s.selected(token));
        CHECK(f.wire.devices[0].storage == 0xa5 && f.wire.devices[1].storage == 0x5a);
        CHECK(s.finishSession().primary.is(Err::Protected));
        CHECK(Session::release(claim, &claim).ok());
    }
}

void idleHigh(bool removed) {
    Fixture f;
    auto& s = f.session;
    f.open(s);
    f.wire.owner.exclusiveRom = a;
    CHECK(s.checkTarget(a).ok());
    if (removed) f.wire.devices[0].present = false;
    Selection token{};
    CHECK(s.selectRom(a, token).ok() && s.selected(token));
    CHECK(f.wire.devices[0].participating != removed);
    // Both an absent target and an idle selected fake return all ones.
    std::uint8_t byte{};
    CHECK(s.transferSelected(token, nullptr, &byte, 1).ok() && byte == 0xff);
    const auto expected = removed ? Err::NoDevice : Err::Ok;
    CHECK(s.confirmTarget(token).is(expected) && !s.selected(token));
    if (!removed) CHECK(s.selectRom(a, token).ok() && !s.selected(token));
    const auto result = s.finishSession();
    CHECK(result.status().is(expected) && result.rxBytes == 1 && result.cleanup && result.cleanup->ok());
}

void ownership() {
    for (auto fault : {Fault::Replace, Fault::Configure, Fault::WithdrawAssurance,
                       Fault::Revoke, Fault::WrongChannel}) {
        Fixture f;
        auto& s = f.session;
        f.open(s);
        const auto token = f.match();
        f.wire.owner.exclusiveRom = a;
        f.bridge.faults[0] = {f.trace.total, fault};
        std::uint8_t byte{};
        const auto error = fault == Fault::WithdrawAssurance || fault == Fault::Revoke ?
                           Err::Protected : Err::StaleBinding;
        CHECK(s.transferSelected(token, nullptr, &byte, 1).is(error));
        CHECK(!s.selected(token) && byte == 0xff);
        const auto result = s.finishSession();
        CHECK(result.primary.is(error) && result.rxBytes == 1);
    }
    Fixture f;
    f.open(f.session);
    const auto token = f.match();
    f.wire.owner.exclusiveRom = a;
    ++f.wire.owner.connection;
    const auto before = f.trace.total;
    CHECK(f.session.transferSelected(token, &writeScratchpad, nullptr, 1).is(Err::StaleBinding));
    CHECK(f.trace.total == before && f.session.finishSession().primary.is(Err::StaleBinding));
}

void reservedOperation() {
    Fixture f;
    auto& s = f.session;
    f.open(s);
    auto token = f.match();
    const auto old = token;
    f.wire.owner.exclusiveRom = a;
    CHECK(s.transferSelected(token, &writeScratchpad, nullptr, 1).ok());
    const auto start = f.trace.total;
    CHECK(s.reselectRom(token).ok());
    CHECK(f.trace.total == start + 2 && f.trace.events[start].op == Op::Reset);
    const auto& frame = f.trace.events[start + 1];
    CHECK(frame.op == Op::Write && frame.transferred == 9 && frame.data[0] == 0x55);
    for (unsigned i = 0; i < 8; ++i) CHECK(frame.data[i + 1] == a[i]);
    CHECK(!s.selected(old) && s.selected(token));
    const std::uint8_t readScratchpad = 0xaa;
    CHECK(s.transferSelected(token, &readScratchpad, nullptr, 1).ok());
    CHECK(s.finishSession().status().ok());
}

void staleContinuation() {
    for (bool reset : {false, true}) {
        Fixture f;
        auto& s = f.session;
        f.open(s);
        auto token = f.match();
        f.wire.owner.exclusiveRom = a;
        if (reset) {
            bool present{};
            CHECK(s.resetLine(present).ok() && present);
        } else {
            CHECK(s.confirmTarget(token).ok());
        }
        const auto before = f.trace.total;
        CHECK(s.reselectRom(token).is(Err::StaleBinding));
        CHECK(before == f.trace.total && s.finishSession().primary.is(Err::StaleBinding));
    }

    Fixture f{false};
    auto& s = f.session;
    f.open(s);
    auto token = f.match();
    f.wire.owner.exclusiveRom = a;
    const auto lost = f.trace.total + 4;
    f.bridge.faults[0] = {lost, Fault::WithdrawAssurance};
    std::uint8_t byte{};
    CHECK(s.transferSelected(token, nullptr, &byte, 1).is(Err::Protected));
    CHECK(!s.selected(token) && s.reselectRom(token).is(Err::Protected));
    CHECK(f.trace.total == lost + 1 && f.trace.events[lost].op == Op::ReadBit);
    const auto result = s.finishSession();
    CHECK(result.primary.is(Err::Protected) && !result.rxBytes);
}

void closingFaults() {
    for (unsigned offset : {0u, 65u, 66u}) {
        Fixture f;
        auto& s = f.session;
        f.open(s);
        auto token = f.match();
        f.wire.owner.exclusiveRom = a;
        std::uint8_t byte{};
        CHECK(s.transferSelected(token, nullptr, &byte, 1).ok());
        f.bridge.faults[0] = {f.trace.total + offset, Fault::WithdrawAssurance};
        CHECK(s.confirmTarget(token).is(offset == 66 ? Err::Ok : Err::Protected));
        CHECK(s.finishSession().primary.is(Err::Protected));
    }
}
} // namespace

int main() {
    for (bool block : {false, true}) {
        alternate(block);
        failedMatch(block);
    }
    sharedReset();
    rejectedCommands();
    unobserved();
    duplicates();
    idleHigh(false);
    idleHigh(true);
    ownership();
    reservedOperation();
    staleContinuation();
    closingFaults();
    return failures ? 1 : 0;
}
