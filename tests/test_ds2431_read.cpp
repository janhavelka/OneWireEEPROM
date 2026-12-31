// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/OneWireEEPROM.h>
#include "FakeBus.h"
#include "TestLine.h"

#include <algorithm>
#include <array>
#include <cstdio>

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::test;

int failures{};
#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); ++failures; \
} } while (false)

// Stage 3 multidrop fixture. The DS24B33 answers reset even if D disappears.
constexpr RomId target{0x2d, 1, 2, 3, 4, 5, 6, 0x57};
constexpr RomId peer{0x23, 1, 2, 3, 4, 5, 6, 0x28};
constexpr Region ordinary{RegionKind::Ordinary, {0, 128}};

struct Fixture {
    Time time;
    Upstream upstream;
    ReadImage image;
    FakeBus bridge{time, upstream};
    Wire& wire{bridge.wires[0]};
    Trace& trace{bridge.trace};
    Transport port{bridge.port(0)};
    LineEnvelope line{searchLine(port)};
    ClaimSlot slot;
    Bus bus;
    Driver driver;
    MemorySource source{};
    std::array<std::uint8_t, 130> output{};

    explicit Fixture(ProfileId id = ProfileId::Ds2431A2Plus, bool blocks = true, bool unique = true) {
        const Config config{target, {id, 19}, {7, id, 2800, 5250, -40, 85}, unique, 3, clientSelection};
        for (std::size_t i = 0; i < image.bytes.size(); ++i)
            image.bytes[i] = static_cast<std::uint8_t>(i ^ 0x5a);
        output.fill(0xcc);
        wire.devices[0] = {target, true};
        wire.devices[0].image = &image;
        wire.devices[1] = {peer, true};
        wire.owner.exclusiveRom = target;
        port.callbackUs = 50000;
        port.envelope = &line;
        if (!blocks) {
            port.maxRxBytes = port.maxTxBytes = 0;
            port.readBlock = nullptr;
            port.writeBlock = nullptr;
        }
        CHECK(bus.bind({port, &slot, 1, false, clientSelection}).ok());
        source = {bus.binding(), port.line, 1, target, config.identity, config.window, 27};
        TransportBounds init{};
        CHECK(bus.estimateSearch(1, false, init).ok());
        CHECK(driver.begin(bus, config, {bus.binding(), 1, {time.caller, init.jobUs}, init}).status().ok());
        CHECK(!image.frames);
        trace.total = trace.size = 0;
    }

    BusRequest job(const MemoryRequest& request) const {
        MemoryPlan plan{};
        CHECK(planMemory(request, plan).ok());
        return {bus.binding(), 1, {time.caller, plan.bounds.jobUs}, plan.bounds};
    }

    MemoryRead read(Range span, Region partition = ordinary) {
        const MemoryRequest request{source, MemoryOp::Read, partition, span};
        const MemoryGrant grant{source, MemoryOp::Read, partition};
        return driver.read(job(request), request, grant, {output.data() + 1, span.length});
    }

    ~Fixture() {
        CHECK(!upstream.lease && trace.size == trace.total);
        CHECK(driver.end().ok() && bus.end().ok());
    }
};

// DS2431 Rev 16 pp. 11-16 and 21. Two full search paths, each with
// LSB-first triplets. At bit 2 the zero branch excludes the peer.
void search(const Trace& trace, std::size_t start) {
    const auto& reset = trace.events[start];
    CHECK(reset.op == Op::Reset && reset.reply.sample == true);
    const auto& command = trace.events[start + 1];
    CHECK(command.op == Op::Write && command.transferred == 1 && command.data[0] == 0xf0);
    for (unsigned i = 0; i < 64; ++i) {
        const auto& triplet = trace.events[start + 2 + i];
        const bool bit = (target[i / 8] & (1u << (i % 8))) != 0;
        CHECK(triplet.op == Op::Triplet && triplet.transferred == 3);
        CHECK(triplet.data[0] == bit && triplet.data[1] == (!bit && i != 1) && triplet.data[2] == bit);
    }
}

void literal(Range span, std::uint8_t ta1, Region partition = ordinary, bool allHigh = false,
             ProfileId id = ProfileId::Ds2431A2Plus) {
    Fixture f(id);
    if (allHigh) f.image.bytes.fill(0xff);
    const auto read = f.read(span, partition);
    const auto& result = read.result;
    CHECK(read.status().ok() && result.requested == span.length && result.validPrefix == span.length);
    CHECK(!result.failed && result.transfer.txBytes == 14 && result.transfer.rxBytes == span.length);
    CHECK(result.transfer.cleanup && result.transfer.cleanup->ok());
    CHECK(read.acquisitions == 1 && read.origin == ReadOrigin::Targeted);
    CHECK(read.integrity == ReadIntegrity::None && !read.erasedByte);
    CHECK(read.physical.offset == ta1 && read.physical.length == span.length);
    CHECK(read.extent.offset == ta1 && read.extent.length == span.length);
    CHECK(read.source.rom == target && read.source.identity.profile == id && read.source.content == 27);
    CHECK(f.driver.isCurrent(read.source, read.generation) && read.generation == 1);
    CHECK(f.driver.getSettings().totalSuccess == 2);
    CHECK(f.output.front() == 0xcc && f.output[span.length + 1] == 0xcc);
    CHECK(std::equal(f.output.data() + 1, f.output.data() + span.length + 1, f.image.bytes.data() + ta1));

    const auto& events = f.trace.events;
    CHECK(events[0].op == Op::Acquire && events[1].op == Op::Select);
    search(f.trace, 2);
    CHECK(events[68].op == Op::Reset && events[68].reply.sample == true);
    constexpr std::uint8_t match[]{0x55, 0x2d, 1, 2, 3, 4, 5, 6, 0x57};
    const std::uint8_t header[]{0xf0, ta1, 0x00};
    CHECK(events[69].op == Op::Write && events[69].transferred == 9);
    CHECK(std::equal(match, match + 9, events[69].data.begin()));
    CHECK(events[70].op == Op::Write && events[70].transferred == 3);
    CHECK(std::equal(header, header + 3, events[70].data.begin()));
    CHECK(f.image.frames == 1);
    // No page restart or trailing payload CRC, even for the full image.
    const auto block = std::min<std::size_t>(span.length, 64);
    CHECK(events[71].op == Op::Read && events[71].transferred == block);
    if (span.length > block)
        CHECK(events[72].op == Op::Read && events[72].transferred == span.length - block);
    const std::size_t close = span.length == block ? 72 : 73;
    search(f.trace, close);
    CHECK(f.trace.total == close + 67 && events[close + 66].op == Op::Unlock);
    const auto* lease = events[0].leaseAfter;
    CHECK(lease && !events[close + 66].leaseAfter);
    for (std::size_t i = 1; i < close + 66; ++i)
        CHECK(!events[i].channel && events[i].leaseBefore == lease && events[i].leaseAfter == lease);
}

void slotOrder() {
    Fixture f(ProfileId::Ds2431A2Plus, false);
    const auto read = f.read({127, 1});
    CHECK(read.status().ok() && read.result.validPrefix == 1 && f.output[1] == 0x25);
    CHECK(read.result.transfer.txBytes == 14 && read.result.transfer.rxBytes == 1);
    CHECK(f.trace.total == 254 && f.image.frames == 1);
    // Keep hardware search triplets. Serialize all other traffic bit by bit.
    constexpr char frame[] = "10101010" "10110100" "10000000" "01000000" "11000000"
                             "00100000" "10100000" "01100000" "11101010"
                             "00001111" "11111110" "00000000";
    CHECK(f.trace.events[75].op == Op::Reset);
    for (unsigned i = 0; i < 96; ++i)
        CHECK(f.trace.bit(76 + i, frame[i] == '1') == Difference::Match);
    for (unsigned i = 0; i < 8; ++i) {
        const auto& slot = f.trace.events[172 + i];
        CHECK(slot.op == Op::ReadBit && slot.reply.sample == ("10100100"[i] == '1'));
    }
    CHECK(f.trace.events[180].op == Op::Reset && f.trace.events[253].op == Op::Unlock);
}

void immutableSource() {
    // Both ROMs are writable eight-byte arrays in caller storage. Neither
    // is a destination, even when the driver has already copied the ID.
    for (auto op : {MemoryOp::Read, MemoryOp::Corroborate}) for (bool grantId : {false, true}) {
        Fixture f;
        MemoryRequest request{f.source, op, ordinary, {0, 8}};
        MemoryGrant grant{f.source, op, ordinary};
        auto& rom = grantId ? grant.source.rom : request.source.rom;
        std::array<std::uint8_t, 16> work{};
        const ReadBuffer buffer{rom.data(), rom.size(), work.data(), work.size()};
        if (!grantId)
            CHECK(checkStorage(request, {rom.data(), rom.size(), work.data(), work.size()})
                      .is(Err::InvalidArgument));
        const auto read = f.driver.read(f.job(request), request, grant, buffer);
        CHECK(read.status().is(Err::InvalidArgument) && !read.result.validPrefix);
        CHECK(rom == target && !f.trace.total && !f.image.frames);
        CHECK(f.driver.getSettings().totalSuccess == 1 && !f.driver.getSettings().totalFailures);
    }
}

void refusals() {
    Fixture f;
    MemoryRequest request{f.source, MemoryOp::Read, ordinary, {0, 2}};
    MemoryGrant grant{f.source, MemoryOp::Read, ordinary};
    const auto job = f.job(request);
    const ReadBuffer good{f.output.data(), f.output.size()};
    const auto reject = [&](ReadBuffer buffer, Err cause = Err::InvalidArgument) {
        const auto read = f.driver.read(job, request, grant, buffer);
        CHECK(read.status().is(cause) && !read.result.validPrefix && !read.result.transfer.rxBytes);
    };
    reject({nullptr, 2});
    reject({f.output.data(), 1}, Err::BufferTooSmall);
    reject({f.output.data(), SIZE_MAX});
    reject({f.output.data(), 2, nullptr, 1});
    reject({f.output.data(), 2, f.output.data() + 1, 1});
    for (auto span : {Range{127, 2}, Range{128, 1}, Range{129, 0}, Range{SIZE_MAX, 2}, Range{1, SIZE_MAX}}) {
        request.span = span;
        reject(good, Err::OutOfRange);
    }
    request.span = {0, 1};
    request.region = {RegionKind::Ordinary, {127, 2}};
    reject(good, Err::OutOfRange);
    request.region = grant.allowed = {RegionKind::Control, {128, 8}};
    reject(good, Err::UnsupportedProfile);
    request.operation = grant.operation = MemoryOp::ReadControls;
    request.span = {0, 8};
    reject(good, Err::UnsupportedProfile);
    request.region = grant.allowed = ordinary;
    request.operation = grant.operation = MemoryOp::Read;
    request.source.identity.profile = grant.source.identity.profile = ProfileId::Ds28e07;
    reject(good, Err::UnsupportedProfile);
    request.source = grant.source = f.source;
    request.source.identity.provenance = grant.source.identity.provenance = 0;
    reject(good, Err::UnsupportedProfile);
    request.source = grant.source = f.source;
    request.span = {128, 0};
    const auto empty = f.driver.read(f.job(request), request, grant, {});
    CHECK(empty.status().ok() && !empty.result.validPrefix && !empty.acquisitions);
    CHECK(!f.trace.total && !f.image.frames && f.driver.getSettings().totalSuccess == 1);
    CHECK(std::all_of(f.output.begin(), f.output.end(), [](auto byte) { return byte == 0xcc; }));
}

void authority() {
    // Neither a positive cached observation nor the live assertion alone
    // can open a read. After an inconclusive probe the owner withholds I/O.
    for (bool unique : {false, true}) {
        Fixture f(ProfileId::Ds2431A2Plus, true, unique);
        if (unique) {
            TransportBounds bounds{};
            CHECK(f.driver.estimateCheck(false, false, bounds).ok());
            f.wire.shorted = true;
            const auto probe = f.driver.probe({f.bus.binding(), 1, {f.time.caller, bounds.jobUs}, bounds});
            CHECK(probe.status().is(Err::LineFault));
            f.wire.shorted = false;
            f.wire.owner.authorized = false;
        }
        const auto before = f.trace.total;
        CHECK(f.driver.isOnline() && f.read({0, 1}).status().is(Err::Protected));
        CHECK(f.trace.total == before && !f.image.frames && f.driver.isOnline());
        if (unique) {
            f.wire.owner.authorized = true;
            TransportBounds bounds{};
            CHECK(f.driver.estimateCheck(true, false, bounds).ok());
            CHECK(f.driver.recover({f.bus.binding(), 1, {f.time.caller, bounds.jobUs}, bounds}).status().ok());
            CHECK(f.read({0, 1}).status().ok() && f.image.frames == 1);
        }
    }
}

void disappearance() {
    // Before the opening reset, before Match, then halfway through the data.
    for (std::size_t when : {2u, 68u, 72u}) {
        Fixture f;
        f.bridge.faults[0] = {when, Fault::Remove, 0};
        const auto read = f.read({0, 128});
        CHECK(read.status().is(Err::NoDevice) && read.origin == ReadOrigin::Unknown);
        CHECK(!read.acquisitions && !read.result.validPrefix && !read.erasedByte);
        CHECK(read.result.transfer.rxBytes == (when == 2 ? 0u : 128u));
        CHECK(f.image.frames == (when == 72 ? 1u : 0u));
        CHECK(f.trace.events[2].reply.sample == true && f.wire.devices[1].present);
        if (when != 2) {
            CHECK(f.trace.events[71].data[0] == (when == 68 ? 0xff : 0x5a));
            CHECK(f.trace.events[72].data[0] == 0xff);
            CHECK(f.trace.events[73].op == Op::Reset && f.trace.events[73].reply.sample == true);
        }
        CHECK(f.driver.state() == DriverState::Offline);
        const auto before = f.trace.total;
        CHECK(f.read({0, 1}).status().is(Err::Protected) && f.trace.total == before);
    }
}

void interrupted() {
    for (const auto fault : {Fault::Partial, Fault::Cancel, Fault::WithdrawAssurance}) {
        Fixture f;
        f.bridge.faults[0] = {71, fault, 1};
        const auto read = f.read({62, 4});
        const auto& result = read.result;
        CHECK(!result.validPrefix && result.failed && !result.failed->offset && result.failed->length == 4);
        CHECK(!read.acquisitions && read.origin == ReadOrigin::Unknown);
        CHECK(result.transfer.txBytes == 13 && result.transfer.rxBytes == (fault == Fault::Partial ? 1u : 4u));
        CHECK(result.transfer.phase == ProtocolPhase::Read);
        if (fault == Fault::Partial) {
            CHECK(read.status().is(Err::Transport) && read.status().detail == -7 && result.transfer.index == 1);
        } else CHECK(read.status().is(fault == Fault::Cancel ? Err::Cancelled : Err::Protected));
        CHECK(f.trace.total == 73 && f.trace.events[72].op == Op::Unlock);
        CHECK(result.transfer.cleanup && result.transfer.cleanup->ok());
    }
    for (std::size_t when : {137u, 138u}) {
        Fixture f;
        f.bridge.faults[0] = {when, Fault::Replace};
        const auto read = f.read({63, 2});
        CHECK(read.status().is(Err::StaleBinding) && read.result.transfer.rxBytes == 2);
        CHECK(f.wire.owner.connection == 2 && f.trace.events[138].op == Op::Unlock);
        CHECK(!read.result.validPrefix && read.origin == ReadOrigin::Unknown);
    }
}

void otherProfile() {
    Ds24b33Image image{};
    Fixture f;
    const Config config{peer, {ProfileId::Ds24b33, 23},
                        {7, ProfileId::Ds24b33, 2800, 5250, -40, 85}, true, 3, clientSelection};
    f.wire.owner.exclusiveRom = peer;
    TransportBounds bounds{};
    CHECK(f.bus.estimateSearch(1, false, bounds).ok());
    CHECK(f.driver.begin(f.bus, config, {f.bus.binding(), 1, {f.time.caller, bounds.jobUs}, bounds}).status().ok());
    f.source = {f.bus.binding(), f.port.line, 1, peer, config.identity, config.window};
    const auto before = f.trace.total;
    // The DS2431 control region is unavailable on the replacement.
    const MemoryRequest controls{f.source, MemoryOp::ReadControls, {RegionKind::Control, {128, 8}}, {0, 8}};
    std::array<std::uint8_t, 8> work{};
    CHECK(f.driver.readControls({}, controls, {f.source, controls.operation, controls.region}, work)
              .status().is(Err::UnsupportedProfile) && f.trace.total == before);
    f.wire.devices[1].ds24b33 = &image;
    image.bytes[31] = 0xab;
    image.bytes[32] = 0x34;
    CHECK(f.read({31, 2}, {RegionKind::Ordinary, {0, 512}}).status().ok());
    CHECK(f.output[1] == 0xab && f.output[2] == 0x34 && image.frames == 1 && !f.image.frames);
}

void rawBitFlip() {
    Fixture f;
    f.bridge.faults[0] = {71, Fault::Flip, 9};
    const auto read = f.read({0, 2});
    CHECK(read.status().ok() && read.result.validPrefix == 2 && read.acquisitions == 1);
    CHECK(read.origin == ReadOrigin::Targeted && read.integrity == ReadIntegrity::None);
    CHECK(f.output[1] == 0x5a && f.output[2] == 0x59 && f.image.bytes[1] == 0x5b);
}
} // namespace

int main() {
    literal({0, 1}, 0x00, ordinary, false, ProfileId::Ds2431A1);
    literal({127, 1}, 0x7f, ordinary, false, ProfileId::Ds2431Unmarked);
    literal({31, 2}, 0x1f);
    literal({3, 4}, 0x3f, {RegionKind::Ordinary, {60, 7}});
    literal({0, 128}, 0x00);
    literal({0, 128}, 0x00, ordinary, true);
    slotOrder();
    immutableSource();
    refusals();
    authority();
    disappearance();
    interrupted();
    otherProfile();
    rawBitFlip();
    return failures ? 1 : 0;
}
