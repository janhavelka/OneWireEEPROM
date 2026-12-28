// SPDX-License-Identifier: MIT
#include "Ds24b33Fixture.h"

namespace {
// Rev 6 p. 10, D036. Start with a one-byte edit interrupted in the simulator.
// Safe bus recovery rechecks the device but must not replay the copy.
struct Recovery : Writer {
    InterruptedPage prior{};
    WriteResult interrupted{};
    Page expected{};
    std::uint64_t& revision{wire.pageRevision};
    RecoveryPermit permit{};
    BusRequest reservation{};
    std::size_t firstArm{};

    void restoreBus() {
        TransportBounds limits{};
        CHECK(driver.estimateCheck(true, true, limits).ok());
        BusRequest check{bus.binding(), 1, {time.caller, limits.jobUs}, limits};
        check.lease = BorrowedLease{&key, check.binding, 1, 1, check.deadline};
        CHECK(driver.recover(check).status().ok());
    }

    Recovery() : Writer({39, 1}, true) {
        prior.id = 70;
        prior.source = request.source;
        prior.generation = 1;
        prior.edit = request.span;
        std::copy_n(image.bytes.begin() + 32, 32, prior.backup.begin());
        prior.backupVerified = true;
        prior.intended = prior.backup;
        prior.intended[7] = input[0];

        fault(release, Fault::Interrupted);
        interrupted = run();
        CHECK(!interrupted.status().ok() && interrupted.possibleCopies == 1);
        CHECK(interrupted.accepted == 1 && !interrupted.verified);
        CHECK(interrupted.uncertain && interrupted.uncertain->offset == 32 &&
              interrupted.uncertain->length == 32);
        prior.original = records[0];
        prior.interrupted = true;
        CHECK(prior.original.attempt == AttemptKind::Ordinary && prior.original.copy == CopyState::Possible);
        CHECK(driver.state() == DriverState::Offline);
        restoreBus();
        CHECK(image.stages == 1 && image.copies == 1 && !image.completions && image.frames == 2);

        // Independent buffers even when the interrupted copy stored every byte.
        std::copy_n(image.bytes.begin() + 32, 32, expected.begin());
        std::copy(prior.intended.begin(), prior.intended.end(), input.begin());
        request.operation = MemoryOp::Recover;
        request.span = {32, 32};
        request.gapUs = 100;
        grant = {request.source, MemoryOp::Recover, {RegionKind::Ordinary, {32, 32}}, {}, 2};
        revision = request.source.content;
        permit = {grant, prior.id, 71, 0, 71, &revision, true};
        storage = {input.data(), 32, scratch.data(), 101, records.data(), 2, expected.data(), 32};
        reservation = job();
        watch();
    }

    WriteResult attempt(PageRecovery& sequence) {
        return driver.recoverPage(reservation, request, permit, sequence, storage);
    }

    void refused(PageRecovery& sequence) {
        const auto before = trace.total;
        const auto result = attempt(sequence);
        CHECK(!result.status().ok() && !result.wear() && !result.verified);
        CHECK(!sequence.mismatch() && trace.total == before);
    }

    // Only the paired mismatch can be persisted and used as a precondition.
    void mismatch(PageRecovery& sequence) {
        auto wrong = prior.intended;
        wrong[31] ^= 0x80;
        image.nextStored = wrong;
        prior.reserved = 1;
        const auto result = attempt(sequence);
        CHECK(result.status().is(Err::VerifyMismatch) && result.confirmedCopies == 1);
        CHECK(result.risk && result.risk->offset == 32 && result.risk->length == 32);
        CHECK(result.failed && result.failed->offset == 32 && result.failed->length == 32);
        CHECK(result.completed == 32 && !result.verified && !result.uncertain);
        CHECK(image.frames == 6 && image.stages == 2 && image.copies == 2 && image.completions == 1);
        CHECK(sequence.mismatch() && *sequence.mismatch() == wrong);
        if (sequence.mismatch()) expected = *sequence.mismatch();
        CHECK(trace.size > arm && trace.events[arm].op == Op::Arm && trace.events[arm].reply.armId);
        firstArm = static_cast<std::size_t>(trace.events[arm].reply.armId);
        permit = {grant, prior.id, 72, 71, 72, &revision, true};
        prior.reserved = 2;
        watch();
    }
};

void equalPreimage() {
    Recovery f;
    PageRecovery sequence(f.prior);
    CHECK(f.expected == f.prior.intended);
    const auto ordinary = f.driver.write(f.reservation, f.request, f.grant, f.storage);
    CHECK(ordinary.status().is(Err::UnsupportedProfile) && !ordinary.wear() && !f.trace.total);
    f.prior.reserved = 1;
    const auto result = f.attempt(sequence);
    CHECK(result.status().ok() && result.confirmedCopies == 1 && !result.skipped);
    CHECK(result.accepted == 32 && result.verified == 32 && !sequence.mismatch());
    CHECK(f.records[0].attempt == AttemptKind::Recovery && !f.records[1].attempt);
    CHECK(f.image.frames == 6 && f.image.stages == 2 && f.image.copies == 2 && f.image.completions == 1);
    CHECK(f.interrupted.uncertain && !f.interrupted.verified && f.prior.original.copy == CopyState::Possible);
    f.refused(sequence);
}

void admission() {
    const auto reject = [](auto change) {
        Recovery f;
        change(f);
        PageRecovery sequence(f.prior);
        f.prior.reserved = 1;
        f.refused(sequence);
        CHECK(f.image.frames == 2 && f.image.stages == 1 && f.image.copies == 1);
    };
    reject([](Recovery& f) { f.permit.authorized = false; });
    reject([](Recovery& f) { f.permit.grant.copies = 1; });
    reject([](Recovery& f) { f.permit.grant.operation = MemoryOp::Edit; });
    reject([](Recovery& f) { f.permit.grant.allowed.physical = {0, 512}; });
    reject([](Recovery& f) { f.permit.continuity = nullptr; });
    reject([](Recovery& f) { f.reservation.lease.reset(); });
    reject([](Recovery& f) { f.prior.interrupted = false; });
    reject([](Recovery& f) { f.prior.backupVerified = false; });
    reject([](Recovery& f) { ++f.prior.original.compare->detail; });
    for (auto error : {Err::NoDevice, Err::StalePreimage, Err::ConflictingReads,
                       Err::VerifyMismatch, static_cast<Err>(255)}) {
        // These causes cannot come from an ordinary possible Copy.
        reject([error](Recovery& f) { f.prior.original.write->code = error; });
    }
    reject([](Recovery& f) { f.input[7] ^= 1; });
    reject([](Recovery& f) { f.input[31] ^= 1; f.prior.intended[31] ^= 1; });
    reject([](Recovery& f) { f.request.span.offset = f.permit.grant.allowed.physical.offset = 64; });
    reject([](Recovery& f) { f.permit.reservationAck = 0; });
    reject([](Recovery& f) { f.storage.count = 1; });
    reject([](Recovery& f) { f.storage.workspaceBytes = 100; });
    reject([](Recovery& f) { f.storage.expectedBytes = 31; });
    reject([](Recovery& f) { f.storage.expected = f.prior.intended.data(); });
}

void freshSecondCopy() {
    for (bool fail : {false, true}) {
        Recovery f;
        auto durable = f.prior;
        PageRecovery sequence(f.prior);
        f.mismatch(sequence);
        if (fail) f.image.nextStored = f.expected;
        // The owner can persist the first result and next reservation
        // without using the reserved master or extending the deadline.
        const auto before = f.trace.total;
        const auto held = [&] {
            const auto master = f.port.master(f.port.context);
            CHECK(master.lease == &f.key && master.reserved && master.route);
            CHECK(master.assist == Assist::Off && !f.bridge.powered() && !f.upstream.lease);
        };
        held();
        const auto saved = f.records[0];
        f.time.advance(f.request.gapUs);
        held();
        CHECK(f.trace.total == before && saved.verify && saved.verify->is(Err::VerifyMismatch));
        const auto result = f.attempt(sequence);
        held();
        CHECK(result.status().is(fail ? Err::VerifyMismatch : Err::Ok));
        CHECK(result.confirmedCopies == 1 && result.verified == (fail ? 0u : 32u));
        CHECK(f.records[0].verify && f.records[0].verify->is(Err::VerifyMismatch));
        CHECK(f.records[1].attempt == AttemptKind::Recovery && f.records[1].stagedBytes == 32);
        CHECK(f.image.frames == 10 && f.image.stages == 3 && f.image.copies == 3 && f.image.completions == 2);
        const auto& payload = f.trace.events[header + 1];
        CHECK(payload.op == Op::Write && payload.requested == 32);
        CHECK(std::equal(f.prior.intended.begin(), f.prior.intended.end(), payload.data.begin()));
        CHECK(!sequence.mismatch() && f.prior.reserved == 2);
        f.permit = {f.grant, f.prior.id, 73, 72, 73, &f.revision, true};
        f.refused(sequence);
        // Reconstruct from durable fields alone without the live latch.
        durable.reserved = f.prior.reserved;
        PageRecovery restarted(durable);
        f.permit.resultAck = 0;
        f.reservation = f.job();
        f.refused(restarted);
    }
}

void brokenContinuity() {
    const auto reject = [](auto change) {
        Recovery f;
        PageRecovery sequence(f.prior);
        f.mismatch(sequence);
        change(f);
        f.refused(sequence);
        CHECK(f.image.stages == 2 && f.image.copies == 2 && f.prior.reserved == 2);
    };
    reject([](Recovery& f) { f.permit.resultAck = 0; });
    reject([](Recovery& f) { f.permit.reservationAck = 0; });
    reject([](Recovery& f) { f.permit.requestId = f.permit.reservationAck = 71; });
    reject([](Recovery& f) { ++f.revision; });
    reject([](Recovery& f) { f.expected[31] ^= 1; });
    reject([](Recovery& f) { f.permit.authorized = false; });
    reject([](Recovery& f) { ++f.permit.interruption; });
    reject([](Recovery& f) { ++f.reservation.deadline.startUs; f.reservation.lease->deadline = f.reservation.deadline; });
    reject([](Recovery& f) { f.reservation.lease->key = &f; });
    reject([](Recovery& f) { f.prior.backupVerified = false; });
    reject([](Recovery& f) { f.prior.backup[7] ^= 1; });
    reject([](Recovery& f) { f.prior.intended[7] ^= 1; });
    reject([](Recovery& f) { ++f.prior.generation; });
    reject([](Recovery& f) { ++f.prior.source.content; });
    reject([](Recovery& f) { f.prior.original.attempt = AttemptKind::Recovery; });
    reject([](Recovery& f) { f.records[0].verify.reset(); });
    reject([](Recovery& f) { ++f.records[0].compare->detail; });
    reject([](Recovery& f) { ++f.records[0].write->detail; });
    reject([](Recovery& f) { ++f.records[0].verify->detail; });
    reject([](Recovery& f) { f.records[0].physical.offset = 64; });
    reject([](Recovery& f) { f.restoreBus(); });

    for (bool late : {false, true}) {
        Recovery f;
        PageRecovery sequence(f.prior);
        f.mismatch(sequence);
        if (late) f.time.advance(f.request.gapUs + 1);
        else f.image.bytes[32] ^= 1;
        const auto result = f.attempt(sequence);
        CHECK(result.status().is(late ? Err::Timeout : Err::StalePreimage));
        CHECK(f.image.frames == (late ? 6u : 8u) && f.image.stages == 2 && f.image.copies == 2);
        CHECK(!result.wear() && !sequence.mismatch() && f.prior.reserved == 2);
    }
}

void reservations() {
    {
        // Constructing another sequence before the debit must not let
        // either a replay or a new request spend that same debit twice.
        Recovery f;
        PageRecovery sequence(f.prior), replay(f.prior), renewed(f.prior);
        f.prior.reserved = 1;
        CHECK(f.attempt(sequence).status().ok());
        f.reservation = f.job();
        f.refused(replay);
        f.reservation = f.job();
        f.permit.requestId = f.permit.reservationAck = 99;
        f.refused(renewed);
        CHECK(f.prior.reserved == 1 && f.image.stages == 2 && f.image.copies == 2);
    }
    for (bool shortTime : {false, true}) {
        Recovery f;
        PageRecovery sequence(f.prior);
        f.prior.reserved = 1;
        if (shortTime) {
            --f.reservation.deadline.budgetUs;
            f.reservation.lease->deadline = f.reservation.deadline;
        } else {
            f.prior.interrupted = false;
        }
        f.refused(sequence);
        CHECK(f.prior.reserved == 1 && f.image.stages == 1);
    }
    // A fresh object and request ID cannot renew the same interruption.
    Recovery f;
    auto durable = f.prior;
    PageRecovery sequence(f.prior), duplicate(f.prior);
    f.prior.reserved = 1;
    f.permit.reservationAck = 0;
    f.refused(sequence);
    durable.reserved = f.prior.reserved;
    PageRecovery reopened(durable);
    f.permit.requestId = f.permit.reservationAck = 99;
    f.refused(duplicate);
    f.refused(reopened);
    CHECK(f.prior.reserved == 1);
}

void cancelledMismatch() {
    Recovery f;
    PageRecovery sequence(f.prior);
    f.prior.reserved = 1;
    f.image.nextStored = f.prior.backup;
    f.fault(release, Fault::CancelAtCutoff);
    const auto w = f.attempt(sequence);
    CHECK(w.status().is(Err::Cancelled) && w.confirmedCopies == 1 && !w.verified);
    CHECK(f.image.frames == 6 && f.image.copies == 2 && !sequence.mismatch());
    f.wire.owner.cancelled = false;
    f.refused(sequence);
}

void interruptedRecovery() {
    Recovery f;
    auto durable = f.prior;
    auto nestedRecord = f.prior;
    PageRecovery sequence(f.prior);
    f.prior.reserved = 1;
    f.fault(release, Fault::Interrupted);
    const auto result = f.attempt(sequence);
    CHECK(result.possibleCopies == 1 && result.uncertain && !result.verified);
    CHECK(f.records[0].attempt == AttemptKind::Recovery && !sequence.mismatch());
    CHECK(f.driver.state() == DriverState::Offline);
    f.restoreBus();
    f.refused(sequence);
    durable.reserved = f.prior.reserved;
    PageRecovery restarted(durable);
    f.permit.requestId = f.permit.reservationAck = 73;
    f.reservation = f.job();
    f.refused(restarted);

    // A new ID on the uncertain recovery cannot start a second chain.
    nestedRecord.id = f.permit.interruption = 71;
    nestedRecord.original = f.records[0];
    nestedRecord.reserved = 0;
    PageRecovery nested(nestedRecord);
    nestedRecord.reserved = 1;
    f.refused(nested);
    CHECK(f.image.frames == 4 && f.image.stages == 2 && f.image.copies == 2);
}

void reusedArm() {
    Recovery f;
    PageRecovery sequence(f.prior);
    f.mismatch(sequence);
    f.fault(arm, Fault::ReusedArm, f.firstArm);
    const auto result = f.attempt(sequence);
    CHECK(result.status().is(Err::Protocol) && !result.wear());
    CHECK(f.records[1].copy == CopyState::Unsent && !sequence.mismatch());
    CHECK(f.image.frames == 8 && f.image.stages == 3 && f.image.copies == 2);
    CHECK(f.trace.size > arm + 1 && f.trace.events[arm + 1].op == Op::Disarm);
}

void liveEvidence() {
    for (bool last : {false, true}) for (auto pos : {arm, finalBit, second}) {
        Recovery f;
        PageRecovery sequence(f.prior);
        f.prior.reserved = 1;
        if (last) f.mismatch(sequence);
        f.fault(pos, Fault::RevisePage);
        const auto result = f.attempt(sequence);
        CHECK(result.status().is(Err::StaleBinding) && !result.verified && !sequence.mismatch());
        CHECK(result.wear() == unsigned(pos != arm) && result.uncertain.has_value() == (pos != arm));
        CHECK(f.image.copies == (last ? 2u : 1u) + result.wear());
        CHECK(f.prior.reserved == (last ? 2u : 1u));
        f.refused(sequence);
    }
    // A corrupted second scratchpad echo must fail even though the
    // first attempt had a fully checked echo for these same bytes.
    Recovery f;
    PageRecovery sequence(f.prior);
    f.mismatch(sequence);
    f.fault(header + 7, Fault::Flip, 255);
    const auto w = f.attempt(sequence);
    CHECK(!w.status().ok() && !w.wear() && !sequence.mismatch());
    CHECK(f.image.stages == 3 && f.image.copyCommands == 2 && f.image.copies == 2);
}

void secondPowerLoss() {
    Recovery f;
    PageRecovery sequence(f.prior);
    f.mismatch(sequence);
    f.fault(release, Fault::Interrupted);
    const auto lost = f.attempt(sequence);
    CHECK(lost.status().is(Err::Transport) && lost.status().detail == -7);
    CHECK(lost.possibleCopies == 1 && !lost.confirmedCopies && !lost.verified);
    CHECK(lost.risk && lost.risk->offset == 32 && lost.risk->length == 32);
    CHECK(lost.uncertain && lost.uncertain->offset == 32 && lost.uncertain->length == 32);
    CHECK(f.interrupted.possibleCopies == 1 && f.interrupted.uncertain && !f.interrupted.verified);
    CHECK(f.interrupted.risk && f.interrupted.risk->offset == 32 && f.interrupted.risk->length == 32);
    CHECK(f.records[0].copy == CopyState::Confirmed && f.records[0].verify &&
          f.records[0].verify->is(Err::VerifyMismatch));
    CHECK(f.records[1].attempt == AttemptKind::Recovery && f.records[1].copy == CopyState::Possible);
    CHECK(f.prior.reserved == 2 && f.image.frames == 8 && f.image.stages == 3);
    CHECK(f.image.copies == 3 && f.image.completions == 1 && !sequence.mismatch());
    CHECK(f.trace.size > release && f.trace.events[release].op == Op::Complete);
    const auto loss = f.trace.events[release].powerLostAt;
    const auto edge = f.trace.events[finalBit].end;
    CHECK(loss && *loss > edge && *loss < edge + 5001 && f.trace.events[release].end >= edge + 5006);
    CHECK(f.time.us >= f.bridge.safeAt() && !f.bridge.powered());
    f.refused(sequence);
    f.restoreBus();
    PageRecovery restart(f.prior);
    f.refused(restart);
    CHECK(f.image.copies == 3 && f.image.stages == 3);
}

void lostEvidence() {
    for (bool last : {false, true}) {
        Recovery f;
        PageRecovery sequence(f.prior);
        f.prior.reserved = 1;
        if (last) f.mismatch(sequence);
        f.fault(second, Fault::Revoke);
        const auto result = f.attempt(sequence);
        const auto& record = f.records[last ? 1 : 0];
        CHECK(result.status().is(Err::Protected) && result.confirmedCopies == 1);
        CHECK(record.verify && record.verify->is(Err::Protected));
        CHECK(result.uncertain && !result.verified && !sequence.mismatch());
        f.refused(sequence);
    }
    for (bool last : {false, true}) {
        Recovery f;
        PageRecovery sequence(f.prior);
        f.prior.reserved = 1;
        if (last) f.mismatch(sequence);
        f.fault(second, Fault::Flip, 255);
        const auto result = f.attempt(sequence);
        CHECK(result.status().is(Err::ConflictingReads) && result.confirmedCopies == 1);
        CHECK(result.uncertain && !result.verified && !sequence.mismatch());
        CHECK(f.image.frames == (last ? 10u : 6u) && f.prior.reserved == (last ? 2u : 1u));
        f.refused(sequence);
    }
    for (bool last : {false, true}) for (bool wrong : {false, true}) for (bool lost : {false, true}) {
        Recovery f;
        PageRecovery sequence(f.prior);
        f.prior.reserved = 1;
        if (last) f.mismatch(sequence);
        if (lost) f.fault(completion, Fault::Fail);
        else f.image.completion = 0x55;
        if (wrong) f.image.nextStored = f.prior.backup;
        const auto result = f.attempt(sequence);
        CHECK(result.status().is(lost ? Err::Transport : Err::Protocol) && result.possibleCopies == 1);
        CHECK(result.uncertain && result.uncertain->length == 32 && !result.verified);
        CHECK(f.image.frames == (last ? 8u : 4u) && f.image.copies == (last ? 3u : 2u));
        CHECK(f.trace.total == f.trace.skip + completion + 1);
        CHECK(f.prior.reserved == (last ? 2u : 1u));
        CHECK(!sequence.mismatch());
        f.refused(sequence);
    }
}
} // namespace

int main() {
    admission();
    equalPreimage();
    freshSecondCopy();
    brokenContinuity();
    reservations();
    cancelledMismatch();
    interruptedRecovery();
    reusedArm();
    liveEvidence();
    lostEvidence();
    secondPowerLoss();
    return failures ? 1 : 0;
}
