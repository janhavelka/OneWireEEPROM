// SPDX-License-Identifier: MIT
#include "Reader.h"
#include "OwnerFake.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::example;
using namespace onewireeeprom::test;

#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); std::exit(1); \
} } while (false)

constexpr Windows window{500000000, 500000000, 500000000, 4, 0};
// Block fixture. Each directed search has reset, opcode and 64 triplets.
constexpr unsigned search = 66;
constexpr unsigned frame = search * 2 + 4; // Reset, Match, F0 + address, payload.
constexpr unsigned payload = 2 + search + 3; // Owner acquire + select.

enum class Change { None, Data, Content, Connection, Pending, Restore, Traffic, Last, AfterRelease, Late };

struct Test {
    OwnerFake f;
    Capture plan{};
    Images output{}, prior{};
    CaptureScratch work{};
    Deadline deadline{f.time.caller, 500000000};
    Change change{};
    std::size_t frames{}, observed{}, transitions{}, locks{}, unlocks{}, occupied{}, longest{};
    std::uint64_t acquired{}, released{};

    explicit Test(unsigned index = 0) {
        plan.count = 1;
        plan.ownerUs = 100;
        plan.parts[0] = crossing(index);
        plan.context = this;
        plan.observe = observation;
        f.first.trace.observer = this;
        f.first.trace.observe = event;
        f.row.bytes[7] = 0x37;
        f.row.bytes[8] = 0x38;
        f.pages[0].bytes[31] = 0x41;
        f.pages[0].bytes[32] = 0x42;
        for (auto& bytes : prior) bytes.fill(0xcc);
        output = prior;
    }

    CapturePart crossing(unsigned index) {
        auto p = f.ports[index];
        p.region.physical = {3, 64};
        return {p, {index ? 28u : 4u, 2}, 2};
    }

    CaptureReport run(Windows limits = window) {
        const auto report = capture(plan, deadline, limits, work, output);
        if (!report.status().ok()) CHECK(output == prior);
        CHECK(!f.script.copies && !f.script.stages && !f.pages[0].stages && !f.pages[0].copyCommands);
        CHECK(!f.second.trace.total);
        return report;
    }

    static void event(void* context, const Event& e) {
        auto& t = *static_cast<Test*>(context);
        CHECK(e.op != Op::Arm && e.op != Op::Final);
        if (e.op == Op::Acquire) {
            ++t.locks;
            t.acquired = e.start;
        } else if (e.op == Op::Unlock) {
            ++t.unlocks;
            t.released = e.end;
        } else if (e.op == Op::Read) {
            ++t.frames;
            if (t.frames == 4) {
                if (t.change == Change::Content) ++t.f.revisions[0];
                if (t.change == Change::Connection) ++t.f.wire(0).owner.connection;
            }
        }
        if (e.upstreamUs) CHECK(e.start <= e.upstreamStart && e.upstreamStart + e.upstreamUs <= e.end);
        t.occupied += e.upstreamUs;
        t.longest = std::max<std::size_t>(t.longest, e.upstreamUs);
    }

    static void observation(void* context, std::size_t index, const MemoryRead& read) noexcept {
        auto& t = *static_cast<Test*>(context);
        const auto& p = t.plan.parts[index].port;
        CHECK(read.source.rom == p.source.rom && read.source.identity.profile == p.source.identity.profile);
        CHECK(read.source.connection == 1 && read.source.route.configuration == 1);
        CHECK(read.source.binding.epoch == p.source.binding.epoch && read.source.content == 1);
        CHECK(!read.erasedByte && read.integrity == ReadIntegrity::None);
        // A transient cancellation must survive even if cleared before the next owner check.
        if (read.status().is(Err::Cancelled)) t.f.wire(0).owner.cancelled = false;
        ++t.observed;
        if (t.change == Change::Data && t.observed == t.plan.parts[0].span.length / 32) {
            if (t.observed == 4) t.f.row.bytes.back() ^= 1;
            else t.f.pages[0].bytes.back() ^= 1;
        }
        if (t.change == Change::Last && t.observed == 4) ++t.f.revisions[1];
        if (t.change == Change::Pending && t.observed == 2) t.f.pending = true;
        // Other work may occupy the upstream resource between transfers.
        if (t.change == Change::Traffic) {
            CHECK(!t.f.upstream.lease);
            t.f.upstream.lease = &t.f.second;
            t.f.time.advance(5);
            t.f.upstream.lease = nullptr;
        }
    }

    static Status mode(void* context, bool measurement) noexcept {
        auto& t = *static_cast<Test*>(context);
        CHECK(measurement == (t.transitions == 1));
        CHECK(t.locks == 1 && t.unlocks == (measurement ? 1u : 0u));
        ++t.transitions;
        t.f.time.advance(32);
        if (measurement && t.change == Change::AfterRelease) ++t.f.revisions[0];
        if (measurement && t.change == Change::Late) t.f.time.advance(1);
        if (measurement && t.change == Change::Restore) return Status::Error(Err::LineFault, "Not settled");
        return Status::Ok();
    }
};

struct Synthetic {
    unsigned reads{}, checks{};
    ChunkResult reply{};
    bool change{};
    static Status check(void* p) noexcept {
        auto& s = *static_cast<Synthetic*>(p);
        ++s.checks;
        return s.change && s.reads == 2 ? Status::Error(Err::StaleBinding, "After last chunk") : Status::Ok();
    }
    static ChunkResult read(void* p, std::size_t offset, Destination out) noexcept {
        auto& s = *static_cast<Synthetic*>(p);
        CHECK(out.size == 2 && offset == 1 + 2 * s.reads);
        ++s.reads;
        return s.reply;
    }
};

void sourceRules() {
    Synthetic s{};
    ReadSource source{&s, Synthetic::read, 5, 2, Synthetic::check};
    std::uint8_t bytes[4]{};
    const Destination scratch{bytes, 4};
    for (auto span : {Range{0, 0}, Range{SIZE_MAX, 2}, Range{1, SIZE_MAX}, Range{2, 4}, Range{5, 1}})
        CHECK(!readSnapshot(source, span, scratch).ok());
    CHECK(readSnapshot(source, {1, 4}, {bytes, 3}).is(Err::BufferTooSmall));
    CHECK(!s.reads && !s.checks);
    for (auto count : {1u, 2u, 3u}) {
        s = {};
        s.reply = {Status::Error(Err::Cancelled, "Cancelled"), count};
        CHECK(readSnapshot(source, {1, 4}, scratch).is(Err::Cancelled));
        CHECK(s.reads == 1 && s.checks == 1);
        s = {};
        s.reply.transferred = count;
        s.change = true;
        const auto status = readSnapshot(source, {1, 4}, scratch);
        if (count == 2) CHECK(status.is(Err::StaleBinding) && s.reads == 2 && s.checks == 3);
        else CHECK(status.is(Err::Protocol) && status.detail == (count == 1 ? -1 : 1) && s.reads == 1);
    }

    Test t;
    CHECK(capture(t.plan, t.deadline, window, t.work, t.work.second).status().is(Err::InvalidArgument));
    t.plan.count = 2;
    t.plan.parts[1] = t.crossing(1);
    auto hooks = *t.plan.parts[0].port.hooks;
    hooks.clock = [](void*) noexcept -> std::uint32_t { CHECK(false); return 0; };
    hooks.pending = [](void*) noexcept -> bool { CHECK(false); return true; };
    hooks.current = [](void*, const Port&) noexcept -> Status { CHECK(false); return {}; };
    t.plan.parts[0].port.hooks = &hooks; // No live callback before checking both ranges.
    const auto& trace = t.f.first.trace;
    const auto snapshots = trace.snapshots;
    for (auto origin : {510u, 512u, UINT32_MAX}) {
        t.plan.parts[1].port.region.physical.offset = origin;
        CHECK(t.run().status().is(Err::OutOfRange));
    }
    t.plan.parts[1] = t.crossing(1);
    t.plan.parts[1].span = {63, 3};
    CHECK(t.run().status().is(Err::OutOfRange));
    t.plan.parts[1].span = {SIZE_MAX, 1};
    CHECK(t.run().status().is(Err::OutOfRange));
    CHECK(!trace.total && trace.snapshots == snapshots && !t.observed);
}

void direct(unsigned part) {
    Test t(part);
    const auto& p = t.f.ports[part];
    const auto width = part ? 32u : 8u;
    std::uint8_t bytes[2]{}, work[64]{};
    MemoryRead evidence{};
    const auto read = [&](MemoryOp op, Range span, bool once = true) {
        return readChip(p, t.deadline, window, op, span, once, {bytes, 2, work, 64}, evidence);
    };
    for (auto op : {MemoryOp::Edit, MemoryOp::Prepare, MemoryOp::Activate, MemoryOp::Recover,
                    MemoryOp::ProtectPage, MemoryOp::LockCopies, MemoryOp::EditUser, MemoryOp::EditEmulated}) {
        CHECK(read(op, {0, 1}).is(Err::Protected));
        CHECK(!p.grant(op).copies && !p.grant(op).source.binding.bus);
    }
    CHECK(read(MemoryOp::Read, {width - 1, 2}).is(Err::InvalidArgument));
    CHECK(!t.f.first.trace.total);
    CHECK(read(MemoryOp::Read, {width - 1, 1}).ok() && bytes[0] == (part ? 0x41 : 0x37));
    CHECK(evidence.origin == ReadOrigin::Targeted && evidence.acquisitions == 1 && !evidence.erasedByte);
    CHECK(read(MemoryOp::Corroborate, {width - 1, 1}).ok());
    CHECK(evidence.integrity == ReadIntegrity::Corroborated && evidence.result.transfer.rxBytes == width * 2);

    // Fail on the second acquisition of the second unit. D034 only
    // credits the preceding slice. The failed unlock is a separate error.
    const auto cut = t.f.first.trace.total + payload + 3 * frame;
    t.f.first.faults[0] = {cut, Fault::Partial, 1, Err::Timeout};
    t.f.first.faults[1] = {cut + 1, Fault::Fail};
    bytes[1] = 0xcc;
    CHECK(read(MemoryOp::Corroborate, {width - 1, 2}, false).is(Err::Timeout));
    const auto& x = evidence.result.transfer;
    CHECK(x.primary.detail == -7 && x.cleanup && x.cleanup->is(Err::Transport) && t.f.unsafe[0]);
    CHECK(x.rxBytes == width * 3 + 1 && evidence.result.validPrefix == 1 && bytes[1] == 0xcc);
    CHECK(evidence.acquisitions == 3 && evidence.origin == ReadOrigin::Unknown &&
          evidence.integrity == ReadIntegrity::Corroborated);
    CHECK(!t.f.script.stages && !t.f.pages[0].stages);
}

void rawFault(unsigned part, Fault fault, Err expected, std::size_t received) {
    Test t(part);
    if (fault == Fault::Remove) {
        t.f.row.bytes.fill(0xff);
        t.f.pages[0].bytes.fill(0xff);
    }
    // Test the last chunk of the second acquisition, including a failed
    // closing target search after receiving both bytes.
    t.f.first.faults[0] = {payload + frame + (fault == Fault::Fail ? 1u : 0u), fault,
                           fault == Fault::Remove ? part : 1u};
    const auto r = t.run();
    const auto& read = r.last[0];
    const auto& x = read.result.transfer;
    CHECK(r.status().is(expected) && x.primary.is(expected) && r.chunks[0] == 2);
    CHECK(r.received[0] == 2 + received && x.rxBytes == received && !x.rxOverflow);
    CHECK(!read.result.validPrefix && !read.acquisitions && read.origin == ReadOrigin::Unknown);
    CHECK(r.release && t.unlocks == 1 && !x.cleanup);
    if (fault == Fault::Remove) CHECK(t.work.first[0][0] == 0xff && t.work.second[0][0] == 0xff);
    if (fault == Fault::Fail || fault == Fault::Partial) CHECK(x.primary.detail == -7 && r.release->ok());
}

void captures(unsigned part) {
    Test t(part);
    auto& plan = t.plan;
    plan.parts[0].span.length = 4;
    const auto r = t.run();
    CHECK(r.status().ok() && r.chunks[0] == 4 && r.received[0] == 8);
    CHECK(t.frames == 4 && t.observed == 4 && t.locks == 1 && t.unlocks == 1);
    CHECK(t.output[0][0] == (part ? 0x41 : 0x37) && t.output[0][1] == (part ? 0x42 : 0x38));
    CHECK(r.last[0].physical.offset == (part ? 33u : 9u));
    CHECK(r.last[0].origin == ReadOrigin::Targeted && r.last[0].acquisitions == 1);
    t.prior = t.output;
    plan.parts[0] = {t.f.ports[part], {0, part ? 512u : 128u}, 32};
    t.f.row.bytes.fill(0xff);
    t.f.pages[0].bytes.fill(0xff);
    const auto all = t.run();
    CHECK(all.status().ok() && all.received[0] == (part ? 1024u : 256u));
    CHECK(all.chunks[0] == (part ? 32u : 8u) && !all.last[0].erasedByte && romCrcValid(all.last[0].source.rom));
    CHECK(std::all_of(t.output[0].begin(), t.output[0].begin() + (part ? 512 : 128),
                      [](auto b) { return b == 0xff; }));
    t.prior = t.output;
    t.observed = t.frames = 0;
    t.change = Change::Data;
    CHECK(t.run().status().is(Err::ConflictingReads));
    CHECK(t.observed == all.chunks[0] && t.frames == t.observed && t.f.revisions[part] == 1);
}

void sharedLine(Change change) {
    Test t;
    t.plan.measurement = Test::mode;
    t.plan.transitionUs = 32;
    t.plan.count = 2;
    t.plan.parts[1] = t.crossing(1);
    t.change = change;
    const auto r = t.run();
    CHECK(t.locks == 1 && t.unlocks == 1 && t.transitions == 2 && r.restoration && r.release);
    if (change == Change::Pending) {
        CHECK(r.status().is(Err::Busy) && t.frames == 2);
        CHECK(t.run().status().is(Err::Busy) && t.locks == 1);
        return;
    }
    CHECK(t.frames == 4 && r.chunks[0] == 2 && r.chunks[1] == 2);
    if (change == Change::None) {
        CHECK(r.status().ok() && t.output[0][1] == 0x38 && t.output[1][1] == 0x42);
        CHECK(r.last[0].source.rom != r.last[1].source.rom && r.last[0].generation == r.last[1].generation);
    } else if (change == Change::Restore || change == Change::Late) {
        CHECK(r.primary.ok() && r.restoration->is(change == Change::Late ? Err::Timeout : Err::LineFault));
        CHECK(t.f.unsafe[0]);
        CHECK(!t.run().status().ok() && t.locks == 1);
    } else {
        CHECK(r.status().is(Err::StaleBinding));
        if (change == Change::Content)
            CHECK(t.f.wire(0).owner.connection == 1 && r.last[1].status().ok() && r.last[0].status().ok());
        if (change == Change::AfterRelease || change == Change::Last)
            CHECK(r.release->ok() && r.primary.is(Err::StaleBinding) && r.received[1] == 4);
    }
}

void windows() {
    Test t;
    t.plan.parts[0].span.length = 4;
    t.plan.measurement = Test::mode;
    t.plan.transitionUs = 32;
    const auto call = (frame + 2) * 20000;
    const auto duration = 4 * call + 3 * 20000 + 100 + 2 * 32;
    auto limits = window;
    limits.dispatchUs = call;
    const auto r = t.run(limits);
    CHECK(r.status().is(Err::Timeout) && r.bounds.blockingUs == duration && r.bounds.jobUs == duration);
    limits = {duration, duration, duration, 4, 0};
    for (auto field : {&Windows::dispatchUs, &Windows::lineUs, &Windows::cpuUs, &Windows::upstreamUs}) {
        auto shortLimit = limits;
        --(shortLimit.*field);
        CHECK(t.run(shortLimit).status().is(Err::Timeout));
    }
    t.deadline.budgetUs = duration - 1;
    CHECK(t.run(limits).status().is(Err::Timeout));
    CHECK(!t.locks && !t.f.first.trace.total && !t.transitions);
    t.deadline.budgetUs = duration;
    t.change = Change::Traffic;
    const auto result = t.run(limits);
    const auto elapsed = t.f.time.caller - t.deadline.startUs;
    CHECK(result.status().ok() && elapsed == t.released - t.acquired + t.plan.transitionUs);
    CHECK(elapsed <= limits.lineUs && elapsed <= limits.cpuUs && elapsed <= limits.dispatchUs &&
          elapsed <= t.deadline.budgetUs && t.observed == 4);
    CHECK(t.longest > 0 && t.longest <= limits.upstreamUs && t.occupied <= result.bounds.upstream.totalUs);
    CHECK(t.f.first.trace.total == 3 + frame * 4);
}

void admissionRollback() {
    for (bool fail : {true, false}) {
        Test t(1);
        t.f.changeOnAcquire = fail;
        t.f.mismatchLease = !fail;
        if (fail) t.f.first.faults[0] = {2, Fault::Fail, 0, Err::Transport};
        const auto r = t.run();
        CHECK(r.primary.is(Err::StaleBinding) && r.status().is(Err::StaleBinding));
        CHECK(r.release && r.release->ok() == !fail && !r.restoration);
        if (fail) CHECK(r.release->is(Err::Transport) && r.release->detail == -7);
        const auto& route = t.f.routes[0];
        CHECK(route.master(route.context).lease == (fail ? &t.f.keys[0] : nullptr));
        CHECK(t.f.unsafe[0] == fail && t.locks == 1 && t.unlocks == 1 && !t.frames);
    }

    Test selection;
    selection.f.first.faults[0] = {1, Fault::Fail, 0, Err::Timeout};
    selection.f.first.faults[1] = {2, Fault::Fail, 0, Err::Transport};
    const auto failed = selection.run();
    CHECK(failed.status().is(Err::Timeout) && failed.release && failed.release->is(Err::Transport));
    CHECK(selection.unlocks == 1 && selection.f.unsafe[0] && !selection.frames);

    Test t;
    t.f.first.faults[0] = {0, Fault::Fail};
    const auto r = t.run();
    CHECK(r.primary.is(Err::Transport) && !r.release && !t.unlocks);
}

void unlockFailure() {
    Test t;
    t.f.first.faults[0] = {2 + 2 * frame, Fault::Fail};
    const auto r = t.run();
    CHECK(r.primary.ok() && r.release && r.release->is(Err::Transport) && t.f.unsafe[0]);
    CHECK(r.received[0] == 4 && r.last[0].result.validPrefix == 2 && r.last[0].origin == ReadOrigin::Targeted);
}
} // namespace

int main() {
    sourceRules();
    for (auto part : {0u, 1u}) {
        captures(part);
        direct(part);
        rawFault(part, Fault::Partial, Err::Transport, 1);
        rawFault(part, Fault::ShortSuccess, Err::Protocol, 1);
        rawFault(part, Fault::Excess, Err::Protocol, 3);
        rawFault(part, Fault::Fail, Err::Transport, 2);
        rawFault(part, Fault::Remove, Err::NoDevice, 2);
        rawFault(part, Fault::Cancel, Err::Cancelled, 2);
    }
    for (auto change : {Change::None, Change::Connection, Change::Content, Change::Pending, Change::Restore,
                        Change::Last, Change::AfterRelease, Change::Late})
        sharedLine(change);
    admissionRollback();
    unlockFailure();
    windows();
}
