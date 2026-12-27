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
constexpr Region data{RegionKind::Ordinary, {0, 128}};
constexpr Region controls{RegionKind::Control, {128, 8}};
constexpr Row open{0xff, 0xff, 0xff, 0xff, 0xff, 0x55, 0x12, 0x34};
constexpr Row original{0, 1, 2, 3, 4, 5, 6, 7};
constexpr auto a1 = ProfileId::Ds2431A1;
constexpr auto a2 = ProfileId::Ds2431A2Plus;

// Rev 16 pp. 11, 21-22 and stage 3 vector D. The two crossing
// literals and the FFh vector are from the stage 18 trace suite.
constexpr CopyReply edit{{{0x49, 0x49}, {32, 0, 7, 0, 1, 2, 3, 4, 5, 6, 0xa5, 0x6e, 0x1e}},
                         {0, 1, 2, 3, 4, 5, 6, 0xa5}};
constexpr CopyReply left{{{0x88, 0x4c}, {24, 0, 7, 0, 1, 2, 3, 4, 5, 6, 0x9a, 0xfb, 0x6e}},
                         {0, 1, 2, 3, 4, 5, 6, 0x9a}};
constexpr CopyReply right{{{0x8f, 0x6b}, {32, 0, 7, 0x6b, 1, 2, 3, 4, 5, 6, 7, 0xa8, 0x3c}},
                          {0x6b, 1, 2, 3, 4, 5, 6, 7}};
constexpr CopyReply ff{{{0x8e, 0x6f}, {0, 0, 7, 255, 255, 255, 255, 255, 255, 255, 255, 3, 0x92}},
                       {255, 255, 255, 255, 255, 255, 255, 255}};

// Fast transport. One bracketed acquisition, then one changed row's
// events relative to its first targeted search. No production estimates.
constexpr std::size_t acquisition = 66 + 2 + 2 + 66;
constexpr std::size_t copyHeader = 77 + 2;
constexpr std::size_t bits = copyHeader + 1;
constexpr std::size_t arm = bits + 7, finalBit = arm + 1, release = finalBit + 1;
constexpr std::size_t completion = release + 1;
constexpr std::size_t first = completion + 1 + 66 + 2 + 1, second = first + acquisition;
constexpr std::size_t next = completion + 1 + 2 * acquisition;

struct Fixture {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream, Power::ExternalCutoff};
    Wire& wire{bridge.wires[0]};
    Trace& trace{bridge.trace};
    Transport port{bridge.port(0)};
    CopyCircuit circuit{syntheticCircuit(port.line)};
    LineEnvelope line{};
    ClaimSlot slot;
    Bus bus;
    Driver driver;
    ReadImage image{};
    CopyScript script{};
    MemoryRequest request{};
    MemoryGrant grant{};
    ControlCheck history{};
    std::array<std::uint8_t, 128> input{}, expected{};
    std::array<std::uint8_t, 157> scratch{};
    std::array<UnitResult, 16> records{};
    MemoryStorage storage{input.data(), input.size(), scratch.data(), scratch.size(),
                          records.data(), records.size()};
    char key{};

    explicit Fixture(ProfileId id = a2, bool loan = false, bool slots = false,
                     std::uint32_t capacity = 12507) {
        circuit.edge = {500, 1000};
        circuit.timerErrorUs = 1;
        circuit.releaseUs = 12514;
        circuit.armUs = 100;
        circuit.sourceUa = 3000;
        circuit.peerUa = 800;
        circuit.switchMilliOhm = 150;
        line = copyLine(circuit, false, 1000, 5001);
        port.envelope = &line;
        port.circuit = &circuit;
        port.supply = CopySupply{3000, 2800, 5250, 5, capacity};
        port.callbackUs = 50000;
        if (slots) {
            port.maxTxBytes = port.maxRxBytes = 0;
            port.writeBlock = nullptr;
            port.readBlock = nullptr;
            port.triplet = false;
            port.search = nullptr;
        }
        image.controls = open;
        for (std::size_t i = 0; i < image.bytes.size(); ++i) image.bytes[i] = original[i % 8];
        wire.devices[0] = {target, true};
        wire.devices[0].image = &image;
        wire.devices[0].script = &script;
        wire.devices[1] = {{0x23, 1, 2, 3, 4, 5, 6, 0x28}, true};
        wire.owner.exclusiveRom = target;
        CHECK(bus.bind({port, &slot, 1}).ok());
        const Config config{target, {id, 19}, {7, id, 2800, 5250, -40, 85}, true};
        TransportBounds init{};
        CHECK(bus.estimateSearch(1, false, init).ok());
        CHECK(driver.begin(bus, config, {bus.binding(), 1, {time.caller, init.jobUs}, init}).status().ok());
        const MemorySource source{bus.binding(), port.line, 1, target, config.identity, config.window, 27};
        request = {source, MemoryOp::Edit, data, {39, 1}, loan};
        grant = {source, MemoryOp::Edit, data, controls, 16};
        history = {source, driver.getSettings().generation, open, {0, 128}};
        if (loan) {
            const Dispatch take{port.line, &key, ProtocolPhase::Select, 50, 10};
            CHECK(port.acquire(port.context, take).status.ok());
            CHECK(port.select(port.context, take).status.ok());
        }
        trace.size = trace.total = 0;
        time.caller = UINT32_MAX - 100;
        input[0] = 0xa5;
        script.replies[0] = edit;
        watch(1);
    }

    void watch(std::size_t rows) {
        trace.skip = (request.borrowed ? 0u : 2u) + 2 * (1 + rows) * acquisition;
    }

    void crossing() {
        request.span = {31, 2};
        input[0] = 0x9a;
        input[1] = 0x6b;
        script.replies[0] = left;
        script.replies[1] = right;
        watch(2);
    }

    void separatedCopies() {
        request.span = {0, 33};
        input = image.bytes;
        std::fill_n(input.begin(), 8, 0xff);
        input[31] = 0x9a;
        input[32] = 0x6b;
        script.replies[0] = ff;
        script.replies[1] = left;
        script.replies[2] = right;
        watch(5);
    }

    BusRequest job() const {
        MemoryPlan plan{};
        CHECK(planMemory(request, plan).ok());
        BusRequest result{bus.binding(), 1, {time.caller, plan.bounds.jobUs}, plan.bounds};
        if (request.borrowed) result.lease = BorrowedLease{&key, result.binding, 1, 1, result.deadline};
        return result;
    }

    WriteResult run() { return driver.write(job(), request, grant, history, storage); }

    void fault(std::size_t offset, Fault what, std::size_t index = 0) {
        bridge.faults[0] = {trace.skip + offset, what, index};
    }

    ~Fixture() {
        CHECK(!upstream.lease && !bridge.powered() && !bridge.armed());
        const auto state = port.master(port.context);
        if (state.assist == Assist::Uncertain) {
            CHECK(state.lease && !bus.end().ok());
        } else {
            if (request.borrowed) {
                CHECK(state.lease == &key);
                const Dispatch drop{port.line, &key, ProtocolPhase::Cleanup, 5, 5};
                CHECK(port.unlock(port.context, drop).status.ok());
            } else CHECK(!state.lease);
            CHECK(driver.end().ok() && bus.end().ok());
        }
    }
};

void literal() {
    for (auto id : {a1, a2}) for (bool loan : {false, true}) {
        Fixture f(id, loan);
        f.expected = f.image.bytes;
        f.storage.expected = f.expected.data() + 32;
        f.storage.expectedBytes = 8;
        f.storage.workspaceBytes = 37;
        f.storage.count = 1;
        const auto w = f.run();
        CHECK(w.status().ok() && w.request.offset == 39 && w.request.length == 1);
        CHECK(w.risk && w.risk->offset == 32 && w.risk->length == 8);
        CHECK(w.accepted == 1 && w.completed == 1 && w.verified == 1 && !w.skipped);
        CHECK(w.confirmedCopies == 1 && w.wear() == 1 && !w.uncertain);
        CHECK(w.transfer.txBytes == 6 * 14 + 44 && w.transfer.rxBytes == 6 * 8 + 16);
        CHECK(f.image.frames == 6 && f.script.stages == 1 && f.script.copies == 1 && f.script.completions == 1);
        CHECK(f.driver.getSettings().totalSuccess == 2);
        CHECK(f.records[0].attempt == AttemptKind::Ordinary && f.records[0].stagedBytes == 8);
        CHECK(f.records[0].verify && f.records[0].verify->ok());
        const auto& t = f.trace.events;
        CHECK(f.trace.total == f.trace.skip + next + (loan ? 0 : 1));
        CHECK(t[copyHeader - 2].op == Op::Reset);
        const auto& match = t[copyHeader - 1];
        CHECK(match.op == Op::Write && match.transferred == 9 && match.data[0] == 0x55);
        CHECK(std::equal(target.begin(), target.end(), match.data.begin() + 1));
        const auto& header = t[copyHeader];
        CHECK(header.op == Op::Write && header.transferred == 3);
        CHECK(header.data[0] == 0x55 && header.data[1] == 32 && header.data[2] == 0);
        for (std::size_t i = 0; i < 7; ++i)
            CHECK(t[bits + i].op == Op::WriteBit && t[bits + i].argument == (i < 3));
        // 1 us latest rise + 5 us tREHmax + tPROG + 1 us timer error.
        // 5001 ns recovery rounds separately to six microseconds.
        CHECK(t[arm].op == Op::Arm && t[arm].duration == (id == a1 ? 12507u : 10007u));
        CHECK(t[finalBit].op == Op::Final && t[finalBit].transferred == 1 && !t[finalBit].data[0]);
        CHECK(t[finalBit].armId && t[finalBit].armId == t[arm].reply.armId);
        CHECK(t[release].op == Op::Complete && t[release].reply.safeUs == t[arm].duration + 6);
        CHECK(t[completion].op == Op::Read && t[completion].transferred == 1 && t[completion].data[0] == 0xaa);
        CHECK(t[completion].start >= f.bridge.safeAt() && t[completion + 1].op == Op::Reset);
        for (std::size_t i = 0; i <= first; ++i)
            CHECK(t[i].leaseBefore && t[i].leaseBefore == t[0].leaseBefore && t[i].leaseAfter == t[0].leaseBefore);
        CHECK(std::equal(edit.stored.begin(), edit.stored.end(), t[first].data.begin()));
    }
    for (bool loan : {false, true}) {
        Fixture f(a2, loan, true);
        f.crossing();
        const auto w = f.run();
        CHECK(w.status().ok() && w.verified == 2 && w.confirmedCopies == 2);
        CHECK(f.script.stages == 2 && f.script.completions == 2 && f.image.frames == 10);
    }
}

void refusals() {
    for (auto id : {ProfileId::Ds2431Unmarked, a1}) {
        Fixture f(id, false, false, id == a1 ? 12506u : 12507u);
        const auto w = f.driver.write({}, f.request, f.grant, f.history, f.storage);
        CHECK(w.status().is(id == a1 ? Err::PowerUnavailable : Err::UnsupportedProfile));
        CHECK(w.risk && w.risk->length == 8 && !f.trace.total);
    }
    for (unsigned test = 0; test < 10; ++test) {
        Fixture f;
        f.crossing();
        auto job = f.job();
        switch (test) {
        case 0: f.grant.allowed.physical.length = 39; break;
        case 1: f.circuit.sourceUa = 1599; break;
        case 2: f.storage.count = 1; break;
        case 3: f.storage.workspaceBytes = 44; break;
        case 4: --job.limits.power.totalUs; break;
        case 5: --job.deadline.budgetUs; break;
        case 6: f.grant.copies = 1; break;
        case 7: f.storage.workspace = f.history.expected.data(); break;
        case 8: f.storage.expected = f.expected.data(); f.storage.expectedBytes = 15; break;
        case 9: f.grant.additional.reset(); break;
        }
        const auto w = f.driver.write(job, f.request, f.grant, f.history, f.storage);
        CHECK(!w.status().ok() && !w.wear() && !f.trace.total && !f.script.stages);
        CHECK(w.risk && w.risk->offset == 24 && w.risk->length == 16);
    }
    for (auto span : {Range{128, 1}, Range{1, SIZE_MAX}, Range{SIZE_MAX, 1}}) {
        Fixture f;
        f.request.span = span;
        const auto w = f.driver.write({}, f.request, f.grant, f.history, f.storage);
        CHECK(w.status().is(Err::OutOfRange) && !w.risk && !f.trace.total);
    }
    // The owner record can be rejected without acquiring the master.
    // A caller error must not turn a healthy binding into a bus failure.
    for (unsigned test = 0; test < 4; ++test) {
        Fixture f;
        switch (test) {
        case 0: f.history.ordinary = {1, SIZE_MAX}; break;
        case 1: f.history.ordinary = {0, 39}; break;
        case 2: ++f.history.generation; break;
        case 3: ++f.history.source.content; break;
        }
        const auto w = f.run();
        CHECK(w.status().is(test == 0 ? Err::OutOfRange : test == 1 ? Err::Protected : Err::StaleBinding));
        CHECK(!f.trace.total && !w.wear() && !w.transfer.cleanup);
        CHECK(f.driver.isInitialized() && !f.driver.getSettings().totalFailures);
    }
    {
        Fixture f;
        f.request.span = {128, 0};
        f.storage = {};
        const auto w = f.run();
        CHECK(w.status().ok() && !w.wear() && w.risk && !w.risk->length && !f.trace.total);
    }
    {
        Fixture f;
        // A known risk uses chip coordinates even on refusal. Without
        // a resolved profile retain the caller's original partition offset.
        f.request.region.physical = {16, 32};
        f.request.span = {7, 2};
        f.grant.allowed.physical = {16, 15};
        const auto denied = f.run();
        CHECK(denied.status().is(Err::Protected) && denied.request.offset == 23);
        CHECK(denied.risk && denied.risk->offset == 16 && denied.risk->length == 16);
        f.request.source.identity.profile = ProfileId::Unknown;
        const auto w = f.driver.write({}, f.request, f.grant, f.history, f.storage);
        CHECK(w.status().is(Err::UnsupportedProfile) && !w.risk && w.request.offset == 7);
        CHECK(w.request.length == 2 && !w.wear() && !denied.wear() && !f.trace.total);
    }
    {
        Fixture f;
        f.crossing();
        f.history.expected[1] = f.image.controls[1] = 0x55;
        const auto w = f.run();
        CHECK(w.status().is(Err::Protected) && f.image.frames == 2 && !f.script.stages);
        CHECK(w.transfer.phase == ProtocolPhase::Compare);
    }
    {
        Fixture f;
        f.history.expected[6] ^= 1;
        const auto w = f.run();
        CHECK(w.status().is(Err::StalePreimage) && w.transfer.phase == ProtocolPhase::Compare);
        CHECK(f.image.frames == 2 && !w.wear() && !f.script.stages);
    }
    {
        Fixture f;
        f.crossing();
        f.expected = f.image.bytes;
        f.storage.expected = f.expected.data() + 24;
        f.storage.expectedBytes = 16;
        // The second row now matches the requested byte, but an
        // untouched neighbor also changed, in both final acquisitions.
        f.image.bytes[32] = 0x6b;
        f.expected[32] = 0x6b;
        f.image.bytes[36] ^= 1;
        const auto w = f.run();
        CHECK(w.status().is(Err::StalePreimage) && w.failed && w.failed->offset == 32);
        CHECK(!w.wear() && !w.verified && !w.skipped && !f.script.stages && f.image.frames == 6);
        CHECK(!f.records[0].write && !f.records[1].attempt && !f.records[1].skipped);
    }
}

void liveBudget(bool loan) {
    // After preflight each changed row needs 360 ordinary callbacks and
    // a powered window. From bit zero, seven slots and 273 callbacks
    // for completion and verification remain. Reserve cleanup once.
    for (bool beforeStage : {false, true}) for (auto shortfall : {0u, 1u}) {
        Fixture f(a2, loan);
        f.crossing();
        const auto d = f.job().deadline;
        constexpr auto power = 4 * 50000u + 100u + 12514u;
        const auto required = ((beforeStage ? 360u : 280u) + 360u + 1u) * 50000u + 2 * power;
        f.bridge.pause = FakeBus::Pause{f.trace.skip + (beforeStage ? 0u : bits),
                                        d.startUs + d.budgetUs - required + shortfall};
        const auto w = f.run();
        CHECK(!f.bridge.pause);
        if (shortfall) {
            CHECK(w.status().is(Err::Timeout) && !w.wear() && !f.script.copies);
            CHECK(f.script.stages == (beforeStage ? 0u : 1u));
            CHECK(f.trace.total == f.trace.skip + (beforeStage ? 0 : bits) + (loan ? 0 : 1));
        } else CHECK(w.status().ok() && w.confirmedCopies == 2 && w.verified == 2);
    }
}

void progress() {
    {
        Fixture f;
        f.request.span = {34, 4};
        f.fault(69, Fault::Partial, 5);
        const auto w = f.run();
        CHECK(!w.status().ok() && !w.wear() && !w.verified && w.accepted == 3);
        CHECK(f.records[0].stagedBytes == 5 && !f.records[0].attempt && !f.script.copies);
    }
    for (unsigned test = 0; test < 4; ++test) {
        Fixture f;
        auto& reply = f.script.replies[0].scratchpad;
        switch (test) {
        case 0: reply.writeCrc[0] ^= 1; break;
        case 1: reply.readFrame[2] ^= 1; break;
        case 2: f.fault(75, Fault::Partial, 4); break;
        case 3: reply.readFrame[11] ^= 1; break;
        }
        const auto w = f.run();
        CHECK(w.status().is(test == 1 ? Err::Protocol : test == 2 ? Err::Transport : Err::Crc));
        CHECK(w.transfer.phase == ProtocolPhase::Stage && !w.wear() && w.accepted == 1);
        constexpr std::size_t stop[]{71, 75, 76, 77};
        CHECK(f.trace.total == f.trace.skip + stop[test] + 1 && !f.script.copies && !f.records[0].attempt);
    }
    {
        Fixture f;
        f.request.span = {0, 128};
        f.input = f.image.bytes;
        f.watch(16);
        const auto w = f.run();
        CHECK(w.status().ok() && w.skipped == 128 && w.verified == 128 && w.completed == 128);
        CHECK(!w.wear() && !w.accepted && !f.script.stages && !f.script.copies && f.image.frames == 34);
        CHECK(f.trace.total == f.trace.skip + 1 && f.trace.events[0].op == Op::Unlock);
        for (const auto& record : f.records) CHECK(record.skipped && !record.attempt && !record.write);
    }
    for (bool mismatch : {false, true}) {
        Fixture f;
        f.crossing();
        if (mismatch) f.script.replies[1].stored[5] ^= 1;
        const auto w = f.run();
        CHECK(w.status().ok() == !mismatch && w.accepted == 2 && w.completed == 2);
        CHECK(w.verified == (mismatch ? 1u : 2u) && w.confirmedCopies == 2 && !w.uncertain);
        CHECK(f.script.copies == 2 && f.script.stages == 2 && f.image.frames == 10);
        if (mismatch) {
            CHECK(w.status().is(Err::VerifyMismatch) && w.failed && w.failed->offset == 32);
            CHECK(!w.mismatch && f.records[1].verify && f.records[1].verify->is(Err::VerifyMismatch));
        }
    }
    for (bool lost : {false, true}) {
        Fixture f;
        f.request.region.physical = {16, 32};
        f.request.span = {7, 18};
        std::copy_n(f.image.bytes.data() + 23, 18, f.input.data());
        f.input[8] = 0x9a;
        f.input[9] = 0x6b;
        f.script.replies[0] = left;
        f.script.replies[1] = right;
        f.watch(4);
        if (lost) f.fault(next + finalBit, Fault::LostTrigger);
        const auto w = f.run();
        CHECK(w.request.offset == 23 && w.risk && w.risk->length == 32);
        CHECK(w.accepted == 16 && w.wear() == 2 && f.script.stages == 2 && f.script.copies == 2);
        CHECK(w.verified == (lost ? 9u : 18u) && w.skipped == (lost ? 1u : 2u));
        CHECK(f.records[0].skipped && f.records[3].skipped == !lost);
        if (lost) CHECK(w.uncertain && w.uncertain->offset == 32 && w.possibleCopies == 1);
        else CHECK(w.status().ok() && w.confirmedCopies == 2);
    }
    for (auto fault : {Fault::Replace, Fault::Cancel, Fault::Revoke}) {
        Fixture f;
        f.crossing();
        f.fault(next, fault);
        const auto w = f.run();
        CHECK(!w.status().ok() && w.verified == 1 && w.wear() == 1 && !w.uncertain);
        CHECK(f.script.stages == 1 && !f.records[1].attempt);
    }
    // Two completed copies separated by equal rows, then a late third
    // trigger. Earlier progress survives, including the verified skips.
    {
        Fixture f;
        f.separatedCopies();
        f.fault(2 * next + finalBit, Fault::LateReturn);
        const auto w = f.run();
        CHECK(w.status().is(Err::Timeout) && w.verified == 32 && w.skipped == 16);
        CHECK(w.accepted == 17 && w.completed == 32 && w.confirmedCopies == 2 && w.possibleCopies == 1);
        CHECK(w.uncertain && w.uncertain->offset == 32 && w.uncertain->length == 8);
        CHECK(f.script.stages == 3 && f.script.copies == 3 && f.script.completions == 2);
    }
}

void verification() {
    for (auto fault : {Fault::Flip, Fault::Partial, Fault::Excess, Fault::ShortSuccess, Fault::Replace,
                       Fault::Remove, Fault::Fail}) {
        Fixture f;
        f.fault(second, fault, fault == Fault::Flip ? 8u : 0u);
        const auto w = f.run();
        CHECK(!w.status().ok() && w.confirmedCopies == 1 && w.completed == 1 && !w.verified);
        CHECK(w.uncertain && w.uncertain->offset == 32 && w.uncertain->length == 8 && !w.mismatch);
        CHECK(f.image.frames == 6);
        if (fault == Fault::Flip) {
            CHECK(w.status().is(Err::ConflictingReads) && w.transfer.phase == ProtocolPhase::Verify);
            CHECK(w.transfer.index == 1);
        }
    }
    for (const auto& injection : {Injection{first, Fault::Partial, 7},
                                  Injection{first, Fault::ShortSuccess, 7},
                                  Injection{first, Fault::Partial, 8, Err::Timeout},
                                  Injection{first, Fault::Partial, 8, Err::VerifyMismatch},
                                  Injection{first, Fault::Partial, 8, Err::ConflictingReads}}) {
        Fixture f;
        f.bridge.faults[0] = injection;
        f.bridge.faults[0].event += f.trace.skip;
        const auto w = f.run();
        CHECK(!w.status().ok() && w.uncertain && !w.verified && w.confirmedCopies == 1);
        CHECK(f.image.frames == 5 && !w.status().is(Err::VerifyMismatch));
    }
    for (bool remove : {true, false}) {
        Fixture f;
        f.image.bytes.fill(0xff);
        f.image.bytes[0] = 0;
        f.input[0] = 0xff;
        f.request.span = {0, 1};
        f.script.replies[0] = ff;
        if (remove) f.fault(second, Fault::Remove);
        const auto w = f.run();
        CHECK(w.status().ok() == !remove && w.uncertain.has_value() == remove);
        CHECK(w.confirmedCopies == 1 && f.records[0].attempt == AttemptKind::Ordinary);
    }
}

void completionEvidence() {
    for (auto fault : {Fault::ShortSuccess, Fault::Excess, Fault::BackendFull}) {
        Fixture f;
        f.fault(completion, fault);
        const auto w = f.run();
        CHECK(w.status().is(fault == Fault::BackendFull ? Err::BufferTooSmall : Err::Protocol));
        CHECK(w.transfer.phase == ProtocolPhase::Copy);
        CHECK(w.uncertain && w.possibleCopies == 1 && !w.verified && !w.completed);
        CHECK(f.script.completions == 1 && f.image.frames == 4);
    }
    for (auto value : {0x55, 0xff, 0, 0xab, 0xaa}) {
        Fixture f;
        f.script.replies[0].completion = static_cast<std::uint8_t>(value);
        if (value == 0xaa) f.fault(completion, Fault::Fail);
        const auto lost = f.run();
        CHECK(!lost.status().ok() && !lost.verified && !lost.completed && lost.possibleCopies == 1);
        CHECK(lost.uncertain && lost.uncertain->length == 8 && f.image.frames == 4);
        CHECK(f.trace.total == f.trace.skip + completion + 2 && f.trace.events[completion + 1].op == Op::Unlock);
        CHECK(std::equal(edit.stored.begin(), edit.stored.end(), f.image.bytes.begin() + 32));
        // New owner admission after an explicit target check. Fresh
        // matching evidence cannot change the prior operation.
        TransportBounds limits{};
        CHECK(f.driver.estimateCheck(false, false, limits).ok());
        CHECK(f.driver.initialize({f.bus.binding(), 1, {f.time.caller, limits.jobUs}, limits}).status().ok());
        f.request.operation = f.grant.operation = MemoryOp::Corroborate;
        f.request.span = {32, 8};
        Row observed{};
        const auto read = f.driver.read(f.job(), f.request, f.grant,
                                        {observed.data(), 8, f.scratch.data(), f.scratch.size()});
        CHECK(read.status().ok() && observed == edit.stored);
        CHECK(!lost.status().ok() && !lost.verified && lost.uncertain && lost.possibleCopies == 1);
    }
}

void lostAtClose() {
    for (bool crossing : {false, true}) for (bool cancel : {false, true}) {
        Fixture f;
        if (crossing) f.crossing();
        if (cancel) f.fault(finalBit, Fault::Cancel);
        const auto copies = crossing && !cancel ? 2u : 1u;
        f.bridge.faults[1] = {f.trace.skip + next * copies, Fault::Replace};
        const auto w = f.run();
        CHECK(w.status().is(cancel ? Err::Cancelled : Err::StaleBinding));
        CHECK(w.verified + 1 == copies && w.confirmedCopies == copies);
        CHECK(w.failed && w.uncertain && w.uncertain->offset == (crossing && cancel ? 24u : 32u));
        const auto& last = f.records[copies - 1];
        CHECK(last.verify && last.verify->is(Err::StaleBinding));
    }
    Fixture f;
    f.script.replies[0].stored[2] ^= 1;
    f.fault(next, Fault::Revoke);
    const auto w = f.run();
    CHECK(w.transfer.primary.is(Err::VerifyMismatch) && w.uncertain && !w.verified && w.wear() == 1);
}

// Repeat the combined trigger and release failures with a verified 07h.
// The retained lease permits explicit recovery, never a second copy.
void failedRelease(ProfileId id, bool loan) {
    for (auto fault : {Fault::LostTrigger, Fault::ShortFinalClock, Fault::Stall, Fault::LateReturn}) {
        Fixture f(id, loan);
        f.fault(finalBit, fault);
        f.bridge.faults[1] = {f.trace.skip + release, Fault::LostRelease};
        const auto w = f.run();
        const bool lost = fault == Fault::LostTrigger;
        CHECK(w.transfer.primary.is(lost ? Err::Transport : Err::Timeout));
        CHECK(!lost || w.transfer.primary.detail == -7);
        CHECK(w.transfer.phase == ProtocolPhase::Copy && w.transfer.txBytes == 4 * 14 + (lost ? 43u : 44u));
        CHECK(w.transfer.cleanup && w.transfer.cleanup->is(Err::Transport) && w.transfer.cleanup->detail == -7);
        CHECK(w.possibleCopies == 1 && w.uncertain && w.uncertain->offset == 32 && w.uncertain->length == 8);
        CHECK(!w.verified && !f.script.completions && f.driver.state() == DriverState::Offline);
        const auto& end = f.trace.events[release];
        CHECK(end.op == Op::Complete && end.end >= f.bridge.safeAt() && end.leaseAfter);
        CHECK(f.trace.size == release + 1 && !f.bridge.powered());

        TransportBounds limits{};
        CHECK(f.driver.estimateCheck(true, loan, limits).ok());
        BusRequest check{f.bus.binding(), 1, {f.time.caller, limits.jobUs}, limits};
        if (loan) check.lease = BorrowedLease{&f.key, check.binding, 1, 1, check.deadline};
        CHECK(!f.driver.probe(check).status().ok() && f.trace.size == release + 1);
        CHECK(f.driver.recover(check).status().ok() && f.driver.isOnline());
        const auto& resume = f.trace.events[release + 1];
        CHECK(resume.op == Op::Recover && resume.leaseBefore == end.leaseAfter);
        CHECK(f.script.stages == 1 && f.script.copies == 1 && f.image.frames == 4);
        CHECK(f.records[0].copy == CopyState::Possible && !f.records[0].verify);
    }
    for (auto fault : {Fault::StaleCompletion, Fault::LateActivation, Fault::LateRelease, Fault::UnexpectedFloor}) {
        Fixture f(id, loan);
        f.fault(finalBit, Fault::ShortFinalClock);
        f.bridge.faults[1] = {f.trace.skip + release, fault};
        const auto w = f.run();
        const auto reason = fault == Fault::StaleCompletion ? Err::Protocol : Err::PowerUnavailable;
        CHECK(w.transfer.primary.is(Err::Timeout) && w.transfer.phase == ProtocolPhase::Copy);
        CHECK(w.transfer.cleanup && w.transfer.cleanup->is(reason));
        CHECK(w.possibleCopies == 1 && w.uncertain && !w.verified && !f.script.completions);
    }
}

void dispatch(bool loan) {
    // A matching final and release echo cannot make a reused arm fresh.
    // Try adjacent copies and a repeat across equal rows and another copy.
    for (bool separated : {false, true}) {
        Fixture f(a2, loan);
        if (separated) f.separatedCopies();
        else f.crossing();
        const auto copies = separated ? 2u : 1u;
        f.trace.skip += copies * next;
        f.fault(arm, Fault::ReusedArm, 1);
        const auto w = f.run();
        CHECK(w.status().is(Err::Protocol) && w.transfer.phase == ProtocolPhase::Copy);
        CHECK(w.transfer.cleanup && w.transfer.cleanup->ok() && !w.uncertain);
        CHECK(w.wear() == copies && w.confirmedCopies == copies && f.script.copies == copies);
        CHECK(w.verified == (separated ? 32u : 1u) && w.failed && w.failed->offset == 32);
        CHECK(f.trace.events[arm].reply.armId == 1 && f.trace.events[arm + 1].op == Op::Disarm);
        CHECK(f.trace.total == f.trace.skip + arm + 2 + (loan ? 0u : 1u));
        const auto& last = f.records[separated ? 4 : 1];
        CHECK(last.attempt && last.copy == CopyState::Unsent && !last.verify);
    }
    {
        Fixture f(a2, loan);
        f.crossing();
        f.fault(next + release, Fault::LostRelease);
        const auto w = f.run();
        CHECK(w.transfer.cleanup && w.transfer.cleanup->is(Err::Transport));
        CHECK(w.transfer.phase == ProtocolPhase::Cleanup && w.status().detail == -7);
        CHECK(w.possibleCopies == 1 && w.confirmedCopies == 1 && w.verified == 1);
        CHECK(w.uncertain && w.uncertain->offset == 32 && f.script.completions == 1);
    }
    {
        Fixture f(a2, loan);
        f.fault(copyHeader, Fault::Partial, 2);
        const auto w = f.run();
        CHECK(w.status().is(Err::Transport) && w.transfer.phase == ProtocolPhase::Copy);
        CHECK(!w.wear() && !f.script.copies && !f.records[0].attempt);
    }
    for (std::size_t i = 0; i < 7; ++i) {
        Fixture f(a2, loan);
        f.fault(bits + i, Fault::Cancel);
        const auto w = f.run();
        CHECK(w.status().is(Err::Cancelled) && !w.wear() && !f.script.copies);
        CHECK(f.records[0].attempt && f.records[0].copy == CopyState::Unsent);
    }
    for (auto fault : {Fault::Cancel, Fault::Replace, Fault::WithdrawAssurance}) {
        Fixture f(a2, loan);
        f.fault(arm, fault);
        const auto w = f.run();
        CHECK(!w.status().ok() && !w.wear() && !w.uncertain && !f.script.copies);
        CHECK(f.trace.events[arm + 1].op == Op::Disarm);
    }
    for (auto fault : {Fault::Fail, Fault::UnexpectedFloor}) {
        Fixture f(a2, loan);
        f.fault(finalBit, Fault::ExpiredArm);
        f.bridge.faults[1] = {f.trace.skip + release, fault};
        const auto w = f.run();
        CHECK(w.transfer.primary.is(Err::Timeout) && w.transfer.cleanup && !w.transfer.cleanup->ok());
        CHECK(f.trace.events[release].op == Op::Disarm && !f.script.completions);
        const bool disputed = fault == Fault::UnexpectedFloor;
        CHECK(w.wear() == unsigned(disputed) && w.uncertain.has_value() == disputed);
        if (disputed) CHECK(f.trace.events[release + 1].op == Op::Complete);
    }
    for (auto fault : {Fault::Fail, Fault::ExpiredArm, Fault::ExpiryRace, Fault::LostTrigger,
                       Fault::Replace, Fault::WithdrawAssurance, Fault::Stall, Fault::BridgeReset,
                       Fault::LateReturn, Fault::BackendFull, Fault::ShortFinalClock, Fault::MissingFinal,
                       Fault::WrongChannel, Fault::ShortSuccess, Fault::Excess}) {
        Fixture f(a2, loan);
        f.fault(finalBit, fault);
        const auto w = f.run();
        const bool triggered = fault != Fault::Fail && fault != Fault::ExpiredArm;
        CHECK(!w.status().ok() && w.wear() == unsigned(triggered) && !w.confirmedCopies);
        CHECK(w.uncertain.has_value() == triggered && !w.verified && f.image.frames == 4);
        CHECK(f.trace.events[release].op == (triggered ? Op::Complete : Op::Disarm));
        CHECK(!triggered || f.trace.events[release].end >= f.bridge.safeAt());
        if (fault == Fault::LostTrigger || fault == Fault::ShortSuccess)
            CHECK(w.transfer.txBytes == 4 * 14 + 43);
    }
    for (auto fault : {Fault::LateActivation, Fault::Interrupted, Fault::EarlyRelease, Fault::LateRelease,
                       Fault::StaleCompletion, Fault::LostRelease, Fault::Stall, Fault::UnexpectedFloor,
                       Fault::ReleaseTimeout, Fault::WrongChannel}) {
        Fixture f(a2, loan);
        f.fault(release, fault);
        const auto w = f.run();
        CHECK(!w.status().ok() && w.transfer.cleanup && !w.transfer.cleanup->ok());
        CHECK(w.possibleCopies == 1 && w.uncertain && !w.verified && !f.script.completions);
    }
    for (auto event : {finalBit, release, completion, second, next - 1}) {
        Fixture f(a2, loan);
        f.crossing();
        f.fault(event, event == release ? Fault::CancelAtCutoff : Fault::Cancel);
        const auto w = f.run();
        CHECK(w.status().is(Err::Cancelled) && w.confirmedCopies == 1 && w.verified == 1 && !w.uncertain);
        CHECK(f.script.stages == 1 && f.image.frames == 8 && !f.records[1].write);
    }
    {
        Fixture f(a2, loan);
        f.crossing();
        f.fault(next + arm, Fault::Replace);
        const auto w = f.run();
        CHECK(w.status().is(Err::StaleBinding) && w.verified == 1 && w.wear() == 1);
        CHECK(f.script.stages == 2 && f.script.copies == 1 && !w.uncertain);
        CHECK(f.records[1].attempt && f.records[1].copy == CopyState::Unsent);
    }
    {
        Fixture f(a2, loan);
        f.crossing();
        f.fault(finalBit, Fault::Replace);
        const auto w = f.run();
        CHECK(w.status().is(Err::StaleBinding) && w.uncertain && w.uncertain->offset == 24);
        CHECK(w.wear() == 1 && !w.verified && f.script.stages == 1 && !f.records[1].write);
    }
}
} // namespace

int main() {
    literal();
    refusals();
    liveBudget(false);
    liveBudget(true);
    progress();
    verification();
    completionEvidence();
    lostAtClose();
    for (auto id : {a1, a2}) for (bool loan : {false, true}) failedRelease(id, loan);
    dispatch(false);
    dispatch(true);
    return failures ? 1 : 0;
}
