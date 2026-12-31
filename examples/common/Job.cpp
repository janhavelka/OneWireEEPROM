// SPDX-License-Identifier: MIT
#include "Job.h"

#include <algorithm>

namespace onewireeeprom::example {
namespace {
constexpr auto invalid = Status::Error(Err::InvalidArgument, "Invalid job");
constexpr auto timeout = Status::Error(Err::Timeout, "Original job deadline");
constexpr auto stale = Status::Error(Err::StaleBinding, "Job binding changed");
constexpr auto denied = Status::Error(Err::Protected, "No reserved maintenance");

bool editing(UnitAction action) { return action == UnitAction::Edit || action == UnitAction::Restore; }

MemoryRequest request(const JobSpec& spec, const JobUnit& unit) {
    const auto operation = editing(unit.action) ? MemoryOp::Edit :
        unit.action == UnitAction::Read ? MemoryOp::Read : MemoryOp::Corroborate;
    return {spec.source, operation, spec.region, unit.span, true};
}

const MemoryGrant& grant(const JobSpec& spec, MemoryOp operation) {
    if (operation == MemoryOp::Edit) return spec.edit;
    return operation == MemoryOp::Read ? spec.raw : spec.paired;
}

bool charge(std::uint32_t& total, std::uint32_t add) {
    if (add > 0x7fffffffu - total) return false;
    total += add;
    return true;
}

bool addBounds(TransportBounds& total, const TransportBounds& next) {
    total.blockingUs = std::max(total.blockingUs, next.blockingUs);
    for (auto member : {&TransportBounds::wire, &TransportBounds::master, &TransportBounds::cpu,
                        &TransportBounds::upstream, &TransportBounds::power}) {
        auto& accumulated = total.*member;
        const auto n = next.*member;
        if (!charge(accumulated.totalUs, n.totalUs)) return false;
        accumulated.longestUs = std::max(accumulated.longestUs, n.longestUs);
    }
    return charge(total.jobUs, next.jobUs);
}

void include(std::optional<Range>& span, Range next) {
    if (!span) {
        span = next;
        return;
    }
    const auto first = std::min(span->offset, next.offset);
    const auto end = std::max(span->offset + span->length, next.offset + next.length);
    span = Range{first, end - first};
}

MemoryStorage storage(const JobSpec& spec, std::size_t i) {
    const auto& unit = spec.units[i];
    return {unit.payload.data, unit.payload.size, spec.buffer.workspace, spec.buffer.workspaceBytes,
            spec.records + i, 1, unit.expected.data, unit.expected.size};
}

// checkStorage covers a single call. No earlier step may write over
// another step's input, the plan, or retained evidence either.
bool disjointStorage(const JobSpec& spec, std::size_t outputBytes, std::size_t recordSlots) {
    struct Span { const void* data; std::size_t size; };
    const Span writes[]{
        {spec.buffer.data, outputBytes},
        {spec.buffer.workspace, spec.buffer.workspaceBytes},
        {spec.records, recordSlots * sizeof(UnitResult)},
        {spec.evidence, spec.evidence ? spec.count * sizeof(StepEvidence) : 0}
    };
    const auto separate = [&](Span input, const Span* self = nullptr) {
        if (!input.size) return true;
        const auto start = reinterpret_cast<std::uintptr_t>(input.data);
        if (!start || input.size > UINTPTR_MAX - start) return false;
        for (const auto& dest : writes) {
            if (&dest == self || !dest.size) continue;
            const auto other = reinterpret_cast<std::uintptr_t>(dest.data);
            if (start < other + dest.size && other < start + input.size) return false;
        }
        return true;
    };
    for (const auto& dest : writes)
        if (!separate(dest, &dest)) return false;
    if (!separate({spec.units, spec.count * sizeof(JobUnit)}) ||
        (spec.controls && !separate({spec.controls, sizeof(ControlCheck)}))) return false;
    for (std::size_t i = 0; i < spec.count; ++i) {
        const auto& unit = spec.units[i];
        if (!separate({unit.payload.data, unit.payload.size}) ||
            !separate({unit.expected.data, unit.expected.size})) return false;
    }
    return true;
}

bool follows(const JobSpec& spec, std::size_t i, const Profile& profile, Range physical) {
    const auto& unit = spec.units[i];
    for (std::size_t previous = i; previous > 0; --previous) {
        const auto& old = spec.units[previous - 1];
        if (!editing(old.action)) continue;
        Unit oldUnit{};
        if (!nextUnit(profile, spec.region, old.span.offset, old.span.length,
                      Boundary::Programming, oldUnit).ok()) return false;
        if (oldUnit.physical.offset != physical.offset) continue;
        const auto offset = oldUnit.slice.offset - physical.offset;
        for (std::size_t n = 0; n < physical.length; ++n) {
            const auto prior = n >= offset && n - offset < old.span.length ?
                old.payload.data[n - offset] : old.expected.data[n];
            if (unit.expected.data[n] != prior) return false;
        }
        break;
    }
    return true;
}

void merge(Transfer& total, const Transfer& next) {
    total.addBytes(next.txBytes, next.rxBytes);
    total.txOverflow |= next.txOverflow;
    total.rxOverflow |= next.rxOverflow;
    total.primary = next.primary;
    total.cleanup = next.cleanup;
    total.phase = next.phase;
    total.index = next.index;
}

bool matches(const std::optional<Line>& a, const Line& b) {
    return a && a->master == b.master && a->channel == b.channel && a->configuration == b.configuration;
}

// A key held across calls follows the rules of the driver's own session.
bool holds(const MasterState& state, const Line& line, const void* key) {
    return state.identity == line.master && state.lease == key && matches(state.reserved, line);
}

// Quarantine an owned or vacant master only. Never touch a peer's reservation.
// Sample again, since one odd report must still leave a lasting latch.
void latch(const Transport& port, const void* key) {
    const auto state = port.master(port.context);
    const bool vacant = state.identity == port.line.master && !state.lease && !state.reserved;
    if (state.assist != Assist::Uncertain && (vacant || holds(state, port.line, key)))
        port.quarantine(port.context);
}

// One callback bound, including the live checks on both sides. Compare
// consecutive samples, since a total can hide a clock that stepped back.
struct Phase {
    const Transport& port;
    std::uint32_t left{port.callbackUs}, last{port.nowUs(port.context)};
    bool late{};
    bool charge() {
        const auto now = port.nowUs(port.context);
        const auto spent = now - last;
        last = now;
        late |= spent > left;
        if (!late) left -= spent;
        return !late;
    }
};
} // namespace

Status acquireJobLease(const Transport& port, const void* key, const MemorySource& source,
                       Deadline deadline, std::uint32_t jobUs, BorrowedLease& lease) {
    lease = {};
    Phase clock{port};
    const auto before = port.master(port.context);
    if (before.assist != Assist::Off) latch(port, key);
    if (!key || !before.generation || before.identity != port.line.master ||
        !matches(source.route, port.line) || !port.envelope ||
        source.window.envelopeId != port.envelope->id) return stale;
    if (before.lease || before.reserved || before.assist != Assist::Off)
        return Status::Error(Err::Busy, "Master unavailable");
    Dispatch call{port.line, key, ProtocolPhase::Select, 0, port.callbackUs, port.envelope};
    const auto current = [&] {
        return checkOwner(port.owner(port.ownerContext), call, source.connection, source.rom);
    };
    MasterState state{};
    const auto inspect = [&](bool taken) {
        const auto live = current();
        state = port.master(port.context);
        const bool ours = holds(state, port.line, key);
        // Even a malformed or failed acquisition can leave a real key. Look
        // again before ruling it out. Keep a dispute or unexplained power
        // in the loan, since a later snapshot can look normal.
        if (taken || ours || state.lease == key || port.master(port.context).lease == key) {
            if (!lease.key)
                lease = {key, source.binding, source.connection, before.generation, {deadline.startUs, 0}};
            if (!ours || state.assist != Assist::Off) lease.generation = 0;
        } else if (state.assist != Assist::Off) latch(port, key);
        if (state.identity != before.identity || state.generation != before.generation) return stale;
        if (!ours) return Status::Error(Err::Busy, "Reservation changed");
        if (state.assist != Assist::Off) return Status::Error(Err::PowerUnavailable, "Unsafe lease");
        return live;
    };
    const auto run = [&](Control callback, unsigned laterCalls) {
        if (!clock.charge() || !clock.left) return timeout;
        call.limitUs = clock.left;
        call.remainingUs = remaining(deadline, clock.last);
        if (call.remainingUs < call.limitUs + std::uint64_t{jobUs} + std::uint64_t{laterCalls} * port.callbackUs)
            return timeout;
        const auto status = checkControlReply(callback(port.context, call), call.phase);
        clock.charge();
        const auto live = inspect(lease.key || status.ok());
        clock.charge();
        return !status.ok() ? status : clock.late ? timeout : live;
    };
    auto status = current();
    if (status.ok()) status = run(port.acquire, port.shared ? 2u : 1u);
    if (status.ok() && port.shared) {
        clock.left = port.callbackUs;
        status = inspect(true);
        if (status.ok()) status = run(port.select, 1);
    }
    if (status.ok() && (!matches(state.route, port.line) || state.speed != WireSpeed::Standard ||
                        state.apu != port.envelope->apu)) status = stale;
    // Without a verified route the lease has no work window. It still needs
    // its release.
    if (status.ok()) lease.deadline = deadline;
    return status;
}

JobRelease releaseJobLease(const Transport& port, const void* key, const BorrowedLease& lease) {
    Phase clock{port};
    const auto before = port.master(port.context);
    const auto keep = [&](Status status) {
        latch(port, key);
        return JobRelease{status, true};
    };
    if (!key || lease.key != key || !lease.generation || !holds(before, port.line, key))
        return keep(Status::Error(Err::Uncertain, "Disputed reservation"));
    if (before.assist != Assist::Off || before.speed != WireSpeed::Standard)
        return keep(Status::Error(Err::Busy, "Recovery required"));
    // Lost evidence does not bar a safe unlock, but later checks cannot
    // restore it. A rollback has no verified route to lose.
    bool lost = before.generation != lease.generation ||
                (lease.deadline.budgetUs && (!matches(before.route, port.line) || !port.envelope ||
                                             before.apu != port.envelope->apu));
    // An expired bound is reported, but cannot excuse a missing unlock.
    if (!clock.charge() || !clock.left) {
        clock.late = true;
        clock.left = port.callbackUs;
    }
    const Dispatch call{port.line, key, ProtocolPhase::Cleanup, 0, clock.left};
    auto status = checkControlReply(port.unlock(port.context, call), call.phase);
    clock.charge();
    const auto after = port.master(port.context);
    clock.charge();
    lost |= after.generation != lease.generation;
    if (status.ok() && clock.late) status = timeout;
    if (status.ok() && after.identity != port.line.master) status = stale;
    if (status.ok() && (after.lease || after.reserved || after.assist != Assist::Off))
        status = Status::Error(Err::Uncertain, "Unconfirmed release");
    // Never repeat the unlock. A failed one needs explicit recovery even
    // if the master now looks vacant.
    if (!status.ok()) return keep(status);
    return {lost ? stale : status};
}

JobAdmission Job::start(const JobSpec& spec, JobOwner owner) {
    if (state_ != State::Idle) return Status::Error(Err::Busy, "Job or result pending");
    if (!spec.id || !spec.driver || !spec.units || !spec.count || spec.count > MaxJobUnits ||
        spec.region.kind != RegionKind::Ordinary || !owner.admit || !owner.current || !owner.release ||
        !remaining(spec.deadline, spec.deadline.startUs)) return invalid;
    if (!spec.driver->isInitialized() || !spec.driver->isCurrent(spec.source, spec.generation)) return stale;
    TransportBounds total{};
    std::optional<Range> requested, exposed;
    std::size_t bytes{}, outputBytes{}, copies{}, recordSlots{};
    for (std::size_t i = 0; i < spec.count; ++i) {
        const auto& unit = spec.units[i];
        if (unit.action == UnitAction::Probe) {
            if (spec.checksum || unit.span.offset || unit.span.length || unit.payload.size || unit.expected.size)
                return invalid;
            const auto status = spec.driver->estimateCheck(false, true, budgets_[i]);
            if (!status.ok()) return status;
            if (!addBounds(total, budgets_[i]) || (i && !charge(total.jobUs, spec.intervalUs))) return timeout;
            continue;
        }
        const auto req = request(spec, unit);
        MemoryPlan plan{};
        auto status = planMemory(req, plan);
        if (!status.ok()) return status;
        if (unit.action < UnitAction::Read || unit.action > UnitAction::Restore ||
            !unit.span.length || unit.span.length > MaxJobBytes - bytes ||
            !checkSingleUnit(*plan.profile, req.region, unit.span).ok() ||
            (spec.checksum && unit.action != UnitAction::Corroborate)) return invalid;
        bytes += unit.span.length;
        if (editing(unit.action)) {
            if (!spec.backupVerified || ++copies > spec.reservedCopies || copies > spec.edit.copies || !spec.records ||
                unit.payload.size != unit.span.length ||
                i >= spec.recordCount || !plan.risk || !unit.expected.data ||
                unit.expected.size != plan.risk->length) return denied;
            if (plan.profile->controls != (spec.controls != nullptr)) return denied;
            if (spec.controls && (!spec.source.content || spec.controls->generation != spec.generation ||
                !spec.driver->isCurrent(spec.controls->source, spec.generation) ||
                spec.controls->source.content != spec.source.content ||
                spec.controls->ordinary.offset > plan.profile->capacity ||
                spec.controls->ordinary.length > plan.profile->capacity - spec.controls->ordinary.offset ||
                plan.risk->offset < spec.controls->ordinary.offset ||
                plan.risk->length > spec.controls->ordinary.length ||
                plan.risk->offset - spec.controls->ordinary.offset >
                    spec.controls->ordinary.length - plan.risk->length)) return denied;
            status = checkStorage(req, storage(spec, i));
            if (!status.ok()) return status;
            if (!follows(spec, i, *plan.profile, *plan.risk)) return denied;
            recordSlots = i + 1;
            include(requested, plan.physical);
            include(exposed, *plan.risk);
        } else {
            if (unit.action == UnitAction::Verify && (!unit.payload.data || unit.payload.size != unit.span.length))
                return invalid;
            if (unit.action != UnitAction::Verify) {
                outputBytes += unit.span.length;
                if (!spec.buffer.data || outputBytes > spec.buffer.capacity) return invalid;
            }
            if (plan.workspaceBytes && (!spec.buffer.workspace || spec.buffer.workspaceBytes < plan.workspaceBytes))
                return invalid;
            // Use the public overlap and storage checks for the exact step.
            const auto* payload = unit.action == UnitAction::Verify ? unit.payload.data : spec.buffer.data;
            const auto capacity = unit.action == UnitAction::Verify ? unit.payload.size : spec.buffer.capacity;
            status = checkStorage(req, {payload, capacity, spec.buffer.workspace, spec.buffer.workspaceBytes});
            if (!status.ok()) return status;
        }
        status = spec.driver->checkAccess(req, grant(spec, req.operation));
        if (!status.ok()) return status;
        budgets_[i] = plan.bounds;
        if (!addBounds(total, plan.bounds) || (i && !charge(total.jobUs, spec.intervalUs))) return timeout;
    }
    if (!disjointStorage(spec, outputBytes, recordSlots)) return invalid;
    if (total.jobUs > remaining(spec.deadline, owner.now ? owner.now(owner.context) : spec.deadline.startUs))
        return timeout;
    // Wire and master stay reserved even between calls.
    total.wire = total.master = {spec.deadline.budgetUs, spec.deadline.budgetUs};
    BorrowedLease selected{};
    auto admitted = owner.admit(owner.context, spec, total, selected);
    if (admitted.ok() && (!selected.key || selected.binding.bus != spec.source.binding.bus ||
        selected.binding.epoch != spec.source.binding.epoch || selected.connection != spec.source.connection ||
        selected.generation != spec.generation ||
        selected.deadline.startUs != spec.deadline.startUs || selected.deadline.budgetUs != spec.deadline.budgetUs))
        admitted = stale;
    if (!admitted.ok()) {
        if (!selected.key) return admitted;
        return {admitted, owner.release(owner.context, selected)};
    }
    spec_ = spec;
    owner_ = owner;
    lease_ = selected;
    result_ = {};
    result_.requested = requested;
    result_.exposed = exposed;
    result_.backupRetained = copies != 0;
    cancelled_ = false;
    outputBytes_ = 0;
    crc_ = 0xffffffffu;
    state_ = State::Active;
    JobAdmission admission{Status::Ok()};
    admission.held = true;
    return admission;
}

bool Job::cancel(std::uint64_t id) {
    if (state_ != State::Active || id != spec_.id) return false;
    cancelled_ = true;
    return true;
}

bool Job::take(std::uint64_t id, JobResult& result) {
    if (state_ != State::Terminal || id != spec_.id) return false;
    result = result_;
    state_ = State::Idle;
    spec_ = {};
    return true;
}

void Job::finish(Status status, std::uint32_t now) {
    if (result_.transfer.status().ok() && !status.ok()) result_.transfer.primary = status;
    result_.release = owner_.release(owner_.context, lease_).status;
    result_.elapsedUs = (owner_.now ? owner_.now(owner_.context) : now) - spec_.deadline.startUs;
    if (result_.status().ok() && result_.elapsedUs > spec_.deadline.budgetUs)
        result_.transfer.primary = timeout;
    if (result_.status().ok() && spec_.checksum) result_.crc = crc_ ^ 0xffffffffu;
    state_ = State::Terminal;
}

std::uint32_t Job::waitUs(std::uint32_t now) const {
    if (state_ != State::Active || !result_.steps) return 0;
    const auto elapsed = now - lastStartUs_;
    return elapsed >= spec_.intervalUs ? 0 : spec_.intervalUs - elapsed;
}

bool stepJob(Job& job, std::uint64_t id, std::uint32_t now, bool dispatch, Status binding) {
    if (job.state_ != Job::State::Active || job.spec_.id != id) return false;
    const auto& spec = job.spec_;
    auto& result = job.result_;
    const auto i = result.steps;
    const auto fits = [&] {
        const auto budget = remaining(spec.deadline, now);
        return budget && budget >= job.budgets_[i].jobUs;
    };
    Status status = binding;
    if (job.cancelled_) status = Status::Error(Err::Cancelled, "Job cancelled");
    else if (!fits()) status = timeout;
    else if (!spec.driver->isCurrent(spec.source, job.lease_.generation)) status = stale;
    else if (status.ok()) status = job.owner_.current(job.owner_.context, spec, i);
    if (job.owner_.now) now = job.owner_.now(job.owner_.context);
    if (status.ok() && !fits()) status = timeout;
    if (!status.ok()) {
        job.finish(status, now);
        return true;
    }
    if (!dispatch || job.waitUs(now)) return false;
    job.lastStartUs_ = now;
    const auto& unit = spec.units[i];
    const auto req = request(spec, unit);
    const auto& permission = grant(spec, req.operation);
    const BusRequest call{spec.source.binding, spec.source.connection, spec.deadline, job.budgets_[i], job.lease_};
    ++result.steps;
    StepEvidence evidence{};
    if (unit.action == UnitAction::Probe) {
        ++result.probes;
        const auto probe = spec.driver->probe(call);
        merge(result.transfer, probe);
        evidence.tx = probe.txBytes;
        evidence.rx = probe.rxBytes;
        status = probe.status();
    } else if (editing(unit.action)) {
        const bool restoring = unit.action == UnitAction::Restore;
        if (restoring) ++result.restores;
        else ++result.edits;
        const auto edit = spec.driver->writeOnce(call, req, permission, storage(spec, i), spec.controls);
        merge(result.transfer, edit.transfer);
        result.accepted += edit.accepted;
        result.completed += edit.completed;
        result.verified += edit.verified;
        result.skipped += edit.skipped;
        result.confirmed += edit.confirmedCopies;
        result.possible += edit.possibleCopies;
        result.failed = edit.failed;
        result.uncertain = edit.uncertain;
        result.mismatch = edit.mismatch;
        status = edit.status();
        evidence.tx = edit.transfer.txBytes;
        evidence.rx = edit.transfer.rxBytes;
        (restoring ? result.restoreOutcome : result.editOutcome) = status;
    } else {
        ++result.reads;
        MemoryRead read{};
        if (unit.action == UnitAction::Verify) {
            const auto compared = spec.driver->verifyOnce(call, req, permission, unit.payload.data, unit.payload.size,
                {spec.buffer.workspace, spec.buffer.workspaceBytes});
            read = compared.read;
            result.mismatch = compared.mismatch;
            if (result.mismatch) result.mismatch->offset += read.physical.offset;
        } else {
            read = spec.driver->readOnce(call, req, permission,
                {spec.buffer.data + job.outputBytes_, spec.buffer.capacity - job.outputBytes_,
                 spec.buffer.workspace, spec.buffer.workspaceBytes});
        }
        merge(result.transfer, read.result.transfer);
        result.acquisitions += read.acquisitions;
        evidence.tx = read.result.transfer.txBytes;
        evidence.rx = read.result.transfer.rxBytes;
        evidence.acquisitions = read.acquisitions;
        status = read.status();
        if (read.result.failed) {
            result.failed = read.result.failed;
            result.failed->offset += read.physical.offset;
        }
        if (status.ok() && spec.checksum && read.integrity != ReadIntegrity::Corroborated)
            status = Status::Error(Err::Protocol, "Missing corroboration");
        if (status.ok() && spec.checksum)
            job.crc_ = crc32Update(job.crc_, spec.buffer.data + job.outputBytes_, unit.span.length);
        const auto valid = read.result.validPrefix;
        result.bytes += valid;
        if (read.integrity == ReadIntegrity::Corroborated) result.corroboratedBytes += valid;
        else result.rawBytes += valid;
        if (unit.action != UnitAction::Verify) {
            job.outputBytes_ += valid;
        }
    }
    const auto finished = job.owner_.now ? job.owner_.now(job.owner_.context) : now;
    evidence.elapsedUs = finished - now;
    evidence.status = status;
    if (spec.evidence) spec.evidence[i] = evidence;
    if (!status.ok() || result.steps == spec.count) job.finish(status, finished);
    return true;
}

} // namespace onewireeeprom::example
