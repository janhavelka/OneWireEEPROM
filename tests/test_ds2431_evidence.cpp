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

constexpr Config config{{0x2d, 1, 2, 3, 4, 5, 6, 0x57}, {ProfileId::Ds2431A2Plus, 17},
                        {7, ProfileId::Ds2431A2Plus, 2800, 5250, -40, 85}, true, 3, clientSelection};
constexpr Region partition{RegionKind::Ordinary, {32, 16}};

// DS2431 Rev 16 pp. 11–12 and 21, plus D034. With block and triplet
// callbacks each search costs reset + F0 + 64 choices. Match costs reset
// + one block. The F0 address block and eight-byte reply precede a fresh
// closing search. Acquire and route selection occur only once per job.
constexpr std::size_t acquisition = 66 + 2 + 2 + 66;
constexpr std::size_t firstData = 2 + 66 + 2 + 1;
constexpr std::size_t secondData = firstData + acquisition;

struct Fixture {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream};
    Wire& wire{bridge.wires[0]};
    Trace& trace{bridge.trace};
    Transport port{bridge.port(0)};
    LineEnvelope line{searchLine(port)};
    ReadImage image{};
    ClaimSlot slot;
    Bus bus;
    Driver driver;
    MemoryRequest request{};
    MemoryGrant grant{};
    std::array<std::uint8_t, 4> out{0xaa, 0xbb, 0xcc, 0xdd};
    std::array<std::uint8_t, 16> work{};
    ReadBuffer buffer{out.data() + 1, 2, work.data(), work.size()};

    explicit Fixture(bool staleReply = false) {
        port.callbackUs = 50000;
        port.envelope = &line;
        if (staleReply) {
            // A broken backend reports the right count and clocks the
            // response but leaves the destination of frame two untouched.
            static const auto receive = port.readBlock;
            port.readBlock = [](void* context, const Dispatch& d, std::uint8_t* dst, std::size_t n) {
                const auto& fake = *static_cast<const FakeBus*>(d.line.master);
                std::array<std::uint8_t, 8> dropped{};
                if (fake.wires[0].devices[0].image->frames == 2 && n == dropped.size())
                    dst = dropped.data();
                return receive(context, d, dst, n);
            };
        }
        // Stage 3 image P at 0020h. The third response, if requested,
        // would still match the original even after a transient bit flip.
        for (std::uint8_t i = 0; i < 32; ++i) image.bytes[32u + i] = i;
        wire.devices[0] = {config.rom, true};
        wire.devices[0].image = &image;
        wire.owner.exclusiveRom = config.rom;
        CHECK(bus.bind({port, &slot, 1, false, clientSelection}).ok());
        TransportBounds bounds{};
        CHECK(bus.estimateSearch(1, false, bounds).ok());
        CHECK(driver.begin(bus, config, {bus.binding(), 1, {time.caller, bounds.jobUs}, bounds}).status().ok());
        const MemorySource source{bus.binding(), port.line, 1, config.rom, config.identity, config.window, 19};
        request = {source, MemoryOp::Corroborate, partition, {2, 2}};
        grant = {source, request.operation, partition};
        trace.total = trace.size = 0;
    }

    BusRequest job() const {
        MemoryPlan plan{};
        CHECK(planMemory(request, plan).ok());
        CHECK(plan.workspaceBytes == 16);
        return {bus.binding(), 1, {time.caller, plan.bounds.jobUs}, plan.bounds};
    }

    MemoryRead read() { return driver.read(job(), request, grant, buffer); }

    ~Fixture() {
        CHECK(!upstream.lease && !port.master(port.context).lease);
        CHECK(out.front() == 0xaa && out.back() == 0xdd);
        CHECK(driver.end().ok() && bus.end().ok());
    }
};

void paired() {
    Fixture f;
    f.grant.allowed.physical.length = 8;
    const auto read = f.read();
    const auto& result = read.result;
    CHECK(read.status().ok() && result.requested == 2 && result.validPrefix == 2 && !result.failed);
    CHECK(result.transfer.txBytes == 28 && result.transfer.rxBytes == 16);
    CHECK(result.transfer.cleanup && result.transfer.cleanup->ok());
    CHECK(read.physical.offset == 34 && read.physical.length == 2);
    CHECK(read.extent.offset == 32 && read.extent.length == 8);
    CHECK(read.acquisitions == 2 && read.origin == ReadOrigin::Targeted);
    CHECK(read.integrity == ReadIntegrity::Corroborated && !read.erasedByte);
    CHECK(read.source.content == 19 && f.driver.isCurrent(read.source, read.generation));
    CHECK(f.out[1] == 2 && f.out[2] == 3);
    CHECK(f.driver.getSettings().totalSuccess == 2); // Initialization and one public read.

    CHECK(f.image.frames == 2 && f.trace.total == 2 + 2 * acquisition + 1);
    const auto& events = f.trace.events;
    CHECK(events[0].op == Op::Acquire && events[1].op == Op::Select);
    for (const auto i : {firstData, secondData}) {
        CHECK(events[i - 3].op == Op::Reset);
        const auto& match = events[i - 2];
        CHECK(match.op == Op::Write && match.transferred == 9 && match.data[0] == 0x55);
        CHECK(std::equal(config.rom.begin(), config.rom.end(), match.data.begin() + 1));
        const auto& command = events[i - 1];
        CHECK(command.op == Op::Write && command.transferred == 3);
        CHECK(command.data[0] == 0xf0 && command.data[1] == 0x20 && command.data[2] == 0);
        CHECK(events[i].op == Op::Read && events[i].transferred == 8);
        for (const auto start : {i - 69, i + 1}) {
            CHECK(events[start].op == Op::Reset && events[start + 1].op == Op::Write);
            CHECK(events[start + 1].transferred == 1 && events[start + 1].data[0] == 0xf0);
        }
    }
}

void allHigh() {
    Fixture f;
    std::array<std::uint8_t, 128> output{};
    f.image.bytes.fill(0xff);
    f.request.span = f.request.region.physical = f.grant.allowed.physical = {0, 128};
    f.buffer.data = output.data();
    f.buffer.capacity = output.size();
    const auto read = f.read();
    CHECK(read.status().ok() && read.result.validPrefix == 128 && output == f.image.bytes);
    CHECK(read.acquisitions == 32 && read.result.transfer.rxBytes == 256);
    CHECK(read.origin == ReadOrigin::Targeted && read.integrity == ReadIntegrity::Corroborated);
    CHECK(!read.erasedByte && f.image.frames == 32 && f.trace.total == 2 + 32 * acquisition + 1);
}

void refuse() {
    Fixture f;
    auto job = f.job();
    const auto before = f.driver.getSettings();
    const auto rejected = [&](Err cause) {
        const auto read = f.driver.read(job, f.request, f.grant, f.buffer);
        CHECK(read.status().is(cause) && !read.result.validPrefix && !read.acquisitions);
        CHECK(!f.trace.total && !f.image.frames);
    };
    // Both requested bytes are covered, but the last neighbor is not.
    f.grant.allowed.physical.length = 7;
    rejected(Err::Protected);
    f.grant.allowed = partition;
    f.grant.operation = MemoryOp::Read;
    rejected(Err::Protected);
    f.grant.operation = MemoryOp::Corroborate;
    --job.deadline.budgetUs; // Even if a single acquisition would fit.
    rejected(Err::Timeout);
    ++job.deadline.budgetUs;
    f.request.region.physical.length = 7;
    rejected(Err::Protected);
    f.request.region = partition;
    f.wire.owner.exclusiveRom.reset();
    rejected(Err::Protected);
    f.wire.owner.exclusiveRom = config.rom;
    f.buffer.workspaceBytes = 15;
    rejected(Err::BufferTooSmall);
    f.buffer.workspaceBytes = 16;
    f.buffer.data = f.work.data() + 7;
    rejected(Err::InvalidArgument);
    const auto after = f.driver.getSettings();
    CHECK(after.totalSuccess == before.totalSuccess && !after.totalFailures && f.driver.isOnline());
}

void staleBuffer() {
    for (std::size_t count = 0; count <= 8; ++count) {
        Fixture f(count == 8);
        // Both workspace halves already hold the same eight bytes. No
        // amount of agreement can complete a missing or partial response.
        std::copy_n(f.image.bytes.data() + 32, 8, f.work.data());
        std::copy_n(f.image.bytes.data() + 32, 8, f.work.data() + 8);
        if (count < 8) f.bridge.faults[0] = {secondData, Fault::Partial, count};
        const auto read = f.read();
        const auto& result = read.result;
        CHECK(!result.validPrefix && result.transfer.rxBytes == 8 + count);
        CHECK(read.integrity == ReadIntegrity::None);
        CHECK(result.failed && !result.failed->offset && result.failed->length == 2);
        CHECK(f.image.frames == 2);
        if (count == 8) {
            CHECK(read.status().is(Err::ConflictingReads) && read.acquisitions == 2);
            CHECK(f.trace.total == 2 + 2 * acquisition + 1);
        } else {
            CHECK(read.status().is(Err::Transport) && read.status().detail == -7);
            CHECK(read.acquisitions == 1 && f.trace.total == secondData + 2);
            CHECK(f.trace.events[secondData + 1].op == Op::Unlock);
        }
    }
}

void staleFirst() {
    Fixture f(true);
    // Warm cache, then drop the first response of this pair. It differs
    // from the cache and from the next physical response.
    f.image.frames = 1;
    std::copy_n(f.image.bytes.data() + 32, 8, f.work.data());
    f.bridge.faults[0] = {firstData, Fault::Flip, 0};
    const auto read = f.read();
    CHECK(f.trace.events[firstData].data[0] == 1 && f.trace.events[secondData].data[0] == 0);
    CHECK(read.status().is(Err::ConflictingReads) && read.acquisitions == 2);
    CHECK(!read.result.validPrefix && read.integrity == ReadIntegrity::None);
}

void staleAfterFailure() {
    // Cleanup observes source loss after an independent primary error.
    // The first row no longer describes the current owner or generation.
    for (auto loss : {Fault::Replace, Fault::Configure, Fault::Revoke,
                      Fault::WithdrawAssurance, Fault::BridgeReset}) {
        for (auto failure : {Fault::Flip, Fault::Partial, Fault::Cancel}) {
            Fixture f;
            f.request.span = {7, 2};
            const auto response = secondData + 2 * acquisition;
            const auto conflict = failure == Fault::Flip;
            f.bridge.faults[0] = {response, failure, conflict ? 63u : 1u};
            f.bridge.faults[1] = {conflict ? 2 + 4 * acquisition : response + 1, loss};
            const auto read = f.read();
            const auto& result = read.result;
            CHECK(read.status().is(conflict ? Err::ConflictingReads :
                  failure == Fault::Partial ? Err::Transport : Err::Cancelled));
            CHECK(result.transfer.cleanup && result.transfer.cleanup->ok() == (loss != Fault::BridgeReset));
            if (loss == Fault::BridgeReset) {
                f.wire.owner.cancelled = false;
                TransportBounds bounds{};
                CHECK(f.driver.estimateCheck(true, false, bounds).ok());
                CHECK(f.driver.recover({f.bus.binding(), 1, {f.time.caller, bounds.jobUs}, bounds}).status().ok());
            }
            CHECK(result.transfer.rxBytes == (failure == Fault::Partial ? 25u : 32u));
            CHECK(!result.validPrefix && result.failed && !result.failed->offset && result.failed->length == 2);
            CHECK(read.origin == ReadOrigin::Unknown && read.integrity == ReadIntegrity::None);
        }
    }
}

void disagreement() {
    // Compare every bit, including all six bytes outside the requested
    // slice. The real image remains available for a forbidden third read.
    for (std::size_t bit = 0; bit < 64; ++bit) {
        Fixture f;
        f.bridge.faults[0] = {secondData, Fault::Flip, bit};
        const auto read = f.read();
        CHECK(read.status().is(Err::ConflictingReads) && read.acquisitions == 2);
        CHECK(read.origin == ReadOrigin::Targeted && read.integrity == ReadIntegrity::None);
        CHECK(!read.result.validPrefix && read.result.transfer.rxBytes == 16);
        const auto byte = bit / 8;
        const auto first = f.trace.events[firstData].data[byte];
        const auto second = f.trace.events[secondData].data[byte];
        CHECK(first == f.image.bytes[32 + byte] && second == (first ^ (1u << (bit % 8))));
        CHECK(f.image.frames == 2 && f.trace.total == 2 + 2 * acquisition + 1);
        CHECK(f.driver.getSettings().totalFailures == 1);
    }
}

void lostAuthority() {
    // A malformed fourth frame reports an impossible count and loss of
    // authority. The protocol error must also invalidate the first row.
    for (auto cause : {Err::Protected, Err::StaleBinding}) {
        Fixture changed;
        changed.request.span = {7, 2};
        changed.bridge.faults[0] = {secondData + 2 * acquisition, Fault::Excess, 0, cause};
        const auto read = changed.read();
        CHECK(read.status().is(Err::Protocol) && read.acquisitions == 3);
        CHECK(!read.result.validPrefix && read.integrity == ReadIntegrity::None);
    }

    // Revoke assurance on the second opening reset. A full valid first
    // acquisition and unchanged generations cannot admit another frame.
    Fixture f;
    f.bridge.faults[0] = {2 + acquisition, Fault::WithdrawAssurance};
    const auto read = f.read();
    CHECK(read.status().is(Err::Protected) && !read.result.validPrefix);
    CHECK(read.acquisitions == 1 && read.result.transfer.rxBytes == 8);
    CHECK(f.image.frames == 1 && f.trace.total == 2 + acquisition + 2);
    CHECK(f.trace.events[2 + acquisition].op == Op::Reset);
    CHECK(f.trace.events[3 + acquisition].op == Op::Unlock);
}

void lostClosingSearch() {
    Fixture f;
    // This final triplet is beyond the retained trace. The injection
    // and total counter cover the entire call even when storage fills.
    f.bridge.faults[0] = {2 + 2 * acquisition - 1, Fault::Fail};
    const auto read = f.read();
    CHECK(read.status().is(Err::Transport) && !read.result.validPrefix);
    CHECK(read.result.transfer.rxBytes == 16 && read.acquisitions == 1);
    CHECK(read.origin == ReadOrigin::Unknown && read.integrity == ReadIntegrity::None);
    CHECK(f.image.frames == 2 && f.trace.total == 2 + 2 * acquisition + 1);
}

void crossing(bool corrupt) {
    Fixture f;
    f.request.span = {7, 2};
    if (corrupt) f.bridge.faults[0] = {secondData + 2 * acquisition, Fault::Flip, 63};
    const auto read = f.read();
    CHECK(read.extent.offset == 32 && read.extent.length == 16);
    CHECK(read.acquisitions == 4 && read.result.transfer.rxBytes == 32);
    CHECK(read.result.transfer.txBytes == 56 && f.image.frames == 4);
    CHECK(f.trace.total == 2 + 4 * acquisition + 1);
    CHECK(f.out[1] == 7 && read.integrity == ReadIntegrity::Corroborated);
    if (corrupt) {
        CHECK(read.status().is(Err::ConflictingReads) && read.result.validPrefix == 1);
        CHECK(read.result.failed && read.result.failed->offset == 1 && read.result.failed->length == 1);
    } else {
        CHECK(read.status().ok() && read.result.validPrefix == 2 && f.out[2] == 8);
    }
}
} // namespace

int main() {
    paired();
    allHigh();
    refuse();
    staleBuffer();
    staleFirst();
    staleAfterFailure();
    disagreement();
    lostAuthority();
    lostClosingSearch();
    crossing(false);
    crossing(true);
    return failures ? 1 : 0;
}
