// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/OneWireEEPROM.h>

#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <limits>
#include <type_traits>

namespace {
using namespace onewireeeprom;

int failures = 0;
#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #condition); \
    ++failures; \
} } while (false)

constexpr auto timeout = Status::Error(Err::Timeout, "deadline", -17);
constexpr auto release = Status::Error(Err::Transport, "release", -51);
constexpr auto limit = std::numeric_limits<std::size_t>::max();

static_assert(std::is_same_v<decltype(&Status::Ok), Status (*)()>);
static_assert(std::is_same_v<decltype(&Status::Error), Status (*)(Err, const char*, std::int32_t)>);
static_assert(!std::is_invocable_v<decltype(&Status::Error), Err, int>);
static_assert(!std::is_convertible_v<Err, int>);
static_assert(Status::Ok().ok() && Status::Ok().is(Err::Ok));
static_assert(!timeout.ok() && timeout.detail == -17 && timeout.is(Err::Timeout));
static_assert(Status::Error(Err::Busy, "busy").detail == 0);

Status backendFailure() {
    static constexpr char message[] = "lost frame";
    return Status::Error(Err::Transport, message, -128);
}

void diagnostics() {
    const auto copy = backendFailure();
    CHECK(std::strcmp(copy.msg, "lost frame") == 0 && copy.detail == -128);
    for (auto error : {Status::Error(Err::Crc, 0), Status::Error(Err::Crc, nullptr)}) {
        CHECK(error.is(Err::Crc) && error.detail == 0 && error.msg && *error.msg);
    }
    CHECK(!Status::Error(Err::Ok, "failure").ok());
    CHECK(std::strcmp(toString(Err::ConflictingReads), "ConflictingReads") == 0);
    CHECK(std::strcmp(toString(ProtocolPhase::Stage), "Stage") == 0);
    CHECK(std::strcmp(toString(AttemptKind::Correction), "Correction") == 0);
    CHECK(std::strcmp(toString(CopyState::Possible), "Possible") == 0);
    const auto unknown = static_cast<Err>(255);
    CHECK(!Status::Error(unknown, nullptr).ok());
    for (auto name : {toString(unknown), toString(static_cast<ProtocolPhase>(255)),
                      toString(static_cast<AttemptKind>(255)), toString(static_cast<CopyState>(255))}) {
        CHECK(std::strcmp(name, "Unknown") == 0);
    }
    Transfer invalid{};
    invalid.phase = static_cast<ProtocolPhase>(255);
    CHECK(invalid.status().is(Err::Protocol));
    const Transfer first{copy, release, ProtocolPhase::Stage, 0, 8, 0};
    auto second = first;
    second.index = 7;
    CHECK(first.index == 0 && second.index == 7 && second.phase == ProtocolPhase::Stage);
    CHECK(first.status().detail == -128 && second.cleanup && second.cleanup->detail == -51);
}

void reads() {
    ReadResult read{3};
    // Two full row acquisitions validate one two-byte caller slice.
    const Transfer pair{Status::Ok(), {}, ProtocolPhase::Read, {}, 6, 16};
    CHECK(read.recordChunk({0, 2}, 16, pair).ok());
    CHECK(read.validPrefix == 2 && read.transfer.rxBytes == 16 && !read.status().ok());
    Transfer lost{timeout, release, ProtocolPhase::Read, 0, 3, 1};
    CHECK(read.recordChunk({2, 1}, 1, lost).is(Err::Timeout));
    CHECK(read.validPrefix == 2 && read.failed && read.failed->offset == 2 && read.failed->length == 1);
    CHECK(read.transfer.rxBytes == 17 && read.transfer.txBytes == 9 && read.transfer.index == 0);
    CHECK(read.transfer.cleanup && read.transfer.cleanup->detail == -51);
    CHECK(read.recordChunk({2, 1}, 16, pair).is(Err::Timeout) && read.transfer.rxBytes == 17);

    ReadResult repeated{2};
    CHECK(repeated.recordChunk({0, 2}, 16, pair).ok() && repeated.status().ok());
    CHECK(!repeated.recordChunk({0, 2}, 16, pair).ok() && repeated.validPrefix == 2);
    CHECK(repeated.transfer.rxBytes == 16);

    for (const auto count : {15u, 17u}) {
        ReadResult bad{2};
        auto inconsistent = pair;
        inconsistent.rxBytes = count;
        CHECK(bad.recordChunk({0, 2}, 16, inconsistent).is(Err::Protocol));
        CHECK(!bad.validPrefix && bad.transfer.rxBytes == count);
    }
    ReadResult conflict{2};
    auto different = pair;
    different.primary = Status::Error(Err::ConflictingReads, "row");
    CHECK(conflict.recordChunk({0, 2}, 16, different).is(Err::ConflictingReads));
    CHECK(!conflict.validPrefix && conflict.transfer.rxBytes == 16);
    ReadResult cleanup{2};
    CHECK(cleanup.recordChunk({0, 2}, 16, pair).ok());
    cleanup.transfer.cleanup = release;
    CHECK(cleanup.validPrefix == 2 && cleanup.status().detail == -51);

    ReadResult badSlice{2};
    CHECK(!badSlice.recordChunk({1, 1}, 1, pair).ok() && !badSlice.transfer.txBytes);
    ReadResult overflow{2};
    auto large = pair;
    large.txBytes = limit;
    CHECK(overflow.recordChunk({0, 1}, 16, large).ok());
    CHECK(!overflow.recordChunk({1, 1}, 16, pair).ok());
    CHECK(overflow.transfer.txBytes == limit && overflow.validPrefix == 1);
}

constexpr Range byte{35, 1};
constexpr Range page{32, 32};

void refusals() {
    const auto unknown = summarizeWrite(byte, {}, nullptr, 0, {});
    CHECK(!unknown.risk && unknown.status().is(Err::UnsupportedProfile) && !unknown.wear());
    const auto empty = summarizeWrite({35, 0}, Range{35, 0}, nullptr, 0, {});
    CHECK(empty.status().ok() && empty.risk && !empty.risk->length);
    const auto shortPlan = summarizeWrite(byte, page, nullptr, 0, {});
    CHECK(shortPlan.status().is(Err::BufferTooSmall) && shortPlan.risk && shortPlan.risk->length == 32);
    CHECK(!shortPlan.transfer.txBytes && !shortPlan.transfer.rxBytes && !shortPlan.wear());
    UnitResult unit{page};
    CHECK(checkUnits(byte, page, &unit, 1).ok());
    const auto denied = summarizeWrite(byte, page, &unit, 1, {Status::Error(Err::Protected, "neighbor")});
    CHECK(denied.status().is(Err::Protected) && denied.request.offset == 35 && denied.request.length == 1);
    CHECK(denied.risk && denied.risk->offset == 32 && denied.risk->length == 32);
    CHECK(!denied.wear() && !denied.accepted && !denied.failed && !denied.transfer.cleanup);
    CHECK(!checkUnits(byte, page, nullptr, 1).ok());
    CHECK(!checkUnits({limit, 2}, page, &unit, 1).ok());
    CHECK(!checkUnits(byte, Range{32, limit}, &unit, 1).ok());
    CHECK(!checkUnits({31, 1}, page, &unit, 1).ok());
    UnitResult duplicate[]{unit, unit};
    CHECK(!checkUnits(byte, page, duplicate, 2).ok());
    CHECK(!unit.recordAttempt(AttemptKind::Ordinary, CopyState::Possible).ok() && !unit.attempt);
}

UnitResult staged(Range range) {
    UnitResult unit{range};
    unit.compare = Status::Ok();
    unit.stagedBytes = range.length;
    return unit;
}

void attempts() {
    UnitResult history[4]{};
    const AttemptKind intents[]{AttemptKind::Ordinary, AttemptKind::Recovery,
                                AttemptKind::Correction, AttemptKind::Restoration};
    std::size_t debit = 0;
    for (std::size_t i = 0; i < 4; ++i) {
        auto& unit = history[i];
        unit = staged(page);
        CHECK(unit.recordAttempt(intents[i], CopyState::Unsent).ok());
        CHECK(unit.recordAttempt(intents[i], CopyState::Possible).ok());
        if (i == 0) unit.write = timeout;
        const auto possible = summarizeWrite(byte, page, &unit, 1, {});
        CHECK(possible.status().is(i == 0 ? Err::Timeout : Err::Uncertain));
        CHECK(possible.wear() == 1 && possible.possibleCopies == 1);
        CHECK(!possible.completed && possible.accepted == 1 && !possible.verified && possible.uncertain);
        CHECK(!unit.recordAttempt(intents[i], CopyState::Unsent).ok());
        if (i == 0) {
            debit += possible.wear();
            continue;
        }
        CHECK(!unit.recordAttempt(AttemptKind::Ordinary, CopyState::Confirmed).ok());
        CHECK(unit.recordAttempt(intents[i], CopyState::Confirmed).ok());
        unit.write = Status::Ok();
        unit.verify = Status::Ok();
        const auto confirmed = summarizeWrite(byte, page, &unit, 1, {});
        CHECK(confirmed.status().ok() && confirmed.accepted == 1 && confirmed.completed == 1);
        CHECK(confirmed.verified == 1 && confirmed.confirmedCopies == 1 && !confirmed.possibleCopies);
        CHECK(confirmed.wear() == 1 && possible.possibleCopies == 1 && possible.uncertain);
        debit += confirmed.wear();
    }
    CHECK(debit == 4 && history[0].copy == CopyState::Possible && history[0].write &&
          history[0].write->is(Err::Timeout));
    CHECK(history[1].attempt == AttemptKind::Recovery && history[3].attempt == AttemptKind::Restoration);
}

void writes() {
    UnitResult equal{page};
    equal.compare = Status::Ok();
    equal.skipped = true;
    const auto skip = summarizeWrite(byte, page, &equal, 1, {});
    CHECK(skip.status().ok() && skip.completed == 1 && skip.skipped == 1 && skip.verified == 1);
    CHECK(!skip.accepted && !skip.wear() && !equal.attempt && !equal.write && !equal.verify);
    CHECK(!equal.recordAttempt(AttemptKind::Ordinary, CopyState::Unsent).ok());
    auto invalid = skip;
    invalid.accepted = 1;
    CHECK(!invalid.status().ok());
    invalid = skip;
    invalid.verified = 2;
    CHECK(!invalid.status().ok());
    invalid = skip;
    invalid.possibleCopies = 1;
    CHECK(!invalid.status().ok());
    equal.stagedBytes = 32;
    CHECK(!summarizeWrite(byte, page, &equal, 1, {}).status().ok());

    auto partial = staged(page);
    partial.stagedBytes = 4;
    partial.write = Status::Error(Err::Protocol, "staging", -7);
    Transfer frame{*partial.write, release, ProtocolPhase::Stage, 4, 7, 0};
    const auto failed = summarizeWrite({35, 3}, page, &partial, 1, frame);
    CHECK(failed.status().detail == -7 && failed.transfer.cleanup && failed.transfer.cleanup->detail == -51);
    CHECK(failed.accepted == 1 && !failed.completed && !failed.verified && !failed.wear());
    CHECK(failed.failed && failed.failed->offset == 32 && !failed.uncertain);
    CHECK(!partial.recordAttempt(AttemptKind::Ordinary, CopyState::Possible).ok());
    partial.stagedBytes = 33;
    partial.write = Status::Ok();
    CHECK(!summarizeWrite(byte, page, &partial, 1, {}).status().ok());

    auto aborted = staged(page);
    CHECK(aborted.recordAttempt(AttemptKind::Ordinary, CopyState::Unsent).ok());
    aborted.write = Status::Error(Err::Cancelled, "before trigger");
    const auto cancelled = summarizeWrite(byte, page, &aborted, 1, {});
    CHECK(cancelled.status().is(Err::Cancelled) && cancelled.accepted == 1 &&
          !cancelled.wear() && !cancelled.uncertain && !cancelled.completed);

    auto unit = staged(page);
    CHECK(!unit.recordAttempt(static_cast<AttemptKind>(255), CopyState::Possible).ok());
    CHECK(!unit.recordAttempt(AttemptKind::Ordinary, static_cast<CopyState>(255)).ok());
    CHECK(unit.recordAttempt(AttemptKind::Ordinary, CopyState::Possible).ok());
    unit.write = Status::Ok();
    unit.verify = Status::Ok();
    const auto contradictory = summarizeWrite(byte, page, &unit, 1, {});
    CHECK(!contradictory.status().ok() && !contradictory.verified && contradictory.uncertain);
    CHECK(contradictory.wear() == 1);
    unit.verify.reset();
    CHECK(unit.recordAttempt(AttemptKind::Ordinary, CopyState::Confirmed).ok());
    unit.verify = Status::Error(Err::ConflictingReads, "neighbor");
    const auto conflict = summarizeWrite(byte, page, &unit, 1, {});
    CHECK(conflict.status().is(Err::ConflictingReads) && conflict.uncertain && !conflict.mismatch);
    CHECK(conflict.confirmedCopies == 1 && conflict.completed == 1 && !conflict.verified);
    unit.verify = Status::Ok();
    const auto expired = summarizeWrite(byte, page, &unit, 1, {timeout, release, ProtocolPhase::Verify, 31, 32, 64});
    CHECK(expired.verified == 1 && expired.status().is(Err::Timeout) && expired.transfer.cleanup);
}

void multiUnit() {
    constexpr Range request{7, 2};
    constexpr Range both{0, 16};
    UnitResult rows[]{staged({0, 8}), staged({8, 8})};
    CHECK(checkUnits(request, both, rows, 2).ok());
    CHECK(rows[0].recordAttempt(AttemptKind::Ordinary, CopyState::Confirmed).ok());
    rows[0].write = Status::Ok();
    const std::uint8_t expected[8]{};
    const std::uint8_t observed[8]{};
    auto invalid = rows[0];
    CHECK(invalid.recordReadback(expected, expected, 8).is(Err::InvalidArgument));
    const auto unverified = summarizeWrite({7, 1}, Range{0, 8}, &invalid, 1, {});
    CHECK(unverified.uncertain && !unverified.verified && unverified.wear() == 1);
    CHECK(rows[0].recordReadback(expected, observed, 8).ok());
    rows[1] = UnitResult{{8, 8}, Status::Ok(), true};
    const auto success = summarizeWrite(request, both, rows, 2, {Status::Ok(), Status::Ok()});
    CHECK(success.status().ok() && success.completed == 2 && success.verified == 2);
    CHECK(success.skipped == 1 && success.accepted == 1 && success.wear() == 1);
    const auto unsafe = summarizeWrite(request, both, rows, 2, {Status::Ok(), release});
    CHECK(unsafe.status().detail == -51 && unsafe.verified == 2 && unsafe.transfer.primary.ok());
    rows[1] = staged({8, 8});
    CHECK(rows[1].recordAttempt(AttemptKind::Ordinary, CopyState::Possible).ok());
    rows[1].write = timeout;
    const auto lost = summarizeWrite(request, both, rows, 2, {timeout, release, ProtocolPhase::Copy});
    CHECK(lost.accepted == 2 && lost.completed == 1 && lost.verified == 1 && !lost.skipped);
    CHECK(lost.wear() == 2 && lost.confirmedCopies == 1 && lost.possibleCopies == 1);
    CHECK(lost.failed && lost.failed->offset == 8 && lost.uncertain && lost.uncertain->length == 8);
    CHECK(lost.status().is(Err::Timeout) && lost.transfer.cleanup && lost.transfer.cleanup->detail == -51);

    rows[0] = UnitResult{{0, 8}, Status::Ok(), true};
    const auto gap = summarizeWrite(request, both, rows, 2, {});
    CHECK(gap.verified == 1 && gap.skipped == 1 && gap.accepted == 1 && gap.wear() == 1);
    rows[1] = UnitResult{{8, 8}, Status::Error(Err::StalePreimage, "drift")};
    const auto stale = summarizeWrite(request, both, rows, 2, {Status::Ok(), release});
    CHECK(stale.status().is(Err::StalePreimage) && stale.failed && stale.failed->offset == 8);
    CHECK(stale.verified == 1 && stale.skipped == 1 && !stale.wear() && !stale.mismatch);
    CHECK(!rows[1].attempt && !rows[1].skipped && !rows[1].write && !rows[1].verify);
    CHECK(stale.transfer.cleanup && stale.transfer.cleanup->detail == -51);
    rows[0].skipped = false;
    const auto preflight = summarizeWrite(request, both, rows, 2, {});
    CHECK(preflight.status().is(Err::StalePreimage) && preflight.failed &&
          preflight.failed->offset == 8 && !preflight.verified && !preflight.wear());
    rows[0].skipped = true;

    for (bool allowed : {false, true}) {
        auto& next = rows[1];
        next = staged({8, 8});
        CHECK(next.recordAttempt(AttemptKind::Ordinary, CopyState::Confirmed).ok());
        next.write = Status::Ok();
        std::uint8_t actual[8]{0, 0, 9, 8};
        CHECK(next.recordReadback(expected, actual, 8, allowed).is(Err::VerifyMismatch));
        actual[2] = 0;
        CHECK(!next.recordReadback(expected, observed, 8, true).ok());
        const auto wrong = summarizeWrite(request, both, rows, 2, {});
        CHECK(wrong.status().is(Err::VerifyMismatch) && wrong.failed && !wrong.uncertain);
        CHECK(wrong.verified == 1 && wrong.completed == 2 && wrong.wear() == 1);
        CHECK(wrong.mismatch.has_value() == allowed && next.mismatch.has_value() == allowed);
        if (allowed) CHECK(wrong.mismatch && wrong.mismatch->offset == 10 &&
                           !wrong.mismatch->expected && wrong.mismatch->actual == 9);
    }
}
} // namespace

int main() {
    diagnostics();
    reads();
    refusals();
    attempts();
    writes();
    multiUnit();
    return failures ? 1 : 0;
}
