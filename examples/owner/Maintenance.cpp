// SPDX-License-Identifier: MIT
#include "Maintenance.h"

#include <algorithm>

namespace onewireeeprom::example::maintenance {
namespace {
constexpr auto invalid = Status::Error(Err::InvalidArgument, "Invalid owner plan");
constexpr auto denied = Status::Error(Err::Protected, "No maintenance authority");
constexpr auto stale = Status::Error(Err::StaleBinding, "Stale owner request");
constexpr auto busy = Status::Error(Err::Busy, "Owner slot or record pending");
constexpr auto timeout = Status::Error(Err::Timeout, "Owner window exhausted");
constexpr auto storage = Status::Error(Err::Transport, "Missing durable acknowledgement");
constexpr auto rejected = Status::Error(Err::Protocol, "Image validation failed");
constexpr Region controls{RegionKind::Control, {128, 8}};
constexpr std::uint32_t automaticFirst = 0x80000000u;

bool same(Range a, Range b) noexcept { return a.offset == b.offset && a.length == b.length; }

BusRequest call(const Port& p, const BorrowedLease& lease, TransportBounds b) noexcept {
    return {p.source.binding, p.source.connection, lease.deadline, b, lease};
}

bool completeRegion(const Port& p) noexcept {
    const auto* part = resolveProfile(p.source.identity, p.source.rom);
    return part && p.region.kind == RegionKind::Ordinary && same(p.region.physical, {0, part->capacity});
}

const std::uint8_t* intended(const Request& r, Phase phase, std::size_t offset) noexcept {
    return (phase == Phase::Temporary ? r.temporary.data() : r.approved.data()) + offset;
}

bool shape(const Port& p, const Schedule& s, TransportBounds& b, std::uint64_t total,
           std::uint64_t blocking) noexcept {
    if (total > 0x7fffffffu || blocking > total) return false;
    b.jobUs = static_cast<std::uint32_t>(total);
    b.blockingUs = static_cast<std::uint32_t>(blocking);
    b.wire = b.master = {b.jobUs, b.jobUs};
    b.cpu = {b.jobUs, b.blockingUs};
    return s.windows.fits(b, s.deadline, p.now());
}
} // namespace

Stamp stamp(const Port& p) noexcept {
    const auto& s = p.source;
    return {p.number, s.rom, s.identity, p.region, s.binding.epoch, s.connection,
            s.route.configuration, p.generation, s.content};
}

bool Stamp::matches(const Stamp& b) const noexcept {
    return port == b.port && rom == b.rom && chip.profile == b.chip.profile &&
        chip.provenance == b.chip.provenance && region.kind == b.region.kind &&
        same(region.physical, b.region.physical) && epoch == b.epoch && connection == b.connection &&
        configuration == b.configuration && master == b.master && content == b.content;
}

std::size_t Journal::debit() const noexcept {
    std::size_t total{};
    for (const auto& e : entries)
        if (e.reserved && (!e.returned || e.unit.copy != CopyState::Unsent)) ++total;
    return total;
}

bool Journal::unresolved() const noexcept {
    for (const auto& e : entries)
        if (e.reserved && (!e.returned || e.unit.copy == CopyState::Possible ||
            (e.unit.copy == CopyState::Confirmed && (!e.unit.verify || !e.unit.verify->ok())))) return true;
    return false;
}

bool Journal::interruption(const Port& p, std::size_t i, InterruptedPage& out) const noexcept {
    if (!id || closed != Match::Neither || i >= count || count > entries.size() ||
        !target.matches(stamp(p)) || target.chip.profile != ProfileId::Ds24b33) return false;
    const auto& e = entries[i];
    const auto at = e.physical.offset;
    if (!e.reserved || !e.returned || e.unit.copy != CopyState::Possible ||
        at > MaxJobBytes - 32 || e.physical.length != 32 || (e.phase != Phase::Ordinary && at)) return false;
    out = {};
    out.id = id;
    out.source = p.source;
    out.generation = p.generation;
    out.original = e.unit;
    out.edit = e.slice;
    const auto* before = e.phase == Phase::Final ? request.temporary.data() : request.original.data() + at;
    std::copy_n(before, 32, out.backup.begin());
    std::copy_n(intended(request, e.phase, at), 32, out.intended.begin());
    out.interrupted = out.backupVerified = true;
    return true;
}

Status Report::status() const noexcept {
    if (!primary.ok()) return primary;
    if (!job.status().ok()) return job.status();
    if (release && !release->ok()) return *release;
    return storage.value_or(Status::Ok());
}

bool accept(const Report& result, std::uint64_t id, const Stamp& current) noexcept {
    return id && result.id == id && result.release && result.status().ok() && result.target.matches(current);
}

Status Owner::append(Range span, Phase phase, bool wholePage) noexcept {
    const auto& r = log_.request;
    const auto* profile = resolveProfile(port_.source.identity, port_.source.rom);
    while (span.length) {
        if (log_.count == units_.size()) return invalid;
        Unit u{};
        auto status = nextUnit(*profile, port_.region, span.offset, span.length, Boundary::Programming, u);
        if (!status.ok()) return status;
        const auto i = log_.count++;
        auto& step = units_[i];
        step = {u.slice, UnitAction::Read};
        if (r.work == Work::Verify)
            step = {u.slice, UnitAction::Verify, {r.approved.data() + span.offset, u.slice.length}};
        if (editing()) {
            const auto* before = (phase == Phase::Final ? r.temporary.data() : r.original.data()) + u.physical.offset;
            step = {u.slice, UnitAction::Edit, {intended(r, phase, span.offset), u.slice.length},
                    {before, u.physical.length}};
        }
        span.offset += u.slice.length;
        span.length -= u.slice.length;
        log_.entries[i] = {phase, u.physical, u.slice, wholePage && !span.length};
    }
    return Status::Ok();
}

Status Owner::prepare() noexcept {
    auto& r = log_.request;
    const auto capacity = port_.region.physical.length;
    if (!completeRegion(port_) || !r.span.length || r.span.offset >= capacity ||
        r.span.length > capacity - r.span.offset || r.work > Work::Pages) return invalid;
    if (!editing()) return append(r.span, Phase::Ordinary, false);
    if (!services_.allow || !services_.save || !services_.validate || !schedule_.saveUs ||
        !r.storageProfile || !r.edition || r.initializeBlank || r.twoMarkers) return denied;
    if (r.work != Work::Pages) {
        const auto end = r.span.offset + r.span.length;
        if (r.work == Work::Fill) std::fill_n(r.approved.data() + r.span.offset, r.span.length, r.fill);
        for (std::size_t n = 0; n < capacity; ++n)
            if ((n < r.span.offset || n >= end) && r.approved[n] != r.original[n]) return invalid;
        return append(r.span, Phase::Ordinary, false);
    }

    // Only the adapter supplies temporary bytes. Never manufacture a
    // checksum or reserve an on-media marker in this example.
    if (!same(r.span, port_.region.physical)) return invalid;
    std::array<unsigned, 16> changed{};
    std::size_t count{};
    for (unsigned n = 0; n < capacity / 32; ++n) {
        const auto* original = r.original.data() + n * 32;
        if (!std::equal(original, original + 32, r.approved.data() + n * 32)) changed[count++] = n;
    }
    if (!count) return r.pages ? invalid : Status::Ok();
    if (count == 1) {
        if (r.pages != 1 || r.order[0] != changed[0]) return invalid;
        return append({changed[0] * 32u, 32}, Phase::Ordinary, true);
    }
    if (std::equal(r.temporary.begin(), r.temporary.end(), r.original.begin()) ||
        std::equal(r.temporary.begin(), r.temporary.end(), r.approved.begin())) return invalid;
    std::size_t n{};
    if (r.order[n++] != 0) return invalid;
    auto status = append({0, 32}, Phase::Temporary, true);
    for (auto k : changed) {
        if (!k || !status.ok()) continue;
        if (r.order[n++] != k) return invalid;
        status = append({k * 32u, 32}, Phase::Ordinary, true);
    }
    if (!status.ok() || r.pages != n + 1 || r.order[n] != 0) return invalid;
    // The verified order bounds pages by order.size(), including both visits to page zero.
    const auto required = r.pages * r.temporary.size();
    if (required > MaxJobBytes)
        return Status::Error(Err::InvalidArgument, "Page order exceeds 512-byte job limit",
                             static_cast<std::int32_t>(required));
    return append({0, 32}, Phase::Final, true);
}

Status Owner::start(const Port& p, std::uint32_t seq, const Request& r, Schedule s, Services hooks) noexcept {
    if (!seq || seq >= automaticFirst || seq <= last_) return stale;
    return begin(p, seq, r, s, hooks);
}

Status Owner::automatic(const Port& p, const Request& r, Schedule s, Services hooks) noexcept {
    if (generated_ == UINT32_MAX) return stale;
    return begin(p, generated_ + 1, r, s, hooks);
}

Status Owner::begin(const Port& p, std::uint32_t seq, const Request& r, Schedule s, Services hooks) noexcept {
    if (active_ || p.busy()) return busy;
    if (!session_ || !s.pollGapUs || !s.ownerUs) return invalid;
    auto status = p.check();
    if (!status.ok()) return status;
    port_ = p;
    schedule_ = s;
    services_ = hooks;
    report_ = {};
    report_.id = (std::uint64_t{session_} << 32) | seq;
    report_.target = stamp(p);
    const Request input = r;
    log_ = {};
    results_.fill({});
    log_.id = report_.id;
    log_.target = report_.target;
    log_.request = input;
    pending_ = reserved_ = done_ = cancelled_ = false;
    status = prepare();
    if (!status.ok()) return rejectStart(status);
    if (editing() && s.copies < log_.count) return rejectStart(denied);
    auto& sequence = seq < automaticFirst ? last_ : generated_;
    if (!log_.count) {
        // Equal page images still require a fresh, complete comparison.
        status = limits({});
        if (status.ok()) status = admit();
        if (!status.ok()) return rejectStart(status);
        sequence = seq;
        active_ = true;
        finish(status);
        return Status::Ok();
    }

    const bool row = resolveProfile(p.source.identity, p.source.rom)->controls;
    spec_ = {};
    spec_.id = log_.id;
    spec_.driver = p.driver;
    spec_.source = p.source;
    spec_.generation = p.generation;
    spec_.region = p.region;
    spec_.deadline = s.deadline;
    spec_.units = units_.data();
    spec_.count = log_.count;
    spec_.raw = p.grant(MemoryOp::Read);
    spec_.paired = p.grant(MemoryOp::Corroborate);
    spec_.buffer = {bytes_.data(), bytes_.size(), scratch_.data(), scratch_.size()};
    if (editing()) {
        spec_.edit = {p.source, MemoryOp::Edit, p.region, row ? std::optional<Region>{controls} : std::nullopt, s.copies};
        if (row && !s.history) return rejectStart(denied);
        if (row) spec_.controls = &*schedule_.history;
        spec_.records = results_.data();
        spec_.recordCount = results_.size();
        spec_.reservedCopies = s.copies;
        // The owner admission callback below must verify and persist
        // this backup before returning a lease to the job.
        spec_.backupVerified = true;
    }

    const JobOwner owner{this,
        [](void* c, const JobSpec&, const TransportBounds& b, BorrowedLease& lease) {
            auto& o = *static_cast<Owner*>(c);
            auto result = o.limits(b);
            if (result.ok()) result = o.admit();
            if (result.ok()) lease = o.lease_;
            return result;
        },
        [](void* c, const JobSpec&, std::size_t i) { return static_cast<Owner*>(c)->before(i); },
        // Return the borrowed job to its enclosing transaction. The
        // outer owner retains the master for outcome and image checks.
        [](void* c, const BorrowedLease&) { return JobRelease{static_cast<Owner*>(c)->port_.check(), true}; },
        [](void* c) { return static_cast<Owner*>(c)->port_.now(); }};
    status = job_.start(spec_, owner).primary;
    // A pending save can commit even if its acknowledgement never arrives.
    if (status.ok() || report_.storage) sequence = seq;
    if (!status.ok()) return rejectStart(status);
    lastPoll_ = p.now();
    active_ = true;
    return status;
}

Status Owner::limits(const TransportBounds& steps) noexcept {
    const auto& s = schedule_;
    auto& b = report_.bounds;
    b = steps;
    const std::uint64_t service = s.ownerUs;
    std::uint64_t initial = 2ULL * port_.callbackUs;
    std::uint64_t tail = port_.callbackUs;
    std::uint64_t extra{}, lock{}, pageRead{}, pages{};
    std::uint64_t upstream = steps.upstream.totalUs;
    const auto cost = [&](MemoryOp op, Region region, Range span, std::size_t count) -> std::uint64_t {
        MemoryPlan plan{};
        if (!planMemory({port_.source, op, region, span, true}, plan).ok()) return UINT32_MAX;
        b.upstream.longestUs = std::max(b.upstream.longestUs, plan.bounds.upstream.longestUs);
        upstream += std::uint64_t{plan.bounds.upstream.totalUs} * count;
        return plan.bounds.jobUs;
    };
    if (editing()) {
        const auto whole = cost(MemoryOp::Corroborate, port_.region, port_.region.physical, log_.count ? 2 : 1);
        // One approval per step, then Original and Approved even for equal images.
        initial += whole + (log_.count + 2) * service;
        if (log_.count) {
            const auto* part = resolveProfile(port_.source.identity, port_.source.rom);
            if (part->controls) lock = cost(MemoryOp::ReadControls, controls, {0, 8}, 2 * log_.count + 1);
            initial += lock + s.saveUs;
            // Four live checks before writeOnce and one after Outcome.
            extra = 5 * service + 2 * (lock + s.saveUs) +
                cost(MemoryOp::Corroborate, port_.region, {0, part->unitBytes}, log_.count);
            // Two live checks bracket the final comparison and validation.
            tail += whole + 3 * service + s.saveUs;
            if (log_.request.work == Work::Pages) {
                pageRead = cost(MemoryOp::Corroborate, port_.region, {0, 32}, log_.request.pages);
                pages = pageRead * log_.request.pages;
                if (log_.entries[0].phase == Phase::Temporary) {
                    initial += service; // Proposed temporary page.
                    pages += service;   // Independent temporary readback.
                }
            }
        }
    } else {
        // Keep the read owner's existing per-dispatch allowances.
        initial += service;
        extra = service;
        tail += service;
    }
    const auto total = initial + tail + steps.jobUs + log_.count * (extra + s.pollGapUs) + pages;
    const auto step = steps.blockingUs + extra;
    // Rejected admission may still need to release after Pending. On
    // success the final poll's tail covers more than temporary validation.
    const auto longest = log_.count ? std::max(initial + port_.callbackUs, step + pageRead + tail) : total;
    upstream += 3ULL * b.upstream.longestUs;
    if (upstream > UINT32_MAX || !shape(port_, s, b, total, longest)) return timeout;
    b.upstream.totalUs = static_cast<std::uint32_t>(upstream);
    stepUs_ = static_cast<std::uint32_t>(step);
    tailUs_ = static_cast<std::uint32_t>(tail);
    controlUs_ = static_cast<std::uint32_t>(lock);
    pageUs_ = static_cast<std::uint32_t>(pageRead);
    return Status::Ok();
}

Status Owner::save(Save phase) noexcept {
    const auto start = port_.now();
    if (!services_.save(services_.context, phase, log_)) report_.storage = storage;
    else if (port_.now() - start > schedule_.saveUs) report_.storage = timeout;
    else report_.storage = Status::Ok();
    return *report_.storage;
}

Status Owner::inspect() noexcept {
    if (!spec_.controls) {
        report_.lock = Protection::NoControls;
        return Status::Ok();
    }
    report_.lock = Protection::Unknown;
    const MemoryRequest req{port_.source, MemoryOp::ReadControls, controls, {0, 8}, true};
    MemoryPlan plan{};
    auto status = planMemory(req, plan);
    if (!status.ok()) return status;
    std::array<std::uint8_t, 8> work{};
    const auto observation = port_.driver->readControls(call(port_, lease_, plan.bounds), req,
        {port_.source, req.operation, controls}, work, spec_.controls);
    if (!observation.status().ok()) return observation.status();
    report_.lock = observation.copyLocked ? Protection::Locked : Protection::Open;
    return observation.editStatus;
}

Status Owner::compare(Range span, const std::uint8_t* expected, bool once) noexcept {
    const MemoryRequest req{port_.source, MemoryOp::Corroborate, port_.region, span, true};
    MemoryPlan plan{};
    auto status = planMemory(req, plan);
    if (!status.ok()) return status;
    const auto job = call(port_, lease_, plan.bounds);
    const auto grant = port_.grant(req.operation);
    if (once) {
        const auto compared = port_.driver->verifyOnce(job, req, grant, expected, span.length,
            {scratch_.data(), scratch_.size()});
        return compared.status();
    }
    const auto read = port_.driver->read(job, req, grant,
        {bytes_.data(), bytes_.size(), scratch_.data(), scratch_.size()});
    if (!read.status().ok()) return read.status();
    if (!std::equal(expected, expected + span.length, bytes_.begin()))
        return Status::Error(Err::VerifyMismatch, "Complete image differs");
    return port_.check();
}

Status Owner::rejectStart(Status status) noexcept {
    if (held_) {
        report_.release = port_.release(lease_);
        held_ = false;
        if (!report_.release->ok()) port_.quarantine();
    }
    // No active slot to take. Leave the admission evidence in record().
    log_.failure = status;
    log_.release = report_.release;
    return status;
}

Status Owner::admit() noexcept {
    // Fit the whole admission before calling even the first approval hook.
    if (editing()) {
        for (std::size_t i = 0; i < log_.count; ++i)
            if (!services_.allow(services_.context, log_, i)) return denied;
        const auto approvals = log_.count * std::uint64_t{schedule_.ownerUs};
        if (remaining(schedule_.deadline, port_.now()) < report_.bounds.jobUs - approvals) return timeout;
    }
    const auto admission = port_.reserve(schedule_.deadline, lease_);
    report_.release = admission.rollback;
    auto status = admission.primary;
    if (!status.ok()) return status;
    held_ = true;
    if (editing()) {
        const auto length = port_.region.physical.length;
        const auto& r = log_.request;
        status = compare({0, length}, r.original.data(), false);
        if (status.ok() && log_.count) status = inspect();
        if (status.ok() && (!services_.valid(Validate::Original, {bytes_.data(), length}, r) ||
            !services_.valid(Validate::Approved, {r.approved.data(), length}, r))) status = rejected;
        if (status.ok() && log_.entries[0].phase == Phase::Temporary &&
            !services_.valid(Validate::Temporary, {r.temporary.data(), r.temporary.size()}, r)) status = rejected;
        if (status.ok()) status = port_.check();
        if (status.ok() && log_.count) {
            if (port_.busy()) status = busy;
            else if (remaining(schedule_.deadline, port_.now()) < schedule_.saveUs + std::uint64_t{port_.callbackUs})
                status = timeout;
        }
        if (status.ok() && log_.count) {
            status = save(Save::Pending);
            pending_ = status.ok();
        }
    }
    return status;
}

Status Owner::live(std::size_t i, std::uint64_t needed) const noexcept {
    if (cancelled_) return Status::Error(Err::Cancelled, "Cancelled owner job");
    auto status = port_.check();
    if (!status.ok()) return status;
    if (!editing() && port_.busy()) return busy;
    if (editing() && (!pending_ || !port_.busy() || !services_.allow(services_.context, log_, i))) return denied;
    return remaining(schedule_.deadline, port_.now()) >= needed ? Status::Ok() : timeout;
}

std::uint64_t Owner::pageCheckUs(const Entry& entry) const noexcept {
    if (!entry.pageEnd) return 0;
    return std::uint64_t{pageUs_} + (entry.phase == Phase::Temporary ? schedule_.ownerUs : 0);
}

Status Owner::before(std::size_t i) noexcept {
    if (!editing()) return live(i, std::uint64_t{stepUs_} + tailUs_);
    auto& entry = log_.entries[i];
    const std::uint64_t service = schedule_.ownerUs;
    const auto pageCheck = pageCheckUs(entry);
    // live checks the clock after allow. Remove each completed allowance once.
    auto needed = stepUs_ + pageCheck + tailUs_ - service;
    auto status = live(i, needed);
    if (!status.ok()) return status;
    status = inspect();
    needed -= controlUs_ + service;
    if (status.ok()) status = live(i, needed);
    if (!status.ok()) return status;
    entry.reserved = true;
    status = save(Save::Reserve);
    if (!status.ok()) return status;
    reserved_ = true;
    // The store may have blocked. Check the entire expected unit here.
    // The driver's conditional write repeats this on its own final pair.
    status = live(i, needed - schedule_.saveUs - service);
    if (status.ok()) status = inspect();
    if (status.ok()) status = compare(entry.physical, units_[i].expected.data, true);
    if (!status.ok()) return status;
    MemoryPlan plan{};
    status = planMemory({port_.source, MemoryOp::Edit, port_.region, entry.slice, true}, plan);
    // Immediately before dispatch reserve Outcome, its live check, any page
    // readback and validation, and all final checks through durable closure.
    return status.ok() ? live(i, plan.bounds.jobUs + service + schedule_.saveUs + pageCheck + tailUs_) : status;
}

Status Owner::page(std::size_t i) noexcept {
    const auto& entry = log_.entries[i];
    const auto at = entry.physical.offset / 32 * 32;
    const auto status = compare({at, 32}, intended(log_.request, entry.phase, at), false);
    if (!status.ok()) return status;
    if (entry.phase == Phase::Temporary &&
        !services_.valid(Validate::Temporary, {bytes_.data(), 32}, log_.request)) return rejected;
    return port_.check();
}

void Owner::finish(Status status) noexcept {
    if (job_.state() == Job::State::Active)
        stepJob(job_, log_.id, port_.now(), false, status);
    if (job_.take(log_.id, report_.job) && !report_.job.status().ok() && status.ok())
        status = report_.job.status();
    if (status.ok() && editing() && log_.count) {
        status = live(log_.count - 1, tailUs_ - schedule_.ownerUs);
        if (status.ok()) status = compare(port_.region.physical, log_.request.approved.data(), false);
        if (status.ok() && !services_.valid(Validate::Final,
            {bytes_.data(), port_.region.physical.length}, log_.request)) status = rejected;
        if (status.ok()) status = live(log_.count - 1, schedule_.saveUs + std::uint64_t{port_.callbackUs});
    }
    report_.release = port_.release(lease_);
    held_ = false;
    if (status.ok() && (!remaining(schedule_.deadline, port_.now()) ||
        (pending_ && remaining(schedule_.deadline, port_.now()) < schedule_.saveUs))) status = timeout;
    report_.primary = status;
    log_.failure = status;
    log_.cleanup = report_.job.transfer.cleanup;
    log_.release = report_.release;
    if (pending_ && report_.storage && report_.storage->ok()) {
        const bool close = report_.status().ok() && !log_.unresolved();
        if (close) log_.closed = Match::Approved;
        if (!save(close ? Save::Close : Save::Stop).ok()) log_.closed = Match::Neither;
    }
    report_.job.elapsedUs = port_.now() - schedule_.deadline.startUs;
    if (report_.status().ok() && report_.job.elapsedUs > schedule_.deadline.budgetUs) report_.primary = timeout;
    done_ = true;
}

bool Owner::poll(std::uint64_t key, unsigned budget) noexcept {
    if (!active_ || done_ || key != log_.id) return false;
    const auto now = port_.now();
    if (now - lastPoll_ > schedule_.pollGapUs || !remaining(schedule_.deadline, now)) {
        finish(timeout);
        return true;
    }
    if (!budget && !cancelled_) return false;
    const auto i = job_.result().steps;
    if (!stepJob(job_, key, now)) return false;
    const auto& result = job_.result();
    auto status = result.status();
    if (reserved_) {
        auto& e = log_.entries[i];
        e.returned = true;
        if (result.steps > i) e.unit = results_[i];
        e.status = status;
        e.cleanup = result.transfer.cleanup;
        log_.verified = result.verified;
        if (!status.ok()) log_.failure = status;
        const auto saved = save(Save::Outcome);
        reserved_ = false;
        if (status.ok()) status = saved;
        if (status.ok()) status = live(i, pageCheckUs(e) + tailUs_);
        if (status.ok() && e.pageEnd) status = page(i);
    }
    if (!status.ok() || job_.state() == Job::State::Terminal) finish(status);
    lastPoll_ = port_.now();
    return true;
}

bool Owner::cancel(std::uint64_t key) noexcept {
    if (!active_ || done_ || !job_.cancel(key)) return false;
    cancelled_ = true;
    return true;
}

bool Owner::progress(std::uint64_t key, Report& result) const noexcept {
    if (!active_ || key != log_.id) return false;
    result = report_;
    if (!done_) result.job = job_.result();
    else if (result.status().ok() && !editing() && port_.busy()) result.primary = busy;
    return true;
}

bool Owner::take(std::uint64_t key, Report& result) noexcept {
    if (!done_ || !progress(key, result)) return false;
    if (result.status().ok()) result.primary = port_.check();
    active_ = false;
    return true;
}

ReviewResult reconcile(const Port& p, std::uint64_t id, Schedule s, Review hooks, Journal& log) noexcept {
    ReviewResult result{denied};
    const auto& svc = hooks.services;
    if (!id || !p.busy() || !completeRegion(p) || !s.ownerUs || !s.saveUs || !hooks.load ||
        !hooks.authorize || !svc.validate || !svc.save) return result;
    const MemoryRequest read{p.source, MemoryOp::Corroborate, p.region, p.region.physical, true};
    MemoryPlan plan{};
    result.primary = planMemory(read, plan);
    if (!result.primary.ok()) return result;
    auto b = plan.bounds;
    // Load and authorization precede reservation. Keep a separate allowance
    // for validating the observed image after release.
    const auto afterApproval = b.jobUs + 3ULL * p.callbackUs + s.ownerUs + s.saveUs;
    const auto total = 2ULL * s.ownerUs + afterApproval;
    if (!shape(p, s, b, total, total)) return {timeout};
    if (!hooks.load(svc.context, id, log)) return {storage};
    const auto fresh = stamp(p);
    const auto& old = log.target;
    if (log.id != id || !log.count || log.count > log.entries.size() || log.closed != Match::Neither ||
        old.port != fresh.port || old.rom != fresh.rom || old.chip.profile != fresh.chip.profile ||
        old.chip.provenance != fresh.chip.provenance || old.region.kind != fresh.region.kind ||
        !same(old.region.physical, fresh.region.physical) || !hooks.authorize(svc.context, log, fresh))
        return {stale};
    if (remaining(s.deadline, p.now()) < afterApproval) return {timeout};
    BorrowedLease lease{};
    const auto admission = p.reserve(s.deadline, lease);
    result.primary = admission.primary;
    result.release = admission.rollback;
    if (!result.primary.ok()) return result;
    Image image{};
    std::array<std::uint8_t, 64> scratch{};
    const auto observed = p.driver->read(call(p, lease, plan.bounds), read, p.grant(read.operation),
        {image.data(), image.size(), scratch.data(), scratch.size()});
    result.primary = observed.status();
    result.release = p.release(lease);
    if (!result.primary.ok() || !result.release->ok()) return result;
    const auto length = p.region.physical.length;
    if (std::equal(image.begin(), image.begin() + length, log.request.original.begin())) result.match = Match::Original;
    else if (std::equal(image.begin(), image.begin() + length, log.request.approved.begin())) result.match = Match::Approved;
    if (!svc.valid(Validate::Review, {image.data(), length}, log.request)) result.primary = rejected;
    else if (result.match == Match::Neither || log.unresolved())
        result.primary = Status::Error(Err::Uncertain, "Pending chip effects or mixed image");
    else if (!p.check().ok() || !p.busy()) result.primary = stale;
    else if (remaining(s.deadline, p.now()) < s.saveUs) result.primary = timeout;
    else {
        log.closed = result.match;
        const auto start = p.now();
        result.closed = svc.save(svc.context, Save::Close, log);
        if (p.now() - start > s.saveUs) result.primary = timeout;
        if (!result.closed) {
            result.primary = storage;
            log.closed = Match::Neither;
        }
    }
    return result;
}

} // namespace onewireeeprom::example::maintenance
