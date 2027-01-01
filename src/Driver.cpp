// SPDX-License-Identifier: MIT
#include "OneWireEEPROM/Driver.h"
#include "Session.h"
#include "Ds28e04.h"

namespace onewireeeprom {
namespace {
constexpr auto busy = Status::Error(Err::Busy, "Driver in use");
constexpr auto stale = Status::Error(Err::StaleBinding, "Stale driver binding");
constexpr auto offline = Status::Error(Err::Protected, "Explicit recovery required");

Status validate(const Transport& port, const Config& config) noexcept {
    if (!config.offlineThreshold) return Status::Error(Err::InvalidArgument, "Zero failure threshold");
#if OWE_DS28E04
    const auto* profile = resolveProfile(config.identity, config.rom);
    if (!profile && !romCrcValid(config.rom)) return Status::Error(Err::Crc, "Invalid driver ROM");
#else
    if (!romCrcValid(config.rom)) return Status::Error(Err::Crc, "Invalid driver ROM");
    const auto* profile = resolveProfile(config.identity, config.rom);
#endif
    if (!profile) return Status::Error(Err::UnsupportedProfile, "Unsupported exact profile");
    return checkWindow(port, *profile, config.window);
}

// The original two parts have distinct families. In an extended registry
// a ROM and its owner record must still identify one exact declaration.
bool conflictingPart(const Config& bound, const RomId& rom, Identity proposed) noexcept {
    if constexpr (clientSelection.optional == 0) return false;
    return bound.rom == rom && bound.identity.provenance == proposed.provenance &&
           bound.identity.profile != proposed.profile;
}

void increment(std::uint32_t& count) noexcept {
    if (count != UINT32_MAX) ++count;
}
} // namespace

void Session::track(SettingsSnapshot& settings, WireStamp entry) const noexcept {
    // A dispatched setup can quarantine the master without an unlock.
    // Refusing an already unsafe master before dispatch is health neutral.
    const bool unsafe = (result_.cleanup && !result_.cleanup->ok()) ||
                        (call.dispatched_ && call.unsafe_);
    if (call.dispatched_ || unsafe)
        recordHealth(settings, result_.status(), call.lastUs_, entry, unsafe, sourceLost(), contentError);
#if ONEWIRE_EEPROM_PROFILE_DS28E05
    if (directGeneration_ && !unsafe && call.generation_ == directGeneration_ + 2)
        settings.generation = call.generation_;
#endif
}

// A semantic mismatch counts as good transport only while the source
// remains trustworthy through cleanup. Keep the first cause in either case.
void recordHealth(SettingsSnapshot& s, Status status, std::uint32_t timeUs,
                  WireStamp entry, bool unsafe, bool sourceLost, bool contentError) noexcept {
    // Local validation and admission failures never reach this point.
    // Once dispatched, even BufferTooSmall can report a failed bridge.
    if (!unsafe && (status.is(Err::Cancelled) || status.is(Err::Protected) || status.is(Err::Busy)))
        return;

    s.connection = entry.connection;
    s.generation = entry.generation;
    s.lastStatus = status;
    if (!status.ok()) {
        s.lastError = status;
        s.lastErrorUs = timeUs;
    }
    if (!unsafe && !sourceLost &&
        (status.ok() || contentError || status.is(Err::VerifyMismatch) || status.is(Err::StalePreimage))) {
        s.lastOkUs = timeUs;
        increment(s.totalSuccess);
        s.consecutiveFailures = 0;
        s.present = true;
        if (status.ok()) {
            s.initialized = true;
            s.state = DriverState::Ready;
        }
        return;
    }

    s.initialized = false;
    if (!unsafe && status.is(Err::NoDevice)) {
        s.present = false;
        increment(s.totalAbsences);
        s.consecutiveFailures = 0;
        s.state = DriverState::Offline;
        return;
    }
    s.present.reset();
    increment(s.totalFailures);
    increment(s.consecutiveFailures);
    if (unsafe || status.is(Err::PowerUnavailable) || s.state == DriverState::Offline ||
        s.consecutiveFailures >= s.config.offlineThreshold)
        s.state = DriverState::Offline;
    else
        s.state = DriverState::Degraded;
}

Status Driver::bind(Bus& bus, Config config) noexcept {
    if (busy_) return busy;
    const auto* port = Session::transport(bus.binding());
    if (!port) return stale;
    if (!config.selection.matches()) return Status::Error(Err::UnsupportedProfile, "Registry mismatch");
    auto status = validate(*port, config);
    if (!status.ok()) return status;

#if OWE_DS28E04
    status = checkExternal(bus.binding(), config.identity, config.rom, config.window);
    if (!status.ok()) return status;
#endif
    auto next = isBound() ? claim_ : Claim{};
    const bool sameTarget = next.bus == &bus && config.rom == settings_.config.rom;
    if (next.bus && conflictingPart(settings_.config, config.rom, config.identity))
        return Status::Error(Err::UnsupportedProfile, "Conflicting part provenance");
    status = Session::claim(bus, this, config.rom, next,
                            resolveProfile(config.identity, config.rom));
    if (!status.ok()) return status;
    claim_ = next;
    // Repeating begin on a failing target must not erase the streak or
    // bypass explicit recovery. A changed declaration still needs a check.
    const auto& old = settings_.config;
    if (!sameTarget) {
        settings_ = {};
    } else if (old.unique != config.unique ||
               !sameDeclaration(old.identity, old.window, config.identity, config.window)) {
        settings_.initialized = false;
        settings_.present.reset();
        settings_.connection = settings_.generation = 0;
        if (settings_.state == DriverState::Ready) settings_.state = DriverState::Uninit;
    }
    settings_.available = true;
    settings_.epoch = claim_.epoch;
    settings_.configuration = port->line.configuration;
    settings_.config = config;
    if (settings_.consecutiveFailures >= config.offlineThreshold) settings_.state = DriverState::Offline;
    return Status::Ok();
}

Status Driver::end() noexcept {
    if (busy_) return busy;
    if (isBound()) {
        const auto status = Session::release(claim_, this);
        if (!status.ok()) return status;
    }
    claim_ = {};
    settings_ = {};
    return Status::Ok();
}

bool Driver::isBound() const noexcept {
    return Session::owns(claim_, this);
}

SettingsSnapshot Driver::getSettings() const {
    return isBound() ? settings_ : SettingsSnapshot{};
}

DriverState Driver::state() const noexcept {
    return isBound() ? settings_.state : DriverState::Uninit;
}

bool Driver::isInitialized() const noexcept {
    return isBound() && settings_.initialized;
}

bool Driver::isOnline() const noexcept {
    return state() == DriverState::Ready && settings_.present.value_or(false);
}

Status Driver::lastStatus() const noexcept {
    return isBound() ? settings_.lastStatus : Status::Ok();
}

Status Driver::lastError() const noexcept {
    return isBound() ? settings_.lastError : Status::Ok();
}

Status Driver::estimateCheck(bool recovery, bool borrowed, TransportBounds& bounds) const noexcept {
    if (!isBound()) return stale;
    const auto& port = *Session::transport(claim_.bus->binding());
    TransportPlan plan{};
    const auto status = searchPlan(port, 1, borrowed, plan);
    plan.recovery = recovery;
    return status.ok() ? estimate(port, plan, bounds) : status;
}

Transfer Driver::begin(Bus& bus, Config config, BusRequest request) noexcept {
    const auto status = bind(bus, config);
    return status.ok() ? initialize(request) : Transfer{status};
}

Transfer Driver::initialize(BusRequest request) noexcept {
    return check(request, false);
}

Transfer Driver::recover(BusRequest request) noexcept {
    return check(request, true);
}

Transfer Driver::probe(BusRequest request) noexcept {
    if (busy_) return {busy};
    if (!isBound() || !request.connection) return {stale};
    Guard guard(busy_);
    return claim_.bus->checkTarget(request, settings_.config.rom);
}

Transfer Driver::check(BusRequest request, bool recovery) noexcept {
    if (busy_) return {busy};
    if (!isBound() || !request.connection || !same(request.binding, claim_.bus->binding())) return {stale};
    if (!recovery && settings_.state == DriverState::Offline) return {offline};
    Guard guard(busy_);
    const auto& port = *Session::transport(request.binding);
    auto status = validate(port, settings_.config);
    if (!status.ok()) return {status};
    TransportPlan plan{};
    status = searchPlan(port, 1, request.lease.has_value(), plan);
    if (!status.ok()) return {status};
    plan.recovery = recovery;
    Session session;
    status = session.openSession(*claim_.bus, request, plan);
    const auto entry = session.stamp();
    if (status.ok()) status = session.checkTarget(settings_.config.rom);
    // Finish checks live owner and master generations under the lease,
    // including the closing callback. No unbudgeted extra checkpoint.
    if (status.ok() && !isBound()) status = stale;
    const auto result = session.finishSession(status);
    session.track(settings_, entry);
    return result;
}

bool Driver::isCurrent(const MemorySource& source, std::uint64_t generation) const noexcept {
    if (!isBound() || !generation || generation != settings_.generation) return false;
    const auto binding = claim_.bus->binding();
    const auto& config = settings_.config;
    return sameSource(source, {binding, Session::transport(binding)->line, settings_.connection,
                               config.rom, config.identity, config.window, source.content});
}

Status Driver::checkBinding(const MemorySource& source) const noexcept {
    if (busy_) return busy;
    if (!isBound()) return stale;
    if (settings_.state == DriverState::Offline) return offline;
    if (conflictingPart(settings_.config, source.rom, source.identity))
        return Status::Error(Err::UnsupportedProfile, "Conflicting part provenance");
    if (!settings_.initialized || !isCurrent(source, settings_.generation)) return stale;
    if (!settings_.config.unique) return Status::Error(Err::Protected, "Target isolation required");
    return Status::Ok();
}

Status Driver::checkAccess(const MemoryRequest& request, const MemoryGrant& grant) const noexcept {
    const auto binding = checkBinding(request.source);
    if (!binding.ok()) return binding;
    Guard guard(busy_);
    const auto status = checkGrant(request, grant);
    if (!status.ok()) return status;
    const auto& port = *Session::transport(request.source.binding);
    const auto master = inspectIdleMaster(port);
    if (master.identity != port.line.master || master.generation != settings_.generation) return stale;
    if (master.assist != Assist::Off) return Status::Error(Err::PowerUnavailable, "Unsafe master");
    return Status::Ok();
}

} // namespace onewireeeprom
