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

constexpr int key = 1, other = 2;
// ADI AN27 Table 1, each byte written out least significant bit first.
constexpr RomId published{0x02, 0x1c, 0xb8, 0x01, 0, 0, 0, 0xa2};
constexpr char publishedBits[] = "01000000" "00111000" "00011101" "10000000"
                                 "00000000" "00000000" "00000000" "01000101";
constexpr CopyRequirement row{800, 2800, 5250, 5, 10000};
constexpr TransportPlan copy{1, 0, 0, 0, row};
constexpr TransportPlan recover{1, 0, 0, 0, {}, false, true};

Status start(TransportCall& call, const Transport& t, TransportPlan plan, const int& lease = key) {
    TransportBounds bounds{};
    auto result = estimate(t, plan, bounds);
    if (!result.ok()) return result;
    return call.open(t, plan, bounds, {t.nowUs(t.context), bounds.jobUs}, 1, &lease);
}

struct Fixture {
    Time time;
    Upstream upstream;
    FakeBus bus{time, upstream, Power::ExternalCutoff};
    Transport port{bus.port(0)};
    CopyCircuit circuit{syntheticCircuit(port.line)};
    Trace& trace{bus.trace};
    Wire& wire{bus.wires[0]};
    Fixture() { port.circuit = &circuit; }
    MasterState state() const { return port.master(port.context); }

    void arm(Dispatch& d, bool bit) {
        d.circuit = &circuit;
        d.supply = &*port.supply;
        const auto reply = port.arm(port.context, d, bit, 10005);
        CHECK(reply.status.ok() && reply.armId);
        d.armId = reply.armId;
    }
};

void mutations() {
    // First slot of Search ROM (F0h, least significant bit first).
    const auto stream = {Op::Acquire, Op::Select, Op::Reset, Op::WriteBit, Op::Unlock};
    for (auto mutation : {Difference::Match, Difference::Bit, Difference::MissingRelease,
                          Difference::Truncated, Difference::ExtraCall, Difference::Gap}) {
        Fixture f;
        if (mutation == Difference::Truncated) f.trace.capacity = 4;
        TransportCall c;
        CHECK(start(c, f.port, {1, 0, 3}).ok());
        bool present = true;
        CHECK(c.reset(present).ok() && !present);
        CHECK(c.writeBit(mutation == Difference::Bit).ok());
        if (mutation == Difference::ExtraCall) CHECK(c.writeBit(false).ok());
        if (mutation == Difference::MissingRelease) {
            CHECK(f.trace.compare(stream) == Difference::MissingRelease);
            CHECK(f.state().lease == &key);
        }
        CHECK(c.finish().status().ok());
        if (mutation == Difference::Gap) ++f.trace.events[1].sequence;
        const auto order = f.trace.compare(stream);
        if (mutation == Difference::Bit || mutation == Difference::Match) {
            CHECK(order == Difference::Match && f.trace.bit(3, false) == mutation);
        } else if (mutation != Difference::MissingRelease) {
            CHECK(order == mutation);
        }
        CHECK(!f.state().lease && !f.upstream.lease);
    }
}

void search(TransportCall& c) {
    bool present = false;
    const std::uint8_t command = 0xf0;
    CHECK(c.reset(present).ok() && present);
    CHECK(c.writeBlock(&command, 1).ok());
}

void responders() {
    for (bool preferred : {false, true}) {
        Fixture f;
        auto& devices = f.wire.devices;
        devices[0] = devices[1] = {published, true};
        devices[2] = {{0x01}, true}; // Deliberately synthetic conflicting family bit.
        TransportCall c;
        CHECK(start(c, f.port, {1, 0, 4}).ok());
        search(c);
        Triplet bits{};
        CHECK(c.triplet(preferred, bits).ok());
        CHECK(!bits.first && !bits.complement && bits.direction == preferred);
        CHECK(devices[0].participating == !preferred && devices[1].participating == !preferred);
        CHECK(devices[2].participating == preferred);
        f.bus.faults[0] = {5, Fault::Remove, 0};
        CHECK(c.triplet(preferred, bits).ok());
        CHECK(!devices[0].present && devices[1].present);
        CHECK(bits.first == !preferred && bits.complement == preferred && bits.direction == !preferred);
        CHECK(c.finish().status().ok());
        CHECK(f.trace.compare({Op::Acquire, Op::Select, Op::Reset, Op::Write, Op::Triplet,
                               Op::Triplet, Op::Unlock}) == Difference::Match);
        const auto& e = f.trace.events[5];
        CHECK(e.transferred == 3 && e.pollCount == 3 && e.upstreamUs == 3);
        CHECK(e.polls[0].firstUpdated && !e.polls[0].secondUpdated && e.polls[1].secondUpdated);
        CHECK(e.polls[0].busy && e.polls[0].sbr == !preferred && !e.polls[0].tsb &&
              e.polls[0].dir == preferred);
        CHECK(e.polls[1].busy && e.polls[1].tsb == preferred && e.polls[1].dir == !preferred);
        CHECK(!e.polls[2].busy && e.polls[2].dir == !preferred);
    }

    for (bool hardware : {true, false}) {
        Fixture f;
        f.wire.devices[0] = {published, true};
        if (!hardware) {
            f.port.triplet = false;
            f.port.search = nullptr;
        }
        f.bus.faults[0] = {4, Fault::Remove, 0};
        TransportCall c;
        CHECK(start(c, f.port, {1, 0, 5}).ok());
        search(c);
        Triplet bits{};
        CHECK(c.triplet(false, bits).is(Err::NoDevice));
        CHECK(c.finish().status().is(Err::NoDevice));
        if (hardware) {
            const auto& e = f.trace.events[4];
            CHECK(e.transferred == 3 && e.data[0] && e.data[1] && e.data[2]);
            CHECK(e.polls[1].dir && e.polls[1].busy && !e.polls[2].busy);
            CHECK(f.trace.events[5].op == Op::Unlock);
        } else {
            CHECK(f.trace.compare({Op::Acquire, Op::Select, Op::Reset, Op::Write,
                                   Op::ReadBit, Op::ReadBit, Op::Unlock}) == Difference::Match);
        }
    }
}

void readCollision() {
    Fixture f;
    auto& devices = f.wire.devices;
    devices[0] = {published, true};
    devices[1] = {{0x01, 0x00}, true};
    f.bus.faults[0] = {5, Fault::Remove, 1};
    TransportCall c;
    CHECK(start(c, f.port, {1, 0, 4}).ok());
    bool present{};
    const std::uint8_t command = 0x33;
    CHECK(c.reset(present).ok() && present && c.writeBlock(&command, 1).ok());
    std::uint8_t byte = 0xff;
    CHECK(c.readBlock(&byte, 1).ok() && byte == 0x00); // 02 and 01 both driving.
    CHECK(c.readBlock(&byte, 1).ok() && byte == 0x1c); // Only the published ROM remains.
    CHECK(devices[0].position == 16 && devices[1].position == 8);
    CHECK(c.finish().status().ok());
    CHECK(f.trace.compare({Op::Acquire, Op::Select, Op::Reset, Op::Write,
                           Op::Read, Op::Read, Op::Unlock}) == Difference::Match);
    CHECK(f.trace.events[2].mode == Wire::Mode::Command);
    CHECK(f.trace.events[3].mode == Wire::Mode::ReadRom);
    CHECK(f.trace.events[5].fault == Fault::Remove && f.trace.events[5].faultIndex == 1);
}

void plausibleCollision() {
    // Synthetic ROMs with CRCs from polynomial division by 0x131.
    // A wired AND of both complete replies looks like a third valid ROM.
    constexpr RomId first{0x2d, 0x23, 0x23, 0xa5, 0x69, 0xf0, 0xd3, 0xa1};
    constexpr RomId second{0x2d, 0x4e, 0x23, 0xa5, 0x69, 0xf0, 0xd3, 0x28};
    constexpr RomId phantom{0x2d, 0x02, 0x23, 0xa5, 0x69, 0xf0, 0xd3, 0x20};
    CHECK(romCrcValid(first) && romCrcValid(second) && romCrcValid(phantom));
    Fixture f;
    auto& devices = f.wire.devices;
    devices[0] = {first, true};
    devices[1] = {second, true};
    TransportCall c;
    CHECK(start(c, f.port, {1, 0, 7}).ok());
    bool present{};
    const std::uint8_t read = 0x33, match = 0x55;
    CHECK(c.reset(present).ok() && present && c.writeBlock(&read, 1).ok());
    RomId observed{};
    CHECK(c.readBlock(observed.data(), observed.size()).ok() && observed == phantom);
    CHECK(c.reset(present).ok() && present && c.writeBlock(&match, 1).ok());
    CHECK(c.writeBlock(observed.data(), observed.size()).ok());
    CHECK(!devices[0].participating && devices[0].position == 9);
    CHECK(!devices[1].participating && devices[1].position == 11);
    std::uint8_t idle{};
    CHECK(f.wire.mode == Wire::Mode::Idle && c.readBlock(&idle, 1).ok() && idle == 0xff);
    CHECK(c.finish().status().ok());
    CHECK(f.trace.compare({Op::Acquire, Op::Select, Op::Reset, Op::Write, Op::Read,
                           Op::Reset, Op::Write, Op::Write, Op::Read, Op::Unlock}) == Difference::Match);
}

void afterSearch() {
    // DS2431 Rev 16 Fig. 9a. Detect a memory command even if the
    // driver were to omit its required reset and Match after Search.
    Fixture f;
    ReadImage image{};
    image.bytes[0] = 0x5a;
    f.wire.devices[0] = {{0x2d, 1, 2, 3, 4, 5, 6, 0x57}, true, false, 0, 0, &image};
    TransportCall c;
    CHECK(start(c, f.port, {1, 0, 68}).ok());
    search(c);
    Triplet bits{};
    for (unsigned i = 0; i < 64; ++i) CHECK(c.triplet(false, bits).ok());
    CHECK(f.wire.mode == Wire::Mode::Selected && !image.frames);
    const std::uint8_t header[]{0xf0, 0, 0};
    std::uint8_t byte{};
    CHECK(c.writeBlock(header, sizeof header).ok() && image.frames == 1);
    CHECK(c.readBlock(&byte, 1).ok() && byte == 0x5a);
    CHECK(c.finish().status().ok());
}

void matchRom() {
    for (unsigned mismatch = 0; mismatch < 64; ++mismatch) {
        Fixture f;
        auto& devices = f.wire.devices;
        devices[0] = devices[1] = devices[2] = {published, true};
        devices[2].rom[mismatch / 8] ^= static_cast<std::uint8_t>(1u << (mismatch % 8));
        TransportCall c;
        CHECK(start(c, f.port, {1, 0, 67}).ok());
        bool present{};
        const std::uint8_t match = 0x55;
        CHECK(c.reset(present).ok() && present && c.writeBlock(&match, 1).ok());
        for (unsigned i = 0; i < 64; ++i) {
            CHECK(f.wire.mode == Wire::Mode::Match);
            CHECK(devices[2].participating == (i <= mismatch));
            CHECK(c.writeBit(publishedBits[i] == '1').ok());
        }
        CHECK(f.wire.mode == Wire::Mode::Selected);
        CHECK(devices[0].participating && devices[0].position == 64);
        CHECK(devices[1].participating && devices[1].position == 64);
        CHECK(!devices[2].participating && devices[2].position == mismatch + 1);
        CHECK(c.reset(present).ok() && present && f.wire.mode == Wire::Mode::Command);
        for (const auto& device : devices)
            CHECK(!device.position && device.participating == device.present);
        CHECK(c.finish().status().ok());
    }
}

void removedMatch() {
    constexpr std::uint8_t frame[]{0x55, 0x02, 0x1c, 0xb8, 0x01, 0, 0, 0, 0xa2};
    // AN27 vector with the last serial bit flipped and CRC recomputed modulo 0x131.
    constexpr RomId peer{0x02, 0x1c, 0xb8, 0x01, 0, 0, 0x80, 0x2e};
    CHECK(romCrcValid(peer));
    for (unsigned removal : {3u, 4u}) { // Before Match or immediately after it.
        Fixture f;
        auto& devices = f.wire.devices;
        devices[0] = {published, true};
        devices[1] = {peer, true};
        f.bus.faults[0] = {removal, Fault::Remove, 0};
        TransportCall c;
        CHECK(start(c, f.port, {1, 0, 4}).ok());
        bool present{};
        CHECK(c.reset(present).ok() && present);
        CHECK(c.writeBlock(frame, sizeof frame).ok());
        CHECK(f.wire.mode == (removal == 3 ? Wire::Mode::Idle : Wire::Mode::Selected));
        std::uint8_t idle{};
        CHECK(c.readBlock(&idle, 1).ok() && idle == 0xff && f.wire.mode == Wire::Mode::Idle);
        CHECK(!devices[0].present && !devices[0].participating);
        CHECK(devices[1].present && !devices[1].participating && devices[1].position == 56);
        CHECK(c.reset(present).ok() && present && devices[1].participating);
        CHECK(c.finish().status().ok());
        CHECK(f.trace.compare({Op::Acquire, Op::Select, Op::Reset, Op::Write,
                               Op::Read, Op::Reset, Op::Unlock}) == Difference::Match);
    }
}

void wireOrder() {
    Fixture f;
    f.wire.devices[0] = f.wire.devices[1] = {published, true};
    TransportCall c;
    CHECK(start(c, f.port, {1, 0, 77}).ok());
    bool present{};
    CHECK(c.reset(present).ok() && present);
    for (char slot : {'0','0','0','0','1','1','1','1'}) CHECK(c.writeBit(slot == '1').ok());
    for (unsigned i = 0; i < 64; ++i) {
        Triplet sample{};
        const bool bit = publishedBits[i] == '1';
        CHECK(c.triplet(!bit, sample).ok());
        CHECK(sample.first == bit && sample.complement != bit && sample.direction == bit);
    }
    CHECK(f.wire.mode == Wire::Mode::Selected);
    CHECK(f.wire.devices[0].participating && f.wire.devices[1].participating);
    CHECK(c.reset(present).ok() && present);
    const std::uint8_t readRom = 0x33;
    CHECK(c.writeBlock(&readRom, 1).ok());
    bool next = false;
    CHECK(c.writeBit(true).ok() && c.readBit(next).ok());
    const auto& write = f.trace.events[f.trace.size - 2];
    CHECK(write.argument && !write.polls[1].sbr && next && f.wire.devices[0].position == 2);
    CHECK(c.finish().status().ok());
}

void bridgeFaults() {
    for (auto fault : {Fault::StaleTriplet, Fault::StuckBusy}) {
        Fixture f;
        f.wire.devices[0] = {published, true};
        f.bus.faults[0] = {5, fault};
        TransportCall c;
        CHECK(start(c, f.port, {1, 0, 4}).ok());
        search(c);
        Triplet bits{};
        CHECK(c.triplet(true, bits).ok() && !bits.first && bits.complement && !bits.direction);
        CHECK(c.triplet(false, bits).is(fault == Fault::StuckBusy ? Err::Timeout : Err::Protocol));
        CHECK(!bits.first && bits.complement && !bits.direction);
        const auto& e = f.trace.events[5];
        CHECK(!e.reply.bits && e.transferred == 3 && e.data[0] && !e.data[1] && e.data[2]);
        const auto result = c.finish();
        if (fault == Fault::StuckBusy) {
            CHECK(e.pollCount == 4 && e.polls[3].busy && e.end - e.start == 5);
            CHECK(result.cleanup && !result.cleanup->ok() && f.state().lease == &key);
            CHECK(f.trace.total == 6 && !f.upstream.lease);
        } else {
            CHECK(!e.polls[2].firstUpdated && !e.polls[2].secondUpdated);
            CHECK(!e.polls[2].sbr && e.polls[2].tsb && !e.polls[2].dir && !e.polls[2].busy);
            CHECK(result.cleanup && result.cleanup->ok() && !f.state().lease);
            CHECK(f.trace.total == 7 && f.trace.events[6].op == Op::Unlock);
        }
    }
    Fixture f;
    f.bus.faults[0] = {1, Fault::WrongChannel};
    TransportCall c;
    CHECK(start(c, f.port, {}).is(Err::StaleBinding));
    CHECK(c.finish().status().is(Err::StaleBinding));
    CHECK(f.trace.events[1].selectCode == 0xf0 && f.trace.events[1].readback == 0xb1);
    CHECK(f.trace.compare({Op::Acquire, Op::Select, Op::Unlock}) == Difference::Match);
    CHECK(!f.state().route && !f.state().lease);
}

void transferFaults() {
    {
        Fixture f;
        f.bus.faults[0] = {3, Fault::Partial, 1};
        TransportCall c;
        CHECK(start(c, f.port, {1, 0, 1, 20}).ok());
        CHECK(c.wait().ok() && f.trace.events[2].end - f.trace.events[2].start == 20);
        const std::uint8_t frame[]{0x55, 2, 0x1c};
        CHECK(c.writeBlock(frame, 3).is(Err::Transport));
        const auto result = c.finish();
        CHECK(result.txBytes == 1 && result.index == 1 && result.phase == ProtocolPhase::Stage);
        CHECK(f.trace.events[3].data[0] == 0x55 && !f.trace.events[3].data[1]);
        CHECK(f.trace.compare({Op::Acquire, Op::Select, Op::Wait, Op::Write,
                               Op::Unlock}) == Difference::Match);
    }
    for (auto fault : {Fault::Partial, Fault::Excess}) {
        Fixture f;
        f.wire.devices[0] = {published, true};
        f.bus.faults[0] = {4, fault, 2};
        TransportCall c;
        CHECK(start(c, f.port, {1, 0, 3}).ok());
        bool present{};
        const std::uint8_t command = 0x33;
        CHECK(c.reset(present).ok() && present && c.writeBlock(&command, 1).ok());
        std::uint8_t bytes[]{0, 0, 0xaa, 0xbb, 0xcc};
        CHECK(!c.readBlock(bytes, 4).ok());
        const auto result = c.finish();
        CHECK(result.txBytes == 1 && result.cleanup && result.cleanup->ok());
        CHECK(bytes[0] == 2 && bytes[1] == 0x1c && bytes[4] == 0xcc);
        if (fault == Fault::Partial) {
            CHECK(result.primary.is(Err::Transport) && result.index == 2 && result.rxBytes == 2);
            CHECK(bytes[2] == 0xaa && bytes[3] == 0xbb);
        } else {
            CHECK(result.primary.is(Err::Protocol) && result.rxBytes == 5);
            CHECK(f.trace.events[4].transferred == 4 && bytes[2] == 0xb8 && bytes[3] == 1);
        }
        CHECK(f.trace.compare({Op::Acquire, Op::Select, Op::Reset, Op::Write, Op::Read,
                               Op::Unlock}) == Difference::Match);
    }
    for (auto fault : {Fault::Cancel, Fault::Replace, Fault::Configure, Fault::Revoke,
                       Fault::Stall, Fault::None}) {
        Fixture f;
        f.wire.shorted = fault == Fault::None;
        f.bus.faults[0] = {2, fault};
        const auto error = fault == Fault::Cancel ? Err::Cancelled : fault == Fault::Revoke ? Err::Protected :
            fault == Fault::Stall ? Err::Timeout : fault == Fault::None ? Err::LineFault : Err::StaleBinding;
        TransportCall c;
        CHECK(start(c, f.port, {1, 0, 2}).ok());
        bool present = true;
        CHECK(c.reset(present).is(error) && present);
        CHECK(c.writeBit(false).is(error));
        CHECK(c.finish().status().is(error));
        CHECK(f.trace.owners && f.trace.compare({Op::Acquire, Op::Select, Op::Reset,
                                                Op::Unlock}) == Difference::Match);
    }
}

void resetScopes() {
    Fixture f;
    auto sibling = f.bus.port(1);
    for (auto& wire : f.bus.wires) wire.devices[0] = {published, true};
    TransportCall first;
    CHECK(start(first, sibling, {1, 0, 2}).ok());
    search(first);
    CHECK(first.finish().status().ok());
    TransportCall c;
    CHECK(start(c, f.port, {1, 0, 8}).ok());
    search(c);
    CHECK(c.setApu(true).ok() && c.setSpeed(WireSpeed::Overdrive).ok());
    bool present{};
    CHECK(c.reset(present).ok() && present);
    const auto snapshot = sibling.master(sibling.context);
    CHECK(snapshot.apu == true && snapshot.speed == WireSpeed::Overdrive);
    CHECK(snapshot.route && snapshot.route->channel == 0 && snapshot.generation == 1);
    CHECK(f.wire.mode == Wire::Mode::Command && f.bus.wires[1].mode == Wire::Mode::Search);
    CHECK(c.setSpeed(WireSpeed::Standard).ok());
    f.bus.faults[0] = {f.trace.total, Fault::BridgeReset};
    CHECK(c.writeBit(true).is(Err::StaleBinding));
    CHECK(!c.finish().status().ok());
    const auto reset = f.state();
    CHECK(reset.lease == &key && reset.generation == 2 && !reset.route && !reset.apu && !reset.speed);
    CHECK(reset.assist == Assist::Uncertain);
    CHECK(f.wire.mode == Wire::Mode::Idle && f.bus.wires[1].mode == Wire::Mode::Idle);
    TransportCall recovery;
    CHECK(start(recovery, f.port, recover).ok());
    CHECK(recovery.finish().status().ok() && !f.state().lease);
    CHECK(f.trace.events[f.trace.size - 3].op == Op::Recover);
}

void exclusion() {
    Fixture f;
    auto& t = f.port;
    auto sibling = f.bus.port(1);
    FakeBus second(f.time, f.upstream);
    auto independent = second.port(0);
    TransportBounds bounds{};
    CHECK(estimate(independent, copy, bounds).is(Err::PowerUnavailable));
    CHECK(!independent.arm && !independent.complete && second.trace.total == 0);

    // Drive the backend directly so the host can stop between callbacks.
    const Dispatch d{t.line, &key, ProtocolPhase::Select, 20000, 5};
    auto power = d;
    power.phase = ProtocolPhase::Copy;
    auto cleanup = d;
    cleanup.phase = ProtocolPhase::Cleanup;
    CHECK(t.acquire(t.context, d).status.ok());
    CHECK(t.select(t.context, d).status.ok());
    f.arm(power, true);
    cleanup.armId = power.armId;
    auto reset = d;
    reset.phase = ProtocolPhase::Reset;
    CHECK(t.reset(t.context, reset).status.is(Err::PowerUnavailable));
    CHECK(t.select(t.context, d).status.is(Err::PowerUnavailable));
    CHECK(f.state().assist == Assist::Armed && f.wire.mode == Wire::Mode::Idle);
    CHECK(t.finalSlot(t.context, power).status.ok());
    const auto edge = f.time.us;
    CHECK(f.bus.powered() && f.bus.cutoff() == edge + 10005 && !f.upstream.lease);
    CHECK(t.reset(t.context, reset).status.is(Err::PowerUnavailable));
    CHECK(t.disarm(t.context, cleanup).status.is(Err::PowerUnavailable));
    TransportCall blocked;
    CHECK(start(blocked, sibling, {}, other).is(Err::Busy));
    CHECK(blocked.finish().status().is(Err::Busy) && f.time.us == edge);
    CHECK(f.trace.events[6].start == edge && f.trace.events[6].transferred == 0);
    TransportCall free;
    CHECK(start(free, independent, {1, 0, 1}, other).ok());
    bool present = true;
    CHECK(free.reset(present).ok() && !present);
    CHECK(free.finish().status().ok());
    CHECK(second.trace.events[0].start == edge && second.trace.events[3].end == edge + 7);
    CHECK(f.state().assist == Assist::Active && f.bus.powered());
    const auto stopped = f.time.caller;
    f.time.advance(9997, true);
    CHECK(f.bus.powered());
    f.time.advance(1, true);
    CHECK(!f.bus.powered() && f.time.caller == stopped && f.state().lease == &key);
    cleanup.limitUs += 10005;
    CHECK(t.complete(t.context, cleanup).heldUs == 10005);
    CHECK(t.unlock(t.context, cleanup).status.ok());
    f.upstream.lease = &other;
    TransportCall contested;
    CHECK(start(contested, sibling, {}).is(Err::Busy));
    CHECK(contested.finish().status().is(Err::Busy) && f.upstream.lease == &other);
    f.upstream.lease = nullptr;
    TransportCall next;
    CHECK(start(next, sibling, {}).ok() && next.finish().status().ok());
    CHECK(f.trace.events[f.trace.size - 3].start > f.bus.cutoff());
}

void refusedSlot() {
    for (unsigned limit : {0u, 1u, 5u}) {
        Fixture f;
        auto& t = f.port;
        f.wire.unit = 18;
        Dispatch d{t.line, &key, ProtocolPhase::Select, 20000, 5};
        CHECK(t.acquire(t.context, d).status.ok() && t.select(t.context, d).status.ok());
        d.phase = ProtocolPhase::Copy;
        f.arm(d, true);
        f.wire.unit = 19;
        if (limit == 5) f.bus.faults[0] = {3, Fault::Fail};
        d.limitUs = limit;
        const auto result = t.finalSlot(t.context, d);
        CHECK(result.status.is(limit == 5 ? Err::Transport : Err::Timeout));
        CHECK(!f.bus.powered() && result.copy == CopyState::Unsent && result.count == 0);
        CHECK(f.trace.events[2].unit == 18 && f.trace.events[3].unit == 18);
        d.phase = ProtocolPhase::Cleanup;
        d.remainingUs = 0;
        d.limitUs = 5;
        CHECK(t.disarm(t.context, d).status.ok() && t.unlock(t.context, d).status.ok());
    }
}

void wrongPhase() {
    Fixture f;
    auto& t = f.port;
    Dispatch d{t.line, &key, ProtocolPhase::Select, 20000, 5};
    CHECK(t.acquire(t.context, d).status.ok() && t.select(t.context, d).status.ok());
    const auto startUs = f.time.us;
    CHECK(t.reset(t.context, d).status.is(Err::InvalidArgument));
    d.phase = ProtocolPhase::Read;
    CHECK(t.arm(t.context, d, true, 10005).status.is(Err::InvalidArgument));
    CHECK(f.wire.mode == Wire::Mode::Idle && f.state().assist == Assist::Off);
    CHECK(f.time.us == startUs);
    d.phase = ProtocolPhase::Copy;
    f.arm(d, true);
    d.phase = ProtocolPhase::Read;
    const auto refused = t.finalSlot(t.context, d);
    CHECK(refused.status.is(Err::InvalidArgument) && refused.count == 0);
    CHECK(refused.copy == CopyState::Unsent && !f.bus.powered() && f.state().assist == Assist::Armed);
    CHECK(t.disarm(t.context, d).status.is(Err::InvalidArgument));
    d.phase = ProtocolPhase::Cleanup;
    CHECK(t.disarm(t.context, d).status.ok() && t.unlock(t.context, d).status.ok());
    CHECK(f.trace.compare({Op::Acquire, Op::Select, Op::Reset, Op::Arm, Op::Arm,
                           Op::Final, Op::Disarm, Op::Disarm, Op::Unlock}) == Difference::Match);
}

void shortedHold(Err firstError) {
    Fixture f;
    auto& t = f.port;
    Dispatch d{t.line, &key, ProtocolPhase::Select, 20000, 5};
    CHECK(t.acquire(t.context, d).status.ok() && t.select(t.context, d).status.ok());
    d.phase = ProtocolPhase::Copy;
    f.arm(d, false);
    CHECK(t.finalSlot(t.context, d).copy == CopyState::Possible);
    const auto edge = f.time.us;
    f.wire.shorted = true;
    f.time.advance(5000, true);
    CHECK(f.bus.powered());
    d.phase = ProtocolPhase::Cleanup;
    d.remainingUs = 0;
    d.limitUs = firstError == Err::Timeout ? 5u : 10010u;
    const bool transient = firstError != Err::LineFault;
    if (transient) {
        // A short observed during a refused completion still invalidates
        // the guarantee when the owner corrects the phase or cap.
        if (firstError == Err::InvalidArgument) d.phase = ProtocolPhase::Read;
        CHECK(t.complete(t.context, d).status.is(firstError) && f.bus.powered());
        d.phase = ProtocolPhase::Cleanup;
        f.wire.shorted = false;
    }
    d.limitUs = 10010;
    const auto release = t.complete(t.context, d);
    CHECK(release.status.is(transient ? Err::PowerUnavailable : Err::LineFault) && !release.heldUs);
    CHECK(f.trace.events[4].shorted && f.trace.events[f.trace.size - 1].upstreamStart == edge + 10005);
    CHECK(!f.bus.powered() && !f.upstream.lease && f.state().assist == Assist::Uncertain);
    CHECK(t.unlock(t.context, d).status.is(Err::PowerUnavailable));
    if (!transient) {
        TransportCall blocked;
        CHECK(start(blocked, t, recover).is(Err::LineFault));
        CHECK(!blocked.finish().status().ok() && f.state().lease == &key);
        f.wire.shorted = false;
    }
    TransportCall recovery;
    CHECK(start(recovery, t, recover).ok() && recovery.finish().status().ok());
    CHECK(!f.state().lease && f.state().assist == Assist::Off);
    CHECK(f.trace.compare({Op::Acquire, Op::Select, Op::Arm, Op::Final, Op::Complete,
                           transient ? Op::Complete : Op::Unlock, transient ? Op::Unlock : Op::Recover,
                           Op::Recover, Op::Select, Op::Unlock}) == Difference::Match);
}

void cleanupBounds() {
    // An expired job still needs cleanup. The independent callback cap
    // must cover the remaining hold and the release confirmation itself.
    for (auto op : {Op::Unlock, Op::Disarm, Op::Complete}) {
        Fixture f;
        auto& t = f.port;
        f.time.us = UINT64_MAX - 500;
        Dispatch d{t.line, &key, ProtocolPhase::Select, 20000, 5};
        CHECK(t.acquire(t.context, d).status.ok() && t.select(t.context, d).status.ok());
        d.phase = ProtocolPhase::Copy;
        if (op != Op::Unlock) f.arm(d, true);
        if (op == Op::Complete) {
            CHECK(t.finalSlot(t.context, d).status.ok() && f.bus.powered());
            f.time.advance(500, true); // Only the autonomous clock wraps.
            CHECK(f.bus.powered());
        }
        const auto cleanup = op == Op::Unlock ? t.unlock : op == Op::Disarm ? t.disarm : t.complete;
        const auto cost = op == Op::Unlock ? 1u : op == Op::Disarm ? 2u : 9507u;
        const auto startUs = f.time.us;
        const auto assist = f.state().assist;
        d.phase = ProtocolPhase::Cleanup;
        d.remainingUs = 0;
        d.limitUs = cost - 1;
        CHECK(cleanup(t.context, d).status.is(Err::Timeout));
        CHECK(f.time.us == startUs && f.state().lease == &key && f.state().assist == assist);
        CHECK(f.bus.powered() == (op == Op::Complete) && !f.upstream.lease);
        d.limitUs = cost;
        const auto reply = cleanup(t.context, d);
        CHECK(reply.status.ok() && f.time.us - startUs == cost);
        CHECK(reply.heldUs == (op == Op::Complete ? 10005u : 0u));
        CHECK(!f.bus.powered() && f.state().assist == Assist::Off);
        if (op != Op::Unlock) CHECK(t.unlock(t.context, d).status.ok());
        CHECK(!f.state().lease);
    }
}

void holds() {
    for (auto fault : {Fault::None, Fault::Cancel, Fault::Stall, Fault::Excess,
                       Fault::LostRelease, Fault::BridgeReset}) {
        Fixture f;
        f.time.caller = 0xfffffff0u;
        f.bus.faults[0] = {fault == Fault::LostRelease ? 4u : 3u, fault};
        f.wire.unit = 17;
        TransportCall c;
        CHECK(start(c, f.port, copy).ok());
        const auto status = c.poweredBit(false);
        const auto result = c.finish();
        CHECK(c.effect() == CopyState::Possible && !f.bus.powered());
        CHECK(status.ok() == (fault == Fault::None) && result.status().code == status.code);
        const auto& final = f.trace.events[3];
        const auto& release = f.trace.events[4];
        CHECK(final.op == Op::Final && final.unit == 17 && final.transferred == 1);
        CHECK(final.before == Assist::Armed && f.bus.cutoff() == final.end + 10005);
        CHECK(release.op == Op::Complete && release.start == final.end);
        CHECK(release.upstreamStart == f.bus.cutoff() && release.end == final.end + 10007);
        CHECK(!f.upstream.lease && result.cleanup);
        if (fault == Fault::Stall || fault == Fault::LostRelease || fault == Fault::BridgeReset) {
            CHECK(result.cleanup && !result.cleanup->ok() && f.state().lease == &key);
            CHECK(f.state().assist == Assist::Uncertain);
            auto sibling = f.bus.port(1);
            TransportCall blocked;
            CHECK(start(blocked, sibling, {}, other).is(Err::Busy));
            CHECK(blocked.finish().status().is(Err::Busy) && f.time.us == release.end);
            TransportCall recovery;
            CHECK(start(recovery, f.port, recover).ok());
            CHECK(recovery.finish().status().ok() && !f.state().lease);
        } else {
            CHECK(result.cleanup && result.cleanup->ok() && !f.state().lease);
            CHECK(f.trace.compare({Op::Acquire, Op::Select, Op::Arm, Op::Final,
                                   Op::Complete, Op::Unlock}) == Difference::Match);
            CHECK(release.reply.heldUs == 10005 && release.after == Assist::Off);
        }
    }
    for (bool lost : {false, true}) {
        Fixture f;
        f.bus.faults[0] = {2, Fault::Cancel};
        if (lost) f.bus.faults[1] = {3, Fault::Fail};
        TransportCall c;
        CHECK(start(c, f.port, copy).ok());
        CHECK(c.poweredBit(true).is(Err::Cancelled));
        const auto result = c.finish();
        CHECK(result.cleanup && result.cleanup->ok() != lost);
        CHECK(c.effect() == CopyState::Unsent && f.bus.cutoff() == 0);
        CHECK(f.trace.compare({Op::Acquire, Op::Select, Op::Arm, Op::Disarm,
                               lost ? Op::Quarantine : Op::Unlock}) == Difference::Match);
    }
    Fixture f;
    f.bus.faults[0] = {2, Fault::Fail};
    TransportCall c;
    CHECK(start(c, f.port, {}).ok());
    const auto result = c.finish();
    CHECK(result.primary.ok() && result.cleanup && result.cleanup->is(Err::Transport));
    CHECK(f.state().lease == &key && f.state().assist == Assist::Uncertain);
}
} // namespace

int main() {
    mutations();
    responders();
    readCollision();
    plausibleCollision();
    afterSearch();
    matchRom();
    removedMatch();
    wireOrder();
    bridgeFaults();
    transferFaults();
    resetScopes();
    exclusion();
    refusedSlot();
    wrongPhase();
    for (auto error : {Err::LineFault, Err::Timeout, Err::InvalidArgument}) shortedHold(error);
    cleanupBounds();
    holds();
    return failures ? 1 : 0;
}
