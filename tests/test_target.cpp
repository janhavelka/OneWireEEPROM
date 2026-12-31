// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/Bus.h>
#include "FakeBus.h"
#include "TestLine.h"

#include <cstdio>
#include <initializer_list>
#include <string_view>

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::test;

int failures{};
#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); ++failures; \
} } while (false)

// docs/first-profile-evidence.md, Selection and search vectors.
// Each group is true sample, complement, direction in wire order.
constexpr RomId d{0x2d, 1, 2, 3, 4, 5, 6, 0x57};
constexpr RomId b{0x23, 1, 2, 3, 4, 5, 6, 0x28};
constexpr auto dFamily = "101 000 101 101 010 101 010 010";
constexpr auto bFamily = "101 001 010 010 010 101 010 010";
constexpr auto serial = "101 010 010 010 010 010 010 010 "
                        "010 101 010 010 010 010 010 010 "
                        "101 101 010 010 010 010 010 010 "
                        "010 010 101 010 010 010 010 010 "
                        "101 010 101 010 010 010 010 010 "
                        "010 101 101 010 010 010 010 010";
constexpr auto dCrc = "101 101 101 010 101 010 101 010";
constexpr auto bCrc = "010 010 010 101 010 101 010 010";

struct Fixture {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream};
    Trace& trace{bridge.trace};
    Wire& wire{bridge.wires[0]};
    Transport port{bridge.port(0)};
    LineEnvelope envelope{};
    Bus bus;
    bool retained{};

    explicit Fixture(bool fast) {
        port.callbackUs = 50000;
        if (!fast) {
            port.triplet = false;
            port.search = nullptr;
            port.maxTxBytes = 0;
            port.writeBlock = nullptr;
        }
        envelope = searchLine(port);
        port.envelope = &envelope;
        CHECK(bus.bind({port, nullptr, 0, false, clientSelection}).ok());
    }

    BusRequest request(bool borrowed = false) {
        TransportBounds bounds{};
        CHECK(bus.estimateSearch(1, borrowed, bounds).ok());
        return {bus.binding(), wire.owner.connection, {time.caller, bounds.jobUs}, bounds};
    }

    ~Fixture() {
        CHECK(!upstream.lease && bool(port.master(port.context).lease) == retained);
        CHECK(bus.end().is(retained ? Err::Busy : Err::Ok));
    }
};

void checkPass(Fixture& f, std::initializer_list<std::string_view> groups) {
    auto& t = f.trace;
    CHECK(t.size == t.total && t.events[0].op == Op::Acquire && t.events[1].op == Op::Select);
    CHECK(t.events[2].op == Op::Reset && t.events[2].reply.sample == true);
    unsigned next = 3;
    if (f.port.maxTxBytes) {
        const auto& e = t.events[next++];
        CHECK(e.op == Op::Write && e.transferred == 1 && e.data[0] == 0xf0);
    } else {
        for (unsigned i = 0; i < 8; ++i) CHECK(t.bit(next++, i >= 4) == Difference::Match);
    }
    CHECK(t.events[next - 1].mode == Wire::Mode::Search);
    for (auto group : groups) {
        CHECK(group.size() % 4 == 3);
        for (unsigned i = 0; i + 2 < group.size(); i += 4) {
            const bool first = group[i] == '1', second = group[i + 1] == '1';
            const bool stop = group[i + 2] == '-';
            const bool direction = group[i + 2] == '1';
            if (f.port.triplet) {
                // On 10-, 01- or 11- the bridge already emitted the third slot.
                const auto& e = t.events[next++];
                CHECK(e.op == Op::Triplet && e.transferred == 3);
                CHECK(e.data[0] == first && e.data[1] == second);
                CHECK(e.data[2] == (stop ? first : direction));
            } else {
                const auto& value = t.events[next++];
                const auto& complement = t.events[next++];
                CHECK(value.op == Op::ReadBit && value.reply.sample == first);
                CHECK(complement.op == Op::ReadBit && complement.reply.sample == second);
                if (!stop) CHECK(t.bit(next++, direction) == Difference::Match);
            }
        }
    }
    CHECK(t.events[next].op == Op::Unlock && t.total == next + 1);
    t.size = t.total = 0;
}

void inventory(bool fast) {
    Fixture f{fast};
    f.wire.devices[0] = {d, true};
    f.wire.devices[1] = {b, true};
    SearchCursor cursor{};
    RomObservation out{};
    auto request = f.request();
    request.deadline.budgetUs *= 4; // Two pages and two independent probes.
    const auto first = f.bus.search(request, cursor, &out, 1);
    CHECK(first.canResume && first.valid == 1 && out.rom == d);
    checkPass(f, {dFamily, serial, dCrc});
    for (const auto& target : {d, b}) {
        const auto result = f.bus.checkTarget(request, target);
        CHECK(result.status().ok() && result.txBytes == 1 && !result.rxBytes);
        CHECK(f.wire.mode == Wire::Mode::Selected);
        checkPass(f, {target == d ? dFamily : bFamily, serial, target == d ? dCrc : bCrc});
        CHECK(cursor.rom == d && cursor.discrepancies == 2 && !cursor.lastDevice);
        CHECK(cursor.lastDiscrepancy == 2 && cursor.lastFamilyDiscrepancy == 2);
    }
    const auto last = f.bus.search(request, cursor, &out, 1);
    CHECK(last.complete && last.valid == 1 && out.rom == b && cursor.lastDevice);
    checkPass(f, {bFamily, serial, bCrc});
}

void missing(bool fast) {
    Fixture f{fast};
    const auto absent = f.bus.checkTarget(f.request(), d);
    CHECK(absent.status().is(Err::NoDevice) && !absent.txBytes && !absent.rxBytes);
    CHECK(f.trace.compare({Op::Acquire, Op::Select, Op::Reset, Op::Unlock}) == Difference::Match);
    f.trace.size = f.trace.total = 0;
    f.wire.devices[1] = {b, true};
    CHECK(f.bus.checkTarget(f.request(), d).status().is(Err::NoDevice));
    checkPass(f, {"101 10-"});
    f.wire.devices[1].present = false;
    f.wire.devices[0] = {d, true};
    CHECK(f.bus.checkTarget(f.request(), b).status().is(Err::NoDevice));
    checkPass(f, {"101 01-"});
    f.wire.devices[1].present = true;
    f.bridge.faults[0] = {fast ? 6u : 17u, Fault::Remove, 0}; // After D wins bit 2.
    const auto vanished = f.bus.checkTarget(f.request(), d);
    CHECK(vanished.status().is(Err::NoDevice) && vanished.txBytes == 1 && !vanished.rxBytes);
    checkPass(f, {"101 000 11-"});
}

void discrepancies(bool fast) {
    // Flip ROM bit 56 of D. Polynomial 0x131 gives DB, with bit 64 set.
    constexpr RomId high{0x2d, 1, 2, 3, 4, 5, 0x86, 0xdb};
    for (const auto& target : {d, high}) {
        // Every possible single fork, including both choices at bit 64.
        for (unsigned i = 0; i < 64; ++i) {
            Fixture f{fast};
            auto corrupt = target;
            corrupt[i / 8] ^= static_cast<std::uint8_t>(1u << (i % 8));
            auto& peer = f.wire.devices[0];
            peer = {corrupt, true};
            CHECK(f.bus.checkTarget(f.request(), corrupt).status().is(Err::Crc) && !f.trace.total);
            f.wire.devices[1] = {target, true};
            CHECK(f.bus.checkTarget(f.request(), target).status().ok());
            CHECK(f.wire.devices[1].participating && f.wire.devices[1].position == 64);
            CHECK(!peer.participating && peer.position == i + 1);
            f.wire.devices[1].present = false;
            f.trace.size = f.trace.total = 0;
            CHECK(f.bus.checkTarget(f.request(), target).status().is(Err::NoDevice));
            CHECK(peer.participating && peer.position == (fast ? i + 1 : i));
            CHECK(f.trace.total == (fast ? 6 + i : 14 + 3 * i));
        }
    }

    // The target needs zero at 2, one at 56 and one again at 64.
    Fixture f{fast};
    auto& devices = f.wire.devices;
    devices[0] = {b, true};
    devices[1] = {d, true};
    devices[2] = {high, true};
    devices[2].rom[7] ^= 0x80;
    devices[3] = {high, true};
    CHECK(f.bus.checkTarget(f.request(), high).status().ok());
    CHECK(devices[0].position == 2 && devices[1].position == 56 && devices[2].position == 64);
    CHECK(!devices[2].participating && devices[3].participating && devices[3].position == 64);
}

void admission(bool fast) {
    Fixture f{fast};
    f.wire.devices[0] = {d, true};
    auto request = f.request();
    CHECK(f.bus.checkTarget(request, {}).status().is(Err::LineFault));
    --request.deadline.budgetUs;
    CHECK(f.bus.checkTarget(request, d).status().is(Err::Timeout));
    request = f.request();
    --request.limits.wire.totalUs;
    CHECK(f.bus.checkTarget(request, d).status().is(Err::Timeout));
    CHECK(!f.trace.total);

    const char key{};
    auto& port = f.port;
    const Dispatch acquire{port.line, &key, ProtocolPhase::Select, 50, 10};
    CHECK(port.acquire(port.context, acquire).status.ok());
    CHECK(port.select(port.context, acquire).status.ok());
    request = f.request(true);
    request.lease = BorrowedLease{&key, request.binding, 1, 1, request.deadline};
    const auto result = f.bus.checkTarget(request, d);
    CHECK(result.status().ok() && !result.cleanup && port.master(port.context).lease == &key);
    CHECK(f.trace.total == (fast ? 68u : 203u));
    const Dispatch release{port.line, &key, ProtocolPhase::Cleanup, 5, 5};
    CHECK(port.unlock(port.context, release).status.ok());
}

void faults(bool fast) {
    Fixture f{fast};
    f.wire.devices[0] = {b, true};
    f.wire.samplesLow = true; // All 00 pairs can echo any requested ROM.
    CHECK(f.bus.checkTarget(f.request(), d).status().is(Err::LineFault));
    CHECK(f.trace.total == (fast ? 69u : 204u));

    const auto last = fast ? 67u : 202u;
    for (auto fault : {Fault::Replace, Fault::Cancel, Fault::Interrupted, Fault::Fail}) {
        Fixture g{fast};
        g.wire.devices[0] = {d, true};
        g.retained = fault == Fault::Fail; // Fail the final unlock alone.
        g.bridge.faults[0] = {last + unsigned(g.retained), fault};
        const auto result = g.bus.checkTarget(g.request(), d);
        const auto expected = fault == Fault::Replace ? Err::StaleBinding :
                              fault == Fault::Cancel ? Err::Cancelled : Err::Transport;
        CHECK(result.status().is(expected) && result.txBytes == 1 && !result.rxBytes);
        CHECK(result.primary.ok() == g.retained && result.cleanup && result.cleanup->ok() != g.retained);
        CHECK(g.trace.events[last + 1].op == Op::Unlock);
        CHECK(g.trace.total == last + (g.retained ? 3u : 2u));
        if (g.retained) CHECK(g.trace.events[last + 2].op == Op::Quarantine);
    }
}

void commandFailure(bool fast) {
    for (bool probe : {false, true}) {
        Fixture f{fast};
        f.wire.devices[0] = {d, true};
        const auto failed = fast ? 3u : 7u;
        f.bridge.faults[0] = {failed, Fault::Fail};
        SearchCursor cursor{};
        RomObservation out{};
        const auto result = probe ? f.bus.checkTarget(f.request(), d)
                                  : f.bus.search(f.request(), cursor, &out, 1).transfer;
        CHECK(result.primary.is(Err::Transport) && result.primary.detail == -7);
        CHECK(result.phase == ProtocolPhase::Select && !result.txBytes);
        CHECK(result.cleanup && result.cleanup->ok() && !cursor.binding.bus);
        CHECK(f.trace.total == failed + 2 && f.trace.events[failed + 1].op == Op::Unlock);
    }
}

void bridgeFailures() {
    for (auto fault : {Fault::StaleTriplet, Fault::WrongDirection, Fault::StuckBusy}) {
        Fixture f{true};
        f.wire.devices[0] = {d, true};
        f.wire.devices[1] = {b, true};
        f.retained = fault == Fault::StuckBusy;
        f.bridge.faults[0] = {5, fault};
        const auto result = f.bus.checkTarget(f.request(), b);
        CHECK(result.status().is(f.retained ? Err::Timeout : Err::Protocol));
        const auto& e = f.trace.events[5];
        CHECK(e.op == Op::Triplet && e.transferred == 3 && e.data[2] == 1);
        CHECK(f.trace.total == (f.retained ? 6u : 7u));
        if (f.retained) CHECK(e.pollCount == 4 && e.polls[3].busy && e.polls[3].dir);
        else CHECK(f.trace.events[6].op == Op::Unlock);
    }
}
} // namespace

int main() {
    for (bool fast : {false, true}) {
        inventory(fast);
        missing(fast);
        discrepancies(fast);
        admission(fast);
        faults(fast);
        commandFailure(fast);
    }
    bridgeFailures();
    return failures ? 1 : 0;
}
