// SPDX-License-Identifier: MIT
#include "Session.h"
#include "Ds28e04.h"

#include <algorithm>

namespace onewireeeprom {
namespace {
constexpr auto full = Status::Error(Err::BufferTooSmall, "More search capacity required");
constexpr auto stale = Status::Error(Err::StaleBinding, "Search route or population changed");
constexpr auto invalid = Status::Error(Err::InvalidArgument, "Invalid search request");
constexpr auto busy = Status::Error(Err::Busy, "Session unavailable");

} // namespace

Status searchPlan(const Transport& port, std::size_t capacity, bool borrowed,
                  TransportPlan& plan) noexcept {
    if (!capacity) return full;
    if (!port.envelope) return invalid;
    // Reset, one F0 byte and 64 read/read/write decisions per pass.
    const auto commands = 1u + (port.maxTxBytes ? 1u : 8u) + 64u * (port.triplet ? 1u : 3u);
    if (capacity > UINT32_MAX / commands || capacity > SIZE_MAX / sizeof(RomObservation))
        return Status::Error(Err::OutOfRange, "Search too large");
    plan.commands = static_cast<std::uint32_t>(capacity) * commands;
    plan.borrowed = borrowed;
    return Status::Ok();
}

namespace {
bool romBit(const RomId& rom, unsigned index) noexcept {
    return (rom[index / 8] & (1u << (index % 8))) != 0;
}

// AN187 leaves a branch pending only where a discrepancy took zero.
std::uint8_t lastZero(const SearchCursor& path, std::uint8_t position) noexcept {
    while (position && path.discrepancies) {
        const auto i = position - 1u;
        if ((path.discrepancies & (std::uint64_t{1} << i)) && !romBit(path.rom, i))
            return position;
        --position;
    }
    return 0;
}

Status checkSamples(const SearchCursor& path) noexcept {
    // With 64 low pairs the master hears only its own choices. On NEXT
    // or a targeted pass even a nonzero, CRC-valid ROM can be echoed.
    if (path.discrepancies == UINT64_MAX)
        return Status::Error(Err::LineFault, "No high search sample");
    return Status::Ok();
}

// Only an exact, prevalidated owner declaration changes CRC treatment.
Status romIntegrity(BusBinding binding, const RomId& rom) noexcept {
#if OWE_DS28E04
    if (Session::externalRom(binding, rom)) return Status::Ok();
#else
    (void)binding;
#endif
    if (!romCrcValid(rom)) return Status::Error(Err::Crc, "ROM CRC");
    if (!familyCode(rom)) return Status::Error(Err::LineFault, "Zero ROM family");
    return Status::Ok();
}

Status inventoryIntegrity(const SearchCursor& path) noexcept {
    const auto samples = checkSamples(path);
    return samples.ok() ? romIntegrity(path.binding, path.rom) : samples;
}

Status checkCursor(const SearchCursor& path, const BusRequest& request) noexcept {
    auto expected = WireSpeed::Standard;
#if ONEWIRE_EEPROM_PROFILE_DS28E05
    if (path.binding.bus) {
        const auto* port = Session::transport(request.binding);
        if (port && port->envelope) expected = port->envelope->speed;
    }
#endif
    if (path.command != 0xf0 || path.filter || path.speed != expected || path.lastDevice)
        return invalid;
    if (!path.binding.bus) {
        if (path.binding.epoch || path.connection || path.generation || path.lastDiscrepancy ||
            path.lastFamilyDiscrepancy || path.discrepancies || path.rejected || path.rom != RomId{})
            return invalid;
        return Status::Ok();
    }
    if (!same(path.binding, request.binding) || path.connection != request.connection) return stale;
    if (!path.generation || !path.lastDiscrepancy ||
        path.lastDiscrepancy != lastZero(path, 64) ||
        path.lastFamilyDiscrepancy != lastZero(path, 8))
        return invalid;
    const auto integrity = inventoryIntegrity(path);
    if (!integrity.ok() && !(path.rejected && integrity.is(Err::Crc))) return invalid;
    return Status::Ok();
}
} // namespace

Status Session::sendRomFrame(const std::uint8_t* bytes, std::size_t length) noexcept {
    const auto sent = transferBlock(bytes, nullptr, length);
    // The transport dispatches a generic write. Its caller failed in
    // ROM selection, before any scratchpad command.
    if (!sent.ok()) call.result_.phase = ProtocolPhase::Select;
    return sent;
}

Status Session::searchPass(SearchCursor& path, bool& present, const RomId* target) noexcept {
    const auto live = stamp();
    if (path.binding.bus && path.generation != live.generation) return stale;
#if defined(OWE_OVERDRIVE_TRACE) || ONEWIRE_EEPROM_PROFILE_DS28E05
    if (path.binding.bus && path.speed != call.speed_) return stale;
#endif
    const auto reset = resetLine(present);
    if (!reset.ok()) return reset;
    SearchCursor next{};
#if defined(OWE_OVERDRIVE_TRACE) || ONEWIRE_EEPROM_PROFILE_DS28E05
    next.speed = call.speed_;
#endif
#if OWE_DS28E04
    if (target) next.command = path.command;
#endif
    next.binding = live.binding;
    next.connection = live.connection;
    next.generation = live.generation;
    next.rejected = path.rejected;
    if (!present) {
        if (target) return Status::Error(Err::NoDevice, "No target presence");
        if (path.binding.bus) return Status::Error(Err::NoDevice, "Pending search branch vanished");
        next.lastDevice = true;
        path = next;
        return Status::Ok();
    }
    const auto sent = sendRomFrame(&next.command, 1);
    if (!sent.ok()) return sent;

    // AN187 v1.1 Table 3. Follow the old prefix, take the pending one,
    // then explore zero first. Only the triplet path chooses a wire bit.
    for (unsigned i = 0; i < 64; ++i) {
        const auto position = static_cast<std::uint8_t>(i + 1);
        const auto mask = std::uint64_t{1} << i;
        const bool preferred = target ? romBit(*target, i)
            : position < path.lastDiscrepancy ? romBit(path.rom, i) : position == path.lastDiscrepancy;
        Triplet bits{};
        const auto status = call.searchBit(preferred, bits, target != nullptr);
        if (!status.ok()) return status;
        if (bits.direction) next.rom[i / 8] |= static_cast<std::uint8_t>(1u << (i % 8));
        const bool split = !bits.first && !bits.complement;
        if (split) next.discrepancies |= mask;
        // A changed pair in the shared prefix could skip a subtree or
        // revisit a previously returned ROM, even with a valid CRC.
        if (!target && position <= path.lastDiscrepancy &&
            (bits.direction != preferred || split != bool(path.discrepancies & mask))) return stale;
    }
    if (!target) {
        next.lastDiscrepancy = lastZero(next, 64);
        next.lastFamilyDiscrepancy = lastZero(next, 8);
        next.lastDevice = !next.lastDiscrepancy;
    }
    path = next;
    return Status::Ok();
}

#if OWE_DS28E04
Status Session::checkTarget(RomId rom, bool conditional) noexcept {
#else
Status Session::checkTarget(RomId rom) noexcept {
    constexpr bool conditional = false;
#endif
    if (!bus_ || call.busy_) return busy;
    call.request_.phase = ProtocolPhase::Select;
    auto status = romIntegrity(binding_, rom);
    if (!status.ok()) return call.fail(status);
    SearchCursor observed{};
#if OWE_DS28E04
    if (conditional) observed.command = 0xec;
#else
    (void)conditional;
#endif
    bool present{};
    status = searchPass(observed, present, &rom);
#if OWE_DS28E04
    if ((!conditional || !present) && status.is(Err::NoDevice) && externalRom(binding_, rom))
        retireExternal(rom);
#endif
    if (status.ok()) status = checkSamples(observed);
#if OWE_DS28E04
    if (status.ok()) status = observeExternal(observed.rom);
#endif
    if (!status.ok()) return call.fail(status);
    if (conditional) participant_.reset();
    else participant_ = observed.rom;
    return status;
}

Status Session::selectRom(RomId rom, Selection& selection, RomCommand command) noexcept {
    if (!bus_ || call.busy_) return busy;
    selection = {};
    call.request_.phase = ProtocolPhase::Select;
    if (command != RomCommand::Match)
        return call.fail(Status::Error(Err::UnsupportedProfile, "Full Match ROM required"));
    const auto integrity = romIntegrity(binding_, rom);
    if (!integrity.ok()) return call.fail(integrity);

    // The reset consumes the preceding targeted observation. Nothing
    // from an earlier session, ordinary search or another ROM qualifies.
    const bool witnessed = participant_ == rom;
    bool present{};
    const auto reset = resetLine(present);
    if (!reset.ok()) return reset;
    if (!present) return call.fail(Status::Error(Err::NoDevice, "No Match ROM presence"));
    std::uint8_t frame[9]{static_cast<std::uint8_t>(command)};
    std::copy(rom.begin(), rom.end(), frame + 1);
    const auto sent = sendRomFrame(frame, sizeof frame);
    if (!sent.ok()) return sent;
    if (witnessed) {
        selection.wire_ = stamp();
        selection.rom_ = rom;
    }
    return sent;
}

bool Session::selected(const Selection& selection) noexcept {
    return current(selection.wire_, true);
}

Status Session::requireSelection(const Selection& selection) noexcept {
    call.request_.phase = ProtocolPhase::Select;
    // Pin the memory operation to one target through cleanup. ownerStatus
    // compares the live assertion on both sides of each dispatch.
    if (call.requiredRom_ && *call.requiredRom_ != selection.rom_) return call.fail(stale);
    call.requiredRom_ = selection.rom_;
    // The following reset, block or slot checks the live owner and
    // master inside its callback budget. Do not query both twice.
    return matchesStamp(selection.wire_, true) ? Status::Ok() : call.fail(stale);
}

Status Session::reselectRom(Selection& selection) noexcept {
    if (!bus_ || call.busy_) return busy;
    const auto status = requireSelection(selection);
    if (!status.ok()) return status;
    // Carry only the live observation into this specific Match. Its
    // reset invalidates all prior tokens even if transmission fails.
    participant_ = selection.rom_;
    return selectRom(selection.rom_, selection);
}

Status Session::transferSelected(Selection selection, const std::uint8_t* tx, std::uint8_t* rx,
                                 std::size_t length) noexcept {
    if (!bus_ || call.busy_) return busy;
    const auto status = requireSelection(selection);
    if (!status.ok()) return status;
    return transferBlock(tx, rx, length);
}

Status Session::confirmTarget(Selection selection) noexcept {
    if (!bus_ || call.busy_) return busy;
    const auto status = requireSelection(selection);
    if (!status.ok()) return status;
    const auto result = checkTarget(selection.rom_);
    participant_.reset(); // A closing check cannot open a new acquisition.
    return result;
}

Transfer Bus::checkTarget(BusRequest request, RomId rom) noexcept {
#if OWE_DS28E04
    auto status = romIntegrity(binding(), rom);
#else
    auto status = romIntegrity({}, rom);
#endif
    if (!status.ok()) return {status};
    TransportPlan plan{};
    status = searchPlan(config_.transport, 1, request.lease.has_value(), plan);
    if (!status.ok()) return {status};
    Session session;
    status = session.openSession(*this, request, plan);
    if (status.ok()) status = session.checkTarget(rom);
    return session.finishSession(status);
}

Status Bus::estimateSearch(std::size_t capacity, bool borrowed, TransportBounds& bounds) const noexcept {
    TransportPlan plan{};
    const auto status = searchPlan(config_.transport, capacity, borrowed, plan);
    return status.ok() ? estimate(config_.transport, plan, bounds) : status;
}

SearchResult Bus::search(BusRequest request, SearchCursor& cursor, RomObservation* observations,
                         std::size_t capacity) noexcept {
    SearchResult result{};
    TransportPlan plan{};
    auto status = checkCursor(cursor, request);
    if (status.ok() && capacity && !observations) status = invalid;
    if (status.ok()) status = searchPlan(config_.transport, capacity, request.lease.has_value(), plan);
    if (!status.ok()) {
        result.transfer.primary = status;
        return result;
    }

    Session session;
    auto path = cursor;
    status = session.openSession(*this, request, plan);
    while (status.ok() && result.stored < capacity) {
        bool present{};
        status = session.searchPass(path, present);
        if (!status.ok() || !present) break;
#if OWE_DS28E04
        auto integrity = inventoryIntegrity(path);
        if (!integrity.is(Err::LineFault)) {
            const auto address = session.observeExternal(path.rom);
            if (!address.ok()) integrity = address;
        }
#else
        const auto integrity = inventoryIntegrity(path);
#endif
        observations[result.stored++] = {path.rom, integrity};
        if (integrity.ok()) ++result.valid;
        else path.rejected = true;
        if (integrity.is(Err::LineFault)) {
            status = integrity; // A stuck-low sample stream must not drive another pass.
            break;
        }
        if (path.lastDevice || result.stored == capacity) break;
        cursor = path;
    }
    // A failed closing check leaves the last observation diagnostic only.
    result.transfer = session.finishSession(status);
    if (result.transfer.status().ok()) {
#if ONEWIRE_EEPROM_PROFILE_DS28E05
        // Resume only from a successfully parked reservation.
        if (session.directGeneration_) path.generation = session.directGeneration_ + 2;
#endif
        cursor = path;
        result.canResume = !path.lastDevice;
        result.complete = path.lastDevice && !path.rejected;
        if (result.canResume) result.transfer.primary = full;
    }
    return result;
}

} // namespace onewireeeprom
