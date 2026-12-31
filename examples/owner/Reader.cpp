// SPDX-License-Identifier: MIT
#include "Reader.h"

#include <algorithm>

namespace onewireeeprom::example {
namespace {
constexpr auto invalid = Status::Error(Err::InvalidArgument, "Invalid snapshot request");
constexpr auto outside = Status::Error(Err::OutOfRange, "Outside source");
constexpr auto timeout = Status::Error(Err::Timeout, "Read window exhausted");
constexpr auto stale = Status::Error(Err::StaleBinding, "Read source changed");

Status ready(const Port& p, Deadline d) noexcept {
    if (p.busy()) return Status::Error(Err::Busy, "Maintenance pending");
    const auto status = p.check();
    if (!status.ok()) return status;
    if (!p.driver->isInitialized()) return stale;
    return remaining(d, p.now()) ? Status::Ok() : timeout;
}

Status inspect(const Port& p, const BusRequest& call, const MemoryRequest& request,
               bool once, ReadBuffer scratch, MemoryRead& evidence) noexcept {
    const auto grant = p.grant(request.operation);
    evidence = once ? p.driver->readOnce(call, request, grant, scratch)
                    : p.driver->read(call, request, grant, scratch);
    const auto& transfer = evidence.result.transfer;
    if (transfer.cleanup && !transfer.cleanup->ok()) p.quarantine();
    if (!evidence.status().ok()) return evidence.status();
    if (!p.driver->isCurrent(evidence.source, evidence.generation)) return stale;
    if (evidence.origin != ReadOrigin::Targeted || evidence.result.validPrefix != request.span.length ||
        transfer.rxOverflow || (request.operation == MemoryOp::Read &&
        (transfer.rxBytes != request.span.length || evidence.acquisitions != 1)) ||
        (request.operation == MemoryOp::Corroborate && evidence.integrity != ReadIntegrity::Corroborated))
        return Status::Error(Err::Protocol, "Incomplete read evidence");
    return Status::Ok();
}

// Plan every relative range before querying even the first live owner.
Status estimateCapture(const Capture& plan, TransportBounds& bounds) noexcept {
    if (!plan.count || plan.count > plan.parts.size() || !plan.ownerUs ||
        bool(plan.measurement) != bool(plan.transitionUs)) return invalid;
    const auto& first = plan.parts[0].port;
    std::uint64_t total = plan.ownerUs + 2ULL * plan.transitionUs + 3ULL * first.callbackUs;
    std::uint64_t upstream{};
    for (std::size_t n = 0; n < plan.count; ++n) {
        const auto& part = plan.parts[n];
        const auto& p = part.port;
        if (!p.driver || !p.hooks || !p.callbackUs || !part.chunk || !part.span.length ||
            part.span.length > MaxJobBytes || p.callbackUs != first.callbackUs) return invalid;
        if (p.number != first.number || p.source.binding.bus != first.source.binding.bus ||
            p.source.binding.epoch != first.source.binding.epoch || p.generation != first.generation ||
            p.source.connection != first.source.connection) return stale;
        const auto capacity = p.region.physical.length;
        if (part.span.offset > capacity || part.span.length > capacity - part.span.offset) return outside;
        for (std::size_t done = 0; done < part.span.length;) {
            const auto length = std::min(part.chunk, part.span.length - done);
            MemoryPlan cost{};
            const auto status = planMemory({p.source, MemoryOp::Read, p.region,
                                           {part.span.offset + done, length}, true}, cost);
            if (!status.ok()) return status;
            total += 2ULL * cost.bounds.jobUs;
            upstream += 2ULL * cost.bounds.upstream.totalUs;
            bounds.upstream.longestUs = std::max(bounds.upstream.longestUs, cost.bounds.upstream.longestUs);
            done += length;
        }
    }
    upstream += 3ULL * bounds.upstream.longestUs;
    if (total > 0x7fffffffu || upstream > total) return timeout;
    const auto duration = static_cast<std::uint32_t>(total);
    bounds.jobUs = bounds.blockingUs = duration;
    bounds.cpu = bounds.wire = bounds.master = {duration, duration};
    bounds.upstream.totalUs = static_cast<std::uint32_t>(upstream);
    return Status::Ok();
}

Status transition(const Capture& plan, bool measurement) noexcept {
    const auto& port = plan.parts[0].port;
    const auto start = port.now();
    const auto status = plan.measurement(plan.context, measurement);
    if (status.ok() && port.now() - start > plan.transitionUs) return timeout;
    return status;
}

struct Reader {
    const Capture& plan;
    CaptureReport& report;
    const BorrowedLease& lease;
    std::size_t index;

    static Status check(void* context) noexcept {
        auto& self = *static_cast<Reader*>(context);
        return ready(self.plan.parts[self.index].port, self.lease.deadline);
    }

    static ChunkResult read(void* context, std::size_t offset, Destination out) noexcept {
        auto& self = *static_cast<Reader*>(context);
        const auto& part = self.plan.parts[self.index];
        const auto& p = part.port;
        if (!out.data || !out.size || out.size > part.chunk) return {invalid};
        const MemoryRequest request{p.source, MemoryOp::Read, p.region, {offset, out.size}, true};
        MemoryPlan cost{};
        const auto status = planMemory(request, cost);
        if (!status.ok()) return {status};
        const auto d = self.lease.deadline;
        const auto left = remaining(d, p.now());
        // Keep enough time for mandatory release and measurement restoration.
        if (left < cost.bounds.jobUs || left - cost.bounds.jobUs < p.callbackUs + self.plan.transitionUs)
            return {timeout};
        const BusRequest call{p.source.binding, p.source.connection, d, cost.bounds, self.lease};
        auto& evidence = self.report.last[self.index];
        const auto result = inspect(p, call, request, false, {out.data, out.size}, evidence);
        const auto received = evidence.result.transfer.rxBytes;
        ++self.report.chunks[self.index];
        self.report.received[self.index] += received;
        if (self.plan.observe) self.plan.observe(self.plan.context, self.index, evidence);
        return {result, received};
    }
};
} // namespace

Status readSnapshot(ReadSource source, Range span, Destination scratch) noexcept {
    if (!source.read || !source.check || !source.maxTransfer || !scratch.data || !span.length) return invalid;
    if (span.offset > source.capacity || span.length > source.capacity - span.offset) return outside;
    if (span.length > scratch.size) return Status::Error(Err::BufferTooSmall, "Snapshot scratch");
    auto status = source.check(source.context);
    for (std::size_t done = 0; status.ok() && done < span.length;) {
        const auto length = std::min(source.maxTransfer, span.length - done);
        const auto result = source.read(source.context, span.offset + done, {scratch.data + done, length});
        if (!result.status.ok()) return result.status;
        if (result.transferred < length) return Status::Error(Err::Protocol, "Short read", -1);
        if (result.transferred > length) return Status::Error(Err::Protocol, "Excess count", 1);
        done += length;
        status = source.check(source.context);
    }
    return status;
}

Status readChip(const Port& p, Deadline d, Windows windows, MemoryOp op, Range span, bool once,
                ReadBuffer scratch, MemoryRead& evidence) noexcept {
    evidence = {};
    if (op != MemoryOp::Read && op != MemoryOp::Corroborate)
        return Status::Error(Err::Protected, "Read-only binding");
    if (!span.length) return invalid;
    const MemoryRequest request{p.source, op, p.region, span};
    MemoryPlan plan{};
    auto status = planMemory(request, plan);
    if (status.ok() && once) status = checkSingleUnit(*plan.profile, p.region, span);
    if (!status.ok()) return status;
    status = ready(p, d);
    if (!status.ok()) return status;
    if (!windows.fits(plan.bounds, d, p.now())) return timeout;
    const BusRequest call{p.source.binding, p.source.connection, d, plan.bounds};
    status = inspect(p, call, request, once, scratch, evidence);
    return status.ok() ? ready(p, d) : status;
}

CaptureReport capture(const Capture& plan, Deadline d, Windows windows,
                      CaptureScratch& scratch, Images& published) noexcept {
    CaptureReport report{};
    auto& status = report.primary;
    status = (&scratch.first == &published || &scratch.second == &published) ? invalid :
             estimateCapture(plan, report.bounds);
    if (!status.ok()) return report;
    const auto& first = plan.parts[0].port;
    for (std::size_t i = 0; status.ok() && i < plan.count; ++i) status = ready(plan.parts[i].port, d);
    if (!status.ok()) return report;
    if (!windows.fits(report.bounds, d, first.now())) {
        status = timeout;
        return report;
    }
    BorrowedLease lease{};
    const auto admission = first.reserve(d, lease);
    status = admission.primary;
    report.release = admission.rollback;
    if (!status.ok()) return report;
    if (plan.measurement) status = transition(plan, false);
    for (auto* images : {&scratch.first, &scratch.second}) {
        for (std::size_t i = 0; status.ok() && i < plan.count; ++i) {
            const auto& part = plan.parts[i];
            Reader reader{plan, report, lease, i};
            const ReadSource source{&reader, Reader::read, part.port.region.physical.length, part.chunk, Reader::check};
            auto& data = (*images)[i];
            status = readSnapshot(source, part.span, {data.data(), data.size()});
        }
    }
    report.release = first.release(lease);
    if (plan.measurement) report.restoration = transition(plan, true);
    if (report.restoration && !report.restoration->ok()) first.quarantine();
    if (!report.status().ok()) return report;
    for (std::size_t i = 0; i < plan.count; ++i) {
        const auto length = plan.parts[i].span.length;
        if (!std::equal(scratch.first[i].data(), scratch.first[i].data() + length, scratch.second[i].data())) {
            status = Status::Error(Err::ConflictingReads, "Complete captures differ");
            return report;
        }
        status = ready(plan.parts[i].port, d);
        if (!status.ok()) return report;
    }
    for (std::size_t i = 0; i < plan.count; ++i)
        std::copy_n(scratch.first[i].data(), plan.parts[i].span.length, published[i].data());
    return report;
}

} // namespace onewireeeprom::example
