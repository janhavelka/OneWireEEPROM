// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/OneWireEEPROM.h>
#include "FakeBus.h"
#include "TestLine.h"
#include "TestSession.h"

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

// Stage 3 multidrop B with D still answering reset on target loss.
// Rev 6 pp. 8, 12-13, 16-17. Search = reset, F0, 64 triplets.
// Match = reset, 55 + ROM. Then F0 + TA, RX and closing search.
constexpr Config config{{0x23, 1, 2, 3, 4, 5, 6, 0x28}, {ProfileId::Ds24b33, 23},
                        {7, ProfileId::Ds24b33, 2800, 5250, -40, 85}, true, 3, clientSelection};
constexpr RomId peer{0x2d, 1, 2, 3, 4, 5, 6, 0x57};
constexpr Region ordinary{RegionKind::Ordinary, {0, 512}};
constexpr std::size_t acquisition = 66 + 2 + 2 + 66;
constexpr std::size_t firstData = 2 + 66 + 2 + 1;
constexpr std::size_t secondData = firstData + acquisition;
using Page = std::array<std::uint8_t, 32>;

struct Fixture {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream};
    Wire& wire{bridge.wires[0]};
    Trace& trace{bridge.trace};
    Transport port{bridge.port(0)};
    LineEnvelope line{searchLine(port)};
    Ds24b33Image image{};
    ClaimSlot slot;
    Bus bus;
    Driver driver;
    MemorySource source{};
    std::array<std::uint8_t, 514> out{};
    std::array<std::uint8_t, 64> work{};
    ReadBuffer buffer{out.data() + 1, 512, work.data(), work.size()};

    enum class Backend { Blocks, Slots, DropSecond };
    explicit Fixture(Backend backend = Backend::Blocks) {
        for (std::size_t i = 0; i < 512; ++i)
            image.bytes[i] = static_cast<std::uint8_t>(i ^ (i < 256 ? 0x31 : 0x9b));
        image.staged = true;
        image.target = 0x123;
        image.scratchpad.fill(0x55);
        out.fill(0xcc);
        wire.devices[0] = {config.rom, true};
        wire.devices[0].ds24b33 = &image;
        wire.devices[1] = {peer, true};
        wire.owner.exclusiveRom = config.rom;
        port.callbackUs = 50000;
        port.envelope = &line;
        if (backend == Backend::Slots) {
            port.maxRxBytes = port.maxTxBytes = 0;
            port.readBlock = nullptr;
            port.writeBlock = nullptr;
        } else if (backend == Backend::DropSecond) {
            // Backend clocks frame two but leaves a stale buffer behind.
            static const auto receive = port.readBlock;
            port.readBlock = [](void* context, const Dispatch& d, std::uint8_t* dst, std::size_t n) {
                const auto& fake = *static_cast<const FakeBus*>(d.line.master);
                Page dropped{};
                if (fake.wires[0].devices[0].ds24b33->frames == 2 && n == dropped.size())
                    dst = dropped.data();
                return receive(context, d, dst, n);
            };
        }
        CHECK(bus.bind({port, &slot, 1, false, clientSelection}).ok());
        source = {bus.binding(), port.line, 1, config.rom, config.identity, config.window, 27};
        TransportBounds init{};
        CHECK(bus.estimateSearch(1, false, init).ok());
        CHECK(driver.begin(bus, config, {bus.binding(), 1, {time.caller, init.jobUs}, init}).status().ok());
        CHECK(!image.frames && image.staged);
        trace.total = trace.size = 0;
    }

    BusRequest job(const MemoryRequest& request) const {
        MemoryPlan plan{};
        CHECK(planMemory(request, plan).ok());
        CHECK(plan.workspaceBytes == (request.operation == MemoryOp::Read ? 0u : 64u));
        CHECK(plan.protection == Protection::NoControls && !plan.copies);
        return {bus.binding(), 1, {time.caller, plan.bounds.jobUs}, plan.bounds};
    }

    MemoryRead read(Range span, MemoryOp op = MemoryOp::Read, Region region = ordinary) {
        const MemoryRequest request{source, op, region, span};
        return driver.read(job(request), request, {source, op, region}, buffer);
    }

    void open(Session& session, std::uint32_t frames) {
        const TransportPlan plan{1, 0, frames * 136};
        TransportBounds bounds{};
        CHECK(estimate(port, plan, bounds).ok());
        CHECK(session.openSession(bus, {bus.binding(), 1, {time.caller, bounds.jobUs}, bounds},
                                  plan, config.rom, 1).ok());
    }

    ~Fixture() {
        CHECK(!upstream.lease && !port.master(port.context).lease);
        CHECK(out.front() == 0xcc && out.back() == 0xcc);
        CHECK(driver.end().ok() && bus.end().ok());
    }
};

void search(const Trace& trace, std::size_t start) {
    CHECK(trace.events[start].op == Op::Reset && trace.events[start].reply.sample == true);
    const auto& command = trace.events[start + 1];
    CHECK(command.op == Op::Write && command.transferred == 1 && command.data[0] == 0xf0);
    for (unsigned i = 0; i < 64; ++i) {
        const auto& t = trace.events[start + 2 + i];
        const bool bit = (config.rom[i / 8] & (1u << (i % 8))) != 0;
        CHECK(t.op == Op::Triplet && t.transferred == 3 && t.data[2] == bit);
        // Both directions present at bit two. B takes the one branch.
        CHECK(t.data[0] == (bit && i != 1) && t.data[1] == !bit);
    }
}

void frame(const Trace& trace, std::size_t start, std::uint8_t lo, std::uint8_t hi, std::size_t size) {
    search(trace, start);
    const auto& reset = trace.events[start + 66];
    const auto& match = trace.events[start + 67];
    const auto& command = trace.events[start + 68];
    CHECK(reset.op == Op::Reset && reset.reply.sample == true);
    CHECK(match.op == Op::Write && match.transferred == 9 && match.data[0] == 0x55);
    CHECK(std::equal(config.rom.begin(), config.rom.end(), match.data.begin() + 1));
    CHECK(command.op == Op::Write && command.transferred == 3 && command.data[0] == 0xf0);
    CHECK(command.data[1] == lo && command.data[2] == hi);
    auto next = start + 69;
    while (size) {
        const auto count = std::min<std::size_t>(64, size);
        CHECK(trace.events[next].op == Op::Read && trace.events[next].transferred == count);
        ++next;
        size -= count;
    }
    search(trace, next);
}

void literal(Range span, std::uint8_t lo, std::uint8_t hi) {
    Fixture f;
    const auto original = f.image.bytes;
    const auto read = f.read(span);
    const auto& r = read.result;
    CHECK(read.status().ok() && r.requested == span.length && r.validPrefix == span.length && !r.failed);
    CHECK(r.transfer.txBytes == 14 && r.transfer.rxBytes == span.length && read.acquisitions == 1);
    CHECK(read.origin == ReadOrigin::Targeted && read.integrity == ReadIntegrity::None && !read.erasedByte);
    CHECK(read.source.rom == config.rom && read.source.content == 27 && read.generation == 1);
    CHECK(f.driver.isCurrent(read.source, read.generation));
    CHECK(read.extent.offset == span.offset && read.extent.length == span.length);
    CHECK(f.image.frames == 1 && !f.image.staged && f.image.target == span.offset);
    CHECK(original == f.image.bytes && f.out[span.length + 1] == 0xcc);
    CHECK(std::equal(f.out.data() + 1, f.out.data() + 1 + span.length, original.data() + span.offset));
    CHECK(f.trace.total == 3 + acquisition + (span.length - 1) / 64);
    frame(f.trace, 2, lo, hi, span.length);
    CHECK(f.trace.events[f.trace.total - 1].op == Op::Unlock);
}

void slotOrder() {
    Fixture f(Fixture::Backend::Slots);
    const auto read = f.read({0x100, 1});
    CHECK(read.status().ok() && read.result.validPrefix == 1 && f.out[1] == 0x9b);
    CHECK(read.result.transfer.txBytes == 14 && read.result.transfer.rxBytes == 1);
    CHECK(f.trace.total == 254 && f.image.frames == 1);
    // LSB first on the wire, F0 00 01 followed by 9B.
    constexpr char header[] = "00001111" "00000000" "10000000";
    for (unsigned i = 0; i < 24; ++i)
        CHECK(f.trace.bit(148 + i, header[i] == '1') == Difference::Match);
    for (unsigned i = 0; i < 8; ++i)
        CHECK(f.trace.events[172 + i].reply.sample == ("11011001"[i] == '1'));
    CHECK(f.trace.events[180].op == Op::Reset && f.trace.events[253].op == Op::Unlock);
}

// Exercise the responder directly, independently of planner and frame writer.
void silicon() {
    Wire wire;
    Ds24b33Image image{};
    wire.devices[0] = {config.rom, true};
    wire.devices[0].ds24b33 = &image;
    for (unsigned i = 0; i < 512; ++i) image.bytes[i] = static_cast<std::uint8_t>(i / 32 + 1);
    const auto original = image.bytes;
    const auto byte = [&](std::uint8_t send) {
        unsigned received{};
        for (unsigned bit = 0; bit < 8; ++bit)
            if (wire.slot((send & (1u << bit)) != 0)) received |= 1u << bit;
        return received;
    };
    const auto address = [&](std::uint8_t lo, std::uint8_t hi) {
        CHECK(wire.reset());
        byte(0x55);
        for (auto part : config.rom) byte(part);
        byte(0xf0);
        byte(lo);
        byte(hi);
    };
    image.staged = true;
    address(0, 2);
    CHECK(!image.staged && image.target == 0 && image.loadedPage == 0 && byte(0xff) == 1);
    address(0x1f, 0xff);
    CHECK(image.target == 0x11f && image.loadedPage == 8);
    CHECK(byte(0xff) == 9 && image.loadedPage == 9 && image.target == 0x11f);
    CHECK(std::all_of(image.scratchpad.begin(), image.scratchpad.end(), [](auto b) { return b == 10; }));
    CHECK(wire.reset() && image.loadedPage == 9 && !image.staged);
    address(0xff, 0xff);
    CHECK(image.target == 511 && byte(0xff) == 16 && !image.loadedPage);
    CHECK(byte(0xff) == 0xff && byte(0xff) == 0xff && image.bytes == original);
}

void refuse() {
    Fixture f;
    MemoryRequest request{f.source, MemoryOp::Corroborate, ordinary, {0x122, 2}};
    MemoryGrant grant{f.source, request.operation, ordinary};
    auto job = f.job(request);
    const auto reject = [&](Err cause) {
        const auto r = f.driver.read(job, request, grant, f.buffer);
        CHECK(r.status().is(cause) && !r.result.validPrefix && !r.acquisitions && !r.result.transfer.txBytes);
        CHECK(!f.trace.total && !f.image.frames && f.image.staged && f.image.target == 0x123);
    };
    for (auto id : {ProfileId::Unknown, ProfileId::Ds24b33Unresolved, ProfileId::Ds24b33A, ProfileId::Ds2433}) {
        auto wrong = config;
        wrong.identity.profile = wrong.window.participant = id;
        CHECK(f.driver.bind(f.bus, wrong).is(Err::UnsupportedProfile));
        request.source.identity = grant.source.identity = wrong.identity;
        request.source.window = grant.source.window = wrong.window;
        reject(Err::UnsupportedProfile);
        request.operation = grant.operation = MemoryOp::Read;
        reject(Err::UnsupportedProfile);
        request.operation = grant.operation = MemoryOp::Corroborate;
    }
    request.source = grant.source = f.source;
    request.source.identity.provenance = grant.source.identity.provenance = 0;
    reject(Err::UnsupportedProfile);
    request.source = grant.source = f.source;
    for (auto span : {Range{511, 2}, Range{512, 1}, Range{513, 0}, Range{SIZE_MAX, 2}, Range{1, SIZE_MAX}}) {
        request.span = span;
        reject(Err::OutOfRange);
    }
    request.span = {0x122, 2};
    grant.allowed.physical = {0x120, 31};
    reject(Err::Protected);
    grant.allowed = ordinary;
    request.region.physical = {0, 0x13f};
    reject(Err::Protected);
    request.region = ordinary;
    f.buffer.workspaceBytes = 63;
    reject(Err::BufferTooSmall);
    ++f.buffer.workspaceBytes;
    f.buffer.data = nullptr;
    reject(Err::InvalidArgument);
    f.buffer.data = f.work.data();
    reject(Err::InvalidArgument);
    f.buffer.data = f.out.data() + 1;
    --job.deadline.budgetUs;
    reject(Err::Timeout);
    ++job.deadline.budgetUs;
    ++job.connection;
    reject(Err::StaleBinding);
    --job.connection;
    f.wire.owner.poweredUs = 1999;
    reject(Err::Busy);
    f.wire.owner.poweredUs = 2000;
    request.operation = grant.operation = MemoryOp::Read;
    request.span = {512, 1};
    reject(Err::OutOfRange);
    request.span = {512, 0};
    CHECK(f.driver.read(job, request, grant, {}).status().ok() && !f.trace.total);
    CHECK(f.read({511, 1}).status().ok() && f.image.frames == 1);
}

void controls() {
    Fixture f;
    const Region registers{RegionKind::Control, {128, 8}};
    MemoryRequest r{f.source, MemoryOp::ReadControls, registers, {0, 8}};
    std::array<std::uint8_t, 8> work{};
    const MemoryGrant grant{f.source, r.operation, registers};
    CHECK(f.driver.readControls({}, r, grant, work).status().is(Err::UnsupportedProfile));
    CHECK(f.driver.read({}, r, grant, f.buffer).status().is(Err::UnsupportedProfile));
    ProtectionPermit permit;
    permit.authorized = true;
    r.span = {0, 1};
    r.operation = MemoryOp::ProtectPage;
    CHECK(f.driver.permanentlyProtectPage({}, {r, true}, permit, {}).write.status().is(Err::UnsupportedProfile));
    r.operation = MemoryOp::Activate;
    CHECK(f.driver.permanentlyActivateEmulation({}, {r, nullptr, true}, permit, {}).write.status()
          .is(Err::UnsupportedProfile));
    r.operation = MemoryOp::LockCopies;
    r.span = {4, 1};
    CHECK(f.driver.permanentlyLockCopies({}, {r, 0x55, 0, true}, permit, {}).write.status()
          .is(Err::UnsupportedProfile));
    r.operation = MemoryOp::EditUser;
    r.span = {6, 2};
    CHECK(f.driver.editUserBytes({}, r, permit, {}).write.status().is(Err::UnsupportedProfile));
    r = {f.source, MemoryOp::Prepare, ordinary, {0, 32}};
    CHECK(f.driver.prepareEmulation({}, r, permit, {}).result.write.status().is(Err::UnsupportedProfile));
    r.operation = MemoryOp::EditEmulated;
    CHECK(f.driver.editEmulated({}, r, permit, {}).write.status().is(Err::UnsupportedProfile));
    CHECK(!f.trace.total && !f.image.frames && f.image.staged);
    CHECK(f.read({128, 8}).status().ok()); // Same addresses are ordinary B data.
}

void allHigh() {
    // All FF at the pins can mean a complete image or only an idle line.
    for (auto when : {2u, 68u}) { // Opening search or reset before Match.
        Fixture f;
        f.bridge.faults[0] = {when, Fault::Remove, 0};
        const auto read = f.read({0, 512});
        CHECK(read.status().is(Err::NoDevice) && read.origin == ReadOrigin::Unknown);
        CHECK(!read.acquisitions && !read.result.validPrefix && !read.erasedByte);
        CHECK(read.integrity == ReadIntegrity::None && !f.image.frames && f.image.staged);
        CHECK(f.trace.events[when].reply.sample == true && f.wire.devices[1].present);
        CHECK(read.result.transfer.rxBytes == (when == 2 ? 0u : 512u));
        if (when == 68)
            CHECK(std::all_of(f.out.begin() + 1, f.out.end() - 1, [](auto b) { return b == 0xff; }));
    }

    for (auto fault : {Fault::None, Fault::Partial, Fault::Remove, Fault::ShortSuccess}) {
        Fixture f;
        f.image.bytes.fill(0xff);
        if (fault == Fault::Remove) f.bridge.faults[0] = {firstData + 4, fault, 0};
        else f.bridge.faults[0] = {firstData + 7, fault, 63};
        const auto read = f.read({0, 512});
        const auto& r = read.result;
        const bool ok = fault == Fault::None;
        const bool shortRead = fault == Fault::Partial || fault == Fault::ShortSuccess;
        CHECK(read.status().ok() == ok && r.validPrefix == (ok ? 512u : 0u));
        CHECK(read.acquisitions == (ok ? 1u : 0u) && f.image.frames == 1);
        CHECK(read.origin == (ok ? ReadOrigin::Targeted : ReadOrigin::Unknown));
        CHECK(read.integrity == ReadIntegrity::None && !read.erasedByte);
        CHECK(read.source.connection == 1 && read.generation == 1 && f.wire.owner.connection == 1);
        CHECK(r.transfer.rxBytes == (shortRead ? 511u : 512u));
        if (fault == Fault::Partial) CHECK(read.status().is(Err::Transport) && r.transfer.index == 511);
        if (fault == Fault::ShortSuccess) CHECK(read.status().is(Err::Protocol));
        if (!shortRead) CHECK(std::equal(f.image.bytes.begin(), f.image.bytes.end(), f.out.begin() + 1));
        if (fault == Fault::Remove) {
            CHECK(read.status().is(Err::NoDevice) && f.wire.devices[1].present);
            CHECK(f.trace.events[firstData + 8].reply.sample == true);
        }
    }

    // Inspect each full acquisition in its own bounded trace window.
    for (unsigned i = 0; i < 32; ++i) {
        Fixture f;
        f.image.bytes.fill(0xff);
        f.trace.skip = 2 + i * acquisition;
        const auto read = f.read({0, 512}, MemoryOp::Corroborate);
        CHECK(read.status().ok() && read.result.validPrefix == 512 && read.acquisitions == 32);
        CHECK(read.origin == ReadOrigin::Targeted && read.integrity == ReadIntegrity::Corroborated);
        CHECK(!read.erasedByte && read.generation == 1 && f.driver.isCurrent(read.source, read.generation));
        CHECK(read.result.transfer.rxBytes == 1024 && read.result.transfer.txBytes == 448);
        CHECK(std::equal(f.image.bytes.begin(), f.image.bytes.end(), f.out.begin() + 1));
        CHECK(f.image.frames == 32 && f.trace.total == 3 + 32 * acquisition);
        frame(f.trace, 0, static_cast<std::uint8_t>((i / 2) * 32), i < 16 ? 0 : 1, 32);
    }
}

void paired() {
    Fixture f;
    const Region partition{RegionKind::Ordinary, {0x120, 32}};
    const auto read = f.read({2, 2}, MemoryOp::Corroborate, partition);
    CHECK(read.status().ok() && read.result.validPrefix == 2 && read.acquisitions == 2);
    CHECK(read.physical.offset == 0x122 && read.physical.length == 2);
    CHECK(read.extent.offset == 0x120 && read.extent.length == 32);
    CHECK(read.result.transfer.txBytes == 28 && read.result.transfer.rxBytes == 64);
    CHECK(read.integrity == ReadIntegrity::Corroborated && read.origin == ReadOrigin::Targeted);
    CHECK(f.out[1] == f.image.bytes[0x122] && f.out[2] == f.image.bytes[0x123] && f.out[3] == 0xcc);
    CHECK(f.trace.total == 3 + 2 * acquisition && f.image.frames == 2);
    CHECK(f.driver.getSettings().totalSuccess == 2);
    for (auto fault : {Fault::None, Fault::Flip, Fault::Replace}) {
        Fixture crossing;
        crossing.bridge.faults[0] = {secondData + 2 * acquisition, fault, 255};
        const auto r = crossing.read({255, 2}, MemoryOp::Corroborate);
        CHECK(r.extent.offset == 224 && r.extent.length == 64);
        CHECK(r.result.transfer.txBytes == (fault == Fault::Replace ? 55u : 56u));
        CHECK(r.result.transfer.rxBytes == 128 && crossing.image.frames == 4);
        if (fault == Fault::Replace) {
            CHECK(r.status().is(Err::StaleBinding) && !r.result.validPrefix);
            CHECK(r.origin == ReadOrigin::Unknown && r.integrity == ReadIntegrity::None);
            CHECK(r.source.connection == 1 && crossing.wire.owner.connection == 2);
        } else {
            CHECK(r.integrity == ReadIntegrity::Corroborated && crossing.out[1] == crossing.image.bytes[255]);
            if (fault == Fault::Flip) {
                CHECK(r.status().is(Err::ConflictingReads) && r.result.validPrefix == 1);
                CHECK(r.result.failed && r.result.failed->offset == 1 && r.result.failed->length == 1);
            } else CHECK(r.status().ok() && r.result.validPrefix == 2 && crossing.out[2] == crossing.image.bytes[256]);
        }
    }
}

void disagreement() {
    for (unsigned bit = 0; bit < 256; ++bit) {
        Fixture f;
        f.bridge.faults[0] = {secondData, Fault::Flip, bit};
        const auto read = f.read({34, 2}, MemoryOp::Corroborate);
        CHECK(read.status().is(Err::ConflictingReads) && read.result.transfer.index == bit / 8);
        CHECK(read.acquisitions == 2 && read.result.transfer.rxBytes == 64 && !read.result.validPrefix);
        CHECK(read.origin == ReadOrigin::Targeted && read.integrity == ReadIntegrity::None);
        CHECK(f.out[1] == 0xcc && f.image.frames == 2 && f.trace.total == 3 + 2 * acquisition);
    }
    Fixture raw;
    raw.bridge.faults[0] = {firstData, Fault::Flip, 0};
    const auto read = raw.read({34, 2});
    CHECK(read.status().ok() && read.integrity == ReadIntegrity::None);
    CHECK(raw.out[1] == (raw.image.bytes[34] ^ 1));
}

void incompletePair() {
    for (unsigned count = 0; count <= 32; ++count) {
        Fixture f(count == 32 ? Fixture::Backend::DropSecond : Fixture::Backend::Blocks);
        std::copy_n(f.image.bytes.data() + 32, 32, f.work.data());
        std::copy_n(f.image.bytes.data() + 32, 32, f.work.data() + 32);
        if (count < 32) f.bridge.faults[0] = {secondData, Fault::Partial, count};
        const auto r = f.read({34, 2}, MemoryOp::Corroborate);
        CHECK(r.status().is(count == 32 ? Err::ConflictingReads : Err::Transport));
        CHECK(r.result.transfer.rxBytes == 32 + count && r.acquisitions == (count == 32 ? 2u : 1u));
        CHECK(!r.result.validPrefix && r.integrity == ReadIntegrity::None && f.image.frames == 2);
    }
    // Lose the second Match, RX or final search triplet. Separately
    // change generations after the response or during cleanup.
    for (const Injection fault : {Injection{secondData - 2, Fault::Fail}, Injection{secondData, Fault::Cancel},
                                  Injection{2 + 2 * acquisition - 1, Fault::Fail},
                                  Injection{secondData + 1, Fault::Replace}, Injection{secondData + 1, Fault::BridgeReset},
                                  Injection{2 + 2 * acquisition, Fault::Configure}}) {
        Fixture f;
        f.bridge.faults[0] = fault;
        const auto r = f.read({34, 2}, MemoryOp::Corroborate);
        const bool missing = fault.event == secondData - 2;
        const auto cause = fault.fault == Fault::Fail ? Err::Transport :
                           fault.fault == Fault::Cancel ? Err::Cancelled : Err::StaleBinding;
        CHECK(r.status().is(cause));
        CHECK(r.result.transfer.rxBytes == (missing ? 32u : 64u) && f.image.frames == (missing ? 1u : 2u));
        CHECK(r.acquisitions == (fault.fault == Fault::Configure ? 2u : 1u));
        CHECK(!r.result.validPrefix && r.integrity == ReadIntegrity::None && r.origin == ReadOrigin::Unknown);
        CHECK(!r.erasedByte && r.generation == 1);
        if (fault.fault == Fault::BridgeReset) {
            CHECK(f.port.master(f.port.context).generation != r.generation);
            TransportBounds bounds{};
            CHECK(f.driver.estimateCheck(true, false, bounds).ok());
            CHECK(f.driver.recover({f.bus.binding(), 1, {f.time.caller, bounds.jobUs}, bounds}).status().ok());
            CHECK(!f.driver.isCurrent(r.source, r.generation));
        }
    }
}

void staleEvidence() {
    // Seed workspace with a matching raw page. Frame two (the first
    // acquisition of the pair) clocks different data but drops its RX.
    Fixture warm(Fixture::Backend::DropSecond);
    CHECK(warm.read({32, 32}).status().ok());
    std::copy_n(warm.out.data() + 1, 32, warm.work.data());
    warm.trace.total = warm.trace.size = 0;
    warm.bridge.faults[0] = {firstData, Fault::Flip, 255};
    const auto stale = warm.read({34, 2}, MemoryOp::Corroborate);
    CHECK(stale.status().is(Err::ConflictingReads) && !stale.result.validPrefix);
    CHECK(stale.acquisitions == 2 && stale.result.transfer.rxBytes == 64 && warm.image.frames == 3);
    CHECK(warm.trace.events[firstData].data[31] != warm.trace.events[secondData].data[31]);

    // Losing the source at unlock withdraws the first page's credit
    // even when an earlier primary error already stopped page two.
    for (auto fault : {Fault::Partial, Fault::Flip}) {
        Fixture f;
        constexpr auto response = secondData + 2 * acquisition;
        const bool conflict = fault == Fault::Flip;
        f.bridge.faults[0] = {response, fault, conflict ? 255u : 31u};
        f.bridge.faults[1] = {conflict ? 2 + 4 * acquisition : response + 1, Fault::Replace};
        const auto r = f.read({255, 2}, MemoryOp::Corroborate);
        CHECK(r.status().is(conflict ? Err::ConflictingReads : Err::Transport));
        CHECK(r.acquisitions == (conflict ? 4u : 3u) && r.result.transfer.rxBytes == (conflict ? 128u : 127u));
        CHECK(r.source.connection == 1 && f.wire.owner.connection == 2);
        CHECK(!r.result.validPrefix && r.result.failed && !r.result.failed->offset && r.result.failed->length == 2);
        CHECK(r.origin == ReadOrigin::Unknown && r.integrity == ReadIntegrity::None);
    }
}

// Use the actual selection behind a staging token. No staging command
// or copy implementation is needed to test consumption of that selection.
void interrupted() {
    const auto* profile = resolveProfile(config.identity, config.rom);
    CHECK(profile);
    if (!profile) return;
    for (const Injection fault : {Injection{}, Injection{firstData - 1, Fault::Partial, 2},
                                  Injection{firstData, Fault::Partial, 1}, Injection{firstData, Fault::Cancel}}) {
        Fixture f;
        BusTest session;
        f.open(session, 1);
        Selection live{};
        CHECK(session.checkTarget(config.rom).ok() && session.selectRom(config.rom, live).ok());
        auto prior = live;
        CHECK(session.selected(prior));
        f.bridge.faults[0] = fault;
        const auto status = session.readFrame(*profile, live, {31, 2}, f.out.data() + 1);
        CHECK(status.ok() == (fault.fault == Fault::None));
        if (fault.event == firstData - 1) {
            // TA2 never arrived. Even if the responder kept the old
            // contents, software cannot use the old selection again.
            CHECK(f.image.staged && !f.image.frames && f.image.target == 0x123);
            CHECK(session.progress().txBytes == 12 && session.progress().phase == ProtocolPhase::Read);
        } else CHECK(!f.image.staged && f.image.target == 31 && f.image.loadedPage == 1);
        CHECK(!session.selected(prior) && session.selected(live) == status.ok());
        const auto before = f.trace.total;
        CHECK(!session.reselectRom(prior).ok() && f.trace.total == before);
        CHECK(!session.finishSession().status().ok());
    }

    Fixture f;
    BusTest session;
    f.open(session, 1);
    Selection old{};
    CHECK(session.checkTarget(config.rom).ok() && session.selectRom(config.rom, old).ok());
    bool present{};
    CHECK(session.resetLine(present).ok() && present);
    const auto before = f.trace.total;
    CHECK(session.readFrame(*profile, old, {0, 1}, f.out.data() + 1).is(Err::StaleBinding));
    CHECK(before == f.trace.total && f.image.staged && !f.image.frames);
    CHECK(session.finishSession().status().is(Err::StaleBinding));
}

void invalidPair() {
    const auto* profile = resolveProfile(config.identity, config.rom);
    CHECK(profile);
    if (!profile) return;
    for (auto extent : {Range{0, 31}, Range{1, 32}, Range{0, 64}, Range{0, 32}}) {
        Fixture f;
        BusTest session;
        f.open(session, 2);
        MemoryRead read{};
        read.source = f.source;
        std::array<std::uint8_t, 64> other{};
        auto* second = extent.offset == 0 && extent.length == 32 ? f.work.data() : other.data();
        CHECK(session.readEvidence(*profile, read, extent, f.work.data(), second).is(Err::InvalidArgument));
        CHECK(!read.acquisitions && !f.image.frames && f.trace.total == 2);
        CHECK(session.finishSession().status().is(Err::InvalidArgument));
    }
}

// Exercise the internal callers independently of public range and storage
// preflight. Even one shared byte can erase the sole differing neighbor.
void independentImages() {
    const auto* profile = resolveProfile(config.identity, config.rom);
    CHECK(profile);
    if (!profile) return;
    enum Case { Disjoint, Overlap, PastEnd, Ambiguous, Expected, Intended };
    for (auto test : {Disjoint, Overlap, PastEnd, Ambiguous, Expected, Intended}) {
        Fixture f;
        BusTest session;
        f.open(session, 2);
        f.image.bytes.fill(0xff);
        auto* first = f.work.data();
        auto* second = first + (test == Overlap ? 31 : 32);
        const Range page{test == PastEnd ? 512u : 0u, 32};
        MemoryRead read{};
        read.source = f.source;
        if (test == Ambiguous) read.source.identity.profile = ProfileId::Ds24b33Unresolved;
        if (test == Disjoint || test == Overlap) f.bridge.faults[0] = {firstData, Fault::Flip, 255};
        Status status{};
        if (test == Expected) {
            status = session.readPreimage(*profile, f.source, page, first, second, second);
        } else if (test == Intended) {
            UnitResult record{page};
            record.compare = Status::Ok();
            record.stagedBytes = 32;
            record.write = Status::Ok();
            CHECK(record.recordAttempt(AttemptKind::Ordinary, CopyState::Confirmed).ok());
            status = session.verifyUnit(*profile, f.source, record, second, first, second);
            CHECK(record.verify && record.verify->is(Err::InvalidArgument));
        } else {
            status = session.readEvidence(*profile, read, page, first, second);
        }
        const auto result = session.finishSession(status);
        if (test == Disjoint) {
            CHECK(result.status().is(Err::ConflictingReads) && result.index == 31);
            CHECK(f.image.frames == 2 && result.rxBytes == 64);
        } else {
            const auto cause = test == PastEnd ? Err::OutOfRange :
                               test == Ambiguous ? Err::UnsupportedProfile : Err::InvalidArgument;
            CHECK(status.is(cause) && result.status().is(cause));
            CHECK(!result.txBytes && !result.rxBytes && !f.image.frames && f.image.staged);
            CHECK(f.trace.total == 3 && f.trace.events[2].op == Op::Unlock);
        }
    }
}

// Read-side callers only. Supply synthetic completion metadata to the
// verification helper. Never send staging, copy or power commands.
void unitEvidence() {
    const auto* profile = resolveProfile(config.identity, config.rom);
    CHECK(profile);
    if (!profile) return;
    constexpr Unit unit{{32, 32}, 32, {39, 1}};
    enum Scenario { Stale, Conflict, Equal, Verified, Mismatch, BadPair };
    for (auto scenario : {Stale, Conflict, Equal, Verified, Mismatch, BadPair}) {
        Fixture f;
        BusTest session;
        f.open(session, 4);
        Page expected{}, before{}, comparison{}, intended{};
        for (std::uint8_t i = 0; i < 32; ++i) expected[i] = f.image.bytes[32u + i] = i;
        if (scenario == Stale) expected[31] ^= 1; // Even an equal caller byte cannot skip.
        if (scenario == Conflict) f.bridge.faults[0] = {secondData, Fault::Flip, 255};
        UnitResult record{unit.physical};
        record.compare = session.readPreimage(*profile, f.source, unit.physical, before.data(),
                                              comparison.data(), expected.data());
        CHECK(f.image.frames == 2 && session.progress().rxBytes == 64);
        if (scenario == Stale || scenario == Conflict) {
            CHECK(record.compare->is(scenario == Stale ? Err::StalePreimage : Err::ConflictingReads));
            CHECK(!record.skipped && !record.verify && !session.finishSession().status().ok());
            continue;
        }
        CHECK(record.compare->ok() && before == expected);
        std::uint8_t edit = scenario == Equal ? 7 : 0xa5;
        record.skipped = mergeUnit(before.data(), unit, &edit, intended.data());
        expected[7] = edit;
        CHECK(intended == expected && record.skipped == (scenario == Equal));
        if (record.skipped) {
            CHECK(session.finishSession().status().ok() && f.image.frames == 2 && !record.attempt);
            continue;
        }
        record.stagedBytes = 32;
        record.write = Status::Ok();
        CHECK(record.recordAttempt(AttemptKind::Ordinary, CopyState::Confirmed).ok());
        // A matching staging echo cannot replace either new F0 frame.
        f.image.scratchpad = intended;
        std::copy(intended.begin(), intended.end(), f.image.bytes.data() + 32);
        if (scenario == Mismatch) f.image.bytes[63] ^= 1;
        if (scenario == BadPair) f.bridge.faults[0] = {secondData + 2 * acquisition, Fault::Flip, 255};
        const auto verified = session.verifyUnit(*profile, f.source, record, intended.data(),
                                                 before.data(), comparison.data());
        CHECK(record.verify && record.verify->ok() == (scenario == Verified));
        if (scenario == Mismatch) CHECK(verified.is(Err::VerifyMismatch));
        if (scenario == BadPair) CHECK(verified.is(Err::ConflictingReads));
        const auto result = session.finishSession(verified);
        CHECK(result.status().ok() == (scenario == Verified));
        CHECK(f.image.frames == 4 && result.txBytes == 56 && result.rxBytes == 128);
        CHECK(f.trace.total == 3 + 4 * acquisition);
    }
}
} // namespace

int main() {
    literal({0, 1}, 0, 0);
    literal({31, 2}, 0x1f, 0);
    literal({255, 2}, 0xff, 0);
    literal({256, 1}, 0, 1);
    literal({511, 1}, 0xff, 1);
    literal({0, 512}, 0, 0);
    for (unsigned i = 0; i < 16; ++i)
        literal({32 * i, 32}, static_cast<std::uint8_t>(32 * i), i < 8 ? 0 : 1);
    slotOrder();
    silicon();
    refuse();
    controls();
    allHigh();
    paired();
    disagreement();
    incompletePair();
    staleEvidence();
    interrupted();
    invalidPair();
    independentImages();
    unitEvidence();
    return failures ? 1 : 0;
}
