// SPDX-License-Identifier: MIT
#include "Recovery.h"

namespace onewireeeprom::example {
namespace {
constexpr auto refused = Status::Error(Err::Protected, "No fresh recovery authority");
constexpr auto expired = Status::Error(Err::Timeout, "Recovery window");
constexpr auto lost = Status::Error(Err::Uncertain, "Missing recovery acknowledgement");

Status run(const Port& port, InterruptedPage prior, const RecoveryOwner& owner,
           RecoveryStatus& result) noexcept {
    const auto service = owner.serviceUs;
    if (!owner.load || !owner.save || !owner.approve || !owner.continuity ||
        !service || service > 0x7fffffffu / 10u || !prior.id || prior.reserved ||
        !prior.interrupted || !prior.backupVerified || !port.busy()) return refused;
    auto status = port.check();
    if (!status.ok()) return status;
    if (!port.driver->isCurrent(prior.source, prior.generation) ||
        prior.source.content != port.source.content || *owner.continuity != port.source.content)
        return Status::Error(Err::StaleBinding, "Interrupted target changed");

    const auto page = prior.original.physical;
    if (page.offset < port.region.physical.offset) return refused;
    const Range span{page.offset - port.region.physical.offset, page.length};
    const MemoryRequest read{port.source, MemoryOp::Corroborate, port.region, span, true};
    // The inter-attempt gap covers saving the first result and admitting,
    // saving and rechecking the second reservation. No intervening Bus call.
    const MemoryRequest request{port.source, MemoryOp::Recover, port.region, span, true, 4 * service};
    const MemoryGrant grant{port.source, MemoryOp::Recover, {RegionKind::Ordinary, page}, {}, 2};
    MemoryPlan capture{}, recovery{};
    status = planMemory(read, capture);
    if (status.ok()) status = planMemory(request, recovery);
    if (status.ok()) status = port.driver->checkAccess(read, port.grant(read.operation));
    if (status.ok()) status = port.driver->checkAccess(request, grant);
    if (!status.ok()) return status;

    // Six services outside the gap (load, save plan, approve, reserve,
    // recheck and save final result), plus acquisition, selection and unlock.
    auto bounds = recovery.bounds;
    const auto total = 3ull * port.callbackUs + 6ull * service + capture.bounds.jobUs + bounds.jobUs;
    if (total > 0x7fffffffu) return expired;
    bounds.jobUs = bounds.blockingUs = static_cast<std::uint32_t>(total);
    bounds.wire = bounds.master = bounds.cpu = {bounds.jobUs, bounds.jobUs};
    const auto deadline = owner.deadline;
    const auto start = port.now();
    if (!owner.windows.fits(bounds, deadline, start)) return expired;

    RecoveryRecord record{};
    if (!owner.load(owner.context, prior, record) || record.interruption || record.reserved ||
        record.attempts[0].request || record.attempts[1].request) return refused;
    if (port.now() - start > service) return expired;
    BorrowedLease lease{};
    const auto admission = port.reserve(deadline, lease);
    if (!admission.primary.ok()) {
        result.cleanup = admission.rollback;
        if (result.cleanup && !result.cleanup->ok()) result.lease = lease;
        return admission.primary;
    }
    result.lease = lease;
    const auto call = [&](const MemoryPlan& plan) {
        return BusRequest{port.source.binding, port.source.connection, deadline, plan.bounds, result.lease};
    };
    record.interruption = prior.id;
    record.page = page;
    record.intended = prior.intended;
    std::array<std::uint8_t, 101> scratch{};
    const auto fresh = port.driver->readOnce(call(capture), read, port.grant(read.operation),
        {record.preimage.data(), record.preimage.size(), scratch.data(), scratch.size()});
    if (!fresh.status().ok()) return fresh.status();
    const auto save = [&]() {
        const auto before = port.now();
        result.saved = owner.save(owner.context, record);
        if (!result.saved) return lost;
        if (port.now() - before > service) return expired;
        return port.check();
    };
    status = save();
    if (!status.ok()) return status;

    PageRecovery sequence(prior);
    std::array<UnitResult, 2> units{};
    for (std::size_t i = 0; i < units.size(); ++i) {
        auto& attempt = record.attempts[i];
        const auto admit = port.now();
        const auto id = owner.approve(owner.context, record, i);
        if (!id || id == prior.id || (i && id == record.attempts[0].request)) return refused;
        if (port.now() - admit > service) return expired;
        attempt.request = id;
        prior.reserved = record.reserved = i + 1;
        status = save();
        if (!status.ok()) return status;
        const auto resume = port.now();
        if (owner.approve(owner.context, record, i) != id || !port.busy() ||
            *owner.continuity != port.source.content) return refused;
        status = port.check();
        if (status.ok()) status = port.driver->checkAccess(request, grant);
        if (!status.ok()) return status;
        const auto now = port.now();
        const auto needed = i ? recovery.bounds.blockingUs : recovery.bounds.jobUs;
        if (now - resume > service ||
            remaining(deadline, now) < needed + service + port.callbackUs) return expired;

        const auto& expected = i ? *record.mismatch : record.preimage;
        const MemoryStorage storage{record.intended.data(), record.intended.size(), scratch.data(),
            scratch.size(), units.data(), units.size(), expected.data(), expected.size()};
        const RecoveryPermit permit{grant, prior.id, id, i ? record.attempts[0].request : 0,
                                    id, owner.continuity, true};
        const auto outcome = port.driver->recoverPage(call(recovery), request, permit, sequence, storage);
        attempt.outcome = outcome;
        attempt.unit = units[i];
        result.last = attempt;
        if (const auto* mismatch = sequence.mismatch()) record.mismatch = *mismatch;
        status = save();
        if (i || !sequence.mismatch()) return outcome.status().ok() ? status : outcome.status();
        if (!status.ok()) return status;
    }
    return refused;
}
} // namespace

RecoveryStatus recoverInterrupted(const Port& port, const InterruptedPage& prior, RecoveryOwner owner) noexcept {
    RecoveryStatus result{};
    result.primary = run(port, prior, owner, result);
    if (result.lease.key && !result.cleanup) {
        result.cleanup = port.release(result.lease);
        if (!result.cleanup->ok()) port.quarantine();
        if (port.now() - owner.deadline.startUs > owner.deadline.budgetUs && result.primary.ok())
            result.primary = expired;
    }
    return result;
}

} // namespace onewireeeprom::example
