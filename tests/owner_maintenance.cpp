// SPDX-License-Identifier: MIT
#include "Maintenance.h"
#include "LiveView.h"
#include "OwnerFake.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::example;
using namespace onewireeeprom::example::maintenance;
using namespace onewireeeprom::test;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "%d: %s\n", __LINE__, #x); std::exit(1); } } while (false)

constexpr Windows ample{2000000000,2000000000,2000000000,4,2000000000};
Schedule window(const Port& p) {
    return {{p.now(), 2000000000}, ample, 10000000, 50, 100, 32};
}

enum class Incident { None, SaveFail, AckLost, Revoke, Exhaust, Expire, Replace, Drift, LateDrift,
                      Cancel, Power, Lost, Interrupted, HoldCancel, HoldExpiry, Neighbor, Unlock, Control };

// Retain only this simulated durable medium when rebuilding a fixture.
struct Disk {
    Journal saved{};
    bool missing{}, unreadable{};
    bool blocked() const {
        return missing || unreadable || (saved.id && saved.closed == Match::Neither);
    }
    bool samePlan(const Journal& j) const {
        const auto& a = saved.request;
        const auto& b = j.request;
        if (missing || unreadable || saved.id != j.id || !saved.target.matches(j.target) ||
            a.storageProfile != b.storageProfile || a.edition != b.edition || a.work != b.work ||
            a.span.offset != b.span.offset || a.span.length != b.span.length || a.fill != b.fill ||
            a.initializeBlank != b.initializeBlank || a.twoMarkers != b.twoMarkers ||
            a.original != b.original || a.approved != b.approved || a.temporary != b.temporary ||
            a.pages != b.pages || a.order != b.order || saved.count != j.count) return false;
        for (std::size_t i = 0; i < j.count; ++i) {
            const auto& x = saved.entries[i];
            const auto& y = j.entries[i];
            if (x.phase != y.phase || x.pageEnd != y.pageEnd || x.physical.offset != y.physical.offset ||
                x.physical.length != y.physical.length || x.slice.offset != y.slice.offset ||
                x.slice.length != y.slice.length) return false;
        }
        return true;
    }
};

struct Fixture : OwnerFake {
    Disk disk{};
    Port& port;
    Owner owner{3};
    Request request{};
    Schedule schedule;
    Report result{};
    Incident fault{};
    Save when{Save::Reserve};
    std::size_t stop{}, reservations{}, outcomes{}, deniedIndex{SIZE_MAX}, stagesAtAck{};
    std::optional<Validate> reject{};
    bool authorized{true}, fresh{}, attended{}, drifted{}, inStep{}, powerGood{true};
    std::size_t validations{}, ackFrames{}, reviewCalls{}, approvals{};
    std::array<std::size_t, MaxJobUnits> framesAtSave{}, framesAtReturn{}, framesAtDriver{}, framesAtCopy{};
    std::array<unsigned, 384> addresses{};
    std::uint64_t ackTime{}, releasedAt{}, started{};
    std::uint32_t maxTransfer{};
    std::uint8_t* image;

    explicit Fixture(unsigned index = 1)
        : port(ports[index]), schedule(window(port)), image(index ? pages[0].bytes.data() : row.bytes.data()) {
        request.work = Work::Update;
        request.span = {7, 1};
        request.storageProfile = 40;
        request.edition = 3;
        request.approved[7] = 9;
        if (!index) schedule.history = ControlCheck{port.source, 1, row.controls, {0, 128}};
        first.trace.observer = this;
        first.trace.observe = observe;
        first.executor = this;
        first.duringHold = hold;
        started = time.us;
    }
    std::size_t frames() const { return pages[0].frames + row.frames; }
    std::size_t stages() const { return pages[0].stages + script.stages; }
    std::size_t copies() const { return pages[0].copies + script.copies; }
    void multi() {
        request.work = Work::Pages;
        request.span = port.region.physical;
        request.approved.fill(0);
        request.approved[70] = 2;
        request.approved[97] = 3;
        request.temporary[31] = 1; // Synthetic parity failure. No TEDS encoding.
        request.order = {0, 2, 3, 0};
        request.pages = 4;
    }
    static Fixture& self(void* c) { return *static_cast<Fixture*>(c); }

    static void hold(void* c) {
        auto& f = self(c);
        CHECK(f.inStep && f.pending && !f.upstream.lease && f.first.powered());
        CHECK(f.disk.saved.entries[f.reservations - 1].reserved);
        if (f.reservations != f.stop + 1) return;
        f.attended = true;
        if (f.fault == Incident::HoldCancel) f.wire(0).owner.cancelled = true;
        if (f.fault == Incident::HoldExpiry) f.time.advance(remaining(f.schedule.deadline, f.time.caller));
    }
    static void observe(void* c, const Event& e) {
        auto& f = self(c);
        f.maxTransfer = std::max(f.maxTransfer, e.upstreamUs);
        if (e.op == Op::Unlock) f.releasedAt = e.end;
        if (e.op == Op::Write && e.mode == Wire::Mode::ReadMemory) {
            CHECK(f.frames() && f.frames() <= f.addresses.size());
            f.addresses[f.frames() - 1] = f.wire(0).command >> 8;
        }
        if (e.op == Op::Final) {
            CHECK(f.reservations && f.reservations <= f.framesAtCopy.size());
            f.framesAtCopy[f.reservations - 1] = f.frames();
        }
        if (f.inStep && f.stages() > f.stagesAtAck)
            CHECK(f.pending && f.ackTime <= e.start && f.reservations == f.outcomes + 1);
        if (!f.inStep || f.reservations != f.stop + 1) return;
        if (e.op == Op::Final && f.fault == Incident::Interrupted)
            f.first.faults[0] = {e.sequence + 1, Fault::Interrupted};
        if (e.op == Op::Complete && (f.fault == Incident::Lost || f.fault == Incident::Unlock))
            f.first.faults[0] = {e.sequence + 1, Fault::Fail, 0, Err::Timeout};
        if (e.op == Op::Final && f.fault == Incident::Power)
            f.first.faults[0] = {e.sequence + 1, Fault::LateActivation};
        // Change storage on the opcode of the first driver
        // preimage frame, after verifyOnce returned its matching pair.
        if (e.op == Op::Write && f.fault == Incident::LateDrift && !f.drifted &&
            f.frames() == f.ackFrames + (f.image == f.row.bytes.data() ? 4u : 2u) &&
            e.transferred == 1 && e.data[0] == 0xf0) {
            f.image[f.disk.saved.entries[f.stop].physical.offset + 5] ^= 1;
            f.drifted = true;
        }
    }

    static bool permit(void* c, const Journal& j, std::size_t i) noexcept {
        auto& f = self(c);
        ++f.approvals;
        if (f.inStep) f.framesAtDriver[i] = f.frames(); // Last live check before writeOnce.
        return f.authorized && f.powerGood && i != f.deniedIndex && j.count <= f.schedule.copies &&
            (!f.pending || f.disk.samePlan(j));
    }

    static bool persist(void* c, Save phase, const Journal& j) noexcept {
        auto& f = self(c);
        CHECK(!f.first.powered() && !f.upstream.lease);
        const auto i = phase == Save::Reserve ? f.reservations : f.outcomes;
        const bool inject = f.when == phase && i == f.stop;
        f.time.advance(8);
        if (inject && f.fault == Incident::SaveFail) return false;
        if (phase == Save::Pending && f.disk.blocked()) return false;
        if (phase != Save::Pending && !f.disk.samePlan(j)) return false;
        f.disk.saved = j;
        // A lost close reply needs independent confirmation from the store.
        f.pending = f.disk.blocked() || (inject && f.fault == Incident::AckLost);
        if (inject && f.fault == Incident::AckLost) return false;
        if (phase == Save::Reserve) {
            CHECK(j.entries[i].reserved && !j.entries[i].returned);
            f.ackTime = f.time.us;
            f.stagesAtAck = f.stages();
            f.framesAtSave[i] = f.ackFrames = f.frames();
            ++f.reservations;
            f.inStep = true;
            if (inject) {
                switch (f.fault) {
                case Incident::Exhaust: f.schedule.copies = 0; break;
                case Incident::Revoke: f.authorized = false; break;
                case Incident::Replace: ++f.wire(0).owner.connection; break;
                case Incident::Expire: f.time.advance(remaining(f.schedule.deadline, f.time.caller)); break;
                case Incident::Cancel: f.wire(0).owner.cancelled = true; break;
                case Incident::Control: f.row.controls[0] = 0x55; break;
                case Incident::Drift: f.image[j.entries[i].physical.offset + 5] ^= 1; break;
                default: break;
                }
            }
        }
        if (phase == Save::Outcome) {
            CHECK(f.inStep && j.entries[i].returned && f.reservations == i + 1);
            f.framesAtReturn[i] = f.frames();
            f.inStep = false;
            ++f.outcomes;
            if (f.fault == Incident::Neighbor && i == f.stop) f.image[j.entries[i].physical.offset + 5] ^= 1;
            if (f.fault == Incident::Unlock && i == f.stop)
                f.first.faults[0] = {f.first.trace.total, Fault::Fail};
        }
        return true;
    }

    static bool validate(void* c, Validate stage, Bytes data, Bytes original) noexcept {
        auto& f = self(c);
        ++f.validations;
        if (stage == Validate::Temporary) {
            CHECK(data.size == 32 && original.size == 32);
            CHECK(f.pending ? f.outcomes && f.copies() == 1 : !f.disk.saved.id && !f.stages());
            if (f.fault == Incident::Unlock && f.reject == stage)
                f.first.faults[0] = {f.first.trace.total, Fault::Fail};
            unsigned sum{};
            for (std::size_t i = 0; i < data.size; ++i) sum += data.data[i];
            if (sum % 2 == 0 || !std::equal(data.data, data.data + 31, original.data)) return false;
        } else CHECK(data.size == f.port.region.physical.length);
        return f.reject != stage;
    }
    static bool load(void* c, std::uint64_t id, Journal& j) noexcept {
        const auto& d = self(c).disk;
        if (d.missing || d.unreadable || d.saved.id != id) return false;
        j = d.saved;
        return true;
    }
    static bool review(void* c, const Journal&, const Stamp& current) noexcept {
        auto& f = self(c);
        ++f.reviewCalls;
        if (!f.fresh || !current.matches(stamp(f.port))) return false;
        f.fresh = false;
        return true;
    }
    Services services() { return {this, permit, persist, validate}; }
    Status start() { return owner.start(port, 7, request, schedule, services()); }
    Report run() {
        const auto initial = start();
        if (!initial.ok()) std::fprintf(stderr, "start %s %s (%d) units %zu frames %zu\n",
            toString(initial.code), initial.msg, initial.detail, owner.record().count, frames());
        CHECK(initial.ok());
        const auto key = owner.id();
        for (std::size_t n = 0; n <= MaxJobUnits; ++n) {
            if (owner.take(key, result)) return result;
            CHECK(owner.poll(key, 255));
        }
        std::abort();
    }
    ReviewResult restart(Fixture& old, bool approve = true) {
        disk = old.disk;
        pending = disk.blocked();
        pages[0].bytes = old.pages[0].bytes;
        fresh = approve;
        Journal loaded{};
        const auto answer = reconcile(port, disk.saved.id, schedule, {services(), load, review}, loaded);
        CHECK(!stages() && !copies());
        return answer;
    }
};

// Decode the observed F0 addresses independently of the owner's unit plan.
void checkFrames(const Fixture& f, bool rows, bool multi) {
    std::size_t cursor{};
    const auto pair = [&](unsigned address) {
        CHECK(cursor + 2 <= f.frames());
        CHECK(f.addresses[cursor] == address && f.addresses[cursor + 1] == address);
        cursor += 2;
    };
    const unsigned width = rows ? 8u : 32u;
    const auto page = [&](unsigned base) {
        for (unsigned offset = 0; offset < 32; offset += width) pair(base + offset);
    };
    const auto full = [&] {
        for (unsigned base = 0; base < (rows ? 128u : 512u); base += 32) page(base);
    };
    full(); // Original image.
    if (rows) pair(128);
    const unsigned bases[]{0, 64, 96, 0};
    const unsigned changed[]{31, 70, 97, 31};
    std::size_t i{};
    for (unsigned p = 0; p < (multi ? 4u : 1u); ++p) {
        for (unsigned at = bases[p]; at < bases[p] + 32; at += width, ++i) {
            if (rows) pair(128);
            CHECK(cursor == f.framesAtSave[i]);
            if (rows) pair(128);
            pair(at); // Owner post-save comparison.
            CHECK(cursor == f.framesAtDriver[i]);
            if (rows) pair(128);
            pair(at); // Driver preimage.
            if (at == (multi ? changed[p] : 7u) / width * width) {
                CHECK(cursor == f.framesAtCopy[i]);
                pair(at); // Readback only after a changed unit.
            } else CHECK(!f.framesAtCopy[i]);
            CHECK(cursor == f.framesAtReturn[i]);
        }
        page(bases[p]);
    }
    full(); // Approved image.
    CHECK(cursor == f.frames());
}

void footprints() {
    for (unsigned index : {0u, 1u}) {
        Fixture f(index);
        f.multi();
        f.request.pages = 1;
        f.request.approved.fill(0);
        f.request.approved[7] = 9;
        auto r = f.run();
        CHECK(r.status().ok() && !f.pending && f.copies() == 1 && f.reservations == (index ? 1u : 4u));
        CHECK(r.lock == (index ? Protection::NoControls : Protection::Open));
        checkFrames(f, !index, false);
        for (std::size_t n = 0; n < f.reservations; ++n) {
            const auto& e = f.disk.saved.entries[n];
            CHECK(e.physical.offset == n * 8 && e.physical.length == (index ? 32u : 8u));
            CHECK(e.unit.skipped == (n > 0) && e.returned);
        }
        CHECK(f.disk.saved.debit() == 1 && f.disk.saved.verified == 32 && f.disk.saved.closed == Match::Approved);
        CHECK(f.releasedAt > f.ackTime && f.releasedAt - f.started <= r.bounds.wire.totalUs);
        CHECK(f.time.us - f.started <= r.bounds.jobUs && f.maxTransfer <= r.bounds.upstream.longestUs);

        Fixture equal(index);
        equal.multi();
        equal.request.pages = 0;
        equal.request.approved.fill(0);
        CHECK(equal.run().status().ok() && !equal.reservations && !equal.stages() && !equal.pending);

        Fixture many(index);
        many.multi();
        r = many.run();
        CHECK(r.status().ok() && many.copies() == 4 && many.disk.saved.debit() == 4);
        checkFrames(many, !index, true);
        const unsigned expected[]{0,64,96,0};
        const auto width = index ? 1u : 4u;
        CHECK(many.reservations == 4 * width && many.validations == 5);
        for (unsigned i = 0; i < many.reservations; ++i) {
            const auto& e = many.disk.saved.entries[i];
            CHECK(e.physical.offset == expected[i / width] + 8 * (i % width));
            CHECK(e.phase == (i < width ? Phase::Temporary : i >= 3 * width ? Phase::Final : Phase::Ordinary));
            CHECK(e.unit.skipped || (e.unit.verify && e.unit.verify->ok()));
        }
        CHECK(many.image[31] == 0 && many.image[70] == 2 && many.image[97] == 3);
    }
}

void pageBudget() {
    for (bool changeZero : {false, true}) {
        for (unsigned steps : {16u, 17u}) {
            Fixture f;
            f.multi();
            auto& q = f.request;
            q.pages = steps;
            q.order = {};
            q.approved.fill(0);
            if (changeZero) q.approved[0] = 2;
            for (unsigned i = 1; i < 16 && i + 1 < steps; ++i) {
                q.order[i] = i;
                q.approved[32 * i] = 2;
            }
            if (steps == 16) {
                const auto r = f.run();
                CHECK(r.status().ok() && r.job.verified == 512 && f.copies() == 16);
                CHECK(f.pages[0].bytes == q.approved && !f.pending);
            } else {
                const auto status = f.start();
                CHECK(status.is(Err::InvalidArgument) && status.detail == 544);
                CHECK(std::strstr(status.msg, "512") && !f.approvals);
                CHECK(!f.first.trace.total && !f.pending && !f.reservations && !f.copies());
            }
        }
    }
}

void temporaryValidation() {
    for (unsigned index : {0u, 1u}) {
        for (unsigned wrong = 0; wrong < 4; ++wrong) {
            Fixture f(index);
            f.multi();
            if (wrong == 3) f.request.temporary[31] = 2; // Valid parity, unchanged payload.
            else if (wrong == 2) f.reject = Validate::Temporary;
            else f.request.temporary[3] = static_cast<std::uint8_t>(wrong + 1);
            CHECK(f.start().is(Err::Protocol));
            CHECK(f.validations == 3 && !f.pending && !f.disk.saved.id && !f.reservations);
            CHECK(!f.stages() && !f.copies() && f.releasedAt && !f.owner.id());
            CHECK(std::equal(f.image, f.image + f.port.region.physical.length, f.request.original.begin()));
        }

        Fixture f(index);
        f.multi();
        CHECK(f.start().ok() && f.validations == 3 && f.pending);
        f.reject = Validate::Temporary; // Fail only the independent readback check.
        const auto key = f.owner.id();
        for (unsigned i = 0; i < (index ? 1u : 4u); ++i) CHECK(f.owner.poll(key));
        CHECK(f.owner.take(key, f.result) && f.result.status().is(Err::Protocol));
        CHECK(f.validations == 4 && f.pending && f.copies() == 1 && f.result.job.verified == 32);
        CHECK(f.disk.saved.debit() == 1 && f.image[31] == 1 && !f.image[70]);
    }

    // Each additional microsecond applies to every approval and validation,
    // including the independent temporary image check after readback.
    Fixture a, b;
    a.multi();
    b.multi();
    ++b.schedule.ownerUs;
    const auto first = a.run();
    const auto second = b.run();
    CHECK(first.status().ok() && second.status().ok());
    CHECK(second.bounds.jobUs == first.bounds.jobUs + a.approvals + a.validations);
}

Services timedServices(Fixture& f) {
    auto services = f.services();
    services.allow = [](void* c, const Journal& j, std::size_t i) noexcept {
        auto& x = Fixture::self(c);
        x.time.advance(x.schedule.ownerUs);
        return Fixture::permit(c, j, i);
    };
    services.validate = [](void* c, Validate stage, Bytes data, Bytes original) noexcept {
        auto& x = Fixture::self(c);
        x.time.advance(x.schedule.ownerUs);
        return Fixture::validate(c, stage, data, original);
    };
    return services;
}

void serviceBounds() {
    for (unsigned index : {0u, 1u}) {
        for (bool multi : {false, true}) {
            TransportBounds bounds{};
            enum Trial { ShortPoll, Measure, Exact, BelowDispatch, BelowJob };
            for (int trial = multi ? Measure : ShortPoll; trial <= BelowJob; ++trial) {
                Fixture f(index);
                if (multi) f.multi();
                auto& s = f.schedule;
                s.ownerUs = multi ? 8000000 : 100000000;
                if (trial == ShortPoll) s.windows.dispatchUs = 500000000;
                if (trial >= Exact) {
                    s.windows.dispatchUs = bounds.blockingUs - unsigned(trial == BelowDispatch);
                    s.deadline.budgetUs = bounds.jobUs - unsigned(trial == BelowJob);
                }
                const auto start = f.port.now();
                const auto status = f.owner.start(f.port, 7, f.request, s, timedServices(f));
                if (trial == ShortPoll || trial > Exact) {
                    CHECK(status.is(Err::Timeout) && !f.first.trace.total && !f.pending && !f.copies());
                    CHECK(!f.approvals && !f.validations);
                    continue;
                }
                CHECK(status.ok());
                const auto key = f.owner.id();
                auto longest = f.port.now() - start;
                for (std::size_t n = 0; !f.owner.take(key, f.result); ++n) {
                    CHECK(n < MaxJobUnits);
                    f.time.advance(s.pollGapUs);
                    const auto poll = f.port.now();
                    CHECK(f.owner.poll(key));
                    longest = std::max(longest, f.port.now() - poll);
                }
                CHECK(f.result.status().ok() && f.copies() == (multi ? 4u : 1u));
                if (trial == Measure) bounds = f.result.bounds;
                CHECK(f.result.bounds.jobUs == bounds.jobUs && f.result.bounds.blockingUs == bounds.blockingUs);
                CHECK(longest <= bounds.blockingUs && f.port.now() - start <= bounds.jobUs);
                CHECK(f.approvals == 6 * f.reservations + 2 && f.validations == (multi ? 5u : 3u));
                if (!index && multi) {
                    // The 16-step admission can lose its Pending acknowledgement
                    // at the last instant and must still release in the same call.
                    const auto& p = f.port;
                    MemoryPlan whole{}, controls{};
                    CHECK(planMemory({p.source, MemoryOp::Corroborate, p.region, p.region.physical, true}, whole).ok());
                    CHECK(planMemory({p.source, MemoryOp::ReadControls, {RegionKind::Control, {128, 8}},
                                      {0, 8}, true}, controls).ok());
                    CHECK(bounds.blockingUs >= 19 * s.ownerUs + whole.bounds.jobUs + controls.bounds.jobUs +
                          3 * p.callbackUs + s.saveUs);
                }
            }
        }
    }
}

void reviewBounds() {
    Fixture old;
    old.fault = Incident::Revoke;
    CHECK(old.run().status().is(Err::Protected));
    for (bool shortWindow : {true, false}) {
        Fixture f;
        f.disk = old.disk;
        f.pending = f.fresh = true;
        auto& s = f.schedule;
        s.ownerUs = 100000000;
        const auto& p = f.port;
        MemoryPlan read{};
        CHECK(planMemory({p.source, MemoryOp::Corroborate, p.region, p.region.physical, true}, read).ok());
        s.deadline.budgetUs = read.bounds.jobUs + 3 * p.callbackUs + 3 * s.ownerUs + s.saveUs;
        s.windows.dispatchUs = s.deadline.budgetUs - unsigned(shortWindow);
        const Review hooks{timedServices(f),
            [](void* c, std::uint64_t id, Journal& j) noexcept {
                Fixture::self(c).time.advance(Fixture::self(c).schedule.ownerUs);
                return Fixture::load(c, id, j);
            },
            [](void* c, const Journal& j, const Stamp& current) noexcept {
                Fixture::self(c).time.advance(Fixture::self(c).schedule.ownerUs);
                return Fixture::review(c, j, current);
            }};
        Journal loaded{};
        const auto r = reconcile(p, f.disk.saved.id, s, hooks, loaded);
        if (shortWindow) CHECK(r.status().is(Err::Timeout) && !loaded.id && !f.first.trace.total);
        else CHECK(r.closed && r.status().ok() && p.now() - s.deadline.startUs <= s.windows.dispatchUs);
    }
}

void lateApproval() {
    for (unsigned index : {0u, 1u}) {
        Fixture f(index);
        auto hooks = f.services();
        hooks.allow = [](void* c, const Journal& j, std::size_t i) noexcept {
            auto& x = Fixture::self(c);
            if (x.inStep && x.frames() > x.ackFrames) {
                // Leave enough for the driver but one microsecond too little
                // for Outcome, its live check, final checks, release and Close.
                const auto& p = x.port;
                const auto& s = x.schedule;
                MemoryPlan write{}, whole{};
                CHECK(planMemory({p.source, MemoryOp::Edit, p.region, j.entries[i].slice, true}, write).ok());
                CHECK(planMemory({p.source, MemoryOp::Corroborate, p.region, p.region.physical, true}, whole).ok());
                const auto needed = write.bounds.jobUs + whole.bounds.jobUs + p.callbackUs +
                    2 * s.saveUs + 4 * s.ownerUs;
                x.time.advance(remaining(s.deadline, p.now()) - needed + 1);
            }
            return Fixture::permit(c, j, i);
        };
        CHECK(f.owner.start(f.port, 7, f.request, f.schedule, hooks).ok());
        const auto key = f.owner.id();
        CHECK(f.owner.poll(key) && f.owner.take(key, f.result));
        CHECK(f.result.status().is(Err::Timeout) && !f.stages() && !f.copies());
        CHECK(f.reservations == 1 && f.outcomes == 1 && !f.disk.saved.debit());
    }
}

void rejectedRecords() {
    for (unsigned mode = 0; mode < 4; ++mode) {
        Fixture f(0);
        if (mode == 0) f.authorized = false;
        if (mode == 1) f.schedule.copies = 0;
        if (mode == 2) f.request.span = {128, 1};
        if (mode == 3) f.schedule.history.reset();
        const auto status = f.start();
        CHECK(status.is(mode == 2 ? Err::InvalidArgument : Err::Protected));
        const auto& record = f.owner.record();
        CHECK(record.id == 0x300000007ULL && record.failure.is(status.code) &&
              record.failure.detail == status.detail && !record.release);
        CHECK(!f.owner.id() && !f.first.trace.total && !f.disk.saved.id);

        // No new slot for invalid scheduling, a busy port or a stale sequence.
        auto bad = f.schedule;
        bad.ownerUs = 0;
        CHECK(f.owner.start(f.port, 8, f.request, bad).is(Err::InvalidArgument));
        f.pending = true;
        CHECK(f.owner.start(f.port, 9, f.request, f.schedule).is(Err::Busy));
        CHECK(f.owner.start(f.port, 0, f.request, f.schedule).is(Err::StaleBinding));
        CHECK(record.id == 0x300000007ULL && record.failure.is(status.code) && !record.release);
    }
}

void refusals() {
    for (auto fault : {Incident::AckLost, Incident::SaveFail}) {
        Fixture f;
        f.fault = fault;
        f.when = Save::Pending;
        CHECK(f.start().is(Err::Transport) && !f.stages() && !f.reservations);
        CHECK(f.pending == (fault == Incident::AckLost));
    }
    for (unsigned mode = 0; mode < 11; ++mode) {
        Fixture f;
        f.multi();
        CHECK(romCrcValid(f.port.source.rom));
        switch (mode) {
        case 0: f.image[511] = 9; break;
        case 1: f.schedule.copies = 3; break;
        case 2: f.request.order[2] = 2; break;
        case 3: f.deniedIndex = 0; break;
        case 4: f.deniedIndex = 3; break;
        case 5: f.request.twoMarkers = true; break;
        case 6: f.request.initializeBlank = true; break;
        case 7: f.schedule.windows.dispatchUs = 100000; break;
        case 8: f.schedule.windows.storageConflict = true; break;
        case 9: f.schedule.windows.powerUs = 1; break;
        case 10: f.schedule.deadline.budgetUs = 100000000; break;
        }
        CHECK(!f.start().ok() && !f.pending && !f.stages() && !f.reservations);
        if (mode) CHECK(!f.first.trace.total);
    }
    for (unsigned step = 0; step < 4; ++step) {
        Fixture f;
        f.multi();
        f.stop = step;
        f.fault = Incident::Neighbor;
        CHECK(f.run().status().is(Err::VerifyMismatch) && f.pending);
        CHECK(f.reservations == step + 1 && f.copies() == step + 1);
        CHECK(f.disk.saved.failure.is(Err::VerifyMismatch) && f.disk.saved.debit() == step + 1);
    }
    for (unsigned index = 0; index < 4; ++index) {
        for (auto fault : {Incident::SaveFail, Incident::AckLost, Incident::Revoke, Incident::Exhaust,
                           Incident::Expire, Incident::Replace, Incident::Cancel, Incident::Drift,
                           Incident::LateDrift}) {
            Fixture f;
            f.multi();
            f.stop = index;
            f.fault = fault;
            const auto r = f.run();
            CHECK(!r.status().ok() && f.pending && f.stages() == index && f.copies() == index);
            CHECK(!r.job.skipped && r.job.verified == 32 * index && f.disk.saved.verified == r.job.verified);
            const bool missingOutcome = fault == Incident::AckLost || fault == Incident::Expire;
            CHECK(f.disk.saved.debit() == index + (missingOutcome ? 1u : 0u));
            if (!missingOutcome && fault != Incident::SaveFail) {
                const auto& stopped = f.disk.saved.entries[index];
                CHECK(stopped.returned && stopped.unit.copy == CopyState::Unsent);
                CHECK(stopped.status.is(r.status().code) && f.disk.saved.failure.is(r.status().code));
                if (fault == Incident::Revoke || fault == Incident::Exhaust)
                    CHECK(f.framesAtReturn[index] == f.framesAtSave[index]);
            }
            if (fault == Incident::Drift) CHECK(r.status().is(Err::VerifyMismatch));
            if (fault == Incident::LateDrift) {
                CHECK(f.drifted && r.status().is(Err::StalePreimage));
                CHECK(f.framesAtReturn[index] - f.framesAtSave[index] == 4);
            }
        }
    }
    Fixture staleSkip;
    staleSkip.request.approved.fill(0);
    staleSkip.fault = Incident::LateDrift;
    const auto failure = staleSkip.run();
    CHECK(failure.status().is(Err::StalePreimage) && !failure.job.skipped && !staleSkip.stages());

    Fixture neighbor;
    neighbor.fault = Incident::Neighbor;
    CHECK(neighbor.run().status().is(Err::VerifyMismatch) && neighbor.pending && neighbor.copies() == 1);
    Fixture bad;
    bad.reject = Validate::Final;
    CHECK(bad.run().status().is(Err::Protocol) && bad.pending && bad.copies() == 1);
}

void restarts() {
    for (auto fault : {Incident::SaveFail, Incident::AckLost}) {
        Fixture old;
        old.fault = fault;
        old.when = fault == Incident::SaveFail ? Save::Outcome : Save::Reserve;
        CHECK(old.run().status().is(Err::Transport));
        CHECK(old.disk.saved.unresolved() && old.disk.saved.debit() == 1);
        CHECK(old.copies() == (fault == Incident::SaveFail ? 1u : 0u));
        Fixture reboot;
        const auto result = reboot.restart(old);
        CHECK(result.match == (fault == Incident::SaveFail ? Match::Approved : Match::Original));
        CHECK(result.status().is(Err::Uncertain) && !result.closed && reboot.pending && reboot.start().is(Err::Busy));
        CHECK(reboot.disk.saved.debit() == 1 && !reboot.stages() && !reboot.copies());
    }
    // Losing only the outcome reply stops the live job. The durable
    // record still proves completion when a new owner reviews it.
    Fixture old;
    old.when = Save::Outcome;
    old.fault = Incident::AckLost;
    CHECK(old.run().status().is(Err::Transport) && old.pending && old.copies() == 1);
    CHECK(!old.disk.saved.unresolved() && old.disk.saved.debit() == 1);
    Fixture reboot;
    const auto reviewed = reboot.restart(old);
    CHECK(reviewed.closed && reviewed.match == Match::Approved && !reboot.pending);
    CHECK(reboot.disk.saved.debit() == 1 && reboot.frames() == 32);
}

void rowStops() {
    for (unsigned index = 0; index < 4; ++index) {
        for (auto fault : {Incident::SaveFail, Incident::AckLost, Incident::Revoke, Incident::Exhaust,
                           Incident::Expire, Incident::Replace, Incident::Drift, Incident::LateDrift}) {
            Fixture f(0);
            f.request.work = Work::Fill;
            f.request.span = {0, 32};
            f.request.fill = 7;
            f.fault = fault;
            f.stop = index;
            const auto r = f.run();
            CHECK(!r.status().ok() && f.pending && f.stages() == index && f.copies() == index);
            CHECK(!r.job.skipped && r.job.verified == 8 * index && f.disk.saved.verified == r.job.verified);
            if (fault == Incident::LateDrift)
                CHECK(f.drifted && r.status().is(Err::StalePreimage) && f.framesAtReturn[index] - f.framesAtSave[index] == 8);
        }
    }
}

void missingCompletion() {
    Fixture lost;
    lost.fault = Incident::Lost;
    const auto failed = lost.run();
    CHECK(failed.status().is(Err::Timeout) && lost.pending && failed.job.possible == 1);
    CHECK(lost.disk.saved.failure.is(Err::Timeout) && lost.disk.saved.unresolved());
    Fixture unresolved;
    const auto match = unresolved.restart(lost);
    CHECK(match.match == Match::Approved && !match.closed && unresolved.pending);
    CHECK(unresolved.disk.saved.failure.is(Err::Timeout) && unresolved.frames() == 32);

}

void closure() {
    Fixture old;
    old.fault = Incident::SaveFail;
    old.when = Save::Close;
    old.stop = 1;
    CHECK(old.run().status().is(Err::Transport) && old.pending && old.disk.saved.debit() == 1);
    CHECK(!old.disk.saved.unresolved());
    for (unsigned mode = 0; mode < 5; ++mode) {
        Fixture reboot;
        if (mode == 0) reboot.reject = Validate::Review;
        if (mode == 1) reboot.first.faults[0] = {5, Fault::Replace};
        if (mode == 2) reboot.first.faults[0] = {5, Fault::Fail};
        const auto answer = reboot.restart(old, mode != 3);
        CHECK(answer.closed == (mode == 4) && reboot.pending != answer.closed);
        if (mode == 4) CHECK(answer.match == Match::Approved && reboot.frames() == 32);
        if (mode == 3) CHECK(!reboot.first.trace.total);
    }
    Fixture torn;
    old.image[511] = 9;
    const auto mixed = torn.restart(old);
    CHECK(mixed.match == Match::Neither && mixed.status().is(Err::Uncertain) && !mixed.closed);
    CHECK(torn.pending && torn.validations == 1 && torn.start().is(Err::Busy));
}

void original() {
    Fixture unsent;
    unsent.fault = Incident::Revoke;
    CHECK(unsent.run().status().is(Err::Protected) && unsent.disk.saved.debit() == 0);
    Fixture rollback;
    auto answer = rollback.restart(unsent);
    CHECK(answer.closed && answer.match == Match::Original && !rollback.pending);
    CHECK(rollback.disk.saved.failure.is(Err::Protected));

}

void movedTarget() {
    Fixture old;
    old.fault = Incident::SaveFail;
    old.when = Save::Close;
    old.stop = 1;
    CHECK(old.run().status().is(Err::Transport) && old.pending);
    Fixture moved;
    moved.disk = old.disk;
    moved.pending = true;
    moved.pages[1].bytes = old.pages[0].bytes;
    Journal j{};
    const auto key = moved.disk.saved.id;
    const Review review{moved.services(), Fixture::load, Fixture::review};
    for (auto& p : moved.ports) {
        CHECK(moved.owner.start(p, 1, moved.request, moved.schedule).is(Err::Busy));
        CHECK(!reconcile(p, key, moved.schedule, review, j).closed); // No old approval.
    }
    moved.fresh = true;
    const auto calls = moved.reviewCalls;
    CHECK(reconcile(moved.ports[2], key, moved.schedule, review, j).status().is(Err::StaleBinding));
    CHECK(moved.reviewCalls == calls); // Reject the route before asking for new authority.
    CHECK(reconcile(moved.ports[0], key, moved.schedule, review, j).status().is(Err::StaleBinding));
    CHECK(moved.reviewCalls == calls);
    CHECK(!reconcile(moved.port, key + 1, moved.schedule, review, j).closed);
    auto stale = review;
    stale.load = [](void* c, std::uint64_t id, Journal& record) noexcept {
        if (!Fixture::load(c, id, record)) return false;
        ++record.id;
        return true;
    };
    CHECK(reconcile(moved.port, key, moved.schedule, stale, j).status().is(Err::StaleBinding));
    CHECK(moved.reviewCalls == calls);
    CHECK(!moved.first.trace.total && !moved.second.trace.total);
    for (bool missing : {true,false}) {
        Fixture corrupt;
        old.disk.missing = missing;
        old.disk.unreadable = !missing;
        CHECK(!corrupt.restart(old).closed && !corrupt.first.trace.total);
        for (auto& p : corrupt.ports)
            CHECK(corrupt.owner.start(p, 1, corrupt.request, corrupt.schedule).is(Err::Busy));
    }
}


void scheduling() {
    OwnerFake f;
    Request read{Work::Read, {7, 26}};
    f.pages[1].bytes[7] = 0x41;
    f.pages[1].bytes[32] = 0x42;
    for (unsigned index : {0u, 1u}) {
        Owner left{1}, right{2};
        auto& a = f.ports[index];
        auto& b = f.ports[2];
        auto s = window(a);
        CHECK(!left.start(a, 0, read, s).ok() && !left.start(a, 0x80000000u, read, s).ok());
        CHECK(left.start(a, 1, read, s).ok() && right.automatic(b, read, s).ok());
        const auto first = left.id(), second = right.id();
        CHECK(first != second && second == 0x280000000ULL);
        Report result{};
        CHECK(left.start(a, 2, read, s).is(Err::Busy));
        const auto calls = f.first.trace.total;
        CHECK(!left.poll(second) && !left.cancel(second) && !left.take(first, result));
        CHECK(!left.poll(first, 0) && calls == f.first.trace.total);
        CHECK(left.poll(first, 255) && left.progress(first, result) && result.job.steps == 1);
        CHECK(!accept(result, first, stamp(a)) && !left.progress(second, result));
        CHECK(right.progress(second, result) && !result.job.steps);
        CHECK(right.poll(second) && right.poll(second) && right.take(second, result));
        CHECK(right.data()[0] == 0x41 && right.data()[25] == 0x42 && result.job.bytes == 26);
        Report partial{};
        CHECK(!left.data()[0] && left.progress(first, partial) && partial.job.steps == 1);
        CHECK(accept(result, second, stamp(b)) && !right.take(second, result));
        if (index) {
            CHECK(a.source.rom == b.source.rom && !accept(result, second, stamp(a)));
            auto other = stamp(b);
            other.rom = f.ports[0].source.rom;
            CHECK(!accept(result, second, other));
        }
        CHECK(left.cancel(first) && left.poll(first) && left.take(first, result));
        CHECK(result.status().is(Err::Cancelled) && result.job.steps == 1);
        CHECK(!left.start(a, 1, read, s).ok() && left.start(a, 2, read, s).ok());
        CHECK(!accept(result, left.id(), stamp(a)));
        CHECK(!left.poll(first) && !left.cancel(first) && !left.take(first, result));
        f.time.advance(s.pollGapUs + 1);
        CHECK(left.poll(left.id()) && left.take(left.id(), result) && result.status().is(Err::Timeout));
        CHECK(!result.job.steps);
    }

    for (bool configuration : {false,true}) {
        Fixture local;
        local.request.work = Work::Read;
        CHECK(local.start().ok());
        const auto key = local.owner.id();
        CHECK(local.owner.poll(key));
        Report remote{};
        CHECK(local.owner.progress(key, remote));
        auto current = stamp(local.port);
        const auto calls = local.first.trace.total;
        CHECK(accept(remote, key, current));
        if (configuration) {
            ++local.wire(0).owner.configuration;
            ++current.configuration;
        } else {
            ++local.wire(0).owner.connection;
            ++current.connection;
        }
        CHECK(!accept(remote, key, current) && !accept(remote, key + 1, remote.target));
        CHECK(local.owner.take(key, local.result) && local.result.status().is(Err::StaleBinding));
        CHECK(local.first.trace.total == calls);
    }
    Fixture blocked;
    blocked.schedule.pollGapUs = 0;
    CHECK(!blocked.start().ok() && !blocked.first.trace.total);
    blocked.schedule = window(blocked.port);
    blocked.schedule.windows.lineUs = 1;
    CHECK(!blocked.start().ok() && !blocked.first.trace.total);

    Fixture mismatch;
    mismatch.request.work = Work::Verify;
    mismatch.request.span = {6, 40};
    auto r = mismatch.run();
    CHECK(r.status().is(Err::VerifyMismatch) && r.job.mismatch && r.job.mismatch->offset == 7);
    CHECK(!mismatch.copies() && r.job.steps == 1);
}

void verifyEvidence() {
    Fixture f;
    f.request.work = Work::Verify;
    f.request.approved.fill(0);
    CHECK(f.run().status().ok() && f.result.job.corroboratedBytes == 1);
    // Both samples of byte 7 agree. A changing neighbor invalidates the
    // entire comparison, without a conclusive mismatch or a third read.
    Fixture conflict;
    conflict.request.work = Work::Verify;
    conflict.request.approved.fill(0);
    conflict.first.faults[0] = {2 + 66 + 3 + 136, Fault::Flip, 0};
    const auto r = conflict.run();
    CHECK(r.status().is(Err::ConflictingReads) && !r.job.mismatch && !r.job.bytes);
    CHECK(conflict.frames() == 2 && !conflict.stages());
}

void powerFailures() {
    for (auto fault : {Incident::Power, Incident::Interrupted, Incident::HoldCancel, Incident::HoldExpiry}) {
        Fixture f;
        f.fault = fault;
        f.request.work = Work::Write;
        f.request.span = {7, 30};
        f.request.approved[36] = 2;
        const auto r = f.run();
        if (fault == Incident::Power) CHECK(r.status().is(Err::PowerUnavailable));
        if (fault == Incident::HoldExpiry) CHECK(r.status().is(Err::Timeout));
        if (fault == Incident::HoldCancel) CHECK(r.status().is(Err::Cancelled));
        CHECK(!r.status().ok() && !f.first.powered() && f.reservations == 1 && f.outcomes == 1);
        CHECK(f.pending && f.disk.saved.debit() == 1 && f.disk.saved.entries[0].returned);
        if (fault == Incident::Interrupted) {
            InterruptedPage prior{};
            CHECK(f.disk.saved.interruption(f.port, 0, prior) && prior.intended[7] == 9);
            CHECK(prior.original.copy == CopyState::Possible && f.unsafe[0]);
        }
        if (fault == Incident::HoldExpiry || fault == Incident::HoldCancel) CHECK(f.attended);
    }
    Fixture f(0);
    f.request.work = Work::Fill;
    f.request.span = {1, 23};
    f.request.fill = 7;
    std::fill_n(f.image + 8, 8, 7);
    std::fill_n(f.request.original.data() + 8, 8, 7);
    f.stop = 2;
    f.fault = Incident::Lost;
    const auto r = f.run();
    CHECK(r.status().is(Err::Timeout) && r.job.confirmed == 1 && r.job.possible == 1);
    CHECK(r.job.verified == 15 && r.job.skipped == 8 && r.job.uncertain && r.job.uncertain->offset == 16);
    CHECK(f.disk.saved.debit() == 2 && !f.image[0] && f.image[1] == 7 && !f.image[24]);
}

void lateResult() {
    Fixture f;
    CHECK(f.start().ok());
    const auto id = f.owner.id();
    CHECK(f.owner.poll(id));
    Report copy{};
    CHECK(f.owner.progress(id, copy) && accept(copy, id, stamp(f.port)));
    CHECK(f.owner.start(f.port, 8, f.request, f.schedule, f.services()).is(Err::Busy));
    CHECK(f.owner.take(id, f.result) && f.result.job.confirmed == 1 && f.disk.saved.debit() == 1);
    CHECK(f.owner.start(f.port, 8, {Work::Read, {7, 1}}, f.schedule).ok());
    const auto next = f.owner.id();
    CHECK(!accept(copy, next, stamp(f.port)) && !f.owner.take(id, f.result));
    CHECK(!f.owner.cancel(id) && !f.owner.poll(id) && f.owner.poll(next));
    CHECK(f.owner.take(next, f.result) && f.result.status().ok() && f.owner.data()[0] == 9);
    CHECK(!f.result.job.confirmed && f.disk.saved.debit() == 1 && f.copies() == 1);
}

void admissionRollback() {
    for (unsigned part : {0u, 1u}) {
        Fixture good(part);
        CHECK(good.run().status().ok());
        const auto unlock = good.first.trace.total - 1;
        {
            Fixture late(part);
            late.first.faults[0] = {unlock, Fault::LateReturn};
            const auto report = late.run();
            CHECK(report.release && report.release->is(Err::Timeout) && report.job.verified == 1);
            CHECK(late.disk.saved.debit() == 1 && late.pending && late.first.trace.total == unlock + 2);
            CHECK(late.routes[0].master(late.routes[0].context).assist == Assist::Uncertain);
        }
        for (auto fault : {Fault::Excess, Fault::WrongPhase, Fault::UnexpectedCopy, Fault::UnexpectedFloor}) {
            for (std::size_t at : {0u, 1u}) {
                Fixture f(part);
                f.first.faults[0] = {at, fault};
                CHECK(f.start().is(Err::Protocol) && !f.owner.id());
                CHECK(f.releasedAt && f.first.trace.total == at + 2 && !f.stages() && !f.pending);
            }
            Fixture f(part);
            f.first.faults[0] = {unlock, fault};
            const auto report = f.run();
            CHECK(report.status().is(Err::Protocol) && report.release && report.release->is(Err::Protocol));
            CHECK(report.job.confirmed == 1 && report.job.verified == 1 && f.disk.saved.debit() == 1);
            CHECK(f.pending && f.disk.blocked() && f.unsafe[0] && f.first.trace.total == unlock + 2);
            CHECK(f.routes[0].master(f.routes[0].context).assist == Assist::Uncertain);
        }
        // One conflicting snapshot, followed by the expected key again.
        for (auto change : {LiveView::Change::Channel, LiveView::Change::Master, LiveView::Change::Power}) {
            for (auto op : {Op::Acquire, Op::Select}) {
                Fixture f(part);
                LiveView view(f.routes[0], f.first, f.time, change);
                view.after = op;
                CHECK(f.start().is(change == LiveView::Change::Master ? Err::StaleBinding :
                                   change == LiveView::Change::Power ? Err::PowerUnavailable : Err::Busy));
                const auto& record = f.owner.record();
                CHECK(record.release && record.release->is(Err::Uncertain) && f.unsafe[0] && !f.pending);
                CHECK(view.altered == 1 && !view.unlocks && view.latches == 1 && !f.stages());
                CHECK(f.routes[0].master(f.routes[0].context).lease == &f.keys[0]);
            }
        }
        Fixture replaced(part);
        LiveView view(replaced.routes[0], replaced.first, replaced.time, LiveView::Change::Master);
        view.after = Op::Unlock;
        const auto report = replaced.run();
        CHECK(report.release && report.release->is(Err::StaleBinding) && !report.status().ok());
        CHECK(report.job.confirmed == 1 && report.job.verified == 1 && replaced.disk.saved.debit() == 1);
        CHECK(replaced.pending && replaced.disk.blocked() && replaced.unsafe[0]);
        CHECK(view.altered == 1 && view.unlocks == 1 && view.latches == 1);
    }
    for (bool fail : {false, true}) {
        Fixture acquired;
        acquired.first.faults[0] = {0, Fault::BackendFull};
        if (fail) acquired.first.faults[1] = {1, Fault::Fail, 0, Err::Transport};
        CHECK(acquired.start().is(Err::BufferTooSmall) && !acquired.owner.id());
        const auto& record = acquired.owner.record();
        CHECK(record.failure.detail == -17 && record.release && record.release->ok() == !fail);
        CHECK(acquired.first.trace.events[1].op == Op::Unlock);
        if (fail) CHECK(acquired.first.trace.events[2].op == Op::Quarantine);
        CHECK(acquired.first.trace.total == (fail ? 3u : 2u) && acquired.unsafe[0] == fail && !acquired.pending);
    }

    Fixture f;
    f.changeOnAcquire = true;
    f.first.faults[0] = {2, Fault::Fail, 0, Err::Transport};
    CHECK(f.start().is(Err::StaleBinding) && !f.owner.id());
    const auto& log = f.owner.record();
    CHECK(log.failure.is(Err::StaleBinding) && log.release && log.release->is(Err::Transport));
    CHECK(f.unsafe[0] && f.first.trace.total == 4 && !f.pending && !f.copies());

    Fixture rejected;
    rejected.multi();
    rejected.reject = Validate::Temporary;
    rejected.fault = Incident::Unlock;
    CHECK(rejected.start().is(Err::Protocol) && !rejected.owner.id());
    const auto& failed = rejected.owner.record();
    CHECK(failed.failure.is(Err::Protocol) && failed.release && failed.release->is(Err::Transport));
    CHECK(rejected.unsafe[0] && !rejected.pending && !rejected.copies());

    Fixture old;
    old.fault = Incident::Revoke;
    CHECK(old.run().status().is(Err::Protected));
    Fixture reboot;
    reboot.mismatchLease = true;
    reboot.first.faults[0] = {2, Fault::Fail, 0, Err::Transport};
    const auto r = reboot.restart(old);
    CHECK(r.status().is(Err::StaleBinding) && r.release && r.release->is(Err::Transport));
    CHECK(reboot.unsafe[0] && reboot.first.trace.total == 4 && reboot.pending && !r.closed);
    CHECK(reboot.disk.saved.failure.is(Err::Protected));
}

void cleanupAndControls() {
    Fixture failed;
    failed.fault = Incident::Unlock;
    const auto r = failed.run();
    CHECK(r.status().is(Err::Timeout) && r.release && !r.release->ok());
    CHECK(failed.disk.saved.failure.is(Err::Timeout) && failed.disk.saved.release &&
          !failed.disk.saved.release->ok() && failed.unsafe[0] && failed.pending);
    CHECK(failed.disk.saved.entries[0].returned && failed.disk.saved.debit() == 1);
    Fixture controls(0);
    controls.fault = Incident::Control;
    CHECK(controls.run().status().is(Err::StalePreimage) && !controls.stages());
    Fixture changed(0);
    changed.row.controls[4] = 0x55;
    changed.schedule.history->expected = changed.row.controls;
    const auto locked = changed.run();
    CHECK(locked.lock == Protection::Locked && changed.row.controls[4] == 0x55);
}

void pendingRead(bool beforePoll) {
    Fixture f;
    f.request.work = Work::Read;
    CHECK(f.start().ok());
    const auto id = f.owner.id();
    f.pending = beforePoll;
    CHECK(f.owner.poll(id));
    f.pending = true;
    CHECK(f.owner.take(id, f.result) && f.result.status().is(Err::Busy));
    CHECK(f.frames() == (beforePoll ? 0u : 1u) && !f.stages());
}

void lostPending(bool automatic) {
    Fixture f;
    f.when = Save::Pending;
    f.fault = Incident::AckLost;
    const auto start = [&] {
        return automatic ? f.owner.automatic(f.port, f.request, f.schedule, f.services()) : f.start();
    };
    CHECK(start().is(Err::Transport) && f.pending);
    const auto id = f.disk.saved.id;
    f.fresh = true;
    Journal log{};
    const auto review = reconcile(f.port, id, f.schedule, {f.services(), Fixture::load, Fixture::review}, log);
    CHECK(review.closed && review.match == Match::Original && !f.copies());
    f.fault = Incident::None;
    if (!automatic) CHECK(start().is(Err::StaleBinding));
    else {
        CHECK(start().ok() && f.owner.id() == id + 1);
        CHECK(f.owner.poll(id + 1) && f.owner.take(id + 1, f.result) && f.result.status().ok());
    }
}

void lostClose() {
    Fixture f;
    f.when = Save::Close;
    f.stop = 1;
    f.fault = Incident::AckLost;
    CHECK(f.run().status().is(Err::Transport) && f.pending);
    CHECK(f.owner.start(f.port, 8, {Work::Read, {0, 1}}, f.schedule).is(Err::Busy));
    CHECK(f.disk.saved.closed == Match::Approved && !f.disk.blocked() && f.copies() == 1);
}

void damagedBackup(unsigned field) {
    Fixture f;
    f.multi();
    CHECK(f.start().ok());
    auto& saved = f.disk.saved;
    if (!field) saved.request.temporary[1] ^= 1;
    else if (field == 1) ++saved.target.connection;
    else if (field == 2) ++saved.request.order[1];
    else ++saved.entries[1].physical.offset;
    const auto key = f.owner.id();
    CHECK(f.owner.poll(key) && f.owner.take(key, f.result));
    CHECK(f.result.status().is(Err::Protected) && f.pending && !f.stages() && !f.reservations);
    CHECK(f.result.storage && !f.result.storage->ok());
}

void changedPlan() {
    Fixture f;
    f.multi();
    f.image[3] = f.request.original[3] = f.request.approved[3] = f.request.temporary[3] = 2;
    CHECK(f.start().ok());
    const auto key = f.owner.id();
    f.request.temporary.fill(42); // Caller edits cannot change the active slot.
    f.request.original.fill(42);
    CHECK(f.owner.poll(key) && f.image[31] == 1);
    f.disk.saved.request.original[64] ^= 1;
    const auto calls = f.first.trace.total;
    CHECK(f.owner.poll(key) && f.owner.take(key, f.result));
    CHECK(f.result.status().is(Err::Protected) && f.copies() == 1 && f.pending);
    CHECK(f.result.storage && !f.result.storage->ok() && f.disk.saved.request.original[64] == 1);
    CHECK(f.first.trace.total == calls + 1);
}

} // namespace

int main() {
    serviceBounds();
    lateApproval();
    reviewBounds();
    rejectedRecords();
    temporaryValidation();
    admissionRollback();
    pageBudget();
    for (bool choice : {false, true}) {
        pendingRead(choice);
        lostPending(choice);
    }
    lostClose();
    for (unsigned field = 0; field < 4; ++field) damagedBackup(field);
    footprints();
    scheduling();
    verifyEvidence();
    powerFailures();
    lateResult();
    cleanupAndControls();
    changedPlan();
    refusals();
    restarts();
    rowStops();
    missingCompletion();
    closure();
    original();
    movedTarget();
}
