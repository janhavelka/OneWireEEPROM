// SPDX-License-Identifier: MIT
#pragma once

#include "Port.h"

namespace onewireeeprom::example {

// Separate D036 appendix to the immutable pending operation. Both attempts
// target the same complete page. Attempt two requires the exact first
// mismatch as its preimage. Never serialize process pointers or lease keys.
using RecoveryImage = std::array<std::uint8_t, 32>;

struct RecoveryAttempt {
    std::uint64_t request{};
    UnitResult unit{};
    std::optional<WriteResult> outcome{};
};

struct RecoveryRecord {
    std::uint64_t interruption{};
    Range page{};
    RecoveryImage preimage{}, intended{};
    std::optional<RecoveryImage> mismatch{};
    std::array<RecoveryAttempt, 2> attempts{};
    std::size_t reserved{};

    // Additional debits only. Keep the original possible copy charged.
    std::size_t wear() const noexcept {
        std::size_t count{};
        for (const auto& a : attempts)
            if (a.request) count += a.outcome ? a.outcome->wear() : 1;
        return count;
    }
};

struct RecoveryOwner {
    Deadline deadline{};
    Windows windows{};
    std::uint32_t serviceUs{}; // Worst owner work per hook, including checks.
    const std::uint64_t* continuity{}; // Advance on any loss of page history.
    void* context{};
    // Attest the exact pending operation, interruption during programming,
    // safe release, exclusive continuity and budget for two further copies.
    // Return a blank record only for a proven unused slot. Fail on missing,
    // unreadable or rolled-back history.
    bool (*load)(void*, const InterruptedPage&, RecoveryRecord&) noexcept{};
    // Append atomically, accepting only the next phase. False includes lost ACK.
    bool (*save)(void*, const RecoveryRecord&) noexcept{};
    // Separately authorize the indexed attempt and recheck after its save.
    // Return the same fresh ID both times or zero on refusal.
    std::uint64_t (*approve)(void*, const RecoveryRecord&, std::size_t) noexcept{};
};

struct RecoveryStatus {
    Status primary{};
    std::optional<Status> cleanup{}; // Rollback during admission or final release.
    bool saved{}; // Last append acknowledged, independent of chip outcome.
    std::optional<RecoveryAttempt> last{}; // Volatile evidence even on save failure.
    BorrowedLease lease{}; // For the owner to resolve a failed release.

    Status status() const noexcept { return primary.ok() && cleanup ? *cleanup : primary; }
};

// One bounded maintenance window. Never called by read-only reconciliation.
// The original pending operation remains blocked even on joint success.
RecoveryStatus recoverInterrupted(const Port&, const InterruptedPage&, RecoveryOwner) noexcept;

} // namespace onewireeeprom::example
