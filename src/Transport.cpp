// SPDX-License-Identifier: MIT
#include "Session.h"

#include <algorithm>
#include <cstring>

namespace onewireeeprom {

bool matches(const std::optional<Line>& actual, Line line) noexcept {
    return actual && actual->master == line.master && actual->channel == line.channel &&
           actual->configuration == line.configuration;
}

namespace {
constexpr std::uint32_t horizon = 0x7fffffffu;
// Arm, final slot, disarm on proven refusal, then autonomous completion
// if the disarm itself contradicts that refusal.
constexpr std::uint32_t powerCallbacks = 4;
constexpr auto invalid = Status::Error(Err::InvalidArgument, "Invalid transport request");
constexpr auto protocol = Status::Error(Err::Protocol, "Contradictory callback evidence");
constexpr auto timeout = Status::Error(Err::Timeout, "Transport time bound");
constexpr auto busy = Status::Error(Err::Busy, "Master reserved");
constexpr auto stale = Status::Error(Err::StaleBinding, "Stale transport");
constexpr auto power = Status::Error(Err::PowerUnavailable, "Unsafe copy supply or release");
constexpr auto lineFault = Status::Error(Err::LineFault, "Line timing or idle recovery");

Status routeTiming(const Transport& port) noexcept {
    const auto* e = port.envelope;
    if (!e) return linePower(port) ? Status::Ok() : power;
#if ONEWIRE_EEPROM_PROFILE_DS28E05
#ifndef OWE_OVERDRIVE_TRACE
    if (e->speed == WireSpeed::Overdrive && !e->population) return invalid;
#endif
    if (e->speed == WireSpeed::Overdrive && !port.overdrive)
        return Status::Error(Err::UnsupportedProfile, "Overdrive master required");
#endif
    if (!matches(e->line, port.line) || e->tickUs != port.tickUs) return stale;
    if (!e->valid() || (e->apu && !port.activePullup)) return invalid;
    if (!linePower(port)) return power;
    const auto bound = 1000ULL * port.callbackUs;
    // Effective reset low ends at VTH. The extra rise is after the last
    // presence release, before the final idle above threshold.
    const auto reset = std::uint64_t{e->beforeResetNs} + e->resetLow.maxNs + e->riseNs + e->resetHighNs;
    if (reset > bound || (port.triplet ? 3ULL : 1ULL) * e->slot.maxNs > bound ||
        std::max(port.maxTxBytes, port.maxRxBytes) > bound / e->slot.maxNs / 8) return invalid;
    return Status::Ok();
}

bool within(const std::optional<TimingWindow>& observed, TimingWindow expected) noexcept {
    return !observed || (observed->minNs <= observed->maxNs &&
                         observed->minNs >= expected.minNs && observed->maxNs <= expected.maxNs);
}

// Even on failure the completed prefix, reset and claimed idle must fit
// the callback clock. Pre-reset idle may predate the call.
std::uint32_t minimumWireUs(const LineEnvelope& e, ProtocolPhase phase,
                            const Reply& r, std::size_t count, std::uint32_t lastLowNs) noexcept {
    std::uint64_t ns = r.idleNs;
    if (phase == ProtocolPhase::Reset) {
        if (r.sample.value_or(false) || r.presenceWidth)
            ns += std::uint64_t{r.presenceDelay.value_or(e.presenceDelay).minNs} +
                  r.presenceWidth.value_or(e.presenceWidth).minNs;
        const auto high = std::max(r.resetHighNs, e.resetHighNs);
        ns = std::max<std::uint64_t>(ns, high) + r.resetLow.value_or(e.resetLow).minNs;
    } else {
        const auto done = std::min(count, r.count);
        const auto slots = phase == ProtocolPhase::Select ? done : done * 8ULL;
        if (slots) {
            ns += lastLowNs;
            ns = (slots - 1) * e.slot.minNs + std::max<std::uint64_t>(e.slot.minNs, ns);
        }
    }
    return static_cast<std::uint32_t>((ns + 999) / 1000);
}

std::uint32_t exitTime(std::uint32_t bound, WireSpeed speed, bool parkBudgeted = false) noexcept {
#if ONEWIRE_EEPROM_PROFILE_DS28E05
    // A direct edit already includes parking in its remaining command count.
    if (parkBudgeted) return bound;
#else
    (void)parkBudgeted;
#endif
    return speed == WireSpeed::Overdrive ? 2 * bound : bound;
}

bool valid(const Transport& t) noexcept {
    const bool copy = t.supply.has_value();
    return t.line.master && t.owner && t.master && t.nowUs && t.tickUs && t.tickUs <= horizon &&
           t.callbackUs && t.callbackUs <= horizon && t.upstreamUs <= t.callbackUs &&
           t.acquire && t.unlock && t.quarantine && t.recover && t.reset && t.readBit &&
           t.writeBit && t.wait && (t.maxTxBytes != 0) == bool(t.writeBlock) &&
           (t.maxRxBytes != 0) == bool(t.readBlock) && t.triplet == bool(t.search) &&
           t.shared == bool(t.select) && (t.shared || !t.line.channel) &&
           t.overdrive == bool(t.speed) && t.activePullup == bool(t.apu) &&
           copy == t.autonomous && (!t.switched || copy) && copy == bool(t.arm) &&
           copy == bool(t.disarm) && copy == bool(t.finalSlot) && copy == bool(t.complete) &&
           (!copy || t.supply->speed == WireSpeed::Standard ||
            (t.overdrive && t.supply->speed == WireSpeed::Overdrive));
}

std::uint64_t rounded(std::uint64_t us, std::uint32_t tick) noexcept {
    return ((us + tick - 1) / tick) * tick;
}

std::uint32_t recoveryUs(const Transport& t) noexcept {
    const auto ns = t.envelope ? t.envelope->recoveryNs : 0u;
    return std::max(t.circuit->settleUs, static_cast<std::uint32_t>((ns + 999ULL) / 1000));
}

// D033. Compare the resistive loss in microamps times milliohms against
// the available millivolts. Neither rounding nor overflow can add margin.
bool loaded(const CopyCircuit& c, const CopySupply& supply, CopyRequirement need) noexcept {
    const auto floor = std::max(c.floorMv, need.floorMv);
    const auto ceiling = std::min(c.ceilingMv, need.ceilingMv);
    // Positive transients count towards the ceiling only.
    const auto peak = std::uint64_t{c.sourceMaxMv} + c.overshootMv;
    if (!c.guaranteed || !c.floorMv || !c.sourceMinMv || c.sourceMinMv > c.sourceMaxMv ||
        c.pullupMilliOhm < 300000 || c.pullupMilliOhm > 2200000 ||
        supply.minimumMv < floor || supply.maximumMv > ceiling ||
        peak > ceiling || c.sourceMaxMv < supply.minimumMv) return false;
    const auto load = std::uint64_t{need.loadUa} + c.peerUa + c.chargingUa + c.boardUa;
    if (load > c.sourceUa || load > supply.availableUa) return false;
    const auto required = std::uint64_t{floor} + c.fixedMv + c.droopMv;
    if (required > c.sourceMinMv) return false;
    const auto drive = c.switched ? c.switchMilliOhm : c.pullupMilliOhm;
    const auto path = std::uint64_t{c.sourceMilliOhm} + drive + c.loopMilliOhm;
    // Prove the floor before multiplying. The circuit and backend
    // voltage ranges must overlap even before rounding to millivolts.
    if (path > (c.sourceMinMv - required) * 1000000 / load) return false;
    const auto low = (c.sourceMinMv - c.fixedMv - c.droopMv) * 1000000ULL - path * load;
    return low <= supply.maximumMv * 1000000ULL;
}

// Timer starts when the backend releases the final low. Cover the
// latest possible device edge and the earliest possible timer cutoff.
Status interval(const Transport& t, CopyRequirement need, std::uint32_t& duration, bool memory) noexcept {
    // Only the typed memory path can substitute a profile proof. Raw calls
    // retain the 2.8 V minimum even if handed a copy of an admitted plan.
    if (!t.supply || !t.circuit || !need.loadUa || !need.holdUs ||
        (need.floorMv < 2800 && !(clientSelection.optional && memory && need.residualProof)) ||
        need.ceilingMv > 5250 || need.floorMv > need.ceilingMv) return power;
    const auto& s = *t.supply;
    if (s.speed != need.speed || s.availableUa < need.loadUa || s.minimumMv < need.floorMv ||
        s.maximumMv > need.ceilingMv || s.minimumMv > s.maximumMv ||
        !s.activationUs || !consistentActivation(t)) return power;
    std::uint64_t end = std::uint64_t{need.offsetUs} + need.holdUs;
    const auto& c = *t.circuit;
    if (!matches(c.line, t.line) || !c.envelopeId || !c.line.configuration ||
        (t.envelope && (c.envelopeId != t.envelope->id || c.speed != t.envelope->speed)))
        return stale;
    if (c.speed != s.speed || c.switched != t.switched ||
        !c.armUs || c.armUs > horizon || c.releaseUs > horizon ||
        c.edge.minNs > c.edge.maxNs || (t.envelope && c.edge.maxNs > t.envelope->riseNs) ||
        !loaded(c, s, need)) return power;
    if (c.switched && !need.offsetUs) {
        // Q023. Only a synthetic row may supply this missing bound.
        if (*s.activationUs > c.handoffLimitUs()) return power;
        end += *s.activationUs;
    } else {
        if (*s.activationUs > std::uint64_t{need.offsetUs} + c.edge.minNs / 1000) return power;
        end += (c.edge.maxNs + 999ULL) / 1000;
    }
    const auto us = rounded(end + c.timerErrorUs, t.tickUs);
    if (us > horizon || us > s.capacityUs) return power;
    if (us + c.timerErrorUs + recoveryUs(t) > c.releaseUs) return power;
    duration = static_cast<std::uint32_t>(us);
    return Status::Ok();
}

bool fits(Occupancy cost, Occupancy limit) noexcept {
    return cost.totalUs <= limit.totalUs && cost.longestUs <= limit.longestUs;
}

bool fits(TransportBounds cost, TransportBounds limit) noexcept {
    return cost.jobUs <= limit.jobUs && cost.blockingUs <= limit.blockingUs &&
           fits(cost.wire, limit.wire) && fits(cost.master, limit.master) &&
           fits(cost.cpu, limit.cpu) && fits(cost.upstream, limit.upstream) &&
           fits(cost.power, limit.power);
}

enum class Report { Plain, Sample, Search, Trigger, Release };

bool losesSource(Status status) noexcept {
    return status.is(Err::StaleBinding) || status.is(Err::Protected);
}

bool canQuarantine(const MasterState& state, const Dispatch& request) noexcept {
    return state.identity == request.line.master &&
           ((!state.lease && !state.reserved) ||
            (state.lease == request.lease && matches(state.reserved, request.line)));
}

bool possibleTrigger(const Reply& r, Assist assist) noexcept {
    return r.status.is(Err::Uncertain) || r.copy != CopyState::Unsent || r.count || r.heldUs ||
           r.floorUs || r.safeUs || assist == Assist::Active || assist == Assist::Uncertain;
}

// Only a matching failure with zero completed final slots can prove Unsent.
// A malformed final report defaults to Possible even if its status says Ok.
Status checked(const Reply& r, ProtocolPhase phase, std::size_t count = 0,
               Report kind = Report::Plain, std::uint32_t hold = 0,
               std::optional<std::size_t>* index = nullptr, bool* provenUnsent = nullptr,
               bool* provenSent = nullptr) noexcept {
    const bool ok = r.status.ok();
    const bool trigger = kind == Report::Trigger;
    const bool unsent = trigger && !ok && !r.status.is(Err::Uncertain) && !r.count &&
                        r.copy == CopyState::Unsent;
    if (r.phase != phase || r.status.code > Err::Uncertain || !r.status.msg || r.status.is(Err::NoDevice) ||
        (phase != ProtocolPhase::Reset && (r.resetLow || r.beforeResetNs || r.resetHighNs ||
                                          r.presenceDelay || r.presenceWidth)) ||
        ((r.presenceDelay || r.presenceWidth) && !r.sample.value_or(false)) ||
        r.status.is(Err::ConflictingReads) || r.status.is(Err::StalePreimage) ||
        r.status.is(Err::VerifyMismatch) || (!trigger && r.status.is(Err::Uncertain)) ||
        r.count > count || (ok && r.count != count) ||
        (r.index && (ok || *r.index >= count || *r.index > r.count)) ||
        r.sample.has_value() != (ok && kind == Report::Sample) ||
        r.bits.has_value() != (ok && kind == Report::Search) ||
        r.copy != (trigger && !unsent ? CopyState::Possible : CopyState::Unsent) ||
        (kind != Report::Release && (r.heldUs || r.floorUs || r.safeUs)) ||
        (ok && kind == Report::Release && r.heldUs < hold)) {
        return Status::Error(Err::Protocol, protocol.msg, r.status.detail);
    }
    if (index) *index = r.index;
    if (provenUnsent) *provenUnsent = unsent;
    if (provenSent) *provenSent = trigger && r.count == 1;
    return r.status;
}
} // namespace

Status checkControlReply(const Reply& reply, ProtocolPhase phase) noexcept {
    return checked(reply, phase);
}

#if defined(OWE_OVERDRIVE_TRACE) || ONEWIRE_EEPROM_PROFILE_DS28E05
// The owner supplies the exact per-part intersection. These structural
// checks also apply before the transport budgets any callback.
bool validFastEnvelope(const LineEnvelope& e) noexcept {
    if (!e.line.master || !e.line.configuration || !e.id || !e.tickUs || !e.startupUs || !e.riseNs ||
        !e.recoveryNs || e.beforeResetNs < e.recoveryNs || e.resetLow.minNs < 48000 ||
        e.resetLow.maxNs > 80000 || e.resetHighNs < 48000) return false;
    for (const auto w : {e.resetLow, e.presenceSample, e.writeZero, e.writeOne,
                         e.readLow, e.readSample, e.slot})
        if (!w.minNs || w.minNs > w.maxNs) return false;
    const std::uint64_t rise = e.riseNs;
    if (e.writeOne.maxNs >= e.writeZero.minNs || e.readSample.minNs < e.readLow.maxNs + rise ||
        e.slot.minNs < std::max(e.writeZero.maxNs, e.readSample.maxNs) + rise + e.recoveryNs) return false;
    // DS28E05 specifies tMSP and tRSTH without separate pulse edges.
    if (!e.presenceDelay.minNs && !e.presenceDelay.maxNs && !e.presenceWidth.minNs &&
        !e.presenceWidth.maxNs && !e.presenceEndNs)
        return e.presenceSample.minNs >= rise + 8000 && e.presenceSample.maxNs <= 10000 &&
               e.resetHighNs >= std::uint64_t{e.presenceSample.maxNs} + e.recoveryNs;
    return e.presenceDelay.minNs && e.presenceDelay.minNs <= e.presenceDelay.maxNs &&
           e.presenceWidth.minNs && e.presenceWidth.minNs <= e.presenceWidth.maxNs &&
           e.presenceSample.minNs >= rise + e.presenceDelay.maxNs &&
           e.presenceSample.maxNs <= std::uint64_t{e.presenceDelay.minNs} + e.presenceWidth.minNs &&
           e.presenceEndNs >= std::uint64_t{e.presenceDelay.minNs} + e.presenceWidth.maxNs &&
           e.presenceEndNs >= std::uint64_t{e.presenceDelay.maxNs} + e.presenceWidth.minNs &&
           e.resetHighNs >= std::uint64_t{e.presenceEndNs} + e.recoveryNs;
}

#endif

bool LineEnvelope::valid() const noexcept {
    if (population && !fitsPopulation(*this)) return false;
#if defined(OWE_OVERDRIVE_TRACE) || ONEWIRE_EEPROM_PROFILE_DS28E05
    if (speed == WireSpeed::Overdrive) return validFastEnvelope(*this);
#endif
    if (!line.master || !line.configuration || !id || !tickUs || !startupUs || !riseNs ||
        !recoveryNs || beforeResetNs < recoveryNs || speed != WireSpeed::Standard) return false;
    for (const auto w : {resetLow, presenceDelay, presenceWidth, presenceSample,
                         writeZero, writeOne, readLow, readSample, slot})
        if (!w.minNs || w.minNs > w.maxNs) return false;

    // Speed exit threshold only. The participant intersection may be tighter.
    // No extended hard reset (Q015), even as a fallback after clean absence.
    if (resetLow.minNs < 480000 || resetLow.maxNs > 5000000 ||
        (!singleTiming && resetHighNs < 480000)) return false;
    const std::uint64_t rise = riseNs;
    return presenceSample.minNs >= rise + presenceDelay.maxNs &&
           presenceSample.maxNs <= std::uint64_t{presenceDelay.minNs} + presenceWidth.minNs &&
           presenceEndNs >= std::uint64_t{singleTiming ? presenceDelay.maxNs : presenceDelay.minNs}
                            + presenceWidth.maxNs &&
           presenceEndNs >= std::uint64_t{presenceDelay.maxNs} + presenceWidth.minNs &&
           resetHighNs >= std::uint64_t{presenceEndNs} + recoveryNs &&
           writeOne.maxNs < writeZero.minNs &&
           readSample.minNs >= readLow.maxNs + rise &&
           slot.minNs >= std::max(writeZero.maxNs, readSample.maxNs) + rise + recoveryNs;
}

std::uint32_t remaining(Deadline deadline, std::uint32_t nowUs) noexcept {
    const std::uint32_t elapsed = nowUs - deadline.startUs;
    return deadline.budgetUs <= horizon && elapsed < deadline.budgetUs
               ? deadline.budgetUs - elapsed : 0;
}

void MasterState::invalidate() noexcept {
    if (generation) ++generation; // Overflow retires the identity permanently.
    route.reset();
    speed.reset();
    apu.reset();
    assist = Assist::Uncertain;
}

Status estimate(const Transport& t, TransportPlan plan, TransportBounds& bounds) noexcept {
    return estimateJob(t, plan, plan.copy ? 1u : 0u, bounds);
}

// The public callback boundary still accepts a single powered slot.
// An entire memory job can reserve several independent intervals per call.
Status estimateJob(const Transport& t, TransportPlan plan, std::size_t copiesPerCall,
                   TransportBounds& bounds, bool memory) noexcept {
    if (!valid(t) || !plan.calls || (plan.recovery && plan.copy) ||
        plan.copy.has_value() != (copiesPerCall != 0)) return invalid;
    const auto timing = routeTiming(t);
    if (!timing.ok()) return timing;
    std::uint32_t hold = 0;
    if (plan.copy) {
        if (!memory && t.envelope && !linePower(t, nullptr, &*plan.copy)) return power;
        const auto status = interval(t, *plan.copy, hold, memory);
        if (!status.ok()) return status;
        // A stalled caller can return just before an unused arm expires.
        // Reserve that entire gap as well as a fresh triggered interval.
        hold = t.circuit->armUs + t.circuit->releaseUs;
        if (t.supply->speed == WireSpeed::Overdrive && plan.commands < 2) return power;
    }
    // Both open and finish require bounded checks, even on a borrowed
    // reservation where neither uses the upstream bus.
    const std::uint64_t setup = 2u + (plan.recovery ? 1u : 0u) +
        (t.shared && (!plan.borrowed || plan.recovery) ? 1u : 0u);
#if ONEWIRE_EEPROM_PROFILE_DS28E05
    // Dedicated fast sessions switch and park exactly once per reservation.
    if (t.envelope && t.envelope->population && t.envelope->speed == WireSpeed::Overdrive) {
        if (plan.commands > UINT32_MAX - 2) return timeout;
        plan.commands += 2;
    }
#endif
    const auto ordinary = setup + plan.commands + (plan.waitUs ? 1u : 0u);
    const auto base = ordinary * t.callbackUs + rounded(plan.waitUs, t.tickUs);
    const auto intervalUs = plan.copy ? std::uint64_t{powerCallbacks} * t.callbackUs + hold : 0;
    if (base > horizon || (intervalUs && copiesPerCall > (horizon - base) / intervalUs)) return timeout;
    const auto call = base + copiesPerCall * intervalUs;
    const auto commands = ordinary + std::uint64_t{powerCallbacks} * copiesPerCall;
    const auto active = call * plan.calls;
    const auto gaps = std::uint64_t{plan.calls - 1} * plan.gapUs;
    if (active > horizon || gaps > horizon - active) return timeout;
    const auto job = static_cast<std::uint32_t>(active + gaps);
    const auto blocking = static_cast<std::uint32_t>(call);
    const Occupancy cpu{static_cast<std::uint32_t>(active), blocking};
    const auto lease = plan.borrowed ? Occupancy{job, job} : cpu;
    const auto powerUs = static_cast<std::uint32_t>(intervalUs);
    const auto upstream = commands - (plan.borrowed ? 2u : 0u);
    bounds = {job, blocking, lease, lease, cpu,
              {static_cast<std::uint32_t>(upstream * t.upstreamUs * plan.calls), upstream ? t.upstreamUs : 0u},
              {static_cast<std::uint32_t>(intervalUs * copiesPerCall * plan.calls), powerUs}};
    return Status::Ok();
}

Status TransportCall::fail(Status status) noexcept {
    // These are passive loads, including after clock and arm callbacks.
    // A changed owner condition stops the next slot, never mandatory cleanup.
    if ((authorized_ && !*authorized_) || (liveRevision_ && *liveRevision_ != expectedRevision_)) {
        sourceLost_ = true;
        if (status.ok()) status = stale;
    }
    // Preserve the first cause but never hide later evidence that a
    // previously completed read belongs to a stale or unauthorized source.
    if (losesSource(status)) sourceLost_ = true;
    if (result_.primary.ok() && (!result_.cleanup || result_.cleanup->ok()) && !status.ok()) {
        result_.phase = request_.phase;
        result_.primary = status;
    }
    return result_.status();
}

Status TransportCall::ownerStatus() noexcept {
    const auto status = checkOwner(port_->owner(port_->ownerContext), request_, connection_, requiredRom_);
    // Cancellation alone after final dispatch stops the next row. Preserve
    // every other live check through this row's completion and readback.
    if (completing_ && status.is(Err::Cancelled)) {
        cancelled_ = true;
        return Status::Ok();
    }
    return status;
}

bool TransportCall::configured(const MasterState& state) const noexcept {
    return state.generation == generation_ && matches(state.route, request_.line) &&
           state.speed == speed_ && state.apu == apu_;
}

Status checkOwner(OwnerState live, const Dispatch& request, std::uint64_t connection,
                  std::optional<RomId> requiredRom) noexcept {
    if (live.connection != connection || live.configuration != request.line.configuration) return stale;
    if (!live.authorized) return Status::Error(Err::Protected, "Authority lost");
    if (requiredRom && live.exclusiveRom != requiredRom)
        return Status::Error(Err::Protected, "Target uniqueness or isolation unconfirmed");
    if (request.circuit && live.envelopeId != request.circuit->envelopeId) return stale;
    if (const auto* e = request.envelope) {
        if (!live.envelopeId || live.envelopeId != e->id || !matches(e->line, request.line)) return stale;
        if (live.poweredUs < e->startupUs) return Status::Error(Err::Busy, "Line starting up");
    }
    if (live.cancelled) return Status::Error(Err::Cancelled, "Owner cancelled");
    return Status::Ok();
}

Status TransportCall::checkpoint(Assist required, MasterState* snapshot) noexcept {
    const auto owner = ownerStatus();
    const auto state = port_->master(port_->context);
    if (snapshot) *snapshot = state;
    if (state.identity != request_.line.master || state.lease != request_.lease ||
        !matches(state.reserved, request_.line)) {
        sourceLost_ = true;
        unsafe_ = true;
        return fail(state.identity != request_.line.master ? stale : busy);
    }
    // Outside the authorized power sequence, a later Off snapshot
    // cannot explain an unexpected arm or prove that a hold ended safely.
    if ((required == Assist::Off || required == Assist::Uncertain) && state.assist != required)
        unsafe_ = true;
    if (state.generation != generation_) return fail(stale);
    if (state.assist != required) return fail(power);
    if (opened_ && !configured(state)) return fail(stale);
    return fail(owner);
}

Status TransportCall::checkSession() noexcept {
    if (busy_ || !opened_ || finished_) return busy;
    Guard guard(busy_);
    const auto start = port_->nowUs(port_->context);
    checkpoint(Assist::Off);
    return fail(budget(0, 0, start));
}

Status TransportCall::budget(std::uint32_t limitUs, std::uint32_t reserveUs,
                             std::optional<std::uint32_t> start) noexcept {
    const auto now = port_->nowUs(port_->context);
    // The pre-dispatch checks are inside this phase's bound. Deduct them
    // from both the remaining time and the allowance passed to the backend.
    const auto spent = now - start.value_or(now);
    request_.remainingUs = std::min(remaining(job_, now), remaining(call_, now));
    const bool exceeded = spent > port_->callbackUs || (limitUs && spent == port_->callbackUs);
    request_.limitUs = exceeded || !limitUs ? limitUs : limitUs - spent;
    const bool reversed = start.value_or(now) - lastUs_ > horizon;
    lastUs_ = now;
    return reversed || exceeded || now - call_.startUs > call_.budgetUs || now - job_.startUs > job_.budgetUs ||
           request_.limitUs > request_.remainingUs || reserveUs > request_.remainingUs - request_.limitUs
               ? timeout : Status::Ok();
}

Status TransportCall::clockStatus(std::uint32_t minimumUs) noexcept {
    const auto now = port_->nowUs(port_->context);
    const auto elapsed = now - lastUs_;
    lastUs_ = now;
    if (elapsed < minimumUs || elapsed > request_.limitUs || elapsed > request_.remainingUs)
        return timeout;
    request_.limitUs -= elapsed;
    request_.remainingUs -= elapsed;
    return Status::Ok();
}

MasterState inspectIdleMaster(const Transport& port) noexcept {
    const auto state = port.master(port.context);
    if (state.identity == port.line.master && !state.lease && !state.reserved &&
        state.assist != Assist::Off) port.quarantine(port.context);
    return state;
}

void TransportCall::quarantine(const MasterState& state) noexcept {
    unsafe_ = true;
    if (state.assist != Assist::Uncertain && canQuarantine(state, request_))
        port_->quarantine(port_->context);
}

Status TransportCall::open(const Transport& t, TransportPlan plan, TransportBounds limits,
                           Deadline deadline, std::uint64_t connection, const void* lease) noexcept {
    if (busy_ || port_ || finished_) return busy;
    Guard guard(busy_);
    port_ = &t;
    request_ = {t.line, lease, ProtocolPhase::Select};
    request_.envelope = t.envelope;
    plan_ = plan;
    job_ = deadline;
    connection_ = connection;
    TransportBounds cost{};
    if (!lease) return fail(invalid);
    if (!fail(estimateJob(t, plan, plan.copy ? copiesLeft_ : 0, cost, requiredRom_.has_value())).ok()) return result_.status();
    if (!fits(cost, limits)) return fail(timeout);
    if (plan.copy) {
        request_.circuit = t.circuit;
        request_.supply = &*t.supply;
        interval(t, *plan.copy, intervalUs_, requiredRom_.has_value());
        releaseUs_ = t.circuit->releaseUs;
        powerUs_ = cost.power.longestUs;
    }
    lastUs_ = t.nowUs(t.context);
    call_ = {lastUs_, cost.blockingUs};
    if (remaining(job_, lastUs_) < cost.jobUs) return fail(timeout);
    if (!fail(ownerStatus()).ok()) return result_.status();
    auto state = t.master(t.context);
    // Stale generations and missing loans take error precedence, but
    // neither disproves a hold. Never interfere with another owner.
    unsafe_ = state.assist != Assist::Off && canQuarantine(state, request_);
    if (state.identity != t.line.master || !state.generation ||
        (generation_ && generation_ != state.generation)) return fail(stale);
    generation_ = state.generation;

    const bool retained = plan.borrowed || (plan.recovery && state.lease);
    if (state.lease != (retained ? lease : nullptr) ||
        (retained ? !matches(state.reserved, t.line) : state.reserved.has_value())) return fail(busy);
    if (unsafe_ && !(plan.recovery && state.assist == Assist::Uncertain)) return fail(power);

    const auto release = t.callbackUs;
    const bool select = t.shared && (!plan.borrowed || plan.recovery);
    const auto route = select ? t.callbackUs : 0u;
    // Sample on both sides of the passive checks. A later owner query
    // cannot make a backwards callback clock look monotonic.
    const auto setup = [&](Control callback, Assist expected) {
        dispatched_ = true;
        fail(checked(callback(t.context, request_), request_.phase));
        fail(clockStatus());
        checkpoint(expected, &state);
        return fail(clockStatus());
    };
    if (!retained) {
        const auto tail = release + route + (plan.recovery ? t.callbackUs : 0u);
        if (!fail(budget(t.callbackUs, tail, call_.startUs)).ok()) return result_.status();
        const auto before = state.assist;
        const auto status = setup(t.acquire, before);
        acquired_ = state.lease == lease;
        // A refused lock cannot clear an earlier hold. Ignore a peer's
        // own assist. Finish rechecks ownership before touching the latch.
        if (!acquired_) unsafe_ = before != Assist::Off ||
                                 (state.assist != Assist::Off && canQuarantine(state, request_));
        if (!status.ok()) return status;
    } else {
        acquired_ = !plan.borrowed;
        if (!fail(budget(0, release, call_.startUs)).ok()) return result_.status();
    }
    if (plan.recovery) {
        if (!fail(budget(t.callbackUs, release + route)).ok()) return result_.status();
        if (!setup(t.recover, Assist::Off).ok()) {
            quarantine(state);
            return result_.status();
        }
        unsafe_ = false;
    }
    if (select) {
        const auto start = t.nowUs(t.context);
        if (!checkpoint(Assist::Off, &state).ok() ||
            !fail(budget(t.callbackUs, release, start)).ok()) return result_.status();
        if (!setup(t.select, Assist::Off).ok()) return result_.status();
    }
    if (state.identity != t.line.master || state.generation != generation_ ||
        !matches(state.route, t.line) || state.speed != WireSpeed::Standard ||
        !state.apu || (*state.apu && !t.activePullup) || (t.envelope && state.apu != t.envelope->apu)) {
        if (plan.recovery) quarantine(state);
        return fail(stale);
    }
    apu_ = *state.apu;
    opened_ = fail(budget(0)).ok();
    return result_.status();
}

bool TransportCall::prepare(ProtocolPhase phase, std::optional<WireSpeed> nextSpeed,
                            std::uint32_t followingSlots) noexcept {
    request_.phase = phase;
    const auto speed = nextSpeed.value_or(speed_);
    const bool restore = speed == WireSpeed::Overdrive;
    if (!opened_ || finished_ || plan_.commands < followingSlots + (restore ? 2u : 1u))
        return fail(invalid).ok();
#if defined(OWE_OVERDRIVE_TRACE) || ONEWIRE_EEPROM_PROFILE_DS28E05
    // Only the explicit speed callback can switch or park without wire traffic.
    if (!nextSpeed && request_.envelope && speed_ != request_.envelope->speed)
        return fail(Status::Error(Err::UnsupportedProfile, "Controller speed outside line envelope")).ok();
#endif
    const auto start = port_->nowUs(port_->context);
    if (!checkpoint(Assist::Off).ok()) return false;
    const auto bound = port_->callbackUs;
    // The admitted command count bounds this sum. Recheck the whole
    // remaining triplet at each dispatch, including the direction slot.
    // A caller stall after preflight must not admit staging on a
    // one-row budget. Until dispatch, reserve every pending row, including
    // completion and verification. estimateJob bounded the sum at open.
    const bool editing = armIds_ && plan_.copy;
    const auto pending = plan_.copy ? (editing ? copiesLeft_ : 1u) * powerUs_ : 0u;
    const auto commands = editing ? plan_.commands - 1 : followingSlots;
#ifdef OWE_OVERDRIVE_TRACE
    // Include the complete exit reset and unlock even after a caller stall.
    const auto reserve = request_.envelope && !plan_.copy ? plan_.commands * bound :
                         commands * bound + exitTime(bound, speed, editing) + static_cast<std::uint32_t>(pending);
#else
    const auto reserve = commands * bound + exitTime(bound, speed, editing) + static_cast<std::uint32_t>(pending);
#endif
    if (!fail(budget(bound, reserve, start)).ok()) return false;
    --plan_.commands;
    return true;
}

Status TransportCall::command(Reply reply, std::size_t count, bool sampled, bool search,
                              std::optional<bool> lastWrite, const std::uint8_t* received) noexcept {
    dispatched_ = true;
    const auto kind = sampled ? Report::Sample : search ? Report::Search : Report::Plain;
    // Even a malformed reply can withdraw the source of an earlier row.
    if (losesSource(reply.status)) sourceLost_ = true;
    const auto report = checked(reply, request_.phase, count, kind, 0, &result_.index);
    fail(report);
    std::uint32_t minimum = count || sampled ? 1u : 0u;
    if (request_.envelope && minimum) {
        const auto& e = *request_.envelope;
        const bool reset = request_.phase == ProtocolPhase::Reset;
        // The backend owns release, even after abort. Lost evidence bars
        // unlock as well as dispatch until explicit recovery confirms idle.
        if (reply.idleNs < e.recoveryNs || (reset && reply.resetHighNs < e.resetHighNs)) {
            unsafe_ = true;
            fail(lineFault);
        }
        if (reset) {
            if (reply.beforeResetNs < e.beforeResetNs || !within(reply.resetLow, e.resetLow) ||
                !within(reply.presenceDelay, e.presenceDelay) ||
                !within(reply.presenceWidth, e.presenceWidth) ||
                (reply.presenceDelay && reply.presenceWidth &&
                 std::uint64_t{reply.presenceDelay->maxNs} + reply.presenceWidth->maxNs > e.presenceEndNs))
                fail(lineFault);
        }
        // A complete triplet ends in a write even when the backend lost
        // the samples. A one is the shortest possible direction slot.
        if (search && reply.count >= 3) lastWrite = !reply.bits || reply.bits->direction;
        auto lastLow = e.readLow.minNs;
        if (lastWrite) lastLow = *lastWrite ? e.writeOne.minNs : e.writeZero.minNs;
        // A sampled zero was still low at the sampling instant. Only a
        // successful exact block makes the final received byte usable.
        else if (count && report.ok() &&
                 (reply.sample == false || (received && !(received[count - 1] & 0x80u))))
            lastLow = e.readSample.minNs;
        minimum = std::max<std::uint32_t>(1, minimumWireUs(e, request_.phase, reply, count, lastLow));
    }
    const auto elapsed = clockStatus(minimum);
    if (!elapsed.ok() && request_.envelope && minimum) unsafe_ = true;
    fail(elapsed);
    checkpoint(Assist::Off);
    return fail(clockStatus());
}

Status TransportCall::reset(bool& present) noexcept {
    if (busy_) return busy;
    Guard guard(busy_);
    if (!prepare(ProtocolPhase::Reset)) return result_.status();
    const auto r = port_->reset(port_->context, request_);
    if (command(r, 0, true).ok()) present = *r.sample;
    return result_.status();
}

Status TransportCall::slot(bool read, bool& bit, std::uint32_t followingSlots, bool* completed) noexcept {
    if (!prepare(ProtocolPhase::Select, {}, followingSlots)) return result_.status();
    const auto r = read ? port_->readBit(port_->context, request_)
                        : port_->writeBit(port_->context, request_, bit);
    if (completed) *completed = r.count == 1;
    if (command(r, 1, read, false, read ? std::nullopt : std::optional<bool>{bit}).ok() && read)
        bit = *r.sample;
    return result_.status();
}

Status TransportCall::transferSlots(const std::uint8_t* tx, std::uint8_t* rx, std::size_t length) noexcept {
    Guard guard(busy_);
    if (length > plan_.commands / 8) return fail(invalid);
    auto left = static_cast<std::uint32_t>(length * 8);
    for (std::size_t i = 0; i < length; ++i) {
        std::uint8_t byte{};
        for (unsigned shift = 0; shift < 8; ++shift) {
            const auto mask = static_cast<std::uint8_t>(1u << shift);
            bool bit = tx && (tx[i] & mask);
            bool completed = false;
            const auto status = slot(rx != nullptr, bit, --left, &completed);
            // Count a completed eighth slot even if the closing owner check failed.
            if (completed && shift == 7) result_.addBytes(tx ? 1 : 0, rx ? 1 : 0);
            if (!status.ok()) {
                result_.phase = tx ? ProtocolPhase::Stage : ProtocolPhase::Read;
                result_.index = i;
                return status;
            }
            if (bit) byte |= mask;
        }
        if (rx) rx[i] = byte;
    }
    return Status::Ok();
}

Status TransportCall::readBit(bool& bit) noexcept {
    if (busy_) return busy;
    Guard guard(busy_);
    return slot(true, bit);
}

Status TransportCall::writeBit(bool bit) noexcept {
    if (busy_) return busy;
    Guard guard(busy_);
    return slot(false, bit);
}

Status TransportCall::block(ProtocolPhase phase, const std::uint8_t* tx, std::uint8_t* rx,
                           std::size_t length) noexcept {
    if (busy_) return busy;
    Guard guard(busy_);
    request_.phase = phase;
    if (!opened_ || finished_ || (!tx && !rx) || !length ||
        length > (tx ? port_->maxTxBytes : port_->maxRxBytes))
        return fail(invalid);
    if (!prepare(phase)) return result_.status();
    const auto reply = tx ? port_->writeBlock(port_->context, request_, tx, length)
                          : port_->readBlock(port_->context, request_, rx, length);
    result_.addBytes(tx ? reply.count : 0, rx ? reply.count : 0);
    std::optional<bool> lastWrite;
    if (request_.envelope && tx && reply.count)
        lastWrite = (tx[std::min(length, reply.count) - 1] & 0x80u) != 0;
    return command(reply, length, false, false, lastWrite, rx);
}

Status TransportCall::readBlock(std::uint8_t* bytes, std::size_t length) noexcept {
    return block(ProtocolPhase::Read, nullptr, bytes, length);
}

Status TransportCall::writeBlock(const std::uint8_t* bytes, std::size_t length) noexcept {
    return block(ProtocolPhase::Stage, bytes, nullptr, length);
}

Status TransportCall::triplet(bool preferred, Triplet& bits) noexcept {
    return searchBit(preferred, bits, false);
}

Status TransportCall::searchBit(bool preferred, Triplet& bits, bool requirePreferred) noexcept {
    if (busy_) return busy;
    Guard guard(busy_);
    request_.phase = ProtocolPhase::Select;
    if (!opened_ || finished_) return fail(invalid);
    Triplet observed{};
    const bool fast = port_->triplet;
    if (fast) {
        if (!prepare(ProtocolPhase::Select)) return result_.status();
        const auto r = port_->search(port_->context, request_, preferred);
        if (!command(r, 3, false, true).ok()) return result_.status();
        observed = *r.bits;
    } else {
        if (!slot(true, observed.first, 2).ok() || !slot(true, observed.complement, 1).ok())
            return result_.status();
    }
    const bool direction = observed.first || (!observed.complement && preferred);
    if (fast && direction != observed.direction) return fail(protocol);
    if (observed.first && observed.complement) return fail(Status::Error(Err::NoDevice, "No responders"));
    // Software can still stop before the third slot. A bridge already
    // sent the forced direction and must never be followed by a retry.
    if (requirePreferred && direction != preferred)
        return fail(Status::Error(Err::NoDevice, "Target branch missing"));
    observed.direction = direction;
    if (!fast && !slot(false, observed.direction).ok()) return result_.status();
    bits = observed;
    return Status::Ok();
}

Status TransportCall::setSpeed(WireSpeed speed) noexcept {
    if (busy_) return busy;
    Guard guard(busy_);
    request_.phase = ProtocolPhase::Select;
    if (!opened_ || finished_ || !port_->overdrive || speed > WireSpeed::Overdrive) return fail(invalid);
#if defined(OWE_OVERDRIVE_TRACE) || ONEWIRE_EEPROM_PROFILE_DS28E05
    // Parking the controller on a dedicated fast line emits no wire slots.
    const bool park = speed_ == WireSpeed::Overdrive && speed == WireSpeed::Standard &&
                      port_->envelope && port_->envelope->speed == WireSpeed::Overdrive;
    if (request_.envelope && !park && speed != request_.envelope->speed) return fail(invalid);
    if (request_.envelope && generation_ == UINT64_MAX) return fail(stale);
#else
    if (request_.envelope && speed != request_.envelope->speed) return fail(invalid);
#endif
    if (!prepare(ProtocolPhase::Select, speed)) return result_.status();
#if defined(OWE_OVERDRIVE_TRACE) || ONEWIRE_EEPROM_PROFILE_DS28E05
    // The simulated backend advances exactly once per verified change.
    // Cursors from either mode must expire, even on a round trip.
    if (request_.envelope && request_.envelope->speed == WireSpeed::Overdrive) ++generation_;
#ifdef OWE_OVERDRIVE_TRACE
    else if (request_.envelope) ++generation_;
#endif
#endif
    speed_ = speed;
    return command(port_->speed(port_->context, request_, speed), 0);
}

Status TransportCall::setApu(bool enabled) noexcept {
    if (busy_) return busy;
    Guard guard(busy_);
    request_.phase = ProtocolPhase::Select;
    if (!opened_ || finished_ || !port_->activePullup) return fail(invalid);
    if (request_.envelope && enabled != request_.envelope->apu) return fail(invalid);
    if (!prepare(ProtocolPhase::Select)) return result_.status();
    apu_ = enabled;
    return command(port_->apu(port_->context, request_, enabled), 0);
}

Status TransportCall::wait() noexcept {
    if (busy_) return busy;
    Guard guard(busy_);
    request_.phase = ProtocolPhase::None;
    if (!opened_ || finished_ || !plan_.waitUs) return fail(invalid);
    const auto duration = static_cast<std::uint32_t>(rounded(plan_.waitUs, port_->tickUs));
    const auto bound = port_->callbackUs;
    const auto reserve = exitTime(bound, speed_);
    const auto start = port_->nowUs(port_->context);
    if (!checkpoint(Assist::Off).ok() ||
        !fail(budget(bound + duration, reserve, start)).ok()) return result_.status();
    plan_.waitUs = 0;
    fail(checked(port_->wait(port_->context, request_, duration), request_.phase));
    fail(clockStatus(duration));
    checkpoint(Assist::Off);
    return fail(clockStatus());
}

// Mandatory cleanup is bounded by the backend even when the caller clock
// fails. Never use an expired budget as permission to interrupt power.
Status TransportCall::cleanup(Control callback, std::optional<std::uint32_t> trigger,
                              std::optional<std::uint32_t> unlockStart, bool badClock) noexcept {
    request_.phase = ProtocolPhase::Cleanup;
    const auto start = unlockStart ? *unlockStart : port_->nowUs(port_->context);
    fail(ownerStatus());
    const auto* circuit = request_.circuit;
    const auto error = circuit ? circuit->timerErrorUs : 0;
    const auto hold = trigger ? intervalUs_ - error : 0u;
    const auto time = budget(port_->callbackUs + (trigger ? releaseUs_ : 0u), 0, start);
    const auto r = callback(port_->context, request_);
    if (losesSource(r.status)) sourceLost_ = true;
    auto status = checked(r, request_.phase, 0, trigger ? Report::Release : Report::Plain, hold);
    const auto returned = clockStatus();
    if (circuit && !unlockStart && status.ok() && (!request_.armId || r.armId != request_.armId))
        status = protocol;
    if (trigger && status.ok()) {
        const auto sinceTrigger = lastUs_ - *trigger;
        if (sinceTrigger > horizon || r.heldUs > sinceTrigger) status = protocol;
        else if (!r.floorUs || *r.floorUs > *port_->supply->activationUs ||
                 (circuit->switched && (!*r.floorUs || *r.floorUs * 1000ULL < circuit->edge.minNs)) ||
                 r.heldUs > std::uint64_t{intervalUs_} + error ||
                 r.safeUs < std::uint64_t{r.heldUs} + recoveryUs(*port_) ||
                 r.safeUs > releaseUs_ || r.safeUs > sinceTrigger) status = power;
    }
    const auto state = port_->master(port_->context);
    const bool disputed = !trigger && !unlockStart && possibleTrigger(r, state.assist);
    if (disputed) effect_ = CopyState::Possible;
    if (status.ok() && (state.identity != request_.line.master || state.assist != Assist::Off ||
                        state.lease != (unlockStart ? nullptr : request_.lease) ||
                        (unlockStart ? state.reserved.has_value() : !matches(state.reserved, request_.line))))
        status = power;
    if (state.identity != request_.line.master ||
        (unlockStart ? state.generation != generation_ : !configured(state))) {
        fail(stale);
        if (!unlockStart) unsafe_ = true;
    }
    if (status.ok() && unsafe_) status = power;
    fail(ownerStatus());
    const auto elapsed = clockStatus();
    // A bad trigger clock bars reuse. Preserve a separate release failure.
    if (status.ok() && badClock) status = timeout;
    if (status.ok() && !time.ok()) status = time;
    if (status.ok() && !returned.ok()) status = returned;
    if (status.ok() && !elapsed.ok()) status = elapsed;
    if (!result_.cleanup || result_.cleanup->ok()) result_.cleanup = status;
    // Await a disputed disarm before latching the backend. A foreign
    // snapshot still bars this call from later unlocking the reservation.
    if (!disputed && !result_.cleanup->ok()) quarantine(state);
    return result_.status();
}

Status TransportCall::poweredBit(bool bit) noexcept {
    if (busy_) return busy;
    Guard guard(busy_);
    request_.phase = ProtocolPhase::Copy;
    if (!opened_ || finished_ || !plan_.copy || !copiesLeft_) return fail(invalid);
    if (speed_ != port_->supply->speed || (speed_ != WireSpeed::Standard && !plan_.commands))
        return fail(power);
    const auto bound = port_->callbackUs;
    const auto window = powerUs_;
    const auto remainingWork = armIds_ ? plan_.commands * bound +
        static_cast<std::uint32_t>(copiesLeft_ - 1) * window : 0u;
    const auto tail = window - 2 * bound + exitTime(bound, speed_, armIds_ != nullptr) + remainingWork;
    const auto start = port_->nowUs(port_->context);
    if (!checkpoint(Assist::Off).ok() || !fail(budget(bound, bound + tail, start)).ok())
        return result_.status();
    const auto need = *plan_.copy;
    --copiesLeft_;
    plan_.copy.reset();
    const auto admitted = [&]() {
        std::uint32_t duration{};
        const auto status = interval(*port_, need, duration, requiredRom_.has_value());
        if (!status.ok()) return fail(status);
        const auto& c = *port_->circuit;
        if (duration != intervalUs_ || releaseUs_ != c.releaseUs ||
            c.armUs != window - releaseUs_ - powerCallbacks * bound) return fail(power);
        return result_.status();
    };
    if (!admitted().ok()) return result_.status();
    auto dispatchStart = lastUs_;
    const auto finishPower = [&](std::optional<std::uint32_t> edge, std::uint32_t minimum = 1) {
        // A possible slot must advance the clock. A stalled or reversed
        // sample can credit time before the edge when the clock catches up.
        // Still drain power, but do not unlock on that evidence.
        const bool badClock = edge && (*edge - dispatchStart < minimum ||
                                       *edge - dispatchStart > horizon || lastUs_ - *edge > horizon);
        if (!edge) {
            cleanup(port_->disarm);
            if (effect_ == CopyState::Possible) edge = lastUs_;
        }
        if (edge) cleanup(port_->complete, edge, {}, badClock);
        request_.armId = 0;
        if (lastUs_ - start > window) fail(timeout);
        return result_.status();
    };
    const auto arm = port_->arm(port_->context, request_, bit, intervalUs_);
    fail(checked(arm, request_.phase));
    request_.armId = arm.armId;
    if (arm.status.ok() && !arm.armId) fail(protocol);
    if (armIds_ && arm.status.ok()) {
        // A repeated ticket could make an earlier release look current.
        // Latch the fault before dispatch, then use the normal disarm path.
        constexpr auto bytes = sizeof arm.armId;
        for (std::size_t i = 0; i < armCount_; ++i)
            if (!std::memcmp(armIds_ + i * bytes, &arm.armId, bytes)) fail(protocol);
        std::memcpy(armIds_ + armCount_ * bytes, &arm.armId, bytes);
        ++armCount_;
    }
    fail(clockStatus());
    const auto armReturn = lastUs_;
    MasterState armed{};
    checkpoint(Assist::Armed, &armed);
    fail(clockStatus());
    if (possibleTrigger(arm, armed.assist)) {
        // Contradictory arm evidence may itself imply a trigger.
        unsafe_ = true;
        effect_ = CopyState::Possible;
        fail(protocol);
        return finishPower(armReturn);
    }
    const auto sameArm = [&](const MasterState& state) {
        return state.identity == request_.line.master && configured(state) &&
               state.lease == request_.lease && state.assist == Assist::Armed &&
               matches(state.reserved, request_.line);
    };
    if (!sameArm(armed)) {
        if (arm.status.ok() || arm.armId || armed.assist != Assist::Off) quarantine(armed);
        return fail(power);
    }
    if (!admitted().ok() || !fail(budget(bound, tail)).ok()) return finishPower({});
    // The final slot, disputed disarm and autonomous completion need the
    // rest of the power window, regardless of unused ordinary commands.
    if (lastUs_ - start > bound) {
        fail(timeout);
        return finishPower({});
    }

    effect_ = CopyState::Possible;
    completing_ = armIds_ != nullptr;
    dispatchStart = lastUs_;
    const auto reply = port_->finalSlot(port_->context, request_);
    bool unsent = false;
    fail(checked(reply, request_.phase, 1, Report::Trigger, 0, &result_.index, &unsent, &sent_));
    if (reply.armId != request_.armId) {
        unsent = sent_ = false;
        fail(protocol);
    }
    std::uint32_t minimum = 1;
    if (request_.envelope) {
        // The effective receiver low includes the rise after release.
        // A callback may return at release, before that edge.
        const auto low = bit ? request_.envelope->writeOne : request_.envelope->writeZero;
        const auto rise = request_.circuit->edge.maxNs;
        if (low.minNs > rise)
            minimum = static_cast<std::uint32_t>((low.minNs - rise + 999ULL) / 1000);
    }
    // Only an undisputed refusal can dispense with the low time.
    // finishPower checks the full minimum if the snapshot disagrees.
    fail(clockStatus(unsent ? 1u : minimum));
    // The master may release as late as callback return. Never credit
    // time spent issuing the slot towards the mandatory interval.
    const auto latestEdge = lastUs_;
    MasterState after{};
    checkpoint(unsent ? Assist::Armed : Assist::Active, &after);
    fail(clockStatus());
    // Only positive evidence of non-dispatch AND the same unused arm
    // allow disarm, even on timeout. A lost or contradictory report must drain.
    const bool pending = sameArm(after);
    if (unsent && pending) {
        effect_ = CopyState::Unsent;
        return finishPower({});
    }
    // A lost reply can leave the original arm pending. A confirmed
    // slot requires Active on the original route. Drain in either case.
    if (!configured(after) || (after.assist != Assist::Active && (sent_ || !pending)))
        unsafe_ = true;
    return finishPower(latestEdge, minimum);
}

Transfer TransportCall::finish() noexcept {
    if (busy_) return {busy};
    if (finished_) return result_;
    Guard guard(busy_);
    finished_ = true;
    if (!port_) fail(invalid);
#ifdef OWE_OVERDRIVE_TRACE
    // "Assist off" during recovery does not prove a wire reset. Even a
    // borrowed route that fails setup after recover must stay interlocked.
    if (request_.envelope && plan_.recovery && dispatched_ && (acquired_ || plan_.borrowed) &&
        !result_.status().ok()) unsafe_ = true;
#endif
    if (!opened_ && !acquired_) {
        // Admission and borrowed setup can encounter an unexplained
        // hold without owning an unlock.
        if (unsafe_) quarantine(port_->master(port_->context));
        return result_;
    }
    request_.phase = ProtocolPhase::Cleanup;
    const auto start = port_->nowUs(port_->context);
    fail(ownerStatus());
    const auto state = port_->master(port_->context);
    if (state.generation != generation_ || (opened_ && !configured(state))) fail(stale);
    const bool wrongSpeed = state.speed != WireSpeed::Standard;
    if (unsafe_ || wrongSpeed || state.identity != request_.line.master || state.lease != request_.lease ||
        !matches(state.reserved, request_.line) || state.assist != Assist::Off) {
        sourceLost_ = true;
        if (!result_.cleanup || result_.cleanup->ok()) result_.cleanup = wrongSpeed ? stale : power;
        quarantine(state);
    } else if (acquired_) {
        cleanup(port_->unlock, {}, start);
    } else {
        fail(budget(0, 0, start));
    }
    // Include the final cleanup callback and clock sample in the observation.
    fail(Status::Ok());
    return result_;
}

} // namespace onewireeeprom
