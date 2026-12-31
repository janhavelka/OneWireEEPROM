// SPDX-License-Identifier: MIT
#pragma once

#include "Job.h"

namespace onewireeeprom::example {

// Budgets in microseconds. The line remains reserved between polls.
// The upstream resource can be released between individual transfers.
struct Windows {
    std::uint32_t dispatchUs{}, lineUs{}, cpuUs{}, upstreamUs{}, powerUs{};
    bool storageConflict{};

    bool fits(const TransportBounds& b, Deadline deadline, std::uint32_t now) const noexcept {
        return !storageConflict && b.blockingUs <= dispatchUs && b.wire.totalUs <= lineUs &&
            b.master.totalUs <= lineUs && b.cpu.longestUs <= cpuUs &&
            b.upstream.longestUs <= upstreamUs && b.power.totalUs <= powerUs &&
            b.jobUs && b.jobUs <= remaining(deadline, now);
    }
};

// A serialized owner's view of one initialized target. The owner checks
// live route, permission, content revision and uniqueness through cleanup.
// All hooks and their context must outlive the last possible release.
struct Port {
    Driver* driver{};
    MemorySource source{};
    std::uint64_t generation{};
    Region region{};
    std::uint32_t number{};
    void* context{};
    std::uint32_t callbackUs{};

    struct Hooks {
        Status (*current)(void*, const Port&) noexcept;
        bool (*pending)(void*) noexcept;
        std::uint32_t (*clock)(void*) noexcept;
        // Return the key as soon as acquired, including on selection failure.
        // Leave rollback to reserve. An empty key on error means no lease.
        Status (*acquire)(void*, const Port&, Deadline, BorrowedLease&) noexcept;
        Status (*unlock)(void*, const Port&, const BorrowedLease&) noexcept;
        void (*isolate)(void*) noexcept;
    };
    const Hooks* hooks{};

    Status check() const noexcept {
        if (!driver || !hooks || !hooks->current || !hooks->clock || !hooks->pending ||
            !hooks->acquire || !hooks->unlock || !hooks->isolate || !callbackUs || !source.content ||
            !driver->isCurrent(source, generation))
            return Status::Error(Err::StaleBinding, "Retired owner binding");
        return hooks->current(context, *this);
    }
    bool busy() const noexcept { return !hooks || !hooks->pending || hooks->pending(context); }
    std::uint32_t now() const noexcept { return hooks && hooks->clock ? hooks->clock(context) : 0; }
    void quarantine() const noexcept { hooks->isolate(context); }
    struct Admission {
        Status primary{};
        std::optional<Status> rollback{}; // Present only if reserve attempted release.
    };
    Admission reserve(Deadline d, BorrowedLease& lease) const noexcept {
        const auto status = check();
        if (!status.ok()) return {status};
        lease = {};
        auto primary = hooks->acquire(context, *this, d, lease);
        if (!primary.ok() && !lease.key) return {primary};
        if (primary.ok()) {
            const bool matches = lease.key && lease.binding.bus == source.binding.bus &&
                lease.binding.epoch == source.binding.epoch && lease.connection == source.connection &&
                lease.generation == generation && lease.deadline.startUs == d.startUs &&
                lease.deadline.budgetUs == d.budgetUs;
            primary = matches ? check() : Status::Error(Err::StaleBinding, "Lease mismatch");
        }
        if (primary.ok()) return {primary};
        const auto rollback = release(lease);
        if (!rollback.ok()) quarantine();
        return {primary, rollback};
    }
    Status release(const BorrowedLease& lease) const noexcept {
        return hooks->unlock(context, *this, lease);
    }
    MemoryGrant grant(MemoryOp op) const noexcept {
        if (op != MemoryOp::Read && op != MemoryOp::Corroborate) return {};
        return {source, op, region};
    }
};

} // namespace onewireeeprom::example
