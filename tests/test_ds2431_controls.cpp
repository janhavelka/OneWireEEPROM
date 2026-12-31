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

using Row = std::array<std::uint8_t, 8>;
constexpr RomId target{0x2d, 1, 2, 3, 4, 5, 6, 0x57};
constexpr Region controls{RegionKind::Control, {128, 8}};
// Rev 16 Fig. 5. All codes except 55 and AA are inert at 80-84.
constexpr Row open{0, 0xff, 0x54, 0xab, 0x5a, 0x55, 0xaa, 0x55};
constexpr Row mixed{0, 0x55, 0xaa, 0xff, 0, 0xaa, 0x12, 0x34};
// Acquire, select, then two passes of Search, reset + Match, F0/TA,
// RX and Search. Each search includes reset, command and 64 triplets.
constexpr std::size_t first = 2 + 66 + 2 + 1;
constexpr std::size_t second = first + 66 + 2 + 2 + 66;
constexpr std::size_t unlock = second + 1 + 66;

struct Fixture {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream, Power::Continuous};
    Wire& wire{bridge.wires[0]};
    Trace& trace{bridge.trace};
    Transport port{bridge.port(0)};
    CopyCircuit circuit{syntheticCircuit(port.line)};
    LineEnvelope line{};
    ClaimSlot slot;
    Bus bus;
    Driver driver;
    ReadImage image{};
    MemoryRequest request{};
    MemoryGrant grant{};
    ControlCheck history{};
    Row scratch{};

    explicit Fixture(Row row = open, ProfileId id = ProfileId::Ds2431A2Plus) {
        const Config config{target, {id, 19}, {7, id, 2800, 5250, -40, 85}, true, 3, clientSelection};
        // Allow passive D027 planning on this simulated route.
        circuit.switched = false;
        circuit.sourceUa = 2500;
        circuit.peerUa = 800;
        circuit.sourceMinMv = 3400;
        circuit.sourceMaxMv = 5250;
        circuit.releaseUs = 12520;
        line = copyLine(circuit, false);
        port.envelope = &line;
        port.circuit = &circuit;
        port.supply = CopySupply{2500, 2800, 5250, 0, 12510};
        port.callbackUs = 50000;
        image.controls = row;
        wire.devices[0] = {target, true};
        wire.devices[0].image = &image;
        wire.devices[1] = {{0x23, 1, 2, 3, 4, 5, 6, 0x28}, true};
        wire.owner.exclusiveRom = target;
        CHECK(bus.bind({port, &slot, 1, false, clientSelection}).ok());
        TransportBounds init{};
        CHECK(bus.estimateSearch(1, false, init).ok());
        CHECK(driver.begin(bus, config, {bus.binding(), 1, {time.caller, init.jobUs}, init}).status().ok());
        const MemorySource source{bus.binding(), port.line, 1, target, config.identity, config.window, 27};
        request = {source, MemoryOp::ReadControls, controls, {0, 8}};
        grant = {source, MemoryOp::ReadControls, controls};
        history = {source, driver.getSettings().generation, row, {0, 128}};
        trace.size = trace.total = 0;
    }

    BusRequest job() const {
        MemoryPlan plan{};
        CHECK(planMemory(request, plan).ok());
        CHECK(plan.workspaceBytes == 8 && plan.acquisitions == 2 && !plan.copies);
        return {bus.binding(), 1, {time.caller, plan.bounds.jobUs}, plan.bounds};
    }

    ControlRead inspect() { return driver.readControls(job(), request, grant, scratch, &history); }

    ~Fixture() {
        CHECK(!upstream.lease && !port.master(port.context).lease);
        CHECK(driver.end().ok() && bus.end().ok());
    }
};

void inspectionEvidence() {
    // Unlike an ordinary read, control inspection has no empty success.
    const ControlRead empty{};
    CHECK(empty.status().is(Err::Protocol) && !empty.editStatus.ok());

    Fixture f(mixed);
    const auto row = f.inspect();
    CHECK(row.status().ok() && row.refreshPossible(1));
    const auto reject = [&](auto change) {
        auto incomplete = row;
        change(incomplete.read);
        CHECK(incomplete.status().is(Err::Protocol) && !incomplete.refreshPossible(1));
    };
    reject([](auto& r) { r.physical.offset = 0; });
    reject([](auto& r) { r.physical.length = 7; });
    reject([](auto& r) { r.result.requested = r.result.validPrefix = 7; });
    reject([](auto& r) { r.acquisitions = 1; });
    reject([](auto& r) { r.result.transfer.rxBytes = 8; });
    reject([](auto& r) { r.origin = ReadOrigin::Unknown; });
    reject([](auto& r) { r.integrity = ReadIntegrity::None; });
}

void literal() {
    Fixture f;
    const auto row = f.inspect();
    CHECK(row.status().ok() && row.raw == open && row.editStatus.ok());
    CHECK(row.field == UserField::UserBytes && row.userWritable && !row.copyLocked);
    CHECK(row.ordinary.offset == 0 && row.ordinary.length == 128);
    for (auto page : row.pages) CHECK(page == Protection::Open);
    const auto& read = row.read;
    CHECK(read.acquisitions == 2 && read.origin == ReadOrigin::Targeted);
    CHECK(read.integrity == ReadIntegrity::Corroborated && read.result.validPrefix == 8);
    CHECK(read.extent.offset == 128 && read.extent.length == 8);
    CHECK(read.result.transfer.txBytes == 28 && read.result.transfer.rxBytes == 16);
    CHECK(f.driver.isCurrent(read.source, read.generation) && f.driver.getSettings().totalSuccess == 2);
    CHECK(f.trace.total == unlock + 1 && f.image.frames == 2);
    const auto& events = f.trace.events;
    CHECK(events[0].op == Op::Acquire && events[1].op == Op::Select);
    for (auto i : {first, second}) {
        const auto& match = events[i - 2];
        CHECK(events[i - 3].op == Op::Reset && match.op == Op::Write && match.transferred == 9);
        CHECK(match.data[0] == 0x55 && std::equal(target.begin(), target.end(), match.data.begin() + 1));
        const auto& header = events[i - 1];
        CHECK(header.op == Op::Write && header.transferred == 3 && header.data[0] == 0xf0);
        CHECK(header.data[1] == 0x80 && header.data[2] == 0);
        CHECK(events[i].op == Op::Read && events[i].transferred == 8);
        CHECK(std::equal(open.begin(), open.end(), events[i].data.begin()));
        for (auto start : {i - 69, i + 1}) {
            CHECK(events[start].op == Op::Reset && events[start + 1].op == Op::Write);
            CHECK(events[start + 1].transferred == 1 && events[start + 1].data[0] == 0xf0);
        }
    }
    // The four search bytes, two Matches and two headers exhaust all TX.
    // In particular neither 55 was Copy and there was no scratchpad traffic.
}

void permissions() {
    for (std::size_t page = 0; page < 4; ++page) {
        auto bytes = open;
        bytes[page] = 0x55;
        Fixture f(bytes);
        auto row = f.inspect();
        CHECK(row.status().ok() && row.editStatus.is(Err::Protected));
        CHECK(row.pages[page] == Protection::Protected && row.refreshPossible(page));
        CHECK(!row.refreshPossible(4));
        f.history.ordinary = {page * 32 + 31, 1};
        CHECK(f.inspect().editStatus.is(Err::Protected));
        f.history.ordinary = {page == 0 ? 32u : 0u, 32};
        CHECK(f.inspect().editStatus.ok());
    }
    Fixture f(mixed, ProfileId::Ds2431A1);
    f.history.ordinary = {31, 2};
    const auto row = f.inspect();
    CHECK(row.status().ok() && row.editStatus.is(Err::Protected) && row.editStatus.detail == 1);
    CHECK(row.field == UserField::ManufacturerId && !row.userWritable && row.raw == mixed);
    CHECK(row.refreshPossible(1) && !row.refreshPossible(2) && row.pages[2] == Protection::Emulated);
    f.history.ordinary = {64, 32};
    CHECK(f.inspect().editStatus.is(Err::Protected));
    for (auto lock : {0x55, 0xaa}) {
        auto bytes = open;
        bytes[0] = 0x55;
        bytes[4] = static_cast<std::uint8_t>(lock);
        Fixture locked(bytes);
        const auto snapshot = locked.inspect();
        CHECK(snapshot.status().ok() && snapshot.copyLocked && !snapshot.userWritable);
        CHECK(!snapshot.refreshPossible(0) && snapshot.editStatus.is(Err::Protected));
        locked.history.ordinary = {32, 96};
        CHECK(locked.inspect().editStatus.ok());
    }
    auto bad = open;
    bad[5] = 0xff;
    Fixture unknown(bad);
    const auto invalid = unknown.inspect();
    CHECK(invalid.status().ok() && invalid.raw == bad && invalid.field == UserField::Unknown);
    CHECK(!invalid.userWritable && invalid.editStatus.is(Err::Protected));
    Fixture unmarked(open, ProfileId::Ds2431Unmarked);
    const auto inspection = unmarked.inspect();
    CHECK(inspection.status().ok() && inspection.editStatus.is(Err::UnsupportedProfile));
}

void noPreparation() {
    Fixture f;
    f.image.bytes.fill(0xff);
    CHECK(f.inspect().editStatus.ok());
    const auto& source = f.request.source;
    const Region page{RegionKind::Ordinary, {32, 32}};
    const MemoryRequest read{source, MemoryOp::Corroborate, page, {0, 32}};
    MemoryPlan plan{};
    CHECK(planMemory(read, plan).ok());
    Preparation history{};
    history.source = source;
    history.page = page.physical;
    std::array<std::uint8_t, 16> work{};
    const auto data = f.driver.read({f.bus.binding(), 1, {f.time.caller, plan.bounds.jobUs}, plan.bounds},
        read, {source, read.operation, page}, {history.verified.data(), 32, work.data(), work.size()});
    CHECK(data.status().ok() && data.acquisitions == 8 && !data.erasedByte);
    for (auto byte : history.verified) CHECK(byte == 0xff);
    history.transfer = data.result.transfer;
    const MemoryRequest activate{source, MemoryOp::Activate, controls, {1, 1}};
    CHECK(planMemory(activate, plan).ok());
    CHECK(checkPreparation(activate, history).is(Err::Protected));
    CHECK(f.image.frames == 10);
}

void stale() {
    Fixture f;
    const auto view = f.driver.readControls(f.job(), f.request, f.grant, f.scratch);
    CHECK(view.status().ok() && !view.editStatus.ok());
    CHECK(f.inspect().editStatus.ok());
    f.image.controls[7] ^= 1;
    CHECK(f.inspect().editStatus.is(Err::StalePreimage) && f.image.frames == 6);
    f.image.controls = open;
    ++f.history.generation;
    CHECK(f.inspect().editStatus.is(Err::StaleBinding));
    --f.history.generation;
    ++f.history.source.connection;
    CHECK(f.inspect().editStatus.is(Err::StaleBinding));
    f.history.source = f.request.source;
    ++f.history.source.content;
    CHECK(f.inspect().editStatus.is(Err::StaleBinding));
    f.history.source.content = f.grant.source.content = f.request.source.content = 0;
    CHECK(f.inspect().editStatus.is(Err::StaleBinding));
    f.history.source.content = f.grant.source.content = f.request.source.content = 28;
    for (Range span : {Range{}, Range{127, 2}, Range{SIZE_MAX, 1}, Range{1, SIZE_MAX}}) {
        f.history.ordinary = span;
        CHECK(!f.inspect().editStatus.ok());
    }
}

void refuse() {
    Fixture f;
    auto job = f.job();
    auto request = f.request;
    const auto reject = [&](Err err) {
        const auto row = f.driver.readControls(job, request, f.grant, f.scratch, &f.history);
        CHECK(row.status().is(err) && !row.editStatus.ok() && row.field == UserField::Unknown);
        CHECK(!f.trace.total && !f.image.frames);
    };
    --job.deadline.budgetUs;
    reject(Err::Timeout);
    ++job.deadline.budgetUs;
    for (auto id : {ProfileId::Unknown, ProfileId::Ds28e07, ProfileId::Ds2431Automotive}) {
        request.source.identity.profile = id;
        reject(Err::UnsupportedProfile);
    }
    request = f.request;
    request.source.identity.provenance = 0;
    reject(Err::UnsupportedProfile);
    request = f.request;
    request.region.physical.offset = 136;
    reject(Err::OutOfRange);
    request = f.request;
    request.span.length = 7;
    reject(Err::InvalidArgument);
    request = f.request;
    request.operation = MemoryOp::Read;
    request.region = {RegionKind::Ordinary, {0, 128}};
    reject(Err::UnsupportedProfile);
    request = f.request;
    f.grant.allowed.physical.length = 7;
    reject(Err::Protected);
    f.grant = {request.source, request.operation, controls};
    ++f.wire.owner.connection;
    reject(Err::StaleBinding);
}

void aliases() {
    Fixture f;
    f.history.expected[0] = 0x55;
    for (auto* alias : {&f.history.expected, &f.history.source.rom, &f.grant.source.rom,
                        &f.request.source.rom}) {
        const auto row = f.driver.readControls(f.job(), f.request, f.grant, *alias, &f.history);
        CHECK(!row.editStatus.ok() && row.status().is(Err::InvalidArgument));
        CHECK(!f.trace.total && !f.image.frames && f.history.expected[0] == 0x55);
    }
}

void cleanup() {
    for (auto cause : {Err::Transport, Err::StaleBinding, Err::Protected}) {
        Fixture f;
        f.bridge.faults[0] = {unlock, Fault::Fail, 0, cause};
        const auto row = f.inspect();
        const auto& result = row.read.result;
        CHECK(result.transfer.primary.ok() && row.status().is(cause) && !row.editStatus.ok());
        CHECK(row.field == UserField::Unknown && !row.userWritable);
        if (cause == Err::Transport) {
            CHECK(result.validPrefix == 8 && row.raw == open);
        } else {
            CHECK(!result.validPrefix && row.raw == Row{});
        }
        TransportBounds bounds{};
        CHECK(f.driver.estimateCheck(true, false, bounds).ok());
        CHECK(f.driver.recover({f.bus.binding(), 1, {f.time.caller, bounds.jobUs}, bounds}).status().ok());
    }
}

void unreliable() {
    for (auto event : {first, second}) {
        for (std::size_t bit = 0; bit < 64; ++bit) {
            Fixture f;
            f.bridge.faults[0] = {event, Fault::Flip, bit};
            const auto row = f.inspect();
            CHECK(row.status().is(Err::ConflictingReads) && !row.editStatus.ok());
            CHECK(!row.read.result.validPrefix && row.read.result.transfer.index == bit / 8);
            CHECK(f.image.frames == 2 && f.trace.total == unlock + 1);
        }
        for (std::size_t count = 0; count < 8; ++count) {
            Fixture f;
            f.scratch = open;
            f.bridge.faults[0] = {event, Fault::Partial, count};
            const auto row = f.inspect();
            CHECK(!row.status().ok() && !row.editStatus.ok() && !row.read.result.validPrefix);
            CHECK(row.read.result.transfer.rxBytes == count + (event == second ? 8u : 0u));
        }
    }
    Fixture gone;
    gone.bridge.faults[0] = {second + 1, Fault::Remove, 0};
    const auto row = gone.inspect();
    CHECK(row.read.result.transfer.rxBytes == 16 && row.read.acquisitions == 1);
    CHECK(row.status().is(Err::NoDevice) && !row.editStatus.ok() && !row.read.result.validPrefix);
    CHECK(gone.trace.events[second + 1].reply.sample == true);
    for (auto fault : {Fault::Replace, Fault::WithdrawAssurance, Fault::Cancel}) {
        Fixture f;
        f.bridge.faults[0] = {unlock, fault};
        const auto late = f.inspect();
        CHECK(!late.status().ok() && !late.editStatus.ok() && late.field == UserField::Unknown);
        CHECK(late.read.acquisitions == 2 && late.read.result.transfer.rxBytes == 16);
    }
}
} // namespace

int main() {
    inspectionEvidence();
    literal();
    permissions();
    noPreparation();
    stale();
    refuse();
    cleanup();
    aliases();
    unreliable();
    return failures ? 1 : 0;
}
