// SPDX-License-Identifier: MIT
#include "Transition.h"

#include <algorithm>

namespace onewireeeprom {
namespace {
constexpr auto unsupported = Status::Error(Err::UnsupportedProfile, "Overdrive route unavailable");
constexpr auto stale = Status::Error(Err::StaleBinding, "Overdrive record changed");
constexpr auto absent = Status::Error(Err::NoDevice, "No transition presence");
constexpr auto fast = WireSpeed::Overdrive;
constexpr auto normal = WireSpeed::Standard;
} // namespace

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

Status planTransition(const Transport& port, const OverdriveRequest& request, bool borrowed,
                      TransportPlan& plan, TransportBounds& bounds) noexcept {
    const auto& line = request.line;
    const bool dual = line.capability == Capability::Dual;
    const bool recovery = request.entry == Entry::Recover;
    if ((!dual && line.capability != Capability::FastOnly) || !line.population ||
        dual != bool(line.standard) || !port.overdrive || !port.speed ||
        line.fast.speed != fast || (dual && line.standard->speed != normal)) return unsupported;
    if (port.envelope != line.initial() || line.fast.id != port.envelope->id ||
        line.fast.apu != port.envelope->apu) return stale;
    if (!recovery) {
        if (dual ? request.entry != Entry::Match && request.entry != Entry::Skip
                 : request.entry != Entry::Direct) return unsupported;
        if (request.entry == Entry::Skip && line.population > 1 && !request.broadcastApproved)
            return Status::Error(Err::Protected, "Shared overdrive broadcast refused");
        if (request.target != line.approvedTarget) return unsupported;
        if (!romCrcValid(request.target) || !familyCode(request.target))
            return Status::Error(Err::Crc, "Invalid transition ROM");
    }

    TransportPlan work{};
    work.borrowed = borrowed;
    work.recovery = recovery;
    if (recovery) {
        work.commands = dual ? 1u : 3u; // Reset alone, or switch, reset and park.
    } else {
        const auto search = searchPlan(port, 1, borrowed, work);
        if (!search.ok()) return search;
        const auto frame = [&](std::uint32_t bytes) { return port.maxTxBytes >= bytes ? 1u : bytes * 8; };
        // One targeted search, reset + full Match and both controller changes.
        work.commands += 1 + frame(9) + 2;
        if (dual) {
            work.commands += 2 + frame(1); // Initial reset, opcode and standard exit reset.
            if (request.entry == Entry::Match) work.commands += frame(8);
        }
    }
    // Same callback caps and owner record, independently checked waveforms.
    auto active = port;
    active.envelope = &line.fast;
    TransportBounds checked{};
    const auto status = estimate(active, work, checked);
    if (!status.ok()) return status;
    const auto initial = estimate(port, work, bounds);
    if (initial.ok()) plan = work;
    return initial;
}

// A closed ROM-only operation. No entry point inside a staged sequence,
// no memory callback, no selection or authority escapes the reservation.
Transfer Session::transition(Bus& bus, BusRequest job, const OverdriveRequest& request) noexcept {
    if (started_) return {Status::Error(Err::Busy, "Transition needs a fresh session")};
    const auto* port = transport(job.binding);
    if (!port || job.binding.bus != &bus) return {stale};
    TransportPlan plan{};
    TransportBounds bounds{};
    auto status = planTransition(*port, request, job.lease.has_value(), plan, bounds);
    if (!status.ok()) return {status};
    const auto target = plan.recovery ? std::optional<RomId>{} : request.target;
    transitionOnly = true;
    status = openSession(bus, job, plan, target);
    if (!status.ok()) return finishSession(status);

    const auto& line = request.line;
    const bool dual = line.standard.has_value();
    const auto change = [&](WireSpeed mode) {
        invalidateSelection();
        speed_.reset();
        present_ = false;
        call.request_.envelope = mode == fast ? &line.fast : line.initial();
        return call.setSpeed(mode);
    };
    bool present{};
    if (dual) {
        status = resetLine(present, normal);
        if (status.ok() && !plan.recovery && !present) return finishSession(absent);
        if (status.ok() && !plan.recovery) {
            // DS2431 Rev 16 p.16, DS24B33 Rev 6 pp.15-18. This full
            // standard reset also retires any previously fast peer.
            const std::uint8_t opcode = request.entry == Entry::Match ? 0x69 : 0x3c;
            status = sendRomFrame(&opcode, 1);
        }
    }
    if (status.ok() && !(plan.recovery && dual)) {
        status = change(fast);
        if (status.ok() && request.entry == Entry::Match) {
            // The remaining 64 bits belong to the same command. They
            // need fast timing with no intervening reset or probe.
            speed_ = fast;
            present_ = true;
            status = sendRomFrame(request.target.data(), request.target.size());
        }
        if (status.ok() && plan.recovery) status = resetLine(present, fast);
        if (status.ok() && !plan.recovery) {
            // Also mandatory after Skip. A broadcast never authorizes
            // memory access. Search and Match each supply a fast reset.
            Selection selection{};
            status = checkTarget(request.target);
            if (status.ok()) status = selectRom(request.target, selection);
            if (status.ok() && !selected(selection)) status = stale;
        }
        if (status.ok()) status = change(normal);
        if (status.ok() && dual) {
            status = resetLine(present, normal);
            if (status.ok() && !present) return finishSession(absent);
        }
    }
    // A speed callback alone cannot establish the state of the wire.
    // Latch the existing interlock even if the controller says Standard.
    // Recovery needs explicit owner admission and the retained key.
    if (!status.ok()) call.unsafe_ = true;
    return finishSession(status);
}

} // namespace onewireeeprom
