// SPDX-License-Identifier: MIT
#pragma once

/// @file
/// Evidence for synchronous calls on one memory region.

#include "OneWireEEPROM/Status.h"
#include <cstddef>
#include <optional>

namespace onewireeeprom {

/// Where a transfer failed, independent of the backend's numeric detail.
enum class ProtocolPhase : std::uint8_t {
    None,    ///< No phase observed.
    Reset,   ///< Reset or presence.
    Select,  ///< ROM search or selection.
    Read,    ///< Memory acquisition.
    Compare, ///< Preimage check.
    Stage,   ///< Scratchpad transfer or check.
    Copy,    ///< Programming trigger or completion.
    Verify,  ///< Final readback.
    Cleanup  ///< Resource release.
};

/// @param phase Protocol step.
/// @return Static enumerator name or "Unknown".
const char* toString(ProtocolPhase phase) noexcept;

/// Whole-call evidence, with counts independent of caller progress.
struct Transfer {
    Status primary{};                ///< First failure, retaining backend detail.
    std::optional<Status> cleanup{};  ///< Release result if attempted.
    ProtocolPhase phase{};           ///< Primary failure phase.
    std::optional<std::size_t> index{}; ///< Zero-based failure position, if known. Absent on success.
    std::size_t txBytes{};           ///< Physical bytes transmitted, including framing.
    std::size_t rxBytes{};           ///< Physical bytes received, including repeated reads.
    bool txOverflow{};               ///< Exact transmit total unavailable. txBytes saturated.
    bool rxOverflow{};               ///< Exact receive total unavailable. rxBytes saturated.

    /// Accumulate physical counts independently, saturating on overflow.
    /// @param tx Additional transmitted bytes.
    /// @param rx Additional received bytes.
    void addBytes(std::size_t tx, std::size_t rx) noexcept;

    /// @return Primary error first. Cleanup alone can prevent success.
    Status status() const noexcept;
};

/// Half-open byte interval, in the coordinates specified by its owner.
struct Range {
    std::size_t offset{}; ///< First byte.
    std::size_t length{}; ///< Number of bytes. Zero means known empty.
};

/// Only destination bytes [0, validPrefix) are valid, even on failure.
/// Remaining bytes may be dirty. A failed call cannot publish a snapshot.
struct ReadResult {
    std::size_t requested{};       ///< Caller byte count.
    std::size_t validPrefix{};     ///< Contiguous bytes with all required checks.
    Transfer transfer{};          ///< Physical totals and failures.
    std::optional<Range> failed{}; ///< First failed caller slice, relative to request.

    /// Record one complete set of acquisitions after checking integrity and source.
    /// @param slice Next request-relative slice, counted once across all acquisitions.
    /// @param expectedRx Total required physical receive bytes for this slice.
    /// @param observed Combined counts and outcome, including any closing check.
    /// @return Failure stops further credit. Attach final cleanup to transfer.
    Status recordChunk(Range slice, std::size_t expectedRx, Transfer observed) noexcept;

    /// @return Success only for an exact valid prefix and successful transfer.
    Status status() const noexcept;
};

/// Intent of a separately admitted attempt.
enum class AttemptKind : std::uint8_t {
    Ordinary,    ///< Normal edit.
    Correction,  ///< Authorized corrective programming.
    Recovery,    ///< Separate recovery request.
    Restoration, ///< Restore a saved image.
    Preparation, ///< DS2431 FFh preparation under separate authority.
    Protection,  ///< Dedicated permanent DS2431 register transition.
    UserBytes,   ///< Dedicated DS2431 user field edit.
    Emulated,    ///< DS2431 emulated data, clearing bits only.
    KeyedEdit,   ///< DS2430A ordinary copy without a completion byte.
    ApplicationLock ///< DS2430A irreversible application copy without a completion byte.
};

/// Trigger evidence. A part without a completion byte needs corroborated readback for confirmation.
enum class CopyState : std::uint8_t {
    Unsent,    ///< Trigger known unsent.
    Possible,  ///< Programming may have started.
    Confirmed  ///< Required completion evidence obtained.
};

/// @param kind Intent of the attempt.
/// @return Static enumerator name or "Unknown".
const char* toString(AttemptKind kind) noexcept;

/// @param state Copy evidence.
/// @return Static enumerator name or "Unknown".
const char* toString(CopyState state) noexcept;

/// First conclusive mismatch in permitted ordinary data only.
struct Mismatch {
    std::size_t offset{};  ///< Region offset, including possible preserved neighbors.
    std::uint8_t expected{}; ///< Intended byte.
    std::uint8_t actual{};   ///< Observed byte.
};

/// One caller-owned slot per physical unit per call. Leave unobserved
/// outcomes absent. A new attempt, even on the same unit, needs a fresh slot.
struct UnitResult {
    Range physical{};                ///< Whole unit in the same coordinates as the planned risk.
    std::optional<Status> compare{};  ///< Preimage outcome before staging or skipping.
    bool skipped{};                  ///< Corroborated equality, never FFh preparation.
    std::size_t stagedBytes{};       ///< Accepted physical prefix from unit start.
    std::optional<Status> write{};    ///< Staging or programming outcome.
    std::optional<AttemptKind> attempt{}; ///< Absent before trigger preparation.
    CopyState copy{};                ///< Latest dispatch and completion evidence.
    std::optional<Status> verify{};   ///< Readback outcome after completion.
    std::optional<Mismatch> mismatch{}; ///< Omit unless ordinary byte disclosure is allowed.

    /// Reserve or refine this slot before recording a terminal write failure.
    /// @param kind Fixed intent for this slot.
    /// @param state Current trigger evidence.
    /// @return Failure for an invalid transition. No automatic replay.
    Status recordAttempt(AttemptKind kind, CopyState state) noexcept;

    /// Compare a complete, already corroborated readback once after completion.
    /// @param expected Intended unit image borrowed for this call.
    /// @param actual Corroborated unit image borrowed for this call. Must not overlap expected.
    /// @param length Available bytes in each image. Must equal the physical length.
    /// @param discloseOrdinary True only for ordinary data with disclosure permission.
    /// @return Verification status. Retain at most the first permitted difference.
    Status recordReadback(const std::uint8_t* expected, const std::uint8_t* actual,
                          std::size_t length, bool discloseOrdinary = false) noexcept;
};

/// Value snapshot of one synchronous mutation. The caller retains the
/// individual unit records. Separate operations never revise this snapshot.
struct WriteResult {
    Range request{};                  ///< Caller span. Driver writes use chip coordinates when risk is known.
    std::optional<Range> risk{};       ///< Planned whole units, absent if indeterminate.
    Transfer transfer{};              ///< Primary and cleanup outcomes plus physical counts.
    std::size_t accepted{};            ///< Caller bytes accepted during staging, excluding skips.
    std::size_t completed{};           ///< Caller bytes in completed copies or equal skips.
    std::size_t verified{};            ///< Caller bytes verified by readback or equal skip.
    std::size_t skipped{};             ///< Verified caller bytes needing no copy.
    std::size_t possibleCopies{};      ///< Unconfirmed, chargeable attempts.
    std::size_t confirmedCopies{};     ///< Completed copies, including failed readbacks.
    std::optional<Range> failed{};     ///< First failed physical unit if known.
    std::optional<Range> uncertain{};  ///< First unresolved unit. Stop at this unit.
    std::optional<Mismatch> mismatch{}; ///< First permitted mismatch, if observed.

    /// @return Physical wear debit for this call, including uncertainty.
    std::size_t wear() const noexcept { return possibleCopies + confirmedCopies; }

    /// @return First failure or inconsistent totals, even with full transfer counts.
    Status status() const noexcept;
};

/// Validate caller storage and the ordered whole-unit plan before any traffic.
/// @param request Caller range within one region.
/// @param risk Exact planned exposure or absent when unresolved.
/// @param units Borrowed contiguous unit records, null only for zero count.
/// @param count Number of supplied records, including unattempted units.
/// @return Failure for unknown exposure, overflow, gaps, overlap or missing storage.
Status checkUnits(Range request, std::optional<Range> risk,
                  const UnitResult* units, std::size_t count) noexcept;

/// Derive caller progress from one preflighted plan, including on refusal.
/// @param request Original region-relative caller range.
/// @param risk Planned physical extent, independent of execution.
/// @param units Borrowed records as for checkUnits. No pointer is retained.
/// @param count Number of records available.
/// @param transfer Whole-call totals covering preimages, staging and readback, plus any cleanup.
/// @return Independent snapshot. Refusals preserve the input spans and cause.
WriteResult summarizeWrite(Range request, std::optional<Range> risk,
                           const UnitResult* units, std::size_t count, Transfer transfer) noexcept;

} // namespace onewireeeprom
