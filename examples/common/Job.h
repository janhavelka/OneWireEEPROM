// SPDX-License-Identifier: MIT
#pragma once

#include <OneWireEEPROM/OneWireEEPROM.h>

namespace onewireeeprom::example {

inline constexpr std::size_t MaxJobUnits = 64;
inline constexpr std::size_t MaxJobBytes = 512;

enum class UnitAction { Read, Corroborate, Verify, Edit, Restore, Probe };

struct Bytes {
    const std::uint8_t* data{};
    std::size_t size{};
};

struct JobUnit {
    Range span{}; // Relative to the job region.
    UnitAction action{};
    Bytes payload{}; // Intended edit or comparison bytes.
    Bytes expected{}; // Full immutable preimage for an edit or restore.
};

struct StepEvidence {
    std::uint32_t elapsedUs{};
    Status status{};
    std::size_t tx{}, rx{}, acquisitions{};
};

struct JobSpec {
    std::uint64_t id{};
    Driver* driver{};
    MemorySource source{};
    std::uint64_t generation{};
    Region region{};
    Deadline deadline{};
    const JobUnit* units{};
    std::size_t count{};
    MemoryGrant raw{}, paired{}, edit{};
    const ControlCheck* controls{};
    // Read output is concatenated without gaps for verify steps. Output and
    // scratch must stay disjoint from all immutable plan inputs and evidence.
    ReadBuffer buffer{};
    UnitResult* records{};
    std::size_t recordCount{};
    std::size_t reservedCopies{};
    StepEvidence* evidence{}; // Optional caller array with count elements.
    std::uint32_t intervalUs{}; // Earliest start spacing in the original clock domain.
    bool checksum{}; // Feed only complete corroborated reads.
    bool backupVerified{}; // Owner attests a retained durable backup for this plan.
};

struct JobRelease {
    Status status{};
    bool held{}; // Held, disputed or quarantined, independent of final source checks.
};

struct JobAdmission {
    Status primary{};
    std::optional<Status> release{};
    bool held{};

    JobAdmission(Status error) : primary(error) {}
    JobAdmission(Status error, JobRelease rollback)
        : primary(error), release(rollback.status), held(rollback.held) {}
    bool ok() const { return primary.ok(); }
    bool is(Err error) const { return primary.is(error); }
};

// For owners that acquire the master directly. Report any new key even on
// failure. Confirm release separately from any final source check. A lease
// with generation zero saw a conflicting snapshot or unexplained power. It
// is never unlocked here. Like a failed release it needs explicit recovery.
// A failed setup exports a zero work budget. Such a lease permits release only.
// A confirmed unlock still returns StaleBinding, without a hold, if the master
// generation or verified route was lost.
Status acquireJobLease(const Transport&, const void* key, const MemorySource&, Deadline,
                       std::uint32_t jobUs, BorrowedLease&);
JobRelease releaseJobLease(const Transport&, const void* key, const BorrowedLease&);

// The serialized owner retains storage, durable backup, reservations and
// authorization. Return the key even on failed selection. Only Job rolls
// back a keyed admission. Release must quarantine disputed ownership.
struct JobOwner {
    void* context{};
    Status (*admit)(void*, const JobSpec&, const TransportBounds&, BorrowedLease&){};
    Status (*current)(void*, const JobSpec&, std::size_t){};
    JobRelease (*release)(void*, const BorrowedLease&){};
    std::uint32_t (*now)(void*){};
};

struct JobResult {
    Transfer transfer{};
    std::optional<Status> release{};
    std::size_t steps{}, bytes{}, acquisitions{}, rawBytes{}, corroboratedBytes{}, pageCrcBytes{};
    std::size_t accepted{}, completed{}, verified{}, skipped{}, confirmed{}, possible{};
    std::size_t reads{}, edits{}, restores{}, probes{};
    std::optional<Range> requested{}, exposed{}; // Bounding spans of admitted edits.
    std::optional<Range> failed{}, uncertain{};
    std::optional<Mismatch> mismatch{};
    std::optional<std::uint32_t> crc{};
    std::uint32_t elapsedUs{};
    std::optional<Status> editOutcome{}, restoreOutcome{};
    bool backupRetained{};

    void countRead(const MemoryRead& read) {
        const auto valid = read.result.validPrefix;
        bytes += valid;
        acquisitions += read.acquisitions;
        if (read.integrity == ReadIntegrity::PageCrc) pageCrcBytes += valid;
        else if (read.integrity == ReadIntegrity::Corroborated) corroboratedBytes += valid;
        else if (read.origin == ReadOrigin::Targeted) rawBytes += valid;
    }

    Status status() const {
        return transfer.status().ok() && release ? *release : transfer.status();
    }
};

struct Job {
    enum class State { Idle, Active, Terminal };
    Job() = default;
    Job(const Job&) = delete;
    Job& operator=(const Job&) = delete;

    JobAdmission start(const JobSpec&, JobOwner);
    bool cancel(std::uint64_t id);
    bool take(std::uint64_t id, JobResult&);
    State state() const { return state_; }
    std::uint64_t id() const { return state_ == State::Idle ? 0 : spec_.id; }
    const JobResult& result() const { return result_; }
    const BorrowedLease& lease() const { return lease_; }
    // Time to the next dispatch opportunity. Owners still poll for revocation.
    std::uint32_t waitUs(std::uint32_t nowUs) const;

private:
    friend bool stepJob(Job&, std::uint64_t, std::uint32_t, bool, Status);
    void finish(Status, std::uint32_t);
    JobSpec spec_{};
    JobOwner owner_{};
    BorrowedLease lease_{};
    std::array<TransportBounds, MaxJobUnits> budgets_{};
    JobResult result_{};
    State state_{};
    bool cancelled_{};
    std::size_t outputBytes_{};
    std::uint32_t lastStartUs_{};
    std::uint32_t crc_{0xffffffffu};
};

// At most one synchronous unit. A stale ID is a no-op, including for a
// terminal job. All buffers and the same lease remain with the owner.
// The caller can report a lost outer binding even while dispatch is paused.
bool stepJob(Job&, std::uint64_t id, std::uint32_t nowUs, bool dispatch = true,
             Status binding = Status::Ok());

} // namespace onewireeeprom::example
