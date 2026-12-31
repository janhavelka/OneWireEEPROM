// SPDX-License-Identifier: MIT
#include "Maintenance.h"
#include "OwnerFake.h"

#include <algorithm>
#include <cstdio>

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::example;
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
    std::size_t validations{}, ackFrames{};
    std::array<std::size_t, 17> framesAtSave{}, framesAtReturn{};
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
        return f.authorized && f.powerGood && i != f.deniedIndex && j.count <= f.schedule.copies &&
            (!f.pending || (j.id == f.disk.saved.id && !f.disk.missing && !f.disk.unreadable &&
                j.request.original == f.disk.saved.request.original && j.request.approved == f.disk.saved.request.approved));
    }

    static bool persist(void* c, Save phase, const Journal& j) noexcept {
        auto& f = self(c);
        CHECK(!f.first.powered() && !f.upstream.lease);
        const auto i = phase == Save::Reserve ? f.reservations : f.outcomes;
        const bool inject = f.when == phase && i == f.stop;
        f.time.advance(8);
        if (inject && f.fault == Incident::SaveFail) return false;
        if (phase == Save::Pending && f.disk.blocked()) return false;
        if (phase != Save::Pending && (f.disk.missing || f.disk.unreadable ||
            f.disk.saved.id != j.id || f.disk.saved.request.original != j.request.original ||
            f.disk.saved.request.approved != j.request.approved)) return false;
        f.disk.saved = j;
        f.pending = f.disk.blocked();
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
            if (f.fault == Incident::Neighbor && i == f.stop) f.image[5] ^= 1;
            if (f.fault == Incident::Unlock && i == f.stop)
                f.first.faults[0] = {f.first.trace.total, Fault::Fail};
        }
        return true;
    }

    static bool validate(void* c, Validate stage, Bytes data) noexcept {
        auto& f = self(c);
        ++f.validations;
        if (stage == Validate::Temporary) {
            CHECK(data.size == 32);
            unsigned sum{};
            for (std::size_t i = 0; i < data.size; ++i) sum += data.data[i];
            if (sum % 2 == 0 || !std::equal(data.data, data.data + 31, f.request.original.begin())) return false;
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
        CHECK(f.framesAtSave[0] == (index ? 32u : 36u)); // Preflight and both row control pairs.
        for (std::size_t n = 0; n < f.reservations; ++n) {
            const auto& e = f.disk.saved.entries[n];
            CHECK(e.physical.offset == n * 8 && e.physical.length == (index ? 32u : 8u));
            CHECK(e.unit.skipped == (n > 0) && e.returned);
            // Owner verify, final driver pair, changed readback and
            // two DS2431 control pairs (post-save and driver).
            CHECK(f.framesAtReturn[n] - f.framesAtSave[n] == (n ? 4u : 6u) + (index ? 0u : 4u));
        }
        CHECK(f.frames() - f.framesAtReturn[f.reservations - 1] == (index ? 34u : 40u));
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
        const unsigned expected[]{0,64,96,0};
        const auto width = index ? 1u : 4u;
        CHECK(many.reservations == 4 * width && many.validations == 4);
        for (unsigned i = 0; i < many.reservations; ++i) {
            const auto& e = many.disk.saved.entries[i];
            CHECK(e.physical.offset == expected[i / width] + 8 * (i % width));
            CHECK(e.phase == (i < width ? Phase::Temporary : i >= 3 * width ? Phase::Final : Phase::Ordinary));
            CHECK(e.unit.skipped || (e.unit.verify && e.unit.verify->ok()));
        }
        CHECK(many.image[31] == 0 && many.image[70] == 2 && many.image[97] == 3);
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
    for (unsigned wrong = 0; wrong < 3; ++wrong) {
        Fixture f;
        f.multi();
        if (wrong == 2) f.reject = Validate::Temporary;
        else f.request.temporary[3] = static_cast<std::uint8_t>(wrong + 1);
        CHECK(f.run().status().is(Err::Protocol) && f.pending && f.copies() == 1);
        CHECK(f.validations == 3 && !f.image[70] && f.reservations == 1);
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
        Fixture reboot;
        const auto result = reboot.restart(old);
        CHECK(result.match == (fault == Incident::SaveFail ? Match::Approved : Match::Original));
        CHECK(!result.closed && reboot.pending && reboot.start().is(Err::Busy));
    }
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
    CHECK(torn.restart(old).match == Match::Neither && torn.pending && torn.validations == 1);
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
    CHECK(!reconcile(moved.ports[2], key, moved.schedule, review, j).closed);
    CHECK(!reconcile(moved.port, key + 1, moved.schedule, review, j).closed);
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
        CHECK(accept(result, second, stamp(b)) && !right.take(second, result));
        CHECK(left.cancel(first) && left.poll(first) && left.take(first, result));
        CHECK(result.status().is(Err::Cancelled) && result.job.steps == 1);
        CHECK(!left.start(a, 1, read, s).ok() && left.start(a, 2, read, s).ok());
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

void changedPlan() {
    Fixture f;
    f.multi();
    CHECK(f.start().ok());
    const auto key = f.owner.id();
    f.request.temporary.fill(42); // Caller edits cannot change the active slot.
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
    footprints();
    scheduling();
    verifyEvidence();
    powerFailures();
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
