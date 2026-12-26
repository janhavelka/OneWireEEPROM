// SPDX-License-Identifier: MIT
#include "FakeBus.h"

#include <algorithm>
#include <iterator>

namespace onewireeeprom::test {
namespace {
constexpr auto busy = Status::Error(Err::Busy, "Resource occupied");
constexpr auto unsafe = Status::Error(Err::PowerUnavailable, "Assist interlock");
constexpr auto failed = Status::Error(Err::Transport, "Injected failure", -7);
constexpr auto invalid = Status::Error(Err::InvalidArgument, "Invalid dispatch");
constexpr auto stale = Status::Error(Err::StaleBinding, "Unverified route");
constexpr auto shorted = Status::Error(Err::LineFault, "Shorted line");

// Independently check the callback table in docs/architecture.md.
ProtocolPhase phaseFor(Op op) {
    switch (op) {
    case Op::Reset: return ProtocolPhase::Reset;
    case Op::Read: return ProtocolPhase::Read;
    case Op::Write: return ProtocolPhase::Stage;
    case Op::Wait: return ProtocolPhase::None;
    case Op::Arm:
    case Op::Final: return ProtocolPhase::Copy;
    case Op::Complete:
    case Op::Disarm:
    case Op::Unlock:
    case Op::Quarantine: return ProtocolPhase::Cleanup;
    default: return ProtocolPhase::Select;
    }
}

bool romBit(const Responder& device) {
    return (device.rom[device.position / 8] & (1u << (device.position % 8))) != 0;
}

void idleIfUnmatched(Wire& wire) {
    if (wire.mode != Wire::Mode::Match && wire.mode != Wire::Mode::Selected) return;
    for (const auto& device : wire.devices)
        if (device.present && device.participating) return;
    wire.mode = Wire::Mode::Idle;
}

bool matches(const std::optional<Line>& actual, const Line& line) {
    return actual && actual->master == line.master && actual->channel == line.channel &&
           actual->configuration == line.configuration;
}

// Timed callbacks finish with the GPIO released. Model the interval
// independently of the caller clock and of the upstream reservation.
std::uint64_t wireTime(Event& e, const Wire& wire, const LineEnvelope& line) {
    const bool reset = e.op == Op::Reset;
    const bool early = e.fault == Fault::EarlyReturn;
    const auto tick = line.tickUs * 1000ULL;
    const auto idle = early && !reset ? 0u : line.recoveryNs;
    if (!wire.shorted && e.fault != Fault::LostRelease) e.reply.idleNs = idle;
    if (reset) {
        const auto low = wire.resetPulse.value_or(line.resetLow);
        const auto high = line.resetHighNs - (early ? std::min<std::uint64_t>(tick, line.resetHighNs) : 0);
        e.reply.resetHighNs = static_cast<std::uint32_t>(high);
        e.reply.beforeResetNs = line.beforeResetNs - (e.fault == Fault::ShortRecovery ? 1u : 0u);
        if (wire.measurePulses && e.fault != Fault::Fail && !wire.shorted) e.reply.resetLow = low;
        // Include rise from the end of presence to the start of final idle.
        const auto ns = std::uint64_t{line.beforeResetNs} + low.maxNs + high + line.riseNs;
        return (ns + 999) / 1000;
    }
    const auto slots = e.op == Op::Triplet ? 3ULL :
                       e.op == Op::Read || e.op == Op::Write ? e.requested * 8ULL : 1ULL;
    return (slots * line.slot.maxNs + 999) / 1000;
}
} // namespace

void Wire::clear() {
    mode = Mode::Idle;
    command = slots = 0;
    for (auto& device : devices) {
        device.participating = false;
        device.position = 0;
    }
}

bool Wire::reset() {
    clear();
    mode = Mode::Command;
    bool presence = false;
    for (auto& device : devices) {
        device.participating = device.present;
        presence |= device.present;
    }
    return presence;
}

// Each device pulls low independently. No discrepancy stack or ROM enumeration.
bool Wire::slot(bool released) {
    bool high = released;
    if (mode == Mode::ReadRom || (mode == Mode::Search && slots < 2)) {
        for (auto& device : devices) {
            if (!device.present || !device.participating || device.position >= 64) continue;
            const bool bit = romBit(device);
            high &= mode == Mode::Search && slots == 1 ? !bit : bit;
            if (mode == Mode::ReadRom) ++device.position;
        }
        if (mode == Mode::Search) {
            ++slots;
            if (samplesLow) return false;
        }
        return high;
    }
    if (mode == Mode::Command) {
        if (released) command |= 1u << slots;
        if (++slots == 8) {
            switch (command) {
            case 0x33: mode = Mode::ReadRom; break;
            case 0x55: mode = Mode::Match; break;
            case 0xf0: mode = Mode::Search; break;
            default: mode = Mode::Idle; break;
            }
            slots = 0;
        }
    } else if (mode == Mode::Match || (mode == Mode::Search && slots == 2)) {
        // DS2431 Rev 16 p.14 and DS24B33 Rev 6 p.16, Fig. 9a.
        // Match has the same 64 decisions as Search without the read pairs.
        slots = 0;
        for (auto& device : devices) {
            if (!device.present || !device.participating || device.position >= 64) continue;
            device.participating = romBit(device) == released;
            if (++device.position == 64 && device.participating) mode = Mode::Selected;
        }
        idleIfUnmatched(*this);
    }
    return high;
}

void Trace::append(Event e) {
    e.sequence = total++;
    if (size < capacity && size < events.size()) events[size++] = e;
}

Difference Trace::compare(std::initializer_list<Op> calls) const {
    if (size != total) return Difference::Truncated;
    std::size_t i = 0;
    for (auto op : calls) {
        if (i == size) return op == Op::Unlock ? Difference::MissingRelease : Difference::MissingCall;
        if (events[i].sequence != i) return Difference::Gap;
        if (events[i].op != op) return size > calls.size() ? Difference::ExtraCall : Difference::Order;
        ++i;
    }
    return i == size ? Difference::Match : Difference::ExtraCall;
}

Difference Trace::bit(std::size_t i, bool expected) const {
    if (size != total) return Difference::Truncated;
    if (i >= size) return Difference::MissingCall;
    const auto& e = events[i];
    if (e.sequence != i) return Difference::Gap;
    if (e.op != Op::WriteBit || e.transferred != 1) return Difference::Order;
    return e.data[0] == expected ? Difference::Match : Difference::Bit;
}

FakeBus::FakeBus(Time& time, Upstream& upstream, Power power)
    : time_(time), upstream_(upstream), power_(power) {}

FakeBus::Context& FakeBus::get(void* p) {
    return *static_cast<Context*>(p);
}

Transport FakeBus::port(std::uint32_t channel) {
    Transport t{};
    if (channel >= 2) return t;
    t.context = t.ownerContext = &contexts_[channel];
    t.line = {this, channel, wires[channel].owner.configuration};
    t.tickUs = 1;
    t.callbackUs = 5;
    t.upstreamUs = 4;
    t.owner = [](void* p) {
        auto& c = get(p);
        ++c.bus.trace.owners;
        return c.bus.wires[c.channel].owner;
    };
    t.master = [](void* p) {
        auto& bus = get(p).bus;
        ++bus.trace.snapshots;
        return bus.state_;
    };
    t.nowUs = [](void* p) {
        auto& bus = get(p).bus;
        ++bus.trace.clocks;
        return bus.time_.caller;
    };
    t.quarantine = [](void* p) {
        auto& c = get(p);
        auto& bus = c.bus;
        Event e{};
        e.op = Op::Quarantine;
        e.channel = c.channel;
        e.mode = bus.wires[c.channel].mode;
        e.start = e.end = bus.time_.us;
        e.leaseBefore = e.leaseAfter = bus.state_.lease;
        e.before = bus.state_.assist;
        e.after = bus.state_.assist = Assist::Uncertain;
        e.speed = bus.state_.speed;
        e.apu = bus.state_.apu;
        e.reply = {Status::Ok(), ProtocolPhase::Cleanup};
        bus.trace.append(e);
    };
    t.acquire = [](void* p, const Dispatch& d) { return invoke(p, d, Op::Acquire); };
    t.unlock = [](void* p, const Dispatch& d) { return invoke(p, d, Op::Unlock); };
    t.select = [](void* p, const Dispatch& d) { return invoke(p, d, Op::Select); };
    t.recover = [](void* p, const Dispatch& d) { return invoke(p, d, Op::Recover); };
    t.reset = [](void* p, const Dispatch& d) { return invoke(p, d, Op::Reset); };
    t.readBit = [](void* p, const Dispatch& d) { return invoke(p, d, Op::ReadBit); };
    t.writeBit = [](void* p, const Dispatch& d, bool b) { return invoke(p, d, Op::WriteBit, b); };
    t.wait = [](void* p, const Dispatch& d, std::uint32_t us) { return invoke(p, d, Op::Wait, false, us); };
    t.maxTxBytes = t.maxRxBytes = Event::block;
    t.writeBlock = [](void* p, const Dispatch& d, const std::uint8_t* src, std::size_t n) {
        return invoke(p, d, Op::Write, false, 0, src, nullptr, n);
    };
    t.readBlock = [](void* p, const Dispatch& d, std::uint8_t* dst, std::size_t n) {
        return invoke(p, d, Op::Read, false, 0, nullptr, dst, n);
    };
    t.shared = t.triplet = t.overdrive = t.activePullup = true;
    t.search = [](void* p, const Dispatch& d, bool b) { return invoke(p, d, Op::Triplet, b); };
    t.speed = [](void* p, const Dispatch& d, WireSpeed speed) {
        return invoke(p, d, Op::Speed, speed == WireSpeed::Overdrive);
    };
    t.apu = [](void* p, const Dispatch& d, bool on) { return invoke(p, d, Op::Apu, on); };
    if (power_ == Power::ExternalCutoff) {
        t.switched = t.autonomous = true;
        t.supply = CopySupply{800, 2800, 5250, 5, 10005};
        t.arm = [](void* p, const Dispatch& d, bool b, std::uint32_t us) {
            return invoke(p, d, Op::Arm, b, us);
        };
        t.disarm = [](void* p, const Dispatch& d) { return invoke(p, d, Op::Disarm); };
        t.finalSlot = [](void* p, const Dispatch& d) { return invoke(p, d, Op::Final); };
        t.complete = [](void* p, const Dispatch& d) { return invoke(p, d, Op::Complete); };
    }
    return t;
}

bool FakeBus::powered() const {
    // Measure elapsed time from the edge even when the cutoff wraps.
    const auto edge = cutoff_ - interval_;
    return triggered_ && time_.us - edge < interval_;
}

void FakeBus::invalidate() {
    state_.invalidate();
    for (auto& wire : wires) wire.clear();
    status_ = {};
}

Reply FakeBus::invoke(void* p, const Dispatch& d, Op op, bool argument, std::uint32_t duration,
                      const std::uint8_t* tx, std::uint8_t* rx, std::size_t length) {
    auto& c = get(p);
    auto& bus = c.bus;
    auto& wire = bus.wires[c.channel];
    auto& state = bus.state_;
    Event e{};
    e.op = op;
    e.channel = c.channel;
    e.argument = argument;
    e.duration = duration;
    if (op == Op::Arm) e.unit = wire.unit;
    if (op == Op::Final || op == Op::Complete || op == Op::Disarm) e.unit = bus.unit_;
    e.requested = length;
    e.shorted = wire.shorted;
    e.start = bus.time_.us;
    e.leaseBefore = state.lease;
    e.before = state.assist;
    e.reply.phase = d.phase;
    for (const auto& fault : bus.faults) {
        if (fault.event == bus.trace.total && fault.fault != Fault::None) {
            e.fault = fault.fault;
            e.faultIndex = fault.index;
            break;
        }
    }
    if (e.fault == Fault::Remove && e.faultIndex < std::size(wire.devices)) {
        auto& device = wire.devices[e.faultIndex];
        device.present = device.participating = false;
        idleIfUnmatched(wire);
    }
    e.reply.status = bus.execute(e, d, tx, rx);
    e.reply.count = e.transferred;
    if (e.fault == Fault::Excess) ++e.reply.count; // Lie only in the report.
    switch (e.fault) {
    case Fault::Cancel: wire.owner.cancelled = true; break;
    case Fault::Replace: ++wire.owner.connection; break;
    case Fault::Configure: ++wire.owner.configuration; break;
    case Fault::Revoke: wire.owner.authorized = false; break;
    case Fault::WithdrawAssurance: wire.owner.exclusiveRom.reset(); break;
    case Fault::BridgeReset: bus.invalidate(); break;
    case Fault::WrongChannel:
        if (op != Op::Select && state.route) state.route->channel = 1u - e.channel;
        break;
    case Fault::WrongDirection:
        if (e.reply.bits) e.reply.bits->direction = !e.reply.bits->direction;
        break;
    case Fault::BackendFull:
        e.reply.status = Status::Error(Err::BufferTooSmall, "Bridge buffer full", -17);
        e.reply.bits.reset();
        break;
    default: break;
    }
    e.end = bus.time_.us;
    e.mode = wire.mode;
    e.after = state.assist;
    e.leaseAfter = state.lease;
    e.speed = state.speed;
    e.apu = state.apu;
    bus.trace.append(e);
    return e.reply;
}

Status FakeBus::execute(Event& e, const Dispatch& d,
                        const std::uint8_t* tx, std::uint8_t* rx) {
    const auto op = e.op;
    const bool stalled = e.fault == Fault::Stall;
    if (!d.lease || d.line.master != this || d.line.channel != e.channel) return invalid;
    // A low observed on the powered line invalidates the guarantee even
    // if a later callback finds it high. Never interrupt the timer.
    if (triggered_ && e.shorted && state_.lease == d.lease && matches(state_.reserved, d.line))
        state_.assist = Assist::Uncertain;
    if (d.phase != phaseFor(op)) return invalid;
    // Cleanup can outlive the caller's budget, but every callback must
    // fit its own cap. Refusal leaves the lease and any cutoff intact.
    const bool cleanup = op == Op::Complete || op == Op::Disarm || op == Op::Unlock;
    const auto hold = op == Op::Complete && powered()
        ? static_cast<std::uint32_t>(cutoff_ - time_.us) : 0u;
    const bool polls = op == Op::Triplet || op == Op::Read || op == Op::Write ||
                       op == Op::ReadBit || op == Op::WriteBit || op == Op::Reset;
    const bool local = op == Op::Acquire || op == Op::Unlock;
    auto& wire = wires[e.channel];
    if (e.requested > Event::block) return invalid;
    const auto wireUs = polls && d.envelope ? wireTime(e, wire, *d.envelope) : 0;
    const auto cost = op == Op::Wait ? e.duration : local ? 1u : polls ? 5u + wireUs : 2u + hold;
    if (cost > d.limitUs || (!cleanup && cost > d.remainingUs))
        return Status::Error(Err::Timeout, "Callback budget");
    if (op == Op::Acquire) {
        if (state_.lease) return busy;
        time_.advance(1, stalled);
        if (e.fault == Fault::Fail) return failed;
        state_.lease = d.lease;
        state_.reserved = d.line;
        return Status::Ok();
    }
    if (state_.lease != d.lease || !matches(state_.reserved, d.line)) return busy;
    if (op == Op::Complete) {
        if (!triggered_) return unsafe;
        // Never hold the upstream lease while waiting. The external cutoff
        // has already taken effect if another master advanced past it.
        time_.advance(hold, stalled);
    } else if (op == Op::Recover) {
        if (powered() || state_.assist == Assist::Armed || state_.assist == Assist::Active) return unsafe;
    } else {
        const auto expected = op == Op::Final || op == Op::Disarm ? Assist::Armed : Assist::Off;
        if (state_.assist != expected || triggered_) return unsafe;
    }
    if (op == Op::Unlock) {
        if (state_.speed != WireSpeed::Standard) return unsafe;
        time_.advance(1, stalled);
        if (e.fault == Fault::Fail) return failed;
        state_.lease = nullptr;
        state_.reserved.reset();
        return Status::Ok();
    }
    if (op != Op::Select && op != Op::Recover && op != Op::Complete &&
        !matches(state_.route, d.line)) return stale;
    if (op == Op::Wait) {
        time_.advance(e.duration, stalled);
        return e.fault == Fault::Fail ? failed : Status::Ok();
    }
    if (upstream_.lease) return busy;
    upstream_.lease = this;
    e.upstreamStart = time_.us;
    auto result = e.fault == Fault::Fail ? failed : transfer(e, tx, rx);
    e.upstreamUs = std::max(1u, e.pollCount);
    time_.advance(e.upstreamUs, stalled);
    upstream_.lease = nullptr;
    if (wireUs) {
        time_.advance(static_cast<std::uint32_t>(wireUs), stalled);
        if (op == Op::Reset && wire.resetPulse && !wire.measurePulses) {
            // A disturbed pulse without duration evidence has no guarantee.
            e.reply.sample.reset();
            result = Status::Error(Err::LineFault, "Reset duration lost");
        }
        if (e.fault == Fault::Interrupted || e.fault == Fault::LostRelease) {
            // A partial block retains its prefix. A lone interrupted slot
            // may have emitted an edge without completing the bit.
            if (op == Op::ReadBit || op == Op::WriteBit) e.transferred = 0;
            e.reply.sample.reset();
            e.reply.bits.reset();
            wire.shorted = e.fault == Fault::LostRelease;
            result = failed;
        }
        if (op == Op::Reset && wire.measurePulses && e.reply.sample.value_or(false)) {
            e.reply.presenceDelay = wire.delay;
            e.reply.presenceWidth = wire.width;
        }
    }
    time_.advance(1, stalled); // Return to the owner with upstream idle.
    if (op == Op::Final && result.ok()) {
        e.data[0] = finalBit_;
        e.transferred = 1;
        status_.sbr = wires[e.channel].slot(finalBit_);
        triggered_ = true;
        cutoff_ = time_.us + interval_;
        state_.assist = Assist::Active;
        e.reply.copy = CopyState::Possible;
    }
    return result;
}

Status FakeBus::transfer(Event& e, const std::uint8_t* tx, std::uint8_t* rx) {
    auto& wire = wires[e.channel];
    switch (e.op) {
    case Op::Recover:
        if (status_.busy) return busy;
        if (wire.shorted) return shorted;
        triggered_ = false;
        state_.assist = Assist::Off;
        return Status::Ok();
    case Op::Select: {
        // DS2482-800 Rev 6 p.12. Trust the readback, not the requested channel.
        e.selectCode = e.channel ? 0xe1 : 0xf0;
        const auto selected = e.fault == Fault::WrongChannel ? 1u - e.channel : e.channel;
        e.readback = selected ? 0xb1 : 0xb8;
        if (e.readback != (e.channel ? 0xb1 : 0xb8)) {
            state_.route.reset();
            return stale;
        }
        state_.route = state_.reserved;
        state_.speed = WireSpeed::Standard;
        state_.apu = false;
        return Status::Ok();
    }
    case Op::Speed:
        state_.speed = e.argument ? WireSpeed::Overdrive : WireSpeed::Standard;
        return Status::Ok();
    case Op::Apu:
        state_.apu = e.argument;
        return Status::Ok();
    case Op::Arm:
        if (power_ != Power::ExternalCutoff || state_.speed != WireSpeed::Standard ||
            !e.duration || e.duration > 10005 || wire.shorted) return unsafe;
        finalBit_ = e.argument;
        interval_ = e.duration;
        unit_ = wire.unit;
        state_.assist = Assist::Armed;
        return Status::Ok();
    case Op::Final:
        return wire.shorted ? unsafe : Status::Ok();
    case Op::Disarm:
    case Op::Complete:
        if (e.fault == Fault::LostRelease) {
            state_.assist = Assist::Uncertain;
            return failed;
        }
        if (e.op == Op::Complete) {
            triggered_ = false;
            if (wire.shorted) return shorted;
            if (state_.assist != Assist::Active) return unsafe;
            e.reply.heldUs = interval_;
        }
        state_.assist = Assist::Off;
        return Status::Ok();
    case Op::Reset:
    case Op::Write:
    case Op::Read:
    case Op::WriteBit:
    case Op::ReadBit:
    case Op::Triplet:
        break;
    default: return invalid;
    }

    if (wire.shorted) return shorted;
    status_.busy = true;
    status_.firstUpdated = status_.secondUpdated = false;
    if (e.op == Op::Triplet) {
        // Rev 6 p.15. Register updates precede completion. Even a stale
        // register or a stuck busy bit cannot undo a slot on the wire.
        const bool first = wire.slot(true);
        if (e.fault != Fault::StaleTriplet) {
            status_.sbr = first;
            status_.firstUpdated = true;
        }
        e.polls[e.pollCount++] = status_;
        const bool second = wire.slot(true);
        const bool direction = first == second ? (first || e.argument) : first;
        if (e.fault != Fault::StaleTriplet) {
            status_.tsb = second;
            status_.dir = direction;
            status_.secondUpdated = true;
        }
        e.polls[e.pollCount++] = status_;
        wire.slot(direction);
        e.data[0] = first;
        e.data[1] = second;
        e.data[2] = direction;
        e.transferred = 3;
    } else {
        e.polls[e.pollCount++] = status_;
        if (e.op == Op::Reset) {
            e.reply.sample = wire.reset();
        } else if (e.op == Op::ReadBit || e.op == Op::WriteBit) {
            const bool read = e.op == Op::ReadBit;
            status_.sbr = wire.slot(read || e.argument);
            status_.firstUpdated = true;
            if (read) e.reply.sample = status_.sbr;
            e.data[0] = read ? status_.sbr : e.argument;
            e.transferred = 1;
        } else {
            if (!e.requested || e.requested > Event::block || (!tx && !rx)) {
                status_.busy = false;
                return invalid;
            }
            const bool partial = e.fault == Fault::Partial || e.fault == Fault::Interrupted ||
                                 e.fault == Fault::LostRelease;
            const auto count = partial ? std::min(e.faultIndex, e.requested) : e.requested;
            for (std::size_t i = 0; i < count; ++i) {
                if (tx) e.data[i] = tx[i];
                for (unsigned bit = 0; bit < 8; ++bit) {
                    const auto mask = static_cast<std::uint8_t>(1u << bit);
                    const bool sample = wire.slot(!tx || (tx[i] & mask) != 0);
                    if (rx && sample) e.data[i] |= mask;
                }
                if (rx) rx[i] = e.data[i];
            }
            e.transferred = count;
        }
    }
    if (e.fault == Fault::StuckBusy) {
        while (e.pollCount < 4) e.polls[e.pollCount++] = status_;
        e.reply.sample.reset();
        state_.assist = Assist::Uncertain;
        return Status::Error(Err::Timeout, "Busy poll limit");
    }
    status_.busy = false;
    e.polls[e.pollCount++] = status_;
    if (e.op == Op::Triplet) {
        if (!status_.firstUpdated || !status_.secondUpdated)
            return Status::Error(Err::Protocol, "Old triplet");
        e.reply.bits = Triplet{status_.sbr, status_.tsb, status_.dir};
    }
    if (e.transferred < e.requested) {
        e.reply.index = e.transferred;
        return failed;
    }
    return Status::Ok();
}

} // namespace onewireeeprom::test
