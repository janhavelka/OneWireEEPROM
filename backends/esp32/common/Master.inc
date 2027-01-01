// SPDX-License-Identifier: MIT
#include "OneWireIdf.h"

#include <algorithm>

namespace onewireeeprom::idf {
namespace {
constexpr auto stale = Status::Error(Err::StaleBinding, "Retired GPIO route");
constexpr auto busy = Status::Error(Err::Busy, "GPIO master reserved");
constexpr auto timeout = Status::Error(Err::Timeout, "GPIO callback budget");
constexpr auto fault = Status::Error(Err::LineFault, "GPIO timing or idle");
constexpr auto invalid = Status::Error(Err::InvalidArgument, "Invalid board contract");
constexpr auto power = Status::Error(Err::PowerUnavailable, "Missing independent cutoff or idle evidence");
constexpr std::uint32_t callbackUs = 1500;

std::uint32_t budget(const Dispatch& d) {
    return std::min(d.remainingUs, d.limitUs);
}
} // namespace

Status Master::begin(const Board& board, Platform platform) {
    if (active_ || cleanup_ || state_.lease) return busy;
    if (!board.owner || !board.clock || !platform.begin || !platform.end || !platform.pulse ||
        board.data < 0 || board.detect < -1 || board.data == board.detect ||
        (board.detect >= 0 && !platform.detect) || !board.errorNs || board.errorNs > 1000 ||
        !board.riseNs || board.riseNs > 1000 || board.recoveryNs < 5000 || board.recoveryNs > 8000 ||
        !board.configuration || !board.envelopeId || !state_.generation) return invalid;
    const auto error = board.errorNs;
    const auto window = [error](std::uint32_t ns) { return TimingWindow{ns - error, ns + error}; };
    const Line line{this, 0, board.configuration};
    envelope_ = {line, board.envelopeId, WireSpeed::Standard, false, 1, board.startupUs,
                 board.riseNs, board.recoveryNs, 10000, 480000, false, window(520000),
                 {15000,60000}, {60000,285000}, window(70000), window(65000), window(7000),
                 window(7000), window(12000), window(85000), 300000};
    for (std::size_t i = 0; const auto* part = compiledPart(i); ++i) {
#if ONEWIRE_EEPROM_PROFILE_DS28E05
        // A dedicated fast line cannot participate on this standard GPIO bus.
        if (part->mode != envelope_.speed) continue;
#endif
        for (std::size_t j = 0; j < part->count; ++j) {
            // This GPIO board contract cannot declare an SDQ population.
            // A TI target still fails fitsProfile at driver admission.
            if (part->variants[j].manufacturer == Manufacturer::TexasInstruments) continue;
            // A compiled profile requiring slower slots cannot join this
            // fixed-rate board. Driver admission checks the same floor.
            if (part->variants[j].minimumSlotNs > envelope_.slot.minNs) continue;
            if (!fitsProfile(part->variants[j], envelope_)) return fault;
        }
    }
    if (board.bypass) {
        const auto& sw = *board.bypass;
        if (!platform.supportsBypass || sw.pin < 0 || sw.pin == board.data || sw.pin == board.detect ||
            !sw.safe || !sw.reserve || !sw.cancel || !sw.trigger || !sw.drain ||
            sw.circuit.sourceMinMv > 3300 || sw.circuit.sourceMaxMv < 3300 ||
            sw.circuit.handoffLimitUs() || !sw.circuit.armUs || !sw.circuit.releaseUs ||
            !sw.circuit.switched || !sw.circuit.guaranteed || sw.circuit.line.master != this ||
            sw.circuit.line.channel || sw.circuit.line.configuration != board.configuration ||
            sw.circuit.envelopeId != board.envelopeId || !sw.safe(board.context)) return power;
    }
    const auto started = platform.begin(board);
    if (!started.ok()) {
        if (started.is(Err::Transport) && started.detail == Platform::cleanupRequired) {
            board_ = board;
            platform_ = platform;
            cleanup_ = true;
        }
        return started;
    }
    board_ = board;
    platform_ = platform;
    active_ = true;
    state_ = {this, state_.generation, nullptr, line, WireSpeed::Standard, false, Assist::Off};
    port_ = {line, this, board.context, board.owner, snapshot, now, 1, callbackUs, 0,
             acquire, unlock, quarantine, recover, reset, read, write, wait};
    port_.envelope = &envelope_;
    if (board.bypass) {
        port_.switched = port_.autonomous = true;
        port_.supply = board.bypass->supply;
        port_.circuit = &board.bypass->circuit;
        port_.arm = arm;
        port_.disarm = disarm;
        port_.finalSlot = finalSlot;
        port_.complete = complete;
    }
    return Status::Ok();
}

Status Master::end() {
    if (cleanup_) {
        const auto closed = platform_.end(board_);
        if (closed.ok()) cleanup_ = false;
        return closed;
    }
    if (!active_) return stale;
    if (state_.lease || state_.assist != Assist::Off) return busy;
    if (board_.bypass && !board_.bypass->safe(board_.context)) return power;
    const auto closed = platform_.end(board_);
    if (!closed.ok()) return closed;
    active_ = false;
    state_.invalidate();
    port_ = {};
    return Status::Ok();
}

Status Master::connector(std::optional<bool>& present) const {
    present.reset();
    if (!active_) return stale;
    if (board_.detect < 0) return Status::Ok();
    const auto level = platform_.detect(board_);
    if (!level) return Status::Error(Err::Transport, "Connector hint unavailable");
    present = *level == board_.detectHigh;
    return Status::Ok();
}

MasterState Master::snapshot(void* context) { return self(context).state_; }
std::uint32_t Master::now(void* context) { const auto& b = self(context).board_; return b.clock(b.context); }
void Master::quarantine(void* context) { self(context).state_.assist = Assist::Uncertain; }

bool Master::route(const Dispatch& d) const {
    return active_ && d.line.master == this && !d.line.channel &&
           d.line.configuration == board_.configuration && d.lease;
}

bool Master::owns(const Dispatch& d) const {
    return route(d) && state_.lease == d.lease;
}

Reply Master::acquire(void* context, const Dispatch& d) {
    auto& m = self(context);
    if (!m.route(d)) return {stale, d.phase};
    if (budget(d) < 10) return {timeout, d.phase};
    if (m.state_.lease) return {busy, d.phase};
    m.state_.lease = d.lease;
    m.state_.reserved = d.line;
    return {Status::Ok(), d.phase};
}

Reply Master::unlock(void* context, const Dispatch& d) {
    auto& m = self(context);
    if (!m.owns(d)) return {stale, d.phase};
    if (m.state_.assist != Assist::Off) return {busy, d.phase};
    m.state_.lease = nullptr;
    m.state_.reserved.reset();
    return {Status::Ok(), d.phase};
}

Reply Master::pulse(const Dispatch& d, Pulse kind) {
    if (!owns(d) || d.envelope != &envelope_) return {stale, d.phase};
    const bool resetSlot = kind == Pulse::Reset;
    const bool idle = kind == Pulse::Idle;
    if (state_.assist != Assist::Off && !(idle && state_.assist == Assist::Uncertain))
        return {busy, d.phase};
    const auto required = resetSlot ? resetBudgetUs : 150u;
    if (budget(d) < required) return {timeout, d.phase};
    const auto start = now(this);
    if (board_.bypass && !board_.bypass->safe(board_.context)) {
        quarantine(this);
        return {power, d.phase};
    }
    if (now(this) - start > budget(d) - required) return {timeout, d.phase};
    const auto observed = platform_.pulse(board_, kind);
    Reply r{Status::Ok(), d.phase};
    if (!observed.idle || !observed.timely) {
        quarantine(this);
        return {fault, d.phase};
    }
    if (idle) state_.assist = Assist::Off;
    else {
        r.idleNs = envelope_.recoveryNs;
        if (resetSlot) {
            r.beforeResetNs = envelope_.beforeResetNs;
            r.resetHighNs = envelope_.resetHighNs;
        } else r.count = 1;
    }
    if (now(this) - start > budget(d)) r.status = timeout;
    else if (resetSlot || kind == Pulse::Read) r.sample = resetSlot ? !observed.sample : observed.sample;
    return r;
}

Reply Master::recover(void* c, const Dispatch& d) { return self(c).pulse(d, Pulse::Idle); }
Reply Master::reset(void* c, const Dispatch& d) { return self(c).pulse(d, Pulse::Reset); }
Reply Master::read(void* c, const Dispatch& d) { return self(c).pulse(d, Pulse::Read); }
Reply Master::write(void* c, const Dispatch& d, bool bit) {
    return self(c).pulse(d, bit ? Pulse::One : Pulse::Zero);
}

Reply Master::wait(void* c, const Dispatch& d, std::uint32_t us) {
    auto& m = self(c);
    if (!m.owns(d) || m.state_.assist != Assist::Off) return {stale, d.phase};
    if (budget(d) <= us || budget(d) - us < 10) return {timeout, d.phase};
    const auto start = now(c);
    // Bound a stopped owner clock as well. A healthy clock advances by
    // at least one microsecond in 1024 successive clock observations.
    auto previous = start;
    unsigned stationary{};
    for (;;) {
        const auto current = now(c);
        if (current - start > budget(d)) return {timeout, d.phase};
        if (current - start > us) return {Status::Ok(), d.phase};
        if (current == previous) {
            if (++stationary == 1024) return {timeout, d.phase};
        } else stationary = 0;
        previous = current;
    }
}

Reply Master::arm(void* c, const Dispatch& d, bool bit, std::uint32_t us) {
    auto& m = self(c);
    const auto* sw = m.board_.bypass;
    if (!m.owns(d) || !sw || d.circuit != &sw->circuit || d.envelope != &m.envelope_ ||
        m.state_.assist != Assist::Off || m.ticket_ == UINT64_MAX ||
        !us || us > sw->supply.capacityUs || !budget(d) || !sw->safe(m.board_.context))
        return {power, d.phase};
    m.armedAt_ = now(c);
    const auto status = sw->reserve(m.board_.context, ++m.ticket_, bit, us);
    Reply result{status, d.phase};
    if (status.ok()) {
        m.state_.assist = Assist::Armed;
        result.armId = m.ticket_;
    } else if (!sw->safe(m.board_.context)) {
        quarantine(c);
        result.armId = m.ticket_;
    }
    return result;
}

Reply Master::disarm(void* c, const Dispatch& d) {
    auto& m = self(c);
    if (!m.owns(d) || m.state_.assist != Assist::Armed || d.armId != m.ticket_) return {stale, d.phase};
    const auto& sw = *m.board_.bypass;
    Reply result{sw.cancel(m.board_.context, m.ticket_), d.phase};
    result.armId = m.ticket_;
    if (result.status.ok() && sw.safe(m.board_.context)) m.state_.assist = Assist::Off;
    else {
        if (result.status.ok()) result.status = power;
        quarantine(c);
    }
    return result;
}

Reply Master::finalSlot(void* c, const Dispatch& d) {
    auto& m = self(c);
    if (!m.owns(d) || m.state_.assist != Assist::Armed || d.armId != m.ticket_) return {stale, d.phase};
    const auto& sw = *m.board_.bypass;
    Reply result{timeout, d.phase};
    result.armId = m.ticket_;
    if (budget(d) < 150 || now(c) - m.armedAt_ >= sw.circuit.armUs) return result;
    // Even a lost response may have started the hardware sequencer.
    m.state_.assist = Assist::Active;
    result.status = sw.trigger(m.board_.context, m.ticket_);
    result.copy = CopyState::Possible;
    if (result.status.ok()) result.count = 1;
    return result;
}

Reply Master::complete(void* c, const Dispatch& d) {
    auto& m = self(c);
    if (!m.owns(d) || !d.armId || d.armId != m.ticket_ || m.state_.assist == Assist::Off)
        return {stale, d.phase};
    const auto& sw = *m.board_.bypass;
    auto result = sw.drain(m.board_.context, m.ticket_);
    if (result.armId == m.ticket_ && result.status.ok() && sw.safe(m.board_.context))
        m.state_.assist = Assist::Off;
    else {
        if (result.status.ok()) result.status = power;
        quarantine(c);
    }
    return result;
}

} // namespace onewireeeprom::idf
