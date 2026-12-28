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
        circuit.releaseUs = 10011;
        line = copyLine(circuit, true);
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
        CHECK(bus.bind({port, claims, 2}).ok());
        for (bool large : {false, true}) {
            const auto rom = large ? x::pageRom : x::rowRom;
            const auto id = large ? ProfileId::Ds24b33 : a2;
            wire.owner.exclusiveRom = rom;
            const Config config{rom, {id, 19}, {line.id, id, 2800, 5250, -40, 85}, true};
            TransportBounds init{};
            CHECK(bus.estimateSearch(1, false, init).ok());
            CHECK(drivers[large].begin(bus, config, {bus.binding(), 1, {time.caller, init.jobUs}, init}).status().ok());
        }
    }

    void reconfigure(std::uint32_t callbackUs, std::size_t block) {
        CHECK(drivers[0].end().ok() && drivers[1].end().ok() && bus.end().ok());
        CHECK(bus.bind({port, claims, 2}).is(Err::StaleBinding));
        port.line.configuration = wire.owner.configuration;
        circuit.line = port.line;
        line = copyLine(circuit, true);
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
            if (step.op == Op::Triplet) CHECK(e.argument == (step.bytes[2] != 0));
        }
    }
};

bool spans(std::optional<Range> actual, std::size_t start, std::size_t length) {
    return actual && actual->offset == start && actual->length == length;
}

void one(const x::Path& path, const x::Case& c) {
    static Capture log;
    Time time{};
    Upstream upstream{};
    Mixed f(time, upstream);
    f.select(path.page, path.operation);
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
        const auto w = f.write(f.job());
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
        const auto r = f.read(f.job());
        transfer = r.result.transfer;
        CHECK(r.status().is(c.expected) && !f.stages());
        CHECK(r.result.validPrefix == unsigned(unlock && !stale && !cancelled));
        if (r.result.validPrefix) CHECK(f.bytes[0] == 7);
    }

    CHECK(transfer.status().is(c.expected));
    if (refusal || c.fault == Fault::Interrupted) CHECK(transfer.status().detail == -7);
    CHECK(log.count == f.trace.total && log.count > c.event && log.events[c.event].fault == c.fault);
    const auto prefix = finishUnit ? path.size : c.event + 1;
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
        std::fprintf(stderr, "profile %u op %u phase %u event %zu callback %u fault %u disarm %u status %s cleanup %s total %zu\n",
            unsigned(c.profile), unsigned(c.operation), unsigned(c.phase), c.event, unsigned(op), unsigned(c.fault),
            unsigned(c.disarm), toString(transfer.status().code),
            transfer.cleanup ? toString(transfer.cleanup->code) : "none", log.count);
    }
}

std::size_t matrix(bool full) {
    std::size_t total{};
    for (auto id : {a2, ProfileId::Ds24b33}) {
        for (auto op : {MemoryOp::Read, MemoryOp::Corroborate, MemoryOp::Edit}) {
            const x::Path path(id, op);
            one(path, {id, op, x::Phase::Cleanup, path.size - 1, Fault::None, Err::Ok});
            ++total;
            x::cases(path, full, [&](const x::Case& c) {
                one(path, c);
                ++total;
            });
        }
    }
    return total;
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
    const auto bound = callbacks * 50000 + 10 + 10011;
    CHECK(bounds.jobUs == bound && bounds.blockingUs == bound);
    for (auto use : {bounds.wire, bounds.master, bounds.cpu})
        CHECK(use.totalUs == bound && use.longestUs == bound);
    CHECK(bounds.upstream.longestUs == 4 && bounds.upstream.totalUs == callbacks * 4);
    CHECK(bounds.power.totalUs == 210021 && bounds.power.longestUs == bounds.power.totalUs);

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
    CHECK(sibling.bind({peerPort}).is(Err::Busy));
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
    const auto total = matrix(full);
    for (bool reverse : {false, true}) {
        executor(reverse);
        bridgeConflict(reverse);
        bridgeStateLoss(reverse, Op::Select);
        bridgeStateLoss(reverse, Op::Select, Fault::LostChannelReadback);
        bridgeStateLoss(reverse, Op::Read);
    }
    for (bool b : {false, true}) {
        policies(b);
        crossingEdit(b);
        for (auto outcome : {Observation::Match, Observation::Conflict, Observation::Replacement}) {
            reconcile(b, false, outcome);
            reconcile(b, true, outcome);
        }
    }
    std::printf("%zu cross-profile cases, %d failures\n", total, failures);
    return failures != 0;
}
