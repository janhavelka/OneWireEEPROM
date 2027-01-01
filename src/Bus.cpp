// SPDX-License-Identifier: MIT
#include "Session.h"
#include "Ds28e04.h"

namespace onewireeeprom {
namespace {
constexpr auto busy = Status::Error(Err::Busy, "Bus in use");
constexpr auto stale = Status::Error(Err::StaleBinding, "Stale bus scope");
constexpr auto invalid = Status::Error(Err::InvalidArgument, "Invalid bus configuration");

Status idle(const Transport& port, bool initial) noexcept {
    const auto state = inspectIdleMaster(port);
    if (state.identity != port.line.master || (initial && !state.generation)) return stale;
    if (state.lease || state.reserved) return busy;
    // Validate only the incoming descriptor. A superseded configuration
    // must still allow the old binding to be retired safely.
    if (initial) {
        const auto live = port.owner(port.ownerContext);
        if (live.configuration != port.line.configuration ||
            (port.envelope && live.envelopeId != port.envelope->id)) return stale;
    }
    // A freshly attached backend may need its first explicit recovery.
    if (state.assist != Assist::Off && !(initial && state.assist == Assist::Uncertain))
        return Status::Error(Err::PowerUnavailable, "Unsafe master");
    return Status::Ok();
}
} // namespace

bool same(BusBinding a, BusBinding b) noexcept {
    return a.bus && a.bus == b.bus && a.epoch == b.epoch;
}

const Transport* Session::transport(BusBinding binding) noexcept {
    if (!binding.bus || !same(binding, binding.bus->binding())) return nullptr;
    return &binding.bus->config_.transport;
}

BusBinding Bus::binding() const noexcept {
    return config_.transport.master ? BusBinding{this, epoch_} : BusBinding{};
}

Status Bus::bind(BusConfig config) noexcept {
    if (active_) return busy;
    if (!config.selection.matches()) return Status::Error(Err::UnsupportedProfile, "Registry mismatch");
#if OWE_DS28E04
    const auto checked = checkExternalList(config.transport.envelope);
    if (!checked.ok()) return checked;
#endif
    TransportBounds bounds{};
    const auto valid = estimate(config.transport, {}, bounds);
    if (!valid.ok()) return valid;
    const auto* envelope = config.transport.envelope;
    if (envelope && envelope->apu != config.apu) return invalid;
    if (bool(config.slots) != bool(config.capacity) ||
        (config.apu && !config.transport.activePullup)) return invalid;
    if (epoch_ == UINT64_MAX) return stale;
    for (std::size_t i = 0; i < config.capacity; ++i) {
        const auto assigned = config.slots[i].bus_;
        if (assigned && assigned != this) return busy;
    }
    return replace(config);
}

Status Bus::end() noexcept {
    if (active_) return busy;
    if (!binding().bus) return Status::Ok();
    for (std::size_t i = 0; i < config_.capacity; ++i)
        if (config_.slots[i].owner_) return busy;
    return replace({});
}

Status Bus::replace(BusConfig next) noexcept {
    active_ = true;
    Status status{};
    if (binding().bus) status = idle(config_.transport, false);
    if (status.ok() && next.transport.master) status = idle(next.transport, true);
    active_ = false;
    if (!status.ok()) return status;

    for (std::size_t i = 0; i < config_.capacity; ++i) {
        config_.slots[i].owner_ = nullptr;
        config_.slots[i].bus_ = nullptr;
    }
    config_ = next;
    for (std::size_t i = 0; i < config_.capacity; ++i)
        config_.slots[i].bus_ = this;
    if (epoch_ != UINT64_MAX) ++epoch_; // Exhaustion permits end but never another bind.
    serial_ = 0;
    selection_ = 1;
    return Status::Ok();
}

bool Session::owns(const Claim& token, const void* owner) noexcept {
    if (!owner || !token.bus || !same({token.bus, token.epoch}, token.bus->binding()) ||
        token.index >= token.bus->config_.capacity) return false;
    const auto& slot = token.bus->config_.slots[token.index];
    return slot.owner_ == owner && slot.serial_ == token.serial;
}

Status Session::release(const Claim& token, const void* owner) noexcept {
    if (!owns(token, owner)) return stale;
    if (token.bus->active_) return busy;
    token.bus->config_.slots[token.index].owner_ = nullptr;
    return Status::Ok();
}

namespace {
// Claimed positions are a lower bound on the population. They must fit the
// declared count. Without one, apply the rules for a shared line and compare
// the circuit's allowance for peers with their published idle current.
struct ClaimedLine {
    const Transport& port;
    const Profile* part{};
    std::size_t total{}, same{};
    std::uint64_t idleNa{};
    std::uint32_t programmerNa{UINT32_MAX};
    bool recovery{true};

    void add(const Profile* claimed) noexcept {
        if (!claimed || !port.envelope) return;
        ++total;
        same += claimed == part;
        idleNa += claimed->idleNa;
        if (claimed->copy && claimed->idleNa < programmerNa) programmerNa = claimed->idleNa;
        recovery = recovery && fitsSharedRecovery(*claimed, *port.envelope);
    }
    Status check() const noexcept {
        if (!port.envelope || !part) return Status::Ok();
        if (const auto* line = port.envelope->population) {
            for (std::size_t i = 0; i < line->size; ++i)
                if (line->parts[i].id == part->id && same <= line->parts[i].count) return Status::Ok();
            return Status::Error(Err::UnsupportedProfile, "Claims exceed declared population");
        }
        if (total < 2) return Status::Ok();
        if (!recovery || !fitsSharedReset(*port.envelope, same != total))
            return Status::Error(Err::UnsupportedProfile, "Line timing covers one position");
        if (port.circuit && programmerNa != UINT32_MAX &&
            1000ULL * port.circuit->peerUa < idleNa - programmerNa)
            return Status::Error(Err::PowerUnavailable, "Circuit omits claimed peers");
        return Status::Ok();
    }
};
} // namespace

Status Session::claim(Bus& bus, const void* owner, const RomId& rom, Claim& token,
                      const Profile* part) noexcept {
    if (!owner) return invalid;
    if (!bus.binding().bus || (token.bus && !owns(token, owner))) return stale;
    if (bus.active_ || (token.bus && token.bus->active_)) return busy;
    if (!romCrcValid(rom)
#if OWE_DS28E04
        && !externalRom(bus.binding(), rom)
#endif
    ) return Status::Error(Err::Crc, "Invalid claim ROM");
    if (bus.serial_ == UINT64_MAX) return stale;

    const auto& config = bus.config_;
    auto index = token.bus == &bus ? token.index : config.capacity;
    ClaimedLine line{config.transport, part};
    line.add(part);
    for (std::size_t i = 0; i < config.capacity; ++i) {
        const auto& slot = config.slots[i];
        if (!slot.owner_) {
            if (index == config.capacity) index = i;
        } else if (!(token.bus == &bus && token.index == i)) {
            if (slot.rom_ == rom || slot.owner_ == owner) return busy;
            line.add(slot.profile_);
        }
    }
    if (index == config.capacity) return Status::Error(Err::BufferTooSmall, "Claim storage full");
    const auto status = line.check();
    if (!status.ok()) return status;

    // Commit only after validating both sides, even across routes.
    if (token.bus) token.bus->config_.slots[token.index].owner_ = nullptr;
    auto& slot = config.slots[index];
    slot.owner_ = owner;
    slot.rom_ = rom;
    slot.serial_ = ++bus.serial_;
    slot.profile_ = part;
    token = {&bus, bus.epoch_, slot.serial_, index};
    return Status::Ok();
}

Status Session::openSession(Bus& bus, BusRequest request, TransportPlan plan,
                            std::optional<RomId> target, std::uint64_t generation,
                            std::size_t copies) noexcept {
    if (started_) return busy;
    started_ = true;
    if (bus.active_) return result_.primary = busy;
    binding_ = request.binding;
    if (!same(binding_, bus.binding())) return result_.primary = stale;
    if (!bus.config_.transport.envelope) return result_.primary = invalid;
#ifdef OWE_OVERDRIVE_TRACE
    // No ordinary inventory or standard recovery on a fast-only binding.
    if (!transitionOnly && bus.config_.transport.envelope->speed == WireSpeed::Overdrive &&
        !bus.config_.transport.envelope->population)
        return result_.primary = Status::Error(Err::UnsupportedProfile, "Dedicated fast line");
#endif
    const void* key = &bus.key_;
    plan.borrowed = request.lease.has_value();
    if (request.lease) {
        const auto& loan = *request.lease;
        if (!loan.key || loan.key == key || !same(loan.binding, binding_) ||
            loan.connection != request.connection || !loan.generation ||
            loan.deadline.startUs != request.deadline.startUs ||
            loan.deadline.budgetUs != request.deadline.budgetUs) return result_.primary = stale;
        key = loan.key;
    }

    bus_ = &bus;
    bus.active_ = true;
    invalidateSelection();
    // Memory sessions require the initialized master generation and
    // live uniqueness from admission, including the first search.
    call.requiredRom_ = target;
    call.generation_ = generation;
    call.copiesLeft_ = copies;
    const auto status = call.open(bus.config_.transport, plan, request.limits,
                                  request.deadline, request.connection, key);
    if (!status.ok()) return status;
    // Explicit recovery revalidates the retained reservation after a master
    // reset. Ordinary calls cannot inherit even a restored route by accident.
    if (call.apu_ != bus.config_.apu ||
        (request.lease && !plan.recovery && call.generation_ != request.lease->generation))
        return call.fail(stale);
#if ONEWIRE_EEPROM_PROFILE_DS28E05
    const auto* line = bus.config_.transport.envelope;
    if (line->population && line->speed == WireSpeed::Overdrive) {
        if (call.generation_ > UINT64_MAX - 2) return call.fail(stale);
        directGeneration_ = call.generation_;
        call.plan_.commands += 2; // Included in estimateJob, including on recovery.
        const auto entered = changeSpeed(line->speed, line);
        // The passive state check in finish() covers a cancelled entry.
        if (!entered.ok() && !entered.is(Err::Cancelled)) call.unsafe_ = true;
        return entered;
    }
#endif
    return status;
}

#if defined(OWE_OVERDRIVE_TRACE) || ONEWIRE_EEPROM_PROFILE_DS28E05
Status Session::changeSpeed(WireSpeed mode, const LineEnvelope* line) noexcept {
    invalidateSelection();
    speed_.reset();
    present_ = false;
    call.request_.envelope = line;
    return call.setSpeed(mode);
}
#endif

Transfer Session::finishSession(Status primary) noexcept {
    if (finished_) return result_;
    if (!started_ || call.busy_) return {busy};
    if (bus_) {
#if ONEWIRE_EEPROM_PROFILE_DS28E05
        auto& held = call.result_;
        const bool cancelled = held.primary.is(Err::Cancelled);
        if (directGeneration_ && !call.unsafe_ && call.speed_ == WireSpeed::Overdrive &&
            (held.status().ok() || cancelled)) {
            // No standard reset. A failed switch retains the reservation.
            // Cancellation alone leaves the line idle and the source intact.
            // Park with every other live check, then report the cancellation.
            const auto phase = cancelled ? held.phase : call.request_.phase;
            const auto index = held.index;
            if (cancelled) {
                primary = held.primary;
                held.primary = {};
            }
            held.index.reset(); // A failed byte contradicts the cleared status.
            call.plan_.copy.reset();
            call.completing_ = true;
            if (!changeSpeed(WireSpeed::Standard, call.request_.envelope).ok()) {
                call.unsafe_ = true;
                if (!primary.ok()) {
                    held.cleanup = held.primary;
                    held.primary = primary;
                    held.phase = phase;
                }
            }
            call.completing_ = false;
            held.index = index;
            call.request_.phase = phase;
        }
#endif
        call.fail(primary);
        result_ = call.finish();
        bus_->active_ = false;
        bus_ = nullptr;
    }
    finished_ = true;
    return result_;
}

void Session::invalidateSelection() noexcept {
    participant_.reset();
    if (bus_->selection_) ++bus_->selection_; // Zero after wrap stays invalid.
}

WireStamp Session::stamp() const noexcept {
    if (!bus_ || !call.opened_ || !call.result_.status().ok()) return {};
#if ONEWIRE_EEPROM_PROFILE_DS28E05
    // Keep the admitted generation stable within the reservation. Every
    // checkpoint checks the actual generation including the speed change.
    if (directGeneration_) return {binding_, call.connection_, directGeneration_, bus_->selection_};
#endif
    return {binding_, call.connection_, call.generation_, bus_->selection_};
}

bool Session::matchesStamp(WireStamp saved, bool selection) const noexcept {
    const auto live = stamp();
    return same(live.binding, saved.binding) && live.connection == saved.connection &&
           live.generation == saved.generation &&
           (!selection || (live.selection && live.selection == saved.selection));
}

bool Session::current(WireStamp saved, bool selection) noexcept {
    return matchesStamp(saved, selection) && call.checkSession().ok();
}

std::optional<WireSpeed> Session::speed() const noexcept {
    return stamp().binding.bus ? speed_ : std::nullopt;
}

Status Session::resetLine(bool& present, WireSpeed requested) noexcept {
    if (!bus_ || call.busy_) return busy;
    invalidateSelection();
    speed_.reset();
    present_ = false;
    call.request_.phase = ProtocolPhase::Reset;
    // A bridge timing switch alone cannot move the participants to overdrive.
#if defined(OWE_OVERDRIVE_TRACE) || ONEWIRE_EEPROM_PROFILE_DS28E05
    if (requested != call.speed_ || requested != call.request_.envelope->speed)
#else
    if (requested != WireSpeed::Standard)
#endif
        return call.fail(Status::Error(Err::UnsupportedProfile, "Unsupported speed transition"));
    const auto status = call.reset(present_);
    if (status.ok()) {
        speed_ = requested;
        present = present_;
    }
    return status;
}

Status Session::transferBlock(const std::uint8_t* tx, std::uint8_t* rx, std::size_t length) noexcept {
    if (!bus_ || call.busy_) return busy;
    if (!call.result_.status().ok()) return call.result_.status();
    call.request_.phase = tx ? ProtocolPhase::Stage : ProtocolPhase::Read;
    if (!speed_ || bool(tx) == bool(rx) || !length) return call.fail(invalid);
    if (!present_) return call.fail(Status::Error(Err::NoDevice, "No presence"));
    const auto& port = bus_->config_.transport;
    // Choose once before dispatch. A short transfer is terminal.
    if (length <= (tx ? port.maxTxBytes : port.maxRxBytes))
        return tx ? call.writeBlock(tx, length) : call.readBlock(rx, length);
    return call.transferSlots(tx, rx, length);
}

Status Session::wait(const void* requiredMaster) noexcept {
    if (!bus_ || call.busy_) return busy;
    if (requiredMaster == bus_->config_.transport.line.master) return call.fail(busy);
    return call.wait();
}

PoweredSlot Session::finishPoweredSlot(Selection selection, std::uint8_t authorization) noexcept {
    if (!bus_ || call.busy_) return {busy};
    const auto status = requireSelection(selection);
    if (!status.ok()) return {status};
    call.request_.phase = ProtocolPhase::Copy;
    if (!call.plan_.copy || !call.request_.circuit || !speed_ ||
        call.plan_.copy->speed != *speed_ || call.plan_.commands < 7)
        return {call.fail(invalid)};

    // Reserve all remaining ordinary slots as well as the powered tail.
    // Only the backend may emit bit eight.
    for (unsigned i = 0; i < 7; ++i) {
        Guard guard(call.busy_);
        bool bit = (authorization & (1u << i)) != 0;
        const auto sent = call.slot(false, bit, 6 - i);
        if (!sent.ok()) {
            call.result_.phase = ProtocolPhase::Copy;
            return {sent};
        }
    }
    const auto result = call.poweredBit((authorization & 0x80) != 0);
    if (call.sent_) call.result_.addBytes(1, 0);
    return {result, call.effect(), call.sent_, call.result_.cleanup};
}

Transfer Bus::recover(BusRequest request) noexcept {
    Session session;
    const TransportPlan plan{1, 0, 1, 0, {}, false, true};
    bool present{};
    if (session.openSession(*this, request, plan).ok()) session.resetLine(present);
    return session.finishSession();
}

} // namespace onewireeeprom
