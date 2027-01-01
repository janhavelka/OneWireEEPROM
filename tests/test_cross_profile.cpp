// SPDX-License-Identifier: MIT
#include "CrossProfileCases.h"
#include "Ds2431Fixture.h"
#include <cstring>

namespace {
namespace x = onewireeeprom::test::cross;

// Both responders are active on each line. Keep each owner's buffers,
// bindings and epoch independent even when sharing the executor clock.
struct Mixed {
    Time& time;
    FakeBus bridge;
    Wire& wire{bridge.wires[0]};
    Trace& trace{bridge.trace};
    Transport port{bridge.port(0)};
    CopyCircuit circuit{syntheticCircuit(port.line)};
    LineEnvelope line{};
    ClaimSlot claims[2];
    Bus bus;
    Driver drivers[2];
    ReadImage row{};
    CopyScript script{};
    Ds24b33Image page{};
    MemoryRequest request{};
    MemoryGrant grant{};
    ControlCheck history{};
    std::array<std::uint8_t, 64> bytes{};
    std::array<std::uint8_t, 160> workspace{};
    UnitResult records[2]{};
    MemoryStorage storage{bytes.data(), bytes.size(), workspace.data(), workspace.size(), records, 2};
    bool b{};

    Mixed(Time& clock, Upstream& shared, std::uint32_t peer = 400)
        : time(clock), bridge(clock, shared, Power::Continuous) {
        circuit.switched = false;
        circuit.sourceUa = 2500;
        circuit.peerUa = peer;
        circuit.sourceMinMv = 3600;
        circuit.sourceMaxMv = 5250;
        circuit.edge = {500, 1000};
        circuit.releaseUs = 10012;
        line = copyLine(circuit, true, 1000, 5001);
        port.envelope = &line;
        port.circuit = &circuit;
        port.supply = CopySupply{2500, 2800, 5250, 0, 10006};
        port.callbackUs = 50000;
        script.modelProtection = true;
        row.controls = open;
        for (std::size_t i = 0; i < row.bytes.size(); ++i) row.bytes[i] = original[i % 8];
        for (std::size_t i = 0; i < page.bytes.size(); ++i) page.bytes[i] = static_cast<std::uint8_t>(i % 32);
        wire.devices[0] = {x::rowRom, true};
        wire.devices[0].image = &row;
        wire.devices[0].script = &script;
        wire.devices[1] = {x::pageRom, true};
        wire.devices[1].ds24b33 = &page;
        bind();
    }

    void bind() {
        CHECK(bus.bind({port, claims, 2, false, clientSelection}).ok());
        for (bool large : {false, true}) {
            const auto rom = large ? x::pageRom : x::rowRom;
            const auto id = large ? ProfileId::Ds24b33 : a2;
            wire.owner.exclusiveRom = rom;
            const Config config{rom, {id, 19}, {line.id, id, 2800, 5250, -40, 85}, true, 3, clientSelection};
            TransportBounds init{};
            CHECK(bus.estimateSearch(1, false, init).ok());
            CHECK(drivers[large].begin(bus, config, {bus.binding(), 1, {time.caller, init.jobUs}, init}).status().ok());
        }
    }

    void reconfigure(std::uint32_t callbackUs, std::size_t block) {
        CHECK(drivers[0].end().ok() && drivers[1].end().ok() && bus.end().ok());
        CHECK(bus.bind({port, claims, 2, false, clientSelection}).is(Err::StaleBinding));
        port.line.configuration = wire.owner.configuration;
        circuit.line = port.line;
        line = copyLine(circuit, true, 1000, 5001);
        port.callbackUs = callbackUs;
        port.maxTxBytes = port.maxRxBytes = block;
        bind();
    }

    void select(bool large, MemoryOp op = MemoryOp::Edit, Range span = {39, 1}) {
        b = large;
        const auto config = drivers[b].getSettings().config;
        wire.owner.exclusiveRom = config.rom;
        const MemorySource source{bus.binding(), port.line, 1, config.rom, config.identity, config.window, 27};
        request = {source, op, {RegionKind::Ordinary, {0, b ? 512u : 128u}}, span};
        grant = {source, op, request.region, {}, 2};
        if (!b && op == MemoryOp::Edit) grant.additional = controls;
        history = {source, drivers[b].getSettings().generation, open, {0, 128}};
        bytes[0] = 0xa5;
        bytes[1] = 0x6b;
        trace.size = trace.total = 0;
        for (auto& fault : bridge.faults) fault = {};
    }

    BusRequest job() const {
        MemoryPlan plan{};
        CHECK(planMemory(request, plan).ok());
        return {bus.binding(), 1, {time.caller, plan.bounds.jobUs}, plan.bounds};
    }
    WriteResult write(const BusRequest& call) {
        return b ? drivers[1].write(call, request, grant, storage)
                 : drivers[0].write(call, request, grant, history, storage);
    }
    MemoryRead read(const BusRequest& call) {
        return drivers[b].read(call, request, grant,
                               {bytes.data(), bytes.size(), workspace.data(), workspace.size()});
    }
    std::size_t copies() const { return page.copies + script.copies; }
    std::size_t stages() const { return page.stages + script.stages; }

    void replaceTarget() {
        // Same family, different serial. Flipping bit 55 changes the CRC by 8Ch.
        auto& d = wire.devices[b];
        d = {b ? RomId{0x23,1,2,3,4,5,0x86,0xa4} : RomId{0x2d,1,2,3,4,5,0x86,0xdb}, true};
        CHECK(romCrcValid(d.rom));
    }
};

// Reuse bounded caller storage outside the small default trace window.
// Use a separate capture for each concurrently observed call.
struct Capture {
    std::array<Event, 2048> events{};
    std::size_t count{};
    Mixed* owner{};
    std::optional<std::size_t> corruptAfter{};
    std::optional<std::size_t> expireAfter{};
    std::uint32_t expiry{};
    void attach(Mixed& f) {
        count = 0;
        owner = &f;
        f.trace.observer = this;
        f.trace.observe = [](void* context, const Event& e) {
            auto& out = *static_cast<Capture*>(context);
            if (out.count >= out.events.size()) { CHECK(false); return; }
            CHECK(out.count == e.sequence);
            out.events[out.count++] = e;
            if (out.corruptAfter == e.sequence && e.op == Op::Final) {
                if (out.owner->b) out.owner->page.bytes[33] ^= 1;
                else out.owner->row.bytes[33] ^= 1;
            }
            if (out.expireAfter == e.sequence) out.owner->time.caller = out.expiry;
            if (e.fault == Fault::Replace) out.owner->replaceTarget();
        };
    }
    void prefix(const x::Path& path, std::size_t n, bool refusal = false) const {
        CHECK(count >= n && n <= path.size);
        for (std::size_t i = 0; i < n && i < count && i < path.size; ++i) {
            const auto& e = events[i];
            const auto& step = path.calls[i];
            CHECK(e.op == step.op && e.channel == 0 && e.end >= e.start);
            if (i) CHECK(events[i - 1].end <= e.start && e.leaseBefore);
            if (refusal && i + 1 == n) {
                CHECK(!e.transferred);
                continue;
            }
            CHECK(e.transferred == step.count);
            CHECK(std::equal(step.bytes.begin(), step.bytes.begin() + step.count, e.data.begin()));
            if (step.op == Op::Triplet) CHECK(e.argument == step.preferred);
        }
    }
};

void sameWireTrace(const Capture& a, const Capture& b) {
    CHECK(a.count == b.count);
    for (std::size_t n = 0; n < a.count && n < b.count; ++n) {
        const auto& left = a.events[n];
        const auto& right = b.events[n];
        CHECK(left.op == right.op && left.argument == right.argument &&
              left.transferred == right.transferred && left.data == right.data);
    }
}

bool spans(std::optional<Range> actual, std::size_t start, std::size_t length) {
    return actual && actual->offset == start && actual->length == length;
}

enum class Helper {
    Explicit, ReadOnce, ReadByte, ReadValue, Verify, VerifyOnce, Crc32,
    Update, WriteVerify, WriteOnce, WriteByte, UpdateByte, WriteValue, Fill, FillVerify
};

WriteResult editWithHelper(Mixed& f, BusRequest job, Helper helper) {
    auto& d = f.drivers[f.b];
    const auto* history = f.b ? nullptr : &f.history;
    auto storage = f.storage;
    switch (helper) {
    case Helper::Explicit: return f.write(job);
    case Helper::Update: return d.update(job, f.request, f.grant, storage, history);
    case Helper::WriteVerify: return d.writeVerify(job, f.request, f.grant, storage, history);
    case Helper::WriteOnce: return d.writeOnce(job, f.request, f.grant, storage, history);
    case Helper::WriteByte: return d.writeByte(job, f.request, f.grant, f.bytes[0], storage, history);
    case Helper::UpdateByte: return d.updateByte(job, f.request, f.grant, f.bytes[0], storage, history);
    case Helper::WriteValue:
        return d.writeValue<ByteOrder::Big>(job, f.request, f.grant, f.bytes[0], storage, history);
    case Helper::Fill:
    case Helper::FillVerify:
        storage.payload = nullptr;
        storage.payloadBytes = 0;
        return helper == Helper::Fill ? d.fill(job, f.request, f.grant, f.bytes[0], storage, history)
                                      : d.fillVerify(job, f.request, f.grant, f.bytes[0], storage, history);
    default: CHECK(false); return {};
    }
}

MemoryRead observe(Mixed& f, BusRequest job, Helper helper) {
    auto& d = f.drivers[f.b];
    const ReadWorkspace scratch{f.workspace.data(), f.workspace.size()};
    constexpr std::uint8_t expected = 7;
    constexpr std::uint8_t sentinel = 0xa5;
    f.bytes[0] = sentinel;
    switch (helper) {
    case Helper::Explicit: return f.read(job);
    case Helper::ReadOnce:
        return d.readOnce(job, f.request, f.grant, {f.bytes.data(), f.bytes.size(), scratch.data, scratch.capacity});
    case Helper::ReadByte:
    case Helper::ReadValue: {
        const auto read = helper == Helper::ReadByte ? d.readByte(job, f.request, f.grant, f.bytes[0], scratch)
            : d.readValue<ByteOrder::Big>(job, f.request, f.grant, f.bytes[0], scratch);
        CHECK(f.bytes[0] == (read.status().ok() ? expected : sentinel));
        return read;
    }
    case Helper::Verify:
    case Helper::VerifyOnce: {
        const auto verified = helper == Helper::Verify ? d.verify(job, f.request, f.grant, &expected, 1, scratch)
            : d.verifyOnce(job, f.request, f.grant, &expected, 1, scratch);
        CHECK(!verified.mismatch);
        return verified.read;
    }
    case Helper::Crc32: {
        std::uint32_t value = 0x12345678;
        const auto read = d.crc32(job, f.request, f.grant, value, scratch);
        CHECK(value == (read.status().ok() ? 0x4c667a2eu : 0x12345678u));
        return read;
    }
    default: CHECK(false); return {};
    }
}

void checkTraffic(const Capture& log, const x::Path& path, const x::Case& c,
                  std::size_t prefix, const Transfer& transfer) {
    const bool refusal = c.fault == Fault::Fail;
    CHECK(log.count > c.event && log.events[c.event].fault == c.fault);
    log.prefix(path, prefix, refusal);
    // Blocks report even a malformed count. Individual E/S bits count
    // as one byte only on a consistent report for the last slot.
    std::size_t tx{}, rx{};
    for (std::size_t i = 0; i < prefix; ++i) {
        const auto& step = path.calls[i];
        if (i == c.event && refusal) break;
        const bool excess = i == c.event && c.fault == Fault::Excess;
        if (step.op == Op::Write) tx += step.count + unsigned(excess);
        if (step.op == Op::Read) rx += step.count + unsigned(excess);
        if (step.op == Op::Final && !excess) ++tx;
    }
    CHECK(transfer.txBytes == tx && transfer.rxBytes == rx);
}

void one(const x::Path& path, const x::Case& c, Helper helper) {
    static Capture log;
    Time time{};
    Upstream upstream{};
    Mixed f(time, upstream);
    f.select(path.page, path.operation);
    std::array<std::uint8_t, 32> expected{};
    if (helper == Helper::WriteOnce) {
        const auto* data = path.page ? f.page.bytes.data() : f.row.bytes.data();
        std::copy_n(data + 32, path.width, expected.data());
        f.storage.expected = expected.data();
        f.storage.expectedBytes = path.width;
    }
    const auto initialRows = f.row.bytes;
    const auto initialPages = f.page.bytes;
    const bool success = c.fault == Fault::None;
    const bool writing = c.operation == MemoryOp::Edit;
    const bool stale = c.fault == Fault::Replace || c.fault == Fault::Disconnect;
    const bool refusal = c.fault == Fault::Fail;
    const auto op = path.calls[c.event].op;
    const bool unlock = op == Op::Unlock;
    const bool cancelled = c.fault == Fault::Cancel || c.fault == Fault::CancelAtCutoff;
    const bool finishUnit = writing && cancelled && c.event >= path.trigger;
    // A nonzero slot count on Arm disputes non-dispatch even though the
    // simulator never saw a final bit. Budget the risk and quarantine.
    const bool disputed = (op == Op::Arm && c.fault == Fault::Excess) || c.disarm == Fault::Excess;
    const bool copied = writing && (c.event > path.trigger || (c.event == path.trigger && !refusal));
    const bool debit = copied || disputed;
    const bool confirmed = copied && (finishUnit || c.event > path.completion);
    const bool verified = confirmed && (finishUnit || (unlock && !stale));
    time.caller = c.event % 2 ? UINT32_MAX - 100 : 0;
    f.bridge.faults[0] = {c.event, c.fault, static_cast<std::size_t>(f.b)};
    if (c.disarm != Fault::None)
        f.bridge.faults[1] = {c.event + 1, c.disarm, static_cast<std::size_t>(f.b)};
    log.attach(f);
    const auto before = failures;
    Transfer transfer{};
    if (writing) {
        const auto w = editWithHelper(f, f.job(), helper);
        transfer = w.transfer;
        CHECK(spans(w.risk, 32, path.width) && w.request.offset == 39 && w.request.length == 1);
        CHECK(w.wear() == unsigned(debit) && w.confirmedCopies == unsigned(confirmed));
        CHECK(w.possibleCopies == unsigned(debit && !confirmed) && w.verified == unsigned(verified));
        CHECK(w.completed == unsigned(confirmed) && !w.skipped);
        if (debit && !verified) CHECK(spans(w.uncertain, 32, path.width));
        else CHECK(!w.uncertain);
        const auto& unit = f.records[0];
        CHECK(spans(unit.physical, 32, path.width) && !unit.skipped && !unit.mismatch);
        const bool staged = c.event > path.payload ||
                            (c.event == path.payload && !refusal && c.fault != Fault::Excess);
        CHECK(unit.stagedBytes == (staged ? path.width : 0) && w.accepted == unsigned(staged));
        CHECK(unit.copy == (confirmed ? CopyState::Confirmed : debit ? CopyState::Possible : CopyState::Unsent));
        CHECK(unit.attempt.has_value() == (c.event >= path.trigger - 8));
        if (unit.attempt) CHECK(unit.attempt == AttemptKind::Ordinary);
        if (verified) CHECK(!w.failed && unit.verify && unit.verify->ok());
        if ((refusal || c.fault == Fault::Interrupted) && c.phase != x::Phase::Open &&
            c.phase != x::Phase::Controls && !unlock) {
            const auto& cause = c.phase == x::Phase::Preimage ? unit.compare :
                                c.phase == x::Phase::Verify ? unit.verify : unit.write;
            CHECK(cause && cause->is(Err::Transport) && cause->detail == -7);
            CHECK(spans(w.failed, 32, path.width));
        }
        CHECK(w.status().is(c.expected));
    } else {
        const auto r = observe(f, f.job(), helper);
        transfer = r.result.transfer;
        CHECK(r.status().is(c.expected) && !f.stages());
        CHECK(r.result.validPrefix == unsigned(unlock && !stale && !cancelled));
        if (r.result.validPrefix && (helper == Helper::Explicit || helper == Helper::ReadOnce))
            CHECK(f.bytes[0] == 7);
    }

    CHECK(transfer.status().is(c.expected));
    if (refusal || c.fault == Fault::Interrupted) CHECK(transfer.status().detail == -7);
    CHECK(log.count == f.trace.total);
    const auto prefix = finishUnit ? path.size : c.event + 1;
    checkTraffic(log, path, c, prefix, transfer);
    auto tail = prefix;
    const auto expect = [&](Op nextOp) {
        CHECK(tail < log.count && log.events[tail].op == nextOp);
        ++tail;
    };
    const bool lockFailed = refusal && op == Op::Acquire;
    const bool badRelease = disputed || c.disarm == Fault::Fail || (op == Op::Complete &&
        (refusal || c.fault == Fault::Interrupted || c.fault == Fault::Excess));
    const bool badUnlock = unlock && (refusal || c.fault == Fault::Excess);
    if (!finishUnit && !success) {
        if ((op == Op::Arm && !refusal && !disputed) || (op == Op::Final && refusal)) expect(Op::Disarm);
        if (c.disarm != Fault::None) {
            CHECK(log.events[c.event + 1].fault == c.disarm);
            CHECK(transfer.primary.is(Err::Transport) && transfer.primary.detail == -7);
            if (badRelease)
                CHECK(transfer.cleanup && transfer.cleanup->is(disputed ? Err::Protocol : Err::Transport));
        }
        if (disputed || (op == Op::Final && !refusal)) expect(Op::Complete);
        if (badRelease || badUnlock) {
            if (c.fault != Fault::Interrupted) expect(Op::Quarantine);
        } else if (!unlock && !lockFailed) expect(Op::Unlock);
    }
    CHECK(log.count == tail);
    const auto& device = f.wire.devices[f.b];
    if (c.fault == Fault::Disconnect || c.disarm == Fault::Disconnect)
        CHECK(!device.present && !device.participating);
    if (c.fault == Fault::Replace || c.disarm == Fault::Replace)
        CHECK(device.present && device.rom != path.rom && device.rom[0] == path.rom[0]);
    CHECK(!upstream.lease && !f.bridge.armed() && !f.bridge.powered());
    const auto state = f.port.master(f.port.context);
    const bool retained = badRelease || (unlock && refusal);
    CHECK((state.lease != nullptr) == retained);
    CHECK((state.assist == Assist::Uncertain) == (badRelease || badUnlock));
    CHECK(transfer.cleanup.has_value() == !lockFailed);
    if (transfer.cleanup) CHECK(transfer.cleanup->ok() == !(badRelease || badUnlock));
    CHECK(f.copies() == unsigned(copied) && f.row.controls == open);
    auto rows = initialRows;
    auto pages = initialPages;
    if (copied) {
        if (path.page) pages[39] = 0xa5;
        else rows[39] = 0xa5;
        CHECK(log.count > path.trigger + 1 && log.events[path.trigger].transferred == 1);
        CHECK(log.events[path.trigger + 1].op == Op::Complete && time.us >= f.bridge.safeAt());
        const auto edge = log.events[path.trigger].end;
        const auto& drain = log.events[path.trigger + 1];
        const auto cutoff = edge + (path.page ? 5001u : 10006u);
        CHECK(drain.end >= cutoff + 5);
        if (c.fault == Fault::Interrupted)
            CHECK(drain.powerLostAt && *drain.powerLostAt > edge && *drain.powerLostAt < cutoff);
        if (c.fault == Fault::CancelAtCutoff) CHECK(drain.cancelledAt == cutoff);
    }
    CHECK(f.row.bytes == rows && f.page.bytes == pages);
    if (failures != before) {
        std::fprintf(stderr, "helper %u profile %u op %u phase %u event %zu callback %u fault %u disarm %u status %s cleanup %s total %zu\n",
            unsigned(helper), unsigned(c.profile), unsigned(c.operation), unsigned(c.phase), c.event, unsigned(op), unsigned(c.fault),
            unsigned(c.disarm), toString(transfer.status().code),
            transfer.cleanup ? toString(transfer.cleanup->code) : "none", log.count);
    }
}

std::size_t matrix(bool full) {
    std::size_t total{};
    constexpr Helper readers[]{Helper::Explicit, Helper::ReadOnce, Helper::ReadByte, Helper::ReadValue};
    constexpr Helper paired[]{Helper::Explicit, Helper::ReadOnce, Helper::ReadByte, Helper::ReadValue,
                              Helper::Verify, Helper::VerifyOnce, Helper::Crc32};
    constexpr Helper writers[]{Helper::Explicit, Helper::Update, Helper::WriteVerify, Helper::WriteOnce,
                                Helper::WriteByte, Helper::UpdateByte, Helper::WriteValue, Helper::Fill, Helper::FillVerify};
    for (auto id : {a2, ProfileId::Ds24b33}) {
        for (auto op : {MemoryOp::Read, MemoryOp::Corroborate, MemoryOp::Edit}) {
            const x::Path path(id, op);
            const auto sweep = [&](Helper helper) {
                one(path, {id, op, x::Phase::Cleanup, path.size - 1, Fault::None, Err::Ok}, helper);
                ++total;
                x::cases(path, full, [&](const x::Case& c) {
                    one(path, c, helper);
                    ++total;
                });
            };
            if (op == MemoryOp::Read) for (auto helper : readers) sweep(helper);
            else if (op == MemoryOp::Corroborate) for (auto helper : paired) sweep(helper);
            else for (auto helper : writers) sweep(helper);
        }
    }
    return total;
}

Transfer diagnose(Mixed& f, x::Diagnostic entry, const x::Case& c) {
    auto& d = f.drivers[f.b];
    if (entry == x::Diagnostic::ReadControls) {
        f.request.operation = f.grant.operation = MemoryOp::ReadControls;
        f.request.region = f.grant.allowed = controls;
        f.request.span = {0, 8};
        std::array<std::uint8_t, 8> scratch{};
        const auto result = d.readControls(f.job(), f.request, f.grant, scratch);
        if (result.read.result.validPrefix)
            CHECK(result.read.result.validPrefix == 8 && result.raw == open && result.read.acquisitions == 2);
        else CHECK(!result.status().ok() && result.raw == (std::array<std::uint8_t, 8>{}));
        return result.read.result.transfer;
    }
    TransportBounds bounds{};
    const bool recover = entry == x::Diagnostic::DriverRecover;
    if (entry == x::Diagnostic::BusRecover)
        CHECK(estimate(f.port, {1, 0, 1, 0, {}, false, true}, bounds).ok());
    else if (entry == x::Diagnostic::Inventory)
        CHECK(f.bus.estimateSearch(2, false, bounds).ok());
    else CHECK(d.estimateCheck(recover, false, bounds).ok());
    const BusRequest job{f.bus.binding(), 1, {f.time.caller, bounds.jobUs}, bounds};
    switch (entry) {
    case x::Diagnostic::Inventory: {
        SearchCursor cursor{};
        RomObservation observations[2]{};
        const auto result = f.bus.search(job, cursor, observations, 2);
        // After acquire and route selection, only complete 66-callback
        // passes yield observations. Unlock can still invalidate completion.
        const auto passes = c.event < 2 ? 0u : (c.event - 2) / 66;
        CHECK(!result.canResume && result.stored == passes && result.valid == result.stored);
        if (result.stored) CHECK(observations[0].status.ok() && observations[0].rom == x::rowRom);
        if (result.stored == 2) CHECK(observations[1].status.ok() && observations[1].rom == x::pageRom);
        CHECK(result.complete == result.transfer.status().ok());
        return result.transfer;
    }
    case x::Diagnostic::Target: return f.bus.checkTarget(job, f.request.source.rom);
    case x::Diagnostic::Begin: return d.begin(f.bus, d.getSettings().config, job);
    case x::Diagnostic::Initialize: return d.initialize(job);
    case x::Diagnostic::Probe: return d.probe(job);
    case x::Diagnostic::DriverRecover: return d.recover(job);
    case x::Diagnostic::BusRecover: return f.bus.recover(job);
    case x::Diagnostic::ReadControls: break; // Uses a memory plan above.
    }
    return {};
}

std::size_t diagnostics(bool full) {
    static Capture log;
    std::size_t total{};
    for (auto id : {a2, ProfileId::Ds24b33}) {
        for (auto entry : {x::Diagnostic::Inventory, x::Diagnostic::Target, x::Diagnostic::Begin,
                           x::Diagnostic::Initialize, x::Diagnostic::Probe, x::Diagnostic::DriverRecover,
                           x::Diagnostic::BusRecover, x::Diagnostic::ReadControls}) {
            if (id == ProfileId::Ds24b33 && entry == x::Diagnostic::Inventory) continue;
            if (id != a2 && entry == x::Diagnostic::ReadControls) continue;
            const x::Path path(id, entry);
            const auto run = [&](const x::Case& c) {
                Time time{};
                Upstream upstream{};
                Mixed f(time, upstream);
                f.select(path.page, path.operation);
                const auto before = failures;
                const auto cached = f.drivers[f.b].getSettings();
                f.bridge.faults[0] = {c.event, c.fault, static_cast<std::size_t>(f.b)};
                log.attach(f);
                const auto result = diagnose(f, entry, c);
                const auto op = path.calls[c.event].op;
                const bool refusal = c.fault == Fault::Fail;
                const bool openRefusal = op == Op::Acquire && refusal;
                CHECK(log.count == f.trace.total);
                checkTraffic(log, path, c, c.event + 1, result);
                CHECK(result.status().is(c.expected));
                if (refusal) CHECK(result.status().detail == -7);
                CHECK(!f.copies() && !f.stages() && !f.bridge.armed() && !f.bridge.powered() && !upstream.lease);
                CHECK(result.cleanup.has_value() == !openRefusal);
                // A failed recovery keeps the reservation. A failed
                // unlock also requires quarantine, never a second unlock.
                const bool badUnlock = op == Op::Unlock && (refusal || c.fault == Fault::Excess);
                const bool quarantine = op == Op::Recover || badUnlock;
                const bool terminal = openRefusal || (op == Op::Unlock && !badUnlock);
                CHECK(log.count == c.event + (terminal ? 1u : 2u));
                if (!terminal && log.count > c.event + 1)
                    CHECK(log.events[c.event + 1].op == (quarantine ? Op::Quarantine : Op::Unlock));
                if (result.cleanup) CHECK(result.cleanup->ok() == !quarantine);
                const auto master = f.port.master(f.port.context);
                CHECK((master.assist == Assist::Uncertain) == quarantine);
                CHECK((master.lease != nullptr) == (op == Op::Recover || (op == Op::Unlock && refusal)));
                if (entry == x::Diagnostic::Probe) {
                    const auto after = f.drivers[f.b].getSettings();
                    CHECK(after.totalSuccess == cached.totalSuccess && after.totalFailures == cached.totalFailures &&
                          after.state == cached.state);
                }
                if (failures != before)
                    std::fprintf(stderr, "diagnostic %u profile %u event %zu fault %u status %s callbacks %zu\n",
                                 unsigned(entry), unsigned(id), c.event, unsigned(c.fault),
                                 toString(result.status().code), log.count);
                ++total;
            };
            run({id, MemoryOp::Read, x::Phase::Cleanup, path.size - 1, Fault::None, Err::Ok});
            x::cases(path, full, run);
        }
    }
    return total;
}

void shortBlock(bool large) {
    Time time{};
    Upstream shared{};
    Mixed f(time, shared);
    f.select(large, MemoryOp::Corroborate);
    const x::Path path(f.request.source.identity.profile, MemoryOp::Corroborate);
    // Let the first acquisition succeed. Report one byte and then stop in
    // the second payload block, with a second fault during release.
    std::size_t secondRead{};
    for (std::size_t i = 0; i < path.size; ++i)
        if (path.calls[i].op == Op::Read) secondRead = i;
    f.bridge.faults[0] = {secondRead, Fault::ShortSuccess, 1};
    f.bridge.faults[1] = {secondRead + 1, Fault::Fail};
    const auto read = f.read(f.job());
    CHECK(read.status().is(Err::Protocol) && read.result.transfer.primary.is(Err::Protocol));
    CHECK(read.result.transfer.cleanup && read.result.transfer.cleanup->is(Err::Transport) &&
          read.result.transfer.cleanup->detail == -7);
    CHECK(read.result.transfer.rxBytes == path.width + 1 && read.acquisitions == 1);
    CHECK(!read.result.validPrefix && !read.erasedByte && f.bytes[0] == 0xa5);
    CHECK(spans(read.result.failed, 0, 1) && read.physical.offset == 39);
    CHECK(!f.stages() && !f.copies());
}

template<ByteOrder Order, class T, std::size_t N>
void codec(const T& value, const std::array<std::uint8_t, N>& expected) {
    std::array<std::uint8_t, N + 1> bytes{};
    CHECK(encodeScalar<Order>(value, bytes.data() + 1).ok());
    CHECK(std::equal(expected.begin(), expected.end(), bytes.begin() + 1));
    T decoded{};
    CHECK(decodeScalar<Order>(bytes.data() + 1, decoded).ok());
    if constexpr (std::is_floating_point_v<T>) CHECK(std::memcmp(&value, &decoded, sizeof value) == 0);
    else CHECK(decoded == value);
}

template<class T>
void integerLimits() {
    std::array<std::uint8_t, sizeof(T)> low{}, high{};
    high.fill(0xff);
    if constexpr (std::is_signed_v<T>) {
        low.back() = 0x80;
        high.back() = 0x7f;
    }
    codec<ByteOrder::Little>(std::numeric_limits<T>::min(), low);
    codec<ByteOrder::Little>(std::numeric_limits<T>::max(), high);
    std::reverse(low.begin(), low.end());
    std::reverse(high.begin(), high.end());
    codec<ByteOrder::Big>(std::numeric_limits<T>::min(), low);
    codec<ByteOrder::Big>(std::numeric_limits<T>::max(), high);
}

constexpr std::array<std::uint8_t, 9> crcInput{'1','2','3','4','5','6','7','8','9'};
void codecs() {
    integerLimits<std::int8_t>(); integerLimits<std::uint8_t>();
    integerLimits<std::int16_t>(); integerLimits<std::uint16_t>();
    integerLimits<std::int32_t>(); integerLimits<std::uint32_t>();
    integerLimits<std::int64_t>(); integerLimits<std::uint64_t>();
    codec<ByteOrder::Little>(false, std::array<std::uint8_t, 1>{0});
    codec<ByteOrder::Big>(true, std::array<std::uint8_t, 1>{1});
    codec<ByteOrder::Little>(std::uint32_t{0x01020304}, std::array<std::uint8_t, 4>{4,3,2,1});
    codec<ByteOrder::Big>(std::uint32_t{0x01020304}, std::array<std::uint8_t, 4>{1,2,3,4});
    codec<ByteOrder::Little>(std::uint64_t{0xfedcba9876543210ull},
                             std::array<std::uint8_t, 8>{0x10,0x32,0x54,0x76,0x98,0xba,0xdc,0xfe});
    codec<ByteOrder::Big>(std::uint64_t{0xfedcba9876543210ull},
                          std::array<std::uint8_t, 8>{0xfe,0xdc,0xba,0x98,0x76,0x54,0x32,0x10});
    codec<ByteOrder::Little>(std::int64_t{-1}, std::array<std::uint8_t, 8>{0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff});
    const std::uint8_t noncanonical = 0x02;
    bool flag{};
    CHECK(decodeScalar<ByteOrder::Little>(&noncanonical, flag).ok() && flag);
    if constexpr (sizeof(float) == 4 && std::numeric_limits<float>::is_iec559) {
        codec<ByteOrder::Big>(-0.0f, std::array<std::uint8_t, 4>{0x80,0,0,0});
        codec<ByteOrder::Little>(std::numeric_limits<float>::infinity(), std::array<std::uint8_t, 4>{0,0,0x80,0x7f});
        const std::uint32_t nan32 = 0x7fc12345;
        float single{};
        std::memcpy(&single, &nan32, sizeof single);
        codec<ByteOrder::Big>(single, std::array<std::uint8_t, 4>{0x7f,0xc1,0x23,0x45});
    }
    if constexpr (sizeof(double) == 8 && std::numeric_limits<double>::is_iec559) {
        codec<ByteOrder::Little>(-0.0, std::array<std::uint8_t, 8>{0,0,0,0,0,0,0,0x80});
        codec<ByteOrder::Big>(std::numeric_limits<double>::infinity(), std::array<std::uint8_t, 8>{0x7f,0xf0,0,0,0,0,0,0});
        const std::uint64_t nan64 = 0x7ff8123456789abc;
        double twice{};
        std::memcpy(&twice, &nan64, sizeof twice);
        codec<ByteOrder::Little>(twice, std::array<std::uint8_t, 8>{0xbc,0x9a,0x78,0x56,0x34,0x12,0xf8,0x7f});
    }
    std::array<std::uint8_t, sizeof(long double)> untouched{};
    untouched.fill(0x55);
    const auto original = untouched;
    long double unsupported = 7;
    CHECK(encodeScalar<ByteOrder::Big>(unsupported, untouched.data()).is(Err::UnsupportedProfile) && untouched == original);
    CHECK(decodeScalar<ByteOrder::Little>(untouched.data(), unsupported).is(Err::UnsupportedProfile) && unsupported == 7);
    CHECK(crc32(nullptr, 0) == 0 && crc32(crcInput.data(), crcInput.size()) == 0xcbf43926u);
    for (std::size_t n = 0; n <= crcInput.size(); ++n) {
        const auto first = crc32Update(0xffffffffu, crcInput.data(), n);
        const auto last = crc32Update(first, crcInput.data() + n, crcInput.size() - n);
        CHECK((last ^ 0xffffffffu) == 0xcbf43926u);
    }
}

void helperLimits(bool b) {
    Time time{};
    Upstream shared{};
    Mixed f(time, shared);
    auto& d = f.drivers[b];
    const auto end = b ? 512u : 128u;
    for (auto span : {Range{0, 0}, Range{end, 0}, Range{end + 1, 0}, Range{end, 1},
                      Range{1, std::numeric_limits<std::size_t>::max()}}) {
        const auto rangeStatus = span.offset <= end && !span.length ? Err::Ok : Err::OutOfRange;
        const auto scalarStatus = span.length == 1 ? Err::OutOfRange : Err::InvalidArgument;
        for (auto op : {MemoryOp::Read, MemoryOp::Corroborate, MemoryOp::Edit}) {
            f.select(b, op, {end, 0});
            const auto job = f.job();
            f.request.span = span;
            if (op == MemoryOp::Edit) {
                for (auto helper : {Helper::Explicit, Helper::WriteOnce, Helper::Update, Helper::WriteVerify,
                                    Helper::Fill, Helper::FillVerify}) {
                    const auto w = editWithHelper(f, job, helper);
                    CHECK(w.status().is(rangeStatus) && !w.wear() && !w.verified);
                }
                for (auto helper : {Helper::WriteByte, Helper::UpdateByte, Helper::WriteValue})
                    CHECK(editWithHelper(f, job, helper).status().is(scalarStatus));
            } else {
                for (auto helper : {Helper::Explicit, Helper::ReadOnce})
                    CHECK(observe(f, job, helper).status().is(rangeStatus));
                for (auto helper : {Helper::ReadByte, Helper::ReadValue})
                    CHECK(observe(f, job, helper).status().is(scalarStatus));
                if (op == MemoryOp::Corroborate) {
                    for (auto helper : {Helper::Verify, Helper::VerifyOnce})
                        CHECK(observe(f, job, helper).status().is(rangeStatus));
                    std::uint32_t checksum = 17;
                    CHECK(d.crc32(job, f.request, f.grant, checksum).status().is(rangeStatus));
                    CHECK(checksum == (rangeStatus == Err::Ok ? 0u : 17u));
                }
            }
            CHECK(!f.trace.total && !f.stages() && !f.copies());
        }
    }
}

void helperReads(bool b) {
    constexpr auto frame = 136u;
    const auto width = b ? 32u : 8u;
    const auto capacity = b ? 512u : 128u;
    for (auto origin : {0u, 3u}) {
        Time time{};
        Upstream shared{};
        Mixed f(time, shared);
        auto& d = f.drivers[b];
        f.select(b, MemoryOp::Read, {width - origin - 1, 2});
        f.request.region.physical = {origin, capacity - origin};
        const auto buffer = ReadBuffer{f.bytes.data(), f.bytes.size()};
        CHECK(d.readOnce(f.job(), f.request, f.grant, buffer).status().is(Err::InvalidArgument));
        CHECK(f.trace.total == 0);
        const auto raw = f.read(f.job());
        CHECK(raw.status().ok() && raw.physical.offset == width - 1 && raw.result.validPrefix == 2);
        CHECK(f.trace.total == frame + 3 && !f.copies());
        f.select(b, MemoryOp::Read, {0, width + 1});
        CHECK(d.readOnce(f.job(), f.request, f.grant, buffer).status().is(Err::InvalidArgument));
        CHECK(!f.trace.total);
    }
    {
        Time time{};
        Upstream shared{};
        Mixed f(time, shared);
        auto& d = f.drivers[b];
        const ReadWorkspace scratch{f.workspace.data(), 2 * width};
        for (auto at : {0u, capacity - 1}) {
            std::uint8_t value = 0xee;
            f.select(b, MemoryOp::Read, {at, 1});
            CHECK(d.readByte(f.job(), f.request, f.grant, value).status().ok());
            CHECK(value == at % width && f.trace.total == frame + 3);
        }
        std::uint32_t checksum = 1;
        f.select(b, MemoryOp::Corroborate, {capacity, 0});
        CHECK(d.crc32(f.job(), f.request, f.grant, checksum).status().ok() && !checksum);
        CHECK(d.verifyOnce(f.job(), f.request, f.grant, nullptr, 0, {}).status().ok() && !f.trace.total);
        f.select(b, MemoryOp::Read, {0, sizeof(long double)});
        long double unsupportedValue = 7;
        CHECK(d.readValue<ByteOrder::Little>(f.job(), f.request, f.grant, unsupportedValue)
                  .status().is(Err::UnsupportedProfile) && unsupportedValue == 7 && !f.trace.total);

        f.select(b, MemoryOp::Corroborate, {width - 2, crcInput.size()});
        MemoryPlan plan{};
        CHECK(planMemory(f.request, plan).ok() && plan.workspaceBytes == 2 * width && plan.acquisitions == 4);
        CHECK(d.verify(f.job(), f.request, f.grant, scratch.data, crcInput.size(), scratch)
                  .status().is(Err::InvalidArgument) && !f.trace.total);
        std::uint32_t overlappingOutput[16]{};
        const ReadWorkspace overlapping{reinterpret_cast<std::uint8_t*>(overlappingOutput), sizeof overlappingOutput};
        CHECK(d.crc32(f.job(), f.request, f.grant, overlappingOutput[0], overlapping)
                  .status().is(Err::InvalidArgument) && !f.trace.total);
        CHECK(d.verifyOnce(f.job(), f.request, f.grant, crcInput.data(), crcInput.size(), scratch)
                  .status().is(Err::InvalidArgument) && !f.trace.total);
        for (auto split = 1u; split < crcInput.size(); ++split) {
            f.select(b, MemoryOp::Corroborate, {width - split, crcInput.size()});
            auto* start = (b ? f.page.bytes.data() : f.row.bytes.data()) + width - split;
            std::copy(crcInput.begin(), crcInput.end(), start);
            checksum = 1;
            CHECK(d.crc32(f.job(), f.request, f.grant, checksum, scratch).status().ok());
            CHECK(checksum == 0xcbf43926 && f.trace.total == 4 * frame + 3 &&
                  f.trace.total == plan.commandsPerCall + 3 && !f.copies());
        }
        // A rejected follow-up cannot reuse the last success or publish a checksum.
        f.select(b, MemoryOp::Corroborate, {width - 2, crcInput.size()});
        checksum = 0x12345678;
        const auto rejected = d.crc32(f.job(), f.request, f.grant, checksum, {scratch.data, scratch.capacity - 1});
        CHECK(rejected.status().is(Err::BufferTooSmall) && !rejected.result.validPrefix &&
              !rejected.acquisitions && checksum == 0x12345678 && !f.trace.total);
    }
    {
        Time time{};
        Upstream shared{};
        Mixed f(time, shared);
        f.select(b, MemoryOp::Corroborate, {width - 1, 4});
        f.request.region.physical = {width, capacity - width};
        const std::uint8_t expected[]{static_cast<std::uint8_t>(width - 1), 0, 0xfe, 0xff};
        const auto checked = f.drivers[b].verify(f.job(), f.request, f.grant, expected, sizeof expected,
                                                 {f.workspace.data(), 2 * width});
        const auto& result = checked.read.result;
        CHECK(checked.status().is(Err::VerifyMismatch) && result.validPrefix == 1 && spans(result.failed, 1, 3));
        CHECK(result.transfer.phase == ProtocolPhase::Compare && result.transfer.index == 2);
        CHECK(checked.mismatch && checked.mismatch->offset == 2 &&
              checked.mismatch->expected == 0xfe && checked.mismatch->actual == 1);
        CHECK(f.trace.total == 4 * frame + 3 && !f.copies() && !f.stages());
    }
    for (bool expire : {false, true}) {
        Time time{};
        Upstream shared{};
        Mixed f(time, shared);
        f.select(b, MemoryOp::Corroborate, {width - 1, 2});
        auto& d = f.drivers[b];
        const auto job = f.job();
        static Capture log;
        log.attach(f);
        const auto lastChunk = 2 + 2 * frame;
        if (expire) {
            log.expireAfter = lastChunk;
            log.expiry = job.deadline.startUs + job.deadline.budgetUs;
        } else f.bridge.faults[0] = {lastChunk + 2 * frame - 67, Fault::Fail};
        std::uint32_t checksum = 0x12345678;
        const auto crc = d.crc32(job, f.request, f.grant, checksum, {f.workspace.data(), 2 * width});
        log.expireAfter.reset();
        CHECK(crc.status().is(expire ? Err::Timeout : Err::Transport) && checksum == 0x12345678);
        CHECK(!f.copies() && crc.acquisitions >= 2);
        if (expire) {
            // The first reset of the final unit exceeded its callback bound.
            // Quarantine invalidates source evidence, even for the first unit.
            CHECK(log.count == lastChunk + 2 && log.events[lastChunk].op == Op::Reset &&
                  log.events[lastChunk + 1].op == Op::Quarantine);
            CHECK(!crc.result.validPrefix && spans(crc.result.failed, 0, 2));
        } else {
            CHECK(crc.result.validPrefix == 1 && spans(crc.result.failed, 1, 1));
            CHECK(log.events[log.count - 1].op == Op::Unlock);
        }
    }
    for (bool conflict : {false, true}) {
        static Capture rangeTrace, onceTrace;
        for (bool once : {false, true}) {
            Time time{};
            Upstream shared{};
            Mixed f(time, shared);
            f.select(b, MemoryOp::Corroborate, {3, 2});
            if (conflict) f.bridge.faults[0] = {2 + 2 * frame - 67, Fault::Flip, 1};
            const std::uint8_t expected[]{3, 0xfe};
            const ReadWorkspace scratch{f.workspace.data(), 2 * width};
            auto& d = f.drivers[b];
            (once ? onceTrace : rangeTrace).attach(f);
            const auto checked = once ? d.verifyOnce(f.job(), f.request, f.grant, expected, 2, scratch)
                                      : d.verify(f.job(), f.request, f.grant, expected, 2, scratch);
            CHECK(checked.status().is(conflict ? Err::ConflictingReads : Err::VerifyMismatch));
            CHECK(!f.copies() && !f.stages() && f.trace.total == 2 * frame + 3 && checked.read.acquisitions == 2);
            if (conflict) CHECK(!checked.mismatch);
            else CHECK(checked.mismatch && checked.mismatch->offset == 1 &&
                       checked.mismatch->expected == 0xfe && checked.mismatch->actual == 4);
        }
        sameWireTrace(rangeTrace, onceTrace);
    }
}

void policies(bool b) {
    Time time{};
    Upstream shared{};
    Mixed f(time, shared);
    const auto width = b ? 32u : 8u;
    f.select(b);
    const auto call = f.job();
    f.grant.allowed.physical = {32, width - 1};
    // Drop a preserved neighbor, keeping the requested byte in scope.
    if (!b) f.grant.allowed.physical.offset = 33;
    const auto denied = f.write(call);
    CHECK(denied.status().is(Err::Protected) && spans(denied.risk, 32, width));
    CHECK(!denied.wear() && !f.trace.total);
    for (auto op : {MemoryOp::Prepare, MemoryOp::Activate, MemoryOp::ProtectPage, MemoryOp::LockCopies}) {
        f.select(b, op);
        const bool prepare = op == MemoryOp::Prepare;
        if (!prepare) f.request.region = f.grant.allowed = controls;
        f.request.span = prepare ? Range{32, 32} : Range{op == MemoryOp::LockCopies ? 4u : 1u, 1};
        const auto refused = f.write(call);
        CHECK(refused.status().is(Err::UnsupportedProfile) && !refused.wear() && !f.trace.total);
    }
    for (auto op : {MemoryOp::Read, MemoryOp::Corroborate}) {
        f.select(b, op);
        const auto readCall = f.job();
        auto& identity = f.request.source.identity;
        identity.profile = b ? ProfileId::Ds24b33Unresolved : ProfileId::Unknown;
        f.grant.source.identity = identity;
        const auto r = f.read(readCall);
        CHECK(r.status().is(Err::UnsupportedProfile) && !r.result.validPrefix && !f.trace.total);
    }
    CHECK(!f.stages() && f.row.controls == open);

    // Price peer load independently of the driver's estimate.
    for (auto extra : {0u, 1u}) {
        Mixed loaded(time, shared, (b ? 500u : 1700u) + extra);
        loaded.select(b);
        MemoryPlan plan{};
        const auto status = planMemory(loaded.request, plan);
        CHECK(spans(plan.risk, 32, width));
        if (extra) {
            CHECK(status.is(Err::PowerUnavailable));
            const auto refused = loaded.write({});
            CHECK(refused.status().is(Err::PowerUnavailable) && !refused.wear() && !loaded.trace.total);
        } else {
            CHECK(status.ok() && loaded.write(loaded.job()).verified == 1);
        }
    }
}

void crossingEdit(bool b) {
    // All reads are bracketed by two 66-callback participation checks,
    // a Match, F0/TA and a single receive block. Check the last pair
    // of preimages before either physical unit can reach 0Fh.
    constexpr auto frame = 136u;
    const auto preimages = 2u + (b ? 4u : 6u) * frame;
    const auto width = b ? 32u : 8u;
    const auto stride = b ? 362u : 363u;
    const auto final = preimages + 87u + (b ? 0u : 1u);
    enum class Scenario { Short, Conflict, Lost, Timeout, TimeoutAndUnlock, Mismatch, VerifyConflict, Success };
    for (auto scenario : {Scenario::Short, Scenario::Conflict, Scenario::Lost, Scenario::Timeout,
                          Scenario::TimeoutAndUnlock, Scenario::Mismatch, Scenario::VerifyConflict,
                          Scenario::Success}) {
        Time time{};
        Upstream shared{};
        Mixed f(time, shared);
        f.select(b, MemoryOp::Edit, {31, 2});
        // Distinct first units catch a repeated or misaddressed preimage.
        f.row.bytes[24] = 0x34;
        f.page.bytes[0] = 0x12;
        auto rows = f.row.bytes;
        auto pages = f.page.bytes;
        const auto job = f.job();
        static Capture log;
        log.attach(f);
        const bool shortBuffer = scenario == Scenario::Short;
        const bool conflict = scenario == Scenario::Conflict;
        const bool unlockFault = scenario == Scenario::TimeoutAndUnlock;
        const bool timeout = scenario == Scenario::Timeout || unlockFault;
        const bool lost = scenario == Scenario::Lost || timeout;
        const bool mismatch = scenario == Scenario::Mismatch;
        const bool verifyConflict = scenario == Scenario::VerifyConflict;
        if (shortBuffer) f.storage.workspaceBytes = (b ? 133u : 45u) - 1u;
        if (conflict) f.bridge.faults[0] = {preimages - 67, Fault::Flip, 9};
        if (scenario == Scenario::Lost) f.bridge.faults[0] = {final + stride + 2, Fault::Fail};
        if (timeout) f.bridge.faults[0] = {final + stride + 2, Fault::Partial, 1, Err::Timeout};
        if (unlockFault) f.bridge.faults[1] = {final + stride + 3, Fault::BackendFull};
        if (mismatch) log.corruptAfter = final + stride;
        if (verifyConflict) f.bridge.faults[0] = {preimages + 2 * stride - 67, Fault::Flip, 9};
        const auto w = f.write(job);
        log.corruptAfter.reset();
        CHECK(spans(w.risk, 32 - width, 2 * width));
        if (shortBuffer || conflict) {
            CHECK(w.status().is(shortBuffer ? Err::BufferTooSmall : Err::ConflictingReads));
            CHECK(!w.wear() && !w.verified && !w.accepted && !w.uncertain && !f.stages());
            CHECK(log.count == (shortBuffer ? 0 : preimages + 1));
            if (conflict) {
                CHECK(log.events[preimages - 67].op == Op::Read && w.transfer.index == 1);
                CHECK(f.records[0].compare && f.records[0].compare->ok());
                CHECK(f.records[1].compare && f.records[1].compare->is(Err::ConflictingReads));
            }
            CHECK(f.row.bytes == rows && f.page.bytes == pages);
            continue;
        }
        CHECK(log.count == (lost ? final + stride + 4 + unsigned(unlockFault) : preimages + 2 * stride + 1));
        CHECK(w.wear() == 2 && f.copies() == 2 && f.stages() == 2 && w.accepted == 2);
        CHECK(w.verified == (scenario == Scenario::Success ? 2u : 1u) && w.completed == (lost ? 1u : 2u));
        CHECK(w.possibleCopies == unsigned(lost) && w.confirmedCopies == (lost ? 1u : 2u));
        CHECK(f.records[0].verify && f.records[0].verify->ok());
        for (auto i : {0u, 1u}) {
            const auto at = final + i * stride;
            const auto start = i ? 32 : 32 - width;
            const auto& header = log.events[at - 9];
            CHECK(header.op == Op::Write && header.data[0] == 0x55 && header.data[1] == start);
            CHECK(log.events[at].op == Op::Final && log.events[at].transferred == 1);
            CHECK(log.events[at + 1].op == Op::Complete && log.events[at + 1].reply.status.ok());
            CHECK(spans(f.records[i].physical, start, width) && f.records[i].attempt == AttemptKind::Ordinary);
            CHECK(f.records[i].copy == (lost && i ? CopyState::Possible : CopyState::Confirmed));
        }
        if (lost) {
            const auto& reply = log.events[final + stride + 2];
            CHECK(reply.op == Op::Read && reply.transferred == unsigned(timeout));
            if (timeout) CHECK(reply.data[0] == 0xaa);
            CHECK(w.status().is(timeout ? Err::Timeout : Err::Transport) && w.status().detail == -7);
            CHECK(spans(w.uncertain, 32, width) && spans(w.failed, 32, width));
            CHECK(f.records[1].write && f.records[1].write->is(w.status().code) &&
                  f.records[1].write->detail == -7 && !f.records[1].verify);
            CHECK(w.transfer.primary.is(w.status().code) && w.transfer.primary.detail == -7);
            CHECK(log.events[final + stride + 3].op == Op::Unlock);
            if (unlockFault) {
                CHECK(w.transfer.cleanup && w.transfer.cleanup->is(Err::BufferTooSmall) &&
                      w.transfer.cleanup->detail == -17);
                CHECK(log.events[final + stride + 4].op == Op::Quarantine);
                CHECK(f.port.master(f.port.context).assist == Assist::Uncertain);
            } else CHECK(w.transfer.cleanup && w.transfer.cleanup->ok());
        } else if (verifyConflict) {
            CHECK(w.status().is(Err::ConflictingReads) && w.transfer.index == 1 && !w.mismatch);
            CHECK(spans(w.uncertain, 32, width) && spans(w.failed, 32, width));
            CHECK(f.records[1].verify && f.records[1].verify->is(Err::ConflictingReads));
        } else if (mismatch) {
            CHECK(w.status().is(Err::VerifyMismatch) && spans(w.failed, 32, width) && !w.uncertain);
            CHECK(f.records[1].verify && f.records[1].verify->is(Err::VerifyMismatch));
            CHECK(!w.mismatch && !f.records[1].mismatch); // No byte disclosure.
        } else CHECK(w.status().ok() && !w.uncertain);
        const auto edited = [mismatch](auto& expected) {
            expected[31] = 0xa5;
            expected[32] = 0x6b;
            if (mismatch) expected[33] ^= 1;
        };
        if (b) edited(pages);
        else edited(rows);
        CHECK(f.row.bytes == rows && f.page.bytes == pages);
        CHECK(f.row.controls == open && !shared.lease);
    }
}

template<ByteOrder Order>
void typedEdit(bool b, std::size_t offset) {
    Time time{};
    Upstream shared{};
    Mixed f(time, shared);
    f.select(b, MemoryOp::Edit, {offset, 2});
    const auto job = f.job();
    const auto* history = b ? nullptr : &f.history;
    auto& d = f.drivers[b];
    static Capture typed, raw;
    typed.attach(f);
    auto result = d.writeValue<Order>(job, f.request, f.grant, std::uint16_t{0x1234}, f.storage, history);
    CHECK(result.status().ok() && result.verified == 2 && result.wear() == (b && offset == 7 ? 1u : 2u));

    Time peerTime{};
    Upstream peerShared{};
    Mixed peer(peerTime, peerShared);
    peer.select(b, MemoryOp::Edit, {offset, 2});
    peer.bytes[0] = Order == ByteOrder::Little ? 0x34 : 0x12;
    peer.bytes[1] = Order == ByteOrder::Little ? 0x12 : 0x34;
    raw.attach(peer);
    const auto ordinary = peer.write(peer.job());
    CHECK(ordinary.status().ok() && result.transfer.txBytes == ordinary.transfer.txBytes &&
          result.transfer.rxBytes == ordinary.transfer.rxBytes);
    sameWireTrace(typed, raw);
    CHECK(f.row.bytes == peer.row.bytes && f.page.bytes == peer.page.bytes);
    CHECK((b ? f.page.bytes[offset] : f.row.bytes[offset]) == peer.bytes[0]);
    CHECK((b ? f.page.bytes[offset + 1] : f.row.bytes[offset + 1]) == peer.bytes[1]);
    f.select(b, MemoryOp::Read, {offset, 2});
    typed.attach(f);
    std::uint16_t read{};
    CHECK(d.readValue<Order>(f.job(), f.request, f.grant, read).status().ok() && read == 0x1234);
    CHECK(typed.count == 139 && f.copies() == ordinary.wear());
    if (!b || offset == 31) {
        f.select(b, MemoryOp::Corroborate, {offset, 2});
        typed.attach(f);
        f.bridge.faults[0] = {2 + 4 * 136 - 67, Fault::Fail};
        read = 0xdeaf;
        const auto failed = d.readValue<Order>(f.job(), f.request, f.grant, read,
                                               {f.workspace.data(), f.workspace.size()});
        CHECK(failed.status().is(Err::Transport) && failed.result.validPrefix == 1 && read == 0xdeaf);
    }
}

void helperWrites(bool b) {
    const auto width = b ? 32u : 8u;
    const auto capacity = b ? 512u : 128u;
    Time time{};
    Upstream shared{};
    Mixed f(time, shared);
    auto& d = f.drivers[b];
    const auto* history = b ? nullptr : &f.history;
    for (auto origin : {0u, 3u, width}) {
        const auto start = origin ? width : 0u;
        f.select(b, MemoryOp::Edit, {start + width - 1 - origin, 2});
        f.request.region.physical = {origin, capacity - origin};
        const auto result = d.writeOnce(f.job(), f.request, f.grant, f.storage, history);
        CHECK(result.status().is(Err::InvalidArgument) && spans(result.risk, start, 2 * width) && !f.trace.total);
    }
    f.select(b, MemoryOp::Edit, {capacity, 0});
    CHECK(d.writeOnce(f.job(), f.request, f.grant, {}, history).status().ok());
    CHECK(d.fill(f.job(), f.request, f.grant, 0, {}, history).status().ok() && !f.trace.total);
    f.select(b, MemoryOp::Edit, {3, sizeof(long double)});
    f.request.region.physical = {width, capacity - width};
    const auto unsupported = d.writeValue<ByteOrder::Big>(f.job(), f.request, f.grant, 3.0L, f.storage, history);
    CHECK(unsupported.status().is(Err::UnsupportedProfile) && !f.trace.total);
    CHECK(unsupported.request.offset == width + 3 && spans(unsupported.risk, width,
          ((3 + sizeof(long double) + width - 1) / width) * width));
    f.request.span.length = 2;
    const auto wrong = d.writeByte(f.job(), f.request, f.grant, 0x55, f.storage, history);
    CHECK(wrong.status().is(Err::InvalidArgument) && !wrong.wear() && !f.trace.total);
    CHECK(wrong.request.offset == width + 3 && spans(wrong.risk, width, width));
    f.select(b, MemoryOp::Edit, {39, 1});
    const auto job = f.job();
    MemoryPlan plan{};
    CHECK(planMemory(f.request, plan).ok());
    auto storage = f.storage;
    storage.workspaceBytes = plan.workspaceBytes;
    storage.count = plan.records;
    storage.payloadBytes = 1;
    auto validate = [&](auto change, Err err) {
        auto bad = storage;
        change(bad);
        CHECK(d.writeOnce(job, f.request, f.grant, bad, history).status().is(err) && !f.trace.total);
    };
    validate([](auto& v) { --v.workspaceBytes; }, Err::BufferTooSmall);
    validate([](auto& v) { --v.count; }, Err::BufferTooSmall);
    validate([](auto& v) { v.count = SIZE_MAX; }, Err::InvalidArgument);
    validate([](auto& v) { v.workspaceBytes = SIZE_MAX; }, Err::InvalidArgument);
    validate([](auto& v) { v.workspace = reinterpret_cast<std::uint8_t*>(v.records); }, Err::InvalidArgument);
    validate([](auto& v) { v.records = reinterpret_cast<UnitResult*>(reinterpret_cast<std::uint8_t*>(v.records) + 1); },
             Err::InvalidArgument);

    std::array<std::uint8_t, 32> expected{};
    for (std::size_t n = 0; n < expected.size(); ++n) expected[n] = static_cast<std::uint8_t>(n);
    storage.expected = expected.data();
    storage.expectedBytes = width;
    validate([](auto& v) { --v.expectedBytes; }, Err::BufferTooSmall);
    validate([](auto& v) { v.expected = v.workspace; }, Err::InvalidArgument);
    auto* bytes = b ? f.page.bytes.data() : f.row.bytes.data();
    for (auto at : {33u, 39u}) {
        f.select(b);
        const auto admitted = f.job();
        CHECK(d.checkAccess(f.request, f.grant).ok() && checkStorage(f.request, storage).ok());
        CHECK(!f.trace.total && std::equal(expected.begin(), expected.begin() + width, bytes + 32));
        bytes[at] = 0xa5;
        const auto changed = d.writeOnce(admitted, f.request, f.grant, storage, history);
        CHECK(changed.status().is(Err::StalePreimage) && !changed.wear() && !changed.skipped && !f.stages());
        CHECK(f.records[0].compare && f.records[0].compare->is(Err::StalePreimage) && !f.records[0].attempt);
        bytes[at] = expected[at - 32];
    }
    f.select(b);
    CHECK(d.writeOnce(f.job(), f.request, f.grant, storage, history).status().ok() && f.copies() == 1);
    f.select(b);
    const auto skip = editWithHelper(f, f.job(), Helper::UpdateByte);
    CHECK(skip.status().ok() && skip.skipped == 1 && skip.verified == 1 && !skip.wear() && f.copies() == 1);
    const auto count = f.trace.total;
    f.select(b);
    const auto change = d.updateByte(f.job(), f.request, f.grant, 0x55, f.storage, history);
    CHECK(change.status().ok() && change.wear() == 1 && bytes[39] == 0x55 && f.trace.total > count);

    // A cross-unit fill reaches exactly the requested edges and preserves both neighbors.
    f.select(b, MemoryOp::Edit, {width - 1, 2});
    const auto left = bytes[width - 2];
    const auto right = bytes[width + 1];
    const auto filled = editWithHelper(f, f.job(), Helper::FillVerify);
    CHECK(filled.status().ok() && filled.wear() == 2 && filled.verified == 2);
    CHECK(bytes[width - 1] == 0xa5 && bytes[width] == 0xa5 && bytes[width - 2] == left && bytes[width + 1] == right);
    f.select(b, MemoryOp::Edit, {width - 1, 2});
    f.bytes[1] = 0x92;
    const auto mixed = editWithHelper(f, f.job(), Helper::Update);
    CHECK(mixed.status().ok() && mixed.skipped == 1 && mixed.wear() == 1 && mixed.verified == 2);
    CHECK(f.records[0].skipped && !f.records[0].attempt && f.records[1].attempt == AttemptKind::Ordinary);
    if (!b) {
        f.select(false, MemoryOp::Edit, {31, 2});
        f.row.controls[1] = 0x55;
        f.history.expected = f.row.controls;
        const auto protectedFill = editWithHelper(f, f.job(), Helper::Fill);
        CHECK(protectedFill.status().is(Err::Protected) && !protectedFill.wear() &&
              !protectedFill.accepted && !protectedFill.verified);
    }
}

// The peer's 64-byte chunk limit is irrelevant here. Exercise a 65-byte
// edit at 1, with one equal interior unit and two bytes in the last unit.
void longFill(bool b) {
    const auto width = b ? 32u : 8u;
    const auto units = b ? 3u : 9u;
    const auto middle = units / 2;
    const auto preimages = 2 + (2 * units + (b ? 0u : 2u)) * 136;
    const auto stride = b ? 362u : 363u;
    const auto completion = preimages + (units - 2) * stride + (b ? 89u : 90u);
    for (bool lost : {false, true}) {
        for (auto helper : {Helper::Explicit, Helper::Update, Helper::WriteVerify, Helper::Fill, Helper::FillVerify}) {
            Time time{};
            Upstream shared{};
            Mixed f(time, shared);
            f.select(b, MemoryOp::Edit, {1, 65});
            auto* image = b ? f.page.bytes.data() : f.row.bytes.data();
            std::fill_n(image + middle * width, width, std::uint8_t{0xa5});
            std::array<std::uint8_t, 65> payload{};
            payload.fill(0xa5);
            std::array<std::uint8_t, 165> scratch{};
            std::array<UnitResult, 9> records{};
            MemoryPlan plan{};
            CHECK(planMemory(f.request, plan).ok() && plan.records == units && plan.copies == units);
            CHECK(plan.workspaceBytes == (b ? 165u : 101u));
            f.storage = {payload.data(), payload.size(), scratch.data(), plan.workspaceBytes, records.data(), units};
            const auto job = f.job();
            // Even the equal unit requires a reserve until its final preimage.
            f.grant.copies = units - 1;
            CHECK(editWithHelper(f, job, helper).status().is(Err::Protected) && !f.trace.total);
            f.grant.copies = units;
            if (lost) {
                f.bridge.faults[0] = {completion, Fault::Partial, 1, Err::Timeout};
                f.bridge.faults[1] = {completion + 1, Fault::BackendFull};
            }
            const auto w = editWithHelper(f, job, helper);
            CHECK(w.status().is(lost ? Err::Timeout : Err::Ok) && spans(w.risk, 0, units * width));
            CHECK(w.skipped == width && w.accepted == 65 - width && w.verified == (lost ? 63u : 65u));
            CHECK(w.completed == w.verified && w.possibleCopies == unsigned(lost));
            CHECK(w.confirmedCopies == units - 1 - unsigned(lost) && f.copies() == units - 1);
            CHECK(f.stages() == f.copies() && f.row.controls == open);
            CHECK(f.trace.total == (lost ? completion + 3 : preimages + (units - 1) * stride + 1));
            if (lost) {
                CHECK(spans(w.failed, 64, width) && spans(w.uncertain, 64, width));
                CHECK(w.transfer.primary.detail == -7 && w.transfer.cleanup && w.transfer.cleanup->detail == -17);
            } else CHECK(!w.failed && !w.uncertain && w.transfer.cleanup && w.transfer.cleanup->ok());
            for (auto i = 0u; i < units; ++i) {
                const auto& r = records[i];
                CHECK(r.compare && r.compare->ok() && r.skipped == (i == middle));
                if (r.skipped) CHECK(!r.attempt && !r.write && !r.verify);
                else {
                    CHECK(r.attempt == AttemptKind::Ordinary);
                    if (lost && i + 1 == units) CHECK(r.copy == CopyState::Possible && !r.verify);
                    else CHECK(r.copy == CopyState::Confirmed && r.verify && r.verify->ok());
                }
            }
            // Even lost completion can leave the entire requested image on the fake.
            for (auto i = 0u; i < units * width; ++i)
                CHECK(image[i] == (i >= 1 && i <= 65 ? 0xa5u : i % width));
        }
    }
}

void helperMutationFailures(bool b) {
    const x::Path path(b ? ProfileId::Ds24b33 : a2, MemoryOp::Edit);
    for (auto helper : {Helper::Update, Helper::WriteVerify, Helper::WriteOnce, Helper::WriteByte,
                        Helper::UpdateByte, Helper::WriteValue, Helper::Fill, Helper::FillVerify}) {
        Time time{};
        Upstream shared{};
        Mixed f(time, shared);
        f.select(b);
        static Capture log;
        log.attach(f);
        log.corruptAfter = path.trigger;
        const auto result = editWithHelper(f, f.job(), helper);
        log.corruptAfter.reset();
        CHECK(result.status().is(Err::VerifyMismatch) && result.wear() == 1 && !result.verified);
        CHECK(f.records[0].verify && f.records[0].verify->is(Err::VerifyMismatch));
        CHECK(f.copies() == 1 && f.stages() == 1 && log.count == path.size);
    }
    for (auto helper : {Helper::Update, Helper::WriteVerify, Helper::Fill, Helper::FillVerify}) {
        Time time{};
        Upstream shared{};
        Mixed f(time, shared);
        const auto width = path.width;
        f.select(b, MemoryOp::Edit, {width - 1, width + 2});
        f.grant.copies = 3;
        std::array<UnitResult, 3> records{};
        std::array<std::uint8_t, 180> scratch{};
        f.storage.workspace = scratch.data();
        f.storage.workspaceBytes = scratch.size();
        f.storage.records = records.data();
        f.storage.count = records.size();
        f.bytes.fill(0xa5);
        constexpr auto frame = 136u;
        const auto preimages = 2 + (b ? 6u : 8u) * frame;
        const auto stride = b ? 362u : 363u;
        const auto thirdCompletion = preimages + 2 * stride + (b ? 87u : 88u) + 2;
        f.bridge.faults[0] = {thirdCompletion, Fault::Fail};
        const auto result = editWithHelper(f, f.job(), helper);
        CHECK(result.status().is(Err::Transport) && result.verified == width + 1 && result.wear() == 3);
        CHECK(result.confirmedCopies == 2 && result.possibleCopies == 1 && spans(result.uncertain, 2 * width, width));
        CHECK(records[0].attempt == AttemptKind::Ordinary && records[1].attempt == AttemptKind::Ordinary &&
              records[2].attempt == AttemptKind::Ordinary);
    }
}

enum class Observation { Match, Conflict, Replacement };

void reconcile(bool b, bool interrupted, Observation outcome) {
    Time time{};
    Upstream shared{};
    Mixed f(time, shared), peer(time, shared);
    f.select(b);
    peer.select(!b, MemoryOp::Read);
    const auto peerRows = peer.row.bytes;
    const auto peerPages = peer.page.bytes;
    const x::Path path(f.request.source.identity.profile, MemoryOp::Edit);
    f.bridge.faults[0] = interrupted ? Injection{path.trigger + 1, Fault::Interrupted}
                                    : Injection{path.completion, Fault::Fail};
    const auto prior = f.write(f.job());
    CHECK(prior.status().detail == -7 && prior.possibleCopies == 1 && spans(prior.uncertain, 32, path.width));
    CHECK(f.copies() == 1 && f.stages() == 1 && !prior.verified);
    CHECK(!f.bridge.powered() && time.us >= f.bridge.safeAt());
    // The failed master may still own its line. It cannot keep the
    // upstream bus or affect a read of the other part on another port.
    const auto calls = f.trace.total;
    CHECK(!peer.trace.total && !shared.lease);
    const auto observation = peer.read(peer.job());
    CHECK(observation.status().ok() && observation.result.validPrefix == 1 && peer.bytes[0] == 7);
    CHECK(f.trace.total == calls && !shared.lease && peer.trace.total == 139);
    f.select(b, MemoryOp::Corroborate, {32, path.width});
    const auto rows = f.row.bytes;
    const auto pages = f.page.bytes;
    if (outcome == Observation::Replacement) {
        f.replaceTarget();
        ++f.wire.owner.connection;
    }
    TransportBounds limits{};
    CHECK(f.drivers[b].estimateCheck(true, false, limits).ok());
    const BusRequest check{f.bus.binding(), f.wire.owner.connection, {time.caller, limits.jobUs}, limits};
    const auto identity = f.drivers[b].recover(check);
    const auto start = interrupted ? 0u : 1u;
    const auto bits = outcome == Observation::Replacement ? 56u : 64u;
    if (!interrupted) CHECK(f.trace.events[0].op == Op::Acquire);
    CHECK(f.trace.total == start + 5 + bits && f.trace.events[start].op == Op::Recover);
    CHECK(f.trace.events[start + 1].op == Op::Select);
    CHECK(f.trace.events[start + 2].op == Op::Reset && f.trace.events[start + 3].data[0] == 0xf0);
    for (std::size_t i = 0; i < bits; ++i) {
        const auto& triplet = f.trace.events[start + 4 + i];
        CHECK(triplet.op == Op::Triplet && triplet.argument == (path.romBit(i) != 0));
        if (outcome != Observation::Replacement || i < 55) CHECK(triplet.data[2] == path.romBit(i));
    }
    CHECK(f.trace.events[start + 4 + bits].op == Op::Unlock);
    if (outcome == Observation::Replacement) {
        CHECK(identity.status().is(Err::NoDevice) && f.drivers[b].state() == DriverState::Offline);
        CHECK(f.trace.events[start + 4 + 55].data[2] != path.romBit(55));
    } else {
        CHECK(identity.status().ok());
        f.trace.total = f.trace.size = 0;
        // Search, Match and F0/TA precede each full frame. Corrupt only
        // a preserved neighbor in the second independent observation.
        constexpr std::size_t firstData = 2 + 66 + 2 + 1;
        constexpr auto secondData = firstData + 136;
        const bool conflict = outcome == Observation::Conflict;
        if (conflict) f.bridge.faults[0] = {secondData, Fault::Flip, 9};
        const auto fresh = f.read(f.job());
        CHECK(f.trace.total == 275 && fresh.acquisitions == 2);
        for (auto index : {firstData, secondData}) {
            const auto& command = f.trace.events[index - 1];
            const auto& data = f.trace.events[index];
            CHECK(command.op == Op::Write && command.transferred == 3 && command.data[0] == 0xf0 &&
                  command.data[1] == 32 && command.data[2] == 0);
            CHECK(data.op == Op::Read && data.transferred == path.width);
        }
        if (conflict) {
            CHECK(fresh.status().is(Err::ConflictingReads) && !fresh.result.validPrefix);
            CHECK(spans(fresh.result.failed, 0, path.width) && fresh.result.transfer.index == 1);
        } else {
            CHECK(fresh.status().ok() && fresh.result.validPrefix == path.width);
            for (std::size_t i = 0; i < path.width; ++i) CHECK(f.bytes[i] == (i == 7 ? 0xa5 : i));
        }
    }
    CHECK(f.stages() == 1 && f.copies() == 1 && f.row.bytes == rows && f.page.bytes == pages);
    CHECK(peer.trace.total == 139 && peer.row.bytes == peerRows && peer.page.bytes == peerPages);
    CHECK(peer.row.controls == open && !peer.stages() && !shared.lease);
    CHECK(prior.possibleCopies == 1 && !prior.verified && spans(prior.uncertain, 32, path.width));
}

// The executor reserves the next acquisition before considering a
// maintenance call. Its release time is absolute on the virtual clock.
struct Reservation {
    std::uint64_t acquisitionAt;
    bool admits(std::uint64_t now, const TransportBounds& cost) const {
        return acquisitionAt >= now && cost.jobUs <= acquisitionAt - now;
    }
    bool overlaps(const Event& e) const { return e.start < acquisitionAt && e.end > acquisitionAt; }
};

struct Competition {
    Mixed& active;
    Mixed& other;
    BusRequest call;
    unsigned invocations{};
    bool admitted{};

    static void run(void* context) {
        auto& self = *static_cast<Competition*>(context);
        ++self.invocations;
        auto& f = self.active;
        auto& peer = self.other;
        CHECK(f.bridge.powered());
        const auto count = f.trace.total;
        CHECK(f.drivers[f.b].probe(self.call).status().is(Err::Busy));
        CHECK(f.drivers[!f.b].probe(self.call).status().is(Err::Busy));
        CHECK(f.trace.total == count);
        // The timer is autonomous. Budget nested work inside Complete's
        // callback allowance, reserving its own upstream transfer and
        // leaving the full hold and recovery allowance untouched.
        TransportBounds bounds{};
        CHECK(estimate(peer.port, {1, 0, 1, 0, {}, false, true}, bounds).ok());
        CHECK(bounds.jobUs == 5 * peer.port.callbackUs && bounds.blockingUs == bounds.jobUs);
        const auto before = f.time.us;
        const Reservation resume{before + f.port.callbackUs - f.port.upstreamUs};
        self.admitted = resume.admits(before, bounds);
        if (!self.admitted) return;
        const BusRequest check{peer.bus.binding(), 1, {f.time.caller, bounds.jobUs}, bounds};
        CHECK(peer.bus.recover(check).status().ok());
        CHECK(f.time.us > before && f.time.us - before <= bounds.blockingUs && f.bridge.powered());
        CHECK(f.time.us <= resume.acquisitionAt);
        CHECK(peer.trace.compare({Op::Acquire, Op::Recover, Op::Select, Op::Reset, Op::Unlock}) == Difference::Match);
        CHECK(peer.trace.events[3].reply.resetHighNs >= 480000 && peer.trace.events[3].reply.idleNs >= 5000);
    }
};

void timing(bool b, Mixed& f, Mixed& peer, bool extraUs) {
    f.select(b);
    peer.select(!b);
    const auto untouchedRows = peer.row.bytes;
    const auto untouchedPages = peer.page.bytes;
    const x::Path path(f.request.source.identity.profile, MemoryOp::Edit);
    const auto call = f.job();
    const auto& bounds = call.limits;
    // The successful trace has Arm, Final, Complete. The stage 6
    // estimate also allows disputed Disarm and both autonomous timers.
    const auto callbacks = path.size + 1;
    const auto bound = callbacks * 50000 + 10 + 10012;
    CHECK(bounds.jobUs == bound && bounds.blockingUs == bound);
    for (auto use : {bounds.wire, bounds.master, bounds.cpu})
        CHECK(use.totalUs == bound && use.longestUs == bound);
    CHECK(bounds.upstream.longestUs == 4 && bounds.upstream.totalUs == callbacks * 4);
    CHECK(bounds.power.totalUs == 210022 && bounds.power.longestUs == bounds.power.totalUs);

    const auto start = f.time.us;
    const Reservation window{start + bound + unsigned(extraUs)};
    CHECK(!Reservation{start + bound - 1}.admits(start, bounds));
    CHECK(Reservation{start + bound}.admits(start, bounds));
    CHECK(Reservation{start + bound + 1}.admits(start, bounds));
    auto shortCall = call;
    --shortCall.deadline.budgetUs;
    const auto refused = f.write(shortCall);
    CHECK(refused.status().is(Err::Timeout) && !refused.wear());
    CHECK(!f.trace.total && !peer.trace.total && f.time.us == start);

    static Capture log;
    log.attach(f);
    Competition contest{f, peer, call};
    if (extraUs) {
        f.bridge.executor = &contest;
        f.bridge.duringHold = Competition::run;
    }
    f.bridge.faults[0] = {1, Fault::LongSelect};
    auto admitted = call;
    admitted.deadline.budgetUs += unsigned(extraUs);
    CHECK(window.admits(start, bounds));
    const auto w = f.write(admitted);
    f.bridge.duringHold = nullptr;
    f.bridge.executor = nullptr;
    f.trace.observe = nullptr;
    CHECK(w.status().ok() && w.confirmedCopies == 1 && w.verified == 1);
    CHECK(log.count == path.size && contest.invocations == unsigned(extraUs));
    // Five peer callbacks cost either 250,000 or 7,500 us.
    CHECK(contest.admitted == (extraUs && peer.port.callbackUs == 1500));
    log.prefix(path, path.size);
    const auto& events = log.events;
    CHECK(events[1].end - events[1].start == 50000);
    const auto elapsed = f.time.us - start;
    CHECK(elapsed <= bounds.blockingUs && f.time.us <= window.acquisitionAt);
    CHECK(events[0].start == start && events[path.size - 1].end == f.time.us);
    const auto& armed = events[path.trigger - 1];
    const auto& edge = events[path.trigger];
    const auto& drained = events[path.trigger + 1];
    const auto hold = b ? 5001u : 10006u;
    CHECK(armed.duration == hold && edge.lowNs == 61000 && drained.reply.heldUs == hold);
    CHECK(drained.end >= edge.end + hold + 5 && drained.end - armed.start <= bounds.power.longestUs);
    CHECK(!f.bridge.powered() && f.time.us >= f.bridge.safeAt());
    std::uint64_t upstream{};
    for (std::size_t i = 0; i < log.count; ++i) {
        const auto& e = events[i];
        CHECK(!window.overlaps(e) && e.upstreamUs <= bounds.upstream.longestUs);
        upstream += e.upstreamUs;
        if (e.op == Op::Reset) CHECK(e.reply.resetHighNs >= 480000 && e.reply.idleNs >= 5000);
        if (e.op != Op::Complete) CHECK(e.end - e.start <= 50000);
    }
    CHECK(upstream <= bounds.upstream.totalUs);
    CHECK(peer.row.bytes == untouchedRows && peer.page.bytes == untouchedPages);
    if (contest.admitted) {
        const auto& reset = peer.trace.events[3];
        CHECK(reset.start >= edge.end && reset.end <= edge.end + hold);
        CHECK(Reservation{reset.start + 1}.overlaps(drained));
        CHECK(reset.upstreamStart + reset.upstreamUs <= drained.upstreamStart);
    } else CHECK(!peer.trace.total);
}

void executor(bool reverse) {
    Time time{};
    Upstream shared{};
    Mixed left(time, shared), right(time, shared);
    auto& firstPort = reverse ? right : left;
    auto& secondPort = reverse ? left : right;
    time.caller = UINT32_MAX - 100;
    timing(reverse, firstPort, secondPort, false);
    timing(!reverse, firstPort, secondPort, true);
    // Reprice the idle port for small blocks and bounded recovery.
    ++firstPort.wire.owner.configuration;
    firstPort.reconfigure(1500, 2);
    timing(!reverse, secondPort, firstPort, true);
    timing(reverse, secondPort, firstPort, true);
    for (const auto* port : {&left, &right}) {
        CHECK(port->script.copies == 1 && port->page.copies == 1 && port->row.controls == open);
        CHECK(port->row.bytes[39] == 0xa5 && port->page.bytes[39] == 0xa5);
    }
    CHECK(!shared.lease);
}

void replacementAndReuse(bool large) {
    Time time{};
    Upstream shared{};
    Mixed first(time, shared), peer(time, shared);
    first.select(large, MemoryOp::Read);
    peer.select(large, MemoryOp::Corroborate);
    const auto removed = first.request.source;
    const auto kept = first.drivers[!large].getSettings().config.rom;
    const auto staleJob = first.job();
    first.replaceTarget();
    ++first.wire.owner.connection;
    std::uint8_t sentinel = 0xcc;
    auto refused = first.drivers[large].readByte(staleJob, first.request, first.grant, sentinel);
    CHECK(refused.status().is(Err::StaleBinding) && sentinel == 0xcc);
    CHECK(!first.copies() && !peer.trace.total);

    auto& replacement = first.drivers[large];
    auto replacementConfig = replacement.getSettings().config;
    auto& installed = first.wire.devices[large];
    replacementConfig.rom = installed.rom;
    ++replacementConfig.identity.provenance;
    // Install a distinct fixture image and begin a new claim in the old slot.
    ReadImage replacementRow{};
    Ds24b33Image replacementPage{};
    replacementRow.bytes[39] = replacementPage.bytes[39] = 0x5a;
    if (large) installed.ds24b33 = &replacementPage;
    else installed.image = &replacementRow;
    first.wire.owner.exclusiveRom = installed.rom;
    TransportBounds check{};
    CHECK(first.bus.estimateSearch(1, false, check).ok());
    CHECK(replacement.begin(first.bus, replacementConfig,
                            {first.bus.binding(), 2, {time.caller, check.jobUs}, check}).status().ok());
    first.select(large, MemoryOp::Read);
    first.request.source.connection = 2;
    first.grant.source = first.request.source;
    auto installedJob = first.job();
    installedJob.connection = 2;
    CHECK(replacement.readByte(installedJob, first.request, first.grant, sentinel).status().ok() && sentinel == 0x5a);

    // The route epoch is unchanged. Refresh the surviving claim against
    // the owner's new connection before using it again.
    first.select(!large, MemoryOp::Corroborate);
    first.request.source.connection = 2;
    first.grant.source = first.request.source;
    auto job = first.job();
    job.connection = 2;
    auto& survivor = first.drivers[!large];
    CHECK(survivor.estimateCheck(false, false, check).ok());
    CHECK(survivor.initialize({job.binding, 2, {time.caller, check.jobUs}, check}).status().ok());
    CHECK(first.bus.binding().epoch == removed.binding.epoch && survivor.getSettings().config.rom == kept);
    CHECK(replacement.getSettings().config.rom == installed.rom && installed.rom != removed.rom);

    // Reuse exactly the same caller memory across masters, then destroy it.
    // The returned snapshots and subsequent diagnostics remain usable.
    MemoryRead saved{}, elsewhere{};
    std::uint32_t checksum{};
    {
        std::array<std::uint8_t, 66> scratch{};
        scratch.fill(0xcc);
        std::uint8_t value{};
        const auto size = large ? 16u : 64u;
        MemoryPlan planned{};
        const auto passive = [&] {
            return first.trace.total + first.trace.clocks + first.trace.owners + first.trace.snapshots;
        };
        const auto before = passive();
        const auto snapshot = survivor.getSettings();
        CHECK(survivor.isBound() && survivor.isInitialized() && survivor.isOnline());
        CHECK(survivor.isCurrent(first.request.source, snapshot.generation));
        CHECK(survivor.estimateCheck(false, false, check).ok());
        CHECK(planMemory(first.request, planned).ok() && planned.workspaceBytes == size);
        CHECK(passive() == before);
        job.deadline.startUs = time.caller;
        const auto shortRead = survivor.readByte(job, first.request, first.grant, value, {scratch.data() + 1, size - 1});
        CHECK(shortRead.status().is(Err::BufferTooSmall) && !value && passive() == before);
        saved = survivor.readByte(job, first.request, first.grant, value, {scratch.data() + 1, size});
        CHECK(saved.status().ok() && value == 7 && saved.result.validPrefix == 1);
        CHECK(scratch.front() == 0xcc && scratch[size + 1] == 0xcc);
        scratch.fill(0xcc);
        const auto otherSize = large ? 64u : 16u;
        CHECK(planMemory(peer.request, planned).ok() && planned.workspaceBytes == otherSize);
        elsewhere = peer.drivers[large].crc32(peer.job(), peer.request, peer.grant, checksum,
                                             {scratch.data() + 1, otherSize});
        CHECK(scratch.front() == 0xcc && scratch[otherSize + 1] == 0xcc);
        scratch.fill(0x55);
        CHECK(elsewhere.status().ok() && checksum == 0x4c667a2e);
    }
    CHECK(saved.status().ok() && saved.source.rom == kept && saved.source.connection == 2);
    CHECK(elsewhere.status().ok() && elsewhere.source.rom == removed.rom && elsewhere.source.connection == 1);
    CHECK(!first.copies() && !peer.copies() && !shared.lease);
    CHECK(survivor.probe({job.binding, 2, {time.caller, check.jobUs}, check}).status().ok());

    // Drop the borrowed edit buffers and evidence, then reuse the driver.
    // A summary must remain independent of both the slots and the next call.
    peer.select(large);
    WriteResult savedEdit{};
    {
        MemoryPlan plan{};
        CHECK(planMemory(peer.request, plan).ok() && plan.records == 1);
        const auto capacity = large ? 101u : 37u;
        CHECK(plan.workspaceBytes == capacity);
        std::array<std::uint8_t, 103> scratch{};
        scratch.fill(0xcc);
        std::uint8_t payload = 0xa5;
        UnitResult record{};
        MemoryStorage edit{&payload, 1, scratch.data() + 1, capacity, &record, 1};
        savedEdit = peer.drivers[large].writeOnce(peer.job(), peer.request, peer.grant, edit,
                                                  large ? nullptr : &peer.history);
        CHECK(record.copy == CopyState::Confirmed && record.verify && record.verify->ok());
        CHECK(scratch.front() == 0xcc && scratch[capacity + 1] == 0xcc);
        record = {};
        scratch.fill(0);
        payload = 0;
    }
    peer.select(large, MemoryOp::Read);
    CHECK(peer.read(peer.job()).status().ok() && peer.bytes[0] == 0xa5 && peer.copies() == 1);
    CHECK(savedEdit.status().ok() && savedEdit.confirmedCopies == 1 && savedEdit.verified == 1 &&
          spans(savedEdit.risk, 32, large ? 32u : 8u) && savedEdit.transfer.cleanup && savedEdit.transfer.cleanup->ok());
    CHECK(!first.copies() && !shared.lease);
}

void bridgeConflict(bool b) {
    Time time{};
    Upstream shared{};
    Mixed f(time, shared);
    f.select(b);
    char foreign{};
    shared.lease = &foreign;
    const auto blocked = f.write(f.job());
    CHECK(blocked.status().is(Err::Busy) && !blocked.wear() && !f.stages());
    CHECK(f.trace.compare({Op::Acquire, Op::Select, Op::Unlock}) == Difference::Match);
    CHECK(shared.lease == &foreign && !f.trace.events[1].upstreamUs);
    shared.lease = nullptr;
    f.select(b);
    const auto old = f.job();
    ++f.wire.owner.configuration;
    CHECK(f.write(old).status().is(Err::StaleBinding) && !f.trace.total);
    f.reconfigure(f.port.callbackUs + 1, f.port.maxTxBytes);
    f.select(b);
    auto fresh = f.job();
    auto stale = fresh;
    stale.limits = old.limits;
    CHECK(fresh.limits.jobUs > old.limits.jobUs);
    CHECK(!f.write(stale).status().ok() && !f.trace.total);
    CHECK(f.write(fresh).verified == 1 && f.copies() == 1);
}

void bridgeStateLoss(bool b, Op interrupted, Fault fault = Fault::BridgeReset) {
    const x::Path path{b ? ProfileId::Ds24b33 : a2, MemoryOp::Read};
    const auto end = path.calls.begin() + static_cast<std::ptrdiff_t>(path.size);
    const auto boundary = std::find_if(path.calls.begin(), end, [interrupted](const x::Step& step) {
        return step.op == interrupted;
    });
    CHECK(boundary != end);
    if (boundary == end) return;
    const auto ordinal = static_cast<std::size_t>(boundary - path.calls.begin());
    Time time{};
    Upstream upstream{};
    Mixed f(time, upstream);
    f.select(b, MemoryOp::Read);
    Capture log;
    log.attach(f);
    const auto before = f.port.master(f.port.context);
    f.bridge.faults[0] = {ordinal, fault};
    const auto read = f.read(f.job());
    const bool lost = fault == Fault::LostChannelReadback;
    CHECK(read.status().is(lost ? Err::Timeout : Err::StaleBinding) && !read.result.validPrefix);
    if (lost) {
        const auto& select = log.events[ordinal];
        CHECK(select.selectCode == 0xf0 && !select.readback && select.upstreamUs);
        CHECK(select.reply.status.is(Err::Timeout) && read.result.transfer.phase == ProtocolPhase::Select);
    }
    CHECK(read.result.transfer.rxBytes == boundary->count && read.result.transfer.cleanup &&
          !read.result.transfer.cleanup->ok());
    log.prefix(path, ordinal + 1);
    CHECK(log.count == ordinal + 1 && !f.stages() && !f.copies() && !upstream.lease);
    const auto peer = f.bridge.port(1);
    const auto after = peer.master(peer.context);
    CHECK(after.generation == before.generation + 1 && !after.route && !after.apu && !after.speed);
    CHECK(after.assist == Assist::Uncertain && after.lease && after.lease == log.events[ordinal].leaseBefore);
    CHECK(after.reserved && after.reserved->channel == f.port.line.channel);

    const auto peerLine = searchLine(peer);
    auto peerPort = peer;
    peerPort.envelope = &peerLine;
    peerPort.callbackUs = f.port.callbackUs;
    TransportBounds bounds{};
    CHECK(estimate(peerPort, {}, bounds).ok());
    Bus sibling;
    CHECK(sibling.bind({peerPort, nullptr, 0, false, clientSelection}).is(Err::Busy));
    CHECK(log.count == ordinal + 1 && !upstream.lease);

    // Reuse the retained key. No wire reset until recovery and fresh
    // channel readback. The old driver generation must stay stale.
    CHECK(estimate(f.port, {1, 0, 1, 0, {}, false, true}, bounds).ok());
    CHECK(f.bus.recover({f.bus.binding(), 1, {time.caller, bounds.jobUs}, bounds}).status().ok());
    const auto* recovery = &log.events[ordinal + 1];
    CHECK(log.count == ordinal + 5 && recovery[0].op == Op::Recover &&
          recovery[0].leaseBefore == after.lease && recovery[1].op == Op::Select &&
          recovery[1].selectCode == 0xf0 && recovery[1].readback == 0xb8 &&
          recovery[2].op == Op::Reset && recovery[3].op == Op::Unlock);
    const auto restored = peer.master(peer.context);
    CHECK(restored.generation == after.generation && restored.assist == Assist::Off &&
          restored.route && restored.route->channel == 0 && restored.speed == WireSpeed::Standard &&
          restored.apu == false && !restored.lease && !restored.reserved && !upstream.lease);
    CHECK(f.drivers[b].state() == DriverState::Offline);
    CHECK(f.read(f.job()).status().is(Err::Protected) && log.count == ordinal + 5);
    f.select(!b, MemoryOp::Read);
    CHECK(f.read(f.job()).status().is(Err::StaleBinding) && !f.trace.total);
}
} // namespace

int main(int argc, char** argv) {
    const bool full = argc == 2 && std::strcmp(argv[1], "--full") == 0;
    if (!full && argc != 1) return 2;
    codecs();
    const auto total = matrix(full);
    const auto diagnosticCases = diagnostics(full);
    for (bool reverse : {false, true}) {
        shortBlock(reverse);
        executor(reverse);
        replacementAndReuse(reverse);
        bridgeConflict(reverse);
        bridgeStateLoss(reverse, Op::Select);
        bridgeStateLoss(reverse, Op::Select, Fault::LostChannelReadback);
        bridgeStateLoss(reverse, Op::Read);
    }
    for (bool b : {false, true}) {
        helperLimits(b);
        helperReads(b);
        helperWrites(b);
        longFill(b);
        typedEdit<ByteOrder::Little>(b, 7);
        typedEdit<ByteOrder::Big>(b, 7);
        if (b) {
            typedEdit<ByteOrder::Little>(b, 31);
            typedEdit<ByteOrder::Big>(b, 31);
        }
        helperMutationFailures(b);
        policies(b);
        crossingEdit(b);
        for (auto outcome : {Observation::Match, Observation::Conflict, Observation::Replacement}) {
            reconcile(b, false, outcome);
            reconcile(b, true, outcome);
        }
    }
    std::printf("%zu ordinary and %zu diagnostic callback cases, %d failures\n", total, diagnosticCases, failures);
    return failures != 0;
}
