// SPDX-License-Identifier: MIT
#include "OneWireEEPROM/Types.h"
#include "Ds2430a.h"

#include <algorithm>
#include <functional>
#include <limits>

namespace onewireeeprom {

const char* toString(Err value) noexcept {
    switch (value) {
    case Err::Ok: return "Ok";
    case Err::InvalidArgument: return "InvalidArgument";
    case Err::OutOfRange: return "OutOfRange";
    case Err::BufferTooSmall: return "BufferTooSmall";
    case Err::NoDevice: return "NoDevice";
    case Err::LineFault: return "LineFault";
    case Err::Transport: return "Transport";
    case Err::Protocol: return "Protocol";
    case Err::Crc: return "Crc";
    case Err::ConflictingReads: return "ConflictingReads";
    case Err::UnsupportedProfile: return "UnsupportedProfile";
    case Err::StaleBinding: return "StaleBinding";
    case Err::Timeout: return "Timeout";
    case Err::Cancelled: return "Cancelled";
    case Err::Busy: return "Busy";
    case Err::Protected: return "Protected";
    case Err::PowerUnavailable: return "PowerUnavailable";
    case Err::StalePreimage: return "StalePreimage";
    case Err::VerifyMismatch: return "VerifyMismatch";
    case Err::Uncertain: return "Uncertain";
    }
    return "Unknown";
}

const char* toString(ProtocolPhase value) noexcept {
    switch (value) {
    case ProtocolPhase::None: return "None";
    case ProtocolPhase::Reset: return "Reset";
    case ProtocolPhase::Select: return "Select";
    case ProtocolPhase::Read: return "Read";
    case ProtocolPhase::Compare: return "Compare";
    case ProtocolPhase::Stage: return "Stage";
    case ProtocolPhase::Copy: return "Copy";
    case ProtocolPhase::Verify: return "Verify";
    case ProtocolPhase::Cleanup: return "Cleanup";
    }
    return "Unknown";
}

const char* toString(AttemptKind value) noexcept {
    switch (value) {
    case AttemptKind::Ordinary: return "Ordinary";
    case AttemptKind::Correction: return "Correction";
    case AttemptKind::Recovery: return "Recovery";
    case AttemptKind::Restoration: return "Restoration";
    case AttemptKind::Preparation: return "Preparation";
    case AttemptKind::Protection: return "Protection";
    case AttemptKind::UserBytes: return "UserBytes";
    case AttemptKind::Emulated: return "Emulated";
    case AttemptKind::KeyedEdit: return "KeyedEdit";
    case AttemptKind::ApplicationLock: return "ApplicationLock";
    }
    return "Unknown";
}

const char* toString(CopyState value) noexcept {
    switch (value) {
    case CopyState::Unsent: return "Unsent";
    case CopyState::Possible: return "Possible";
    case CopyState::Confirmed: return "Confirmed";
    }
    return "Unknown";
}

namespace {
constexpr auto inconsistent = Status::Error(Err::Protocol, "Inconsistent evidence");

bool fits(std::size_t start, std::size_t length) noexcept {
    return length <= std::numeric_limits<std::size_t>::max() - start;
}

void addCount(std::size_t previous, std::size_t& total, bool& overflow) noexcept {
    overflow = overflow || !fits(previous, total);
    total = overflow ? std::numeric_limits<std::size_t>::max() : previous + total;
}

bool validSuccess(const Transfer& transfer) noexcept {
    return transfer.primary.msg && (!transfer.cleanup || transfer.cleanup->msg) &&
           !transfer.txOverflow && !transfer.rxOverflow &&
           transfer.phase <= ProtocolPhase::Cleanup && !transfer.index;
}

#ifdef OWE_DS2430A
constexpr auto lastAttempt = AttemptKind::ApplicationLock;
// DS2430A has no completion reply. A conclusive result always needs
// two preimages, the echo and two readbacks, plus four lock samples
// for OTP. Each independent acquisition sends two searches, Match and
// a two-byte header. Staging adds one search, three Matches and six
// framing bytes (including the powered key).
bool keyedEvidence(const UnitResult& unit, const Transfer& transfer) noexcept {
    const bool lock = unit.attempt == AttemptKind::ApplicationLock;
    const auto width = lock ? 8u : 32u;
    return !unit.physical.offset && unit.physical.length == width &&
           unit.stagedBytes == width && !transfer.txOverflow && !transfer.rxOverflow &&
           transfer.txBytes == (lock ? 8u : 4u) * 13 + 34 + width &&
           transfer.rxBytes == 5 * width + (lock ? 4u : 0u);
}
#else
constexpr auto lastAttempt = AttemptKind::Emulated;
#endif

bool completedCopy(const UnitResult& unit) noexcept {
    return unit.compare && unit.compare->ok() && !unit.skipped &&
           unit.stagedBytes == unit.physical.length && unit.write && unit.write->ok() &&
           unit.attempt && *unit.attempt <= lastAttempt && unit.copy == CopyState::Confirmed;
}
} // namespace

void Transfer::addBytes(std::size_t tx, std::size_t rx) noexcept {
    addCount(tx, txBytes, txOverflow);
    addCount(rx, rxBytes, rxOverflow);
}

Status Transfer::status() const noexcept {
    if (!primary.ok()) return primary;
    if (cleanup && !cleanup->ok()) return *cleanup;
    return validSuccess(*this) ? Status::Ok() : inconsistent;
}

Status ReadResult::status() const noexcept {
    const auto result = transfer.status();
    if (!result.ok()) return result;
    return !failed && validPrefix == requested && validPrefix <= transfer.rxBytes
               ? Status::Ok() : inconsistent;
}

Status ReadResult::recordChunk(Range slice, std::size_t expectedRx, Transfer observed) noexcept {
    if (!transfer.status().ok()) return transfer.status();
    if (validPrefix > transfer.rxBytes || validPrefix > requested) {
        validPrefix = 0;
        transfer.primary = inconsistent;
        return transfer.primary;
    }
    if (transfer.cleanup || failed || slice.offset != validPrefix ||
        slice.length == 0 || slice.length > requested - validPrefix || expectedRx < slice.length) {
        transfer.primary = Status::Error(Err::InvalidArgument, "Invalid read slice");
        return transfer.primary;
    }

    const bool exact = observed.rxBytes == expectedRx;
    observed.addBytes(transfer.txBytes, transfer.rxBytes);
    if (observed.primary.ok() && (!validSuccess(observed) || !exact)) {
        observed.primary = inconsistent;
    }
    transfer = observed;
    if (transfer.primary.ok()) validPrefix += slice.length;
    else failed = slice;
    return transfer.status();
}

Status UnitResult::recordAttempt(AttemptKind kind, CopyState state) noexcept {
    if (kind > lastAttempt || state > CopyState::Confirmed ||
        (attempt && *attempt != kind) || state < copy || skipped || verify ||
        (write && !write->ok()) ||
        !compare || !compare->ok() || physical.length == 0 ||
        !fits(physical.offset, physical.length) || stagedBytes != physical.length) {
        return inconsistent;
    }
    attempt = kind;
    copy = state;
    return Status::Ok();
}

Status UnitResult::recordReadback(const std::uint8_t* expected, const std::uint8_t* actual,
                                  std::size_t length, bool discloseOrdinary) noexcept {
    if (verify || mismatch || !completedCopy(*this)) {
        return inconsistent;
    }
    const std::less<const std::uint8_t*> before;
    if (!expected || !actual || !length || length != physical.length ||
        !fits(physical.offset, length) ||
        (before(expected, actual + length) && before(actual, expected + length))) {
        verify = Status::Error(Err::InvalidArgument, "Invalid readback");
        return *verify;
    }
    verify = Status::Ok();
    for (std::size_t i = 0; i < length; ++i) {
        if (expected[i] == actual[i]) continue;
        verify = Status::Error(Err::VerifyMismatch, "Readback differs");
        if (discloseOrdinary) mismatch = Mismatch{physical.offset + i, expected[i], actual[i]};
        break;
    }
    return *verify;
}

Status checkUnits(Range request, std::optional<Range> risk,
                  const UnitResult* units, std::size_t count) noexcept {
    if (!fits(request.offset, request.length)) return Status::Error(Err::OutOfRange, "Request wraps");
    if (!risk) return Status::Error(Err::UnsupportedProfile, "Unknown exposure");
    if (!fits(risk->offset, risk->length)) return Status::Error(Err::OutOfRange, "Exposure wraps");
    if (count && !units) return Status::Error(Err::InvalidArgument, "Missing unit records");
    if (!request.length) return !risk->length && !count ? Status::Ok() : inconsistent;

    const auto end = request.offset + request.length;
    const auto limit = risk->offset + risk->length;
    if (request.offset < risk->offset || end > limit) return inconsistent;
    auto next = risk->offset;
    for (std::size_t i = 0; i < count; ++i) {
        const auto unit = units[i].physical;
        if (!unit.length || unit.offset != next || unit.length > limit - next ||
            next >= end || next + unit.length <= request.offset) return inconsistent;
        next += unit.length;
    }
    if (next != limit) return Status::Error(Err::BufferTooSmall, "Incomplete unit plan");
    return Status::Ok();
}

namespace {
Status unitStatus(const UnitResult& unit) noexcept {
    if (!unit.compare || !unit.compare->msg) return inconsistent;
    if (!unit.compare->ok()) return *unit.compare;
    if (unit.skipped) {
        return !unit.stagedBytes && !unit.write && !unit.attempt &&
               unit.copy == CopyState::Unsent && !unit.verify && !unit.mismatch
                   ? Status::Ok() : inconsistent;
    }
    if (!unit.write && unit.copy == CopyState::Possible && !unit.verify) {
        return Status::Error(Err::Uncertain, "Copy outcome unknown");
    }
    if (!unit.write || !unit.write->msg || unit.stagedBytes > unit.physical.length) return inconsistent;
    if (!unit.write->ok()) return *unit.write;
#ifdef OWE_DS2430A
    if ((unit.attempt == AttemptKind::KeyedEdit || unit.attempt == AttemptKind::ApplicationLock) &&
        unit.copy == CopyState::Possible && unit.verify && unit.verify->msg && !unit.verify->ok() &&
        !unit.mismatch) return *unit.verify;
#endif
    if (!completedCopy(unit) || !unit.verify || !unit.verify->msg) return inconsistent;
    if (unit.mismatch && !unit.verify->is(Err::VerifyMismatch)) return inconsistent;
    return *unit.verify;
}

bool consume(std::size_t& remaining, std::size_t bytes) noexcept {
    if (bytes > remaining) return false;
    remaining -= bytes;
    return true;
}

void accountUnit(WriteResult& result, const UnitResult& unit, bool compared,
                 std::size_t& txLeft, std::size_t& readbackLeft) noexcept {
    const auto range = unit.physical;
    const auto start = std::max(range.offset, result.request.offset);
    const auto end = std::min(range.offset + range.length,
                              result.request.offset + result.request.length);
    const auto bytes = end - start;
    auto status = unitStatus(unit);

    // Each successful comparison and conclusive readback needs at least
    // one whole image. The profile checks exact frame and acquisition counts.
    const bool staged = compared && !unit.skipped && unit.stagedBytes <= range.length &&
                        consume(txLeft, unit.stagedBytes);
    bool confirmed = completedCopy(unit);
    bool creditCopy = unit.copy == CopyState::Confirmed;
    bool mismatch = false;
#ifdef OWE_DS2430A
    const bool keyed = unit.attempt == AttemptKind::KeyedEdit || unit.attempt == AttemptKind::ApplicationLock;
    if (keyed) {
        const bool observed = staged && keyedEvidence(unit, result.transfer);
        confirmed = confirmed && observed && status.ok();
        creditCopy = confirmed;
        mismatch = observed && unit.copy == CopyState::Possible && status.is(Err::VerifyMismatch) &&
                   unit.verify && unit.verify->is(Err::VerifyMismatch) && unit.write && unit.write->ok();
        if (!confirmed && !mismatch && (status.ok() || status.is(Err::VerifyMismatch))) status = inconsistent;
    }
#endif
    const bool completed = staged && confirmed;
    if (status.ok() || (confirmed && status.is(Err::VerifyMismatch))) {
        const bool supported = unit.skipped ? compared : completed && consume(readbackLeft, range.length);
        if (!supported) status = inconsistent;
    }

    // Keep wear even on contradictory evidence. A failed verification can
    // leave the contents unknown despite confirmed programming completion.
    if (creditCopy) {
        ++result.confirmedCopies;
    } else if (unit.copy != CopyState::Unsent) {
        ++result.possibleCopies;
    }
    mismatch = mismatch || (completed && status.is(Err::VerifyMismatch));
    if (unit.copy != CopyState::Unsent && !(completed && status.ok()) &&
        !mismatch && !result.uncertain) {
        result.uncertain = range;
    }

    if (result.failed) return;
    if (staged) {
        const auto stagedEnd = std::min(end, range.offset + unit.stagedBytes);
        if (stagedEnd > start) result.accepted += stagedEnd - start;
    }
    if (completed) result.completed += bytes;
    if (status.ok()) {
        result.verified += bytes;
        if (unit.skipped) {
            result.skipped += bytes;
            result.completed += bytes;
        }
        return;
    }

    result.failed = range;
    if (result.transfer.primary.ok()) result.transfer.primary = status;
    if (mismatch && unit.mismatch) {
        const auto& difference = *unit.mismatch;
        if (difference.offset >= range.offset && difference.offset < range.offset + range.length &&
            difference.actual != difference.expected) result.mismatch = difference;
    }
}
} // namespace

Status WriteResult::status() const noexcept {
    const auto outcome = transfer.status();
    if (!outcome.ok()) return outcome;
    if (!risk || failed || uncertain || mismatch || possibleCopies ||
        !fits(request.offset, request.length) || !fits(risk->offset, risk->length) ||
        (request.length == 0) != (risk->length == 0) ||
        (request.length && (risk->offset > request.offset ||
                            risk->offset + risk->length < request.offset + request.length)) ||
        completed != request.length || verified != completed || skipped > verified ||
        accepted != verified - skipped || confirmedCopies > accepted ||
        (accepted != 0) != (confirmedCopies != 0)) return inconsistent;
    // A snapshot alone cannot locate skipped neighbors. summarizeWrite
    // checks the full physical length of each individual unit.
    const auto programmed = skipped ? accepted : risk->length;
    if (transfer.txBytes < programmed || transfer.rxBytes < risk->length ||
        transfer.rxBytes - risk->length < programmed) return inconsistent;
    return Status::Ok();
}

WriteResult summarizeWrite(Range request, std::optional<Range> risk,
                           const UnitResult* units, std::size_t count, Transfer transfer) noexcept {
    WriteResult result{request, risk, transfer};
    const auto plan = checkUnits(request, risk, units, count);
    if (!plan.ok()) {
        if (transfer.primary.ok()) result.transfer.primary = plan;
        return result;
    }
    // Reserve all successful preimages before spending any RX bytes on
    // readback. checkUnits bounds their sum by the physical risk length.
    std::size_t preimages = 0;
    for (std::size_t i = 0; i < count; ++i) {
        if (units[i].compare && units[i].compare->ok()) preimages += units[i].physical.length;
    }
    auto preimageLeft = std::min(preimages, transfer.rxBytes);
    auto readbackLeft = transfer.rxBytes - preimageLeft;
    auto txLeft = transfer.txBytes;
    for (std::size_t i = 0; i < count; ++i) {
        const auto& unit = units[i];
        const bool compared = unit.compare && unit.compare->ok() && consume(preimageLeft, unit.physical.length);
        // A successful preflight comparison alone earns no progress and
        // must not mask a later unit's refusal.
        if ((!unit.compare || compared) && !unit.skipped && !unit.stagedBytes && !unit.write &&
            !unit.attempt && unit.copy == CopyState::Unsent && !unit.verify && !unit.mismatch) {
            continue;
        }
        accountUnit(result, unit, compared, txLeft, readbackLeft);
    }
    if (result.transfer.primary.ok() && result.verified != request.length) {
        result.transfer.primary = inconsistent;
    }
    return result;
}

} // namespace onewireeeprom
