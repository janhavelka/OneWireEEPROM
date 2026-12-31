// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/OneWireEEPROM.h>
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

constexpr Config row{{0x2d, 1, 2, 3, 4, 5, 6, 0x57}, {ProfileId::Ds2431A2Plus, 17},
                     {7, ProfileId::Ds2431A2Plus, 2800, 5250, -40, 85}, true, 3, clientSelection};
constexpr Config page{{0x23, 1, 2, 3, 4, 5, 6, 0x28}, {ProfileId::Ds24b33, 23},
                      {7, ProfileId::Ds24b33, 2800, 5250, -40, 85}, true, 3, clientSelection};

// Stage 3 D and B. One F0 frame across two one-byte blocks.
// Compare the independently counted callbacks with the estimate.
struct Fixture {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream};
    Wire& wire{bridge.wires[0]};
    Trace& trace{bridge.trace};
    Transport port{bridge.port(0)};
    LineEnvelope line{searchLine(port)};
    ReadImage image{};
    Ds24b33Image pages{};
    ClaimSlot slot;
    Bus bus;
    Driver driver;
    MemoryRequest request{};
    MemoryGrant grant{};
    BusRequest job{};
    std::uint8_t bytes[2]{};
    char key{};
    unsigned finalQueries{};
    bool changeOnFinish{}, loseLease{};

    Fixture(bool borrowed, bool usePage) {
        const auto& config = usePage ? page : row;
        const Region data{RegionKind::Ordinary, {0, usePage ? 512u : 128u}};
        const auto start = usePage ? 31u : 7u;
        wire.devices[0] = {config.rom, true};
        if (usePage) wire.devices[0].ds24b33 = &pages;
        else wire.devices[0].image = &image;
        auto* memory = usePage ? pages.bytes.data() : image.bytes.data();
        memory[start] = 0x75;
        memory[start + 1] = 0xac;
        wire.owner.exclusiveRom = config.rom;
        port.envelope = &line;
        port.callbackUs = 50000;
        port.maxRxBytes = 1;
        port.ownerContext = this;
        port.owner = [](void* context) {
            auto& f = *static_cast<Fixture*>(context);
            f.time.advance(1);
            ++f.trace.owners;
            // Last triplet post-check succeeds. Simulate a change at borrowed finish.
            if (f.trace.total == 139 && ++f.finalQueries == 2) {
                if (f.changeOnFinish) ++f.wire.owner.connection;
                if (f.loseLease) f.release();
            }
            return f.wire.owner;
        };
        CHECK(bus.bind({port, &slot, 1, false, clientSelection}).ok());
        TransportBounds init{};
        CHECK(bus.estimateSearch(1, false, init).ok());
        CHECK(driver.begin(bus, config, {bus.binding(), 1, {time.caller, init.jobUs}, init}).status().ok());
        trace.total = trace.size = 0;
        const MemorySource source{bus.binding(), port.line, 1, config.rom, config.identity, config.window};
        request = {source, MemoryOp::Read, data, {start, 2}, borrowed};
        grant = {source, MemoryOp::Read, data};
        MemoryPlan plan{};
        CHECK(planMemory(request, plan).ok());
        CHECK(plan.acquisitions == 1 && !plan.workspaceBytes && plan.commandsPerCall == 137);
        CHECK(plan.bounds.jobUs == (borrowed ? 139u : 140u) * port.callbackUs);
        time.caller = UINT32_MAX - 100;
        job = {bus.binding(), 1, {time.caller, plan.bounds.jobUs}, plan.bounds};
        if (borrowed) {
            job.deadline.budgetUs += 3 * port.callbackUs;
            const Dispatch take{port.line, &key, ProtocolPhase::Select, 50, 10};
            CHECK(port.acquire(port.context, take).status.ok());
            CHECK(port.select(port.context, take).status.ok());
            job.lease = BorrowedLease{&key, job.binding, 1, 1, job.deadline};
        }
    }

    MemoryRead run() {
        return driver.read(job, request, grant, {bytes, sizeof bytes});
    }

    std::size_t frames() const { return pages.frames + image.frames; }

    void release() {
        const auto count = trace.total;
        CHECK(port.master(port.context).lease == &key);
        const Dispatch drop{port.line, &key, ProtocolPhase::Cleanup, 5, 5};
        CHECK(port.unlock(port.context, drop).status.ok());
        CHECK(trace.total == count + 1 && trace.events[count].op == Op::Unlock);
    }

    ~Fixture() {
        CHECK(!upstream.lease && !port.master(port.context).lease && trace.size == trace.total);
        CHECK(driver.end().ok() && bus.end().ok());
    }
};

void borrowed(bool usePage) {
    Fixture f(true, usePage);
    const auto owners = f.trace.owners;
    const auto read = f.run();
    CHECK(read.status().ok() && !read.result.transfer.cleanup && read.acquisitions == 1);
    CHECK(read.result.validPrefix == 2 && read.result.transfer.rxBytes == 2);
    CHECK(read.result.transfer.txBytes == 14 && f.bytes[0] == 0x75 && f.bytes[1] == 0xac);
    CHECK(f.trace.total == 139 && f.frames() == 1);
    CHECK(f.trace.owners == owners + 2 * 137 + 2);
    const auto& events = f.trace.events;
    for (std::size_t i = 2; i < 139; ++i) {
        CHECK(events[i].channel == 0 && events[i].leaseBefore == &f.key && events[i].leaseAfter == &f.key);
        const auto op = i == 2 || i == 68 || i == 73 ? Op::Reset :
                        i == 3 || i == 69 || i == 70 || i == 74 ? Op::Write :
                        i == 71 || i == 72 ? Op::Read : Op::Triplet;
        CHECK(events[i].op == op);
    }
    for (auto index : {3u, 74u})
        CHECK(events[index].transferred == 1 && events[index].data[0] == 0xf0);
    CHECK(events[69].transferred == 9 && events[69].data[0] == 0x55);
    CHECK(events[70].transferred == 3 && events[70].data[0] == 0xf0 &&
          events[70].data[1] == (usePage ? 31 : 7) && !events[70].data[2]);
    CHECK(events[71].transferred == 1 && events[72].transferred == 1);
    f.release();
}

void failure(bool usePage) {
    for (auto when : {72u, 73u, 138u, 139u}) {
        Fixture f(true, usePage);
        if (when == 139) f.changeOnFinish = true;
        else f.bridge.faults[0] = {when, when == 72 ? Fault::Partial : Fault::Fail};
        const auto read = f.run();
        const auto& r = read.result;
        CHECK(read.status().is(when == 139 ? Err::StaleBinding : Err::Transport));
        CHECK(r.transfer.rxBytes == (when == 72 ? 1u : 2u));
        CHECK(!r.validPrefix && r.failed && !r.failed->offset && r.failed->length == 2);
        CHECK(read.origin == ReadOrigin::Unknown && f.frames() == 1);
        if (usePage) CHECK(f.pages.loadedPage == 1 && f.pages.scratchpad[0] == 0xac);
        CHECK(f.trace.total == (when == 139 ? 139u : when + 1) && !r.transfer.cleanup);
        if (when == 72) CHECK(r.transfer.index == 1 && r.transfer.phase == ProtocolPhase::Read);
        f.release();
    }
}

void cleanup(bool usePage, Err cause, Fault fault) {
    Fixture f(false, usePage);
    f.bridge.faults[0] = {139, fault, 0, cause};
    const auto read = f.run();
    const auto& r = read.result;
    const auto expected = fault == Fault::Excess ? Err::Protocol : cause;
    CHECK(r.transfer.primary.ok() && r.transfer.cleanup && r.transfer.cleanup->is(expected));
    CHECK(read.status().is(expected) && r.transfer.rxBytes == 2);
    if (cause == Err::Transport) {
        CHECK(r.validPrefix == 2 && read.origin == ReadOrigin::Targeted);
    } else {
        CHECK(!r.validPrefix && r.failed && r.failed->length == 2);
        CHECK(read.origin == ReadOrigin::Unknown && read.integrity == ReadIntegrity::None);
    }
    CHECK(f.trace.events[139].op == Op::Unlock && f.trace.events[140].op == Op::Quarantine);
    CHECK(f.frames() == 1 && f.driver.state() == DriverState::Offline);
    TransportBounds bounds{};
    CHECK(f.driver.estimateCheck(true, false, bounds).ok());
    CHECK(f.driver.recover({f.bus.binding(), 1, {f.time.caller, bounds.jobUs}, bounds}).status().ok());
    CHECK(f.frames() == 1 && !read.status().ok());
}

void lostReservation(bool usePage) {
    Fixture f(true, usePage);
    f.loseLease = true;
    const auto read = f.run();
    CHECK(read.status().is(Err::PowerUnavailable) && read.result.transfer.rxBytes == 2);
    CHECK(!read.result.validPrefix && read.origin == ReadOrigin::Unknown);
    CHECK(f.trace.total == 141 && f.trace.events[140].op == Op::Quarantine);
    TransportBounds bounds{};
    CHECK(f.driver.estimateCheck(true, false, bounds).ok());
    CHECK(f.driver.recover({f.bus.binding(), 1, {f.time.caller, bounds.jobUs}, bounds}).status().ok());
}

void preflight(bool usePage) {
    Fixture f(false, usePage);
    --f.job.limits.wire.totalUs;
    CHECK(f.run().status().is(Err::Timeout));
    ++f.job.limits.wire.totalUs;
    f.request.borrowed = true;
    CHECK(!f.run().status().ok());
    f.request.borrowed = false;
    ++f.job.connection;
    CHECK(f.run().status().is(Err::StaleBinding));
    --f.job.connection;
    ++f.job.binding.epoch;
    CHECK(f.run().status().is(Err::StaleBinding));
    CHECK(!f.trace.total && f.driver.getSettings().totalSuccess == 1);
}
} // namespace

int main() {
    for (bool usePage : {false, true}) {
        borrowed(usePage);
        failure(usePage);
        lostReservation(usePage);
        preflight(usePage);
        for (auto cause : {Err::Transport, Err::StaleBinding, Err::Protected}) {
            cleanup(usePage, cause, Fault::Fail);
            cleanup(usePage, cause, Fault::Excess);
        }
    }
    return failures ? 1 : 0;
}
