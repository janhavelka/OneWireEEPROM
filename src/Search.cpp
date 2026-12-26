// SPDX-License-Identifier: MIT
#include "Session.h"

namespace onewireeeprom {
namespace {
constexpr auto full = Status::Error(Err::BufferTooSmall, "More search capacity required");
constexpr auto stale = Status::Error(Err::StaleBinding, "Search route or population changed");
constexpr auto invalid = Status::Error(Err::InvalidArgument, "Invalid search request");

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

bool romBit(const RomId& rom, unsigned index) noexcept {
    return (rom[index / 8] & (1u << (index % 8))) != 0;
}

Status checkCursor(const SearchCursor& path, const BusRequest& request) noexcept {
    if (path.command != 0xf0 || path.filter || path.speed != WireSpeed::Standard ||
        path.lastDevice || path.lastDiscrepancy > 64 || path.lastFamilyDiscrepancy > 8)
        return invalid;
    if (!path.binding.bus) {
        if (path.binding.epoch || path.connection || path.generation || path.lastDiscrepancy ||
            path.lastFamilyDiscrepancy || path.discrepancies || path.rejected || path.rom != RomId{})
            return invalid;
    } else {
        if (path.binding.bus != request.binding.bus || path.binding.epoch != request.binding.epoch ||
            path.connection != request.connection) return stale;
        if (!path.generation || !path.lastDiscrepancy) return invalid;
        const auto pivot = path.lastDiscrepancy - 1u;
        if (!(path.discrepancies & (std::uint64_t{1} << pivot)) || romBit(path.rom, pivot))
            return invalid;
    }
    return Status::Ok();
}

// Keep ordinary inventory separate from any later profile-specific check
// of the raw bytes (in particular the DS28E04-100 address inputs).
Status romIntegrity(const RomId& rom) noexcept {
    if (!romCrcValid(rom)) return Status::Error(Err::Crc, "ROM CRC");
    if (!familyCode(rom)) return Status::Error(Err::LineFault, "Zero ROM family");
    return Status::Ok();
}
} // namespace

Status Session::searchPass(SearchCursor& path, bool& present) noexcept {
    const auto live = stamp();
    if (path.binding.bus && path.generation != live.generation) return stale;
    const auto reset = resetLine(present);
    if (!reset.ok()) return reset;
    SearchCursor next{};
    next.binding = live.binding;
    next.connection = live.connection;
    next.generation = live.generation;
    next.rejected = path.rejected;
    if (!present) {
        if (path.binding.bus) return Status::Error(Err::NoDevice, "Pending search branch vanished");
        next.lastDevice = true;
        path = next;
        return Status::Ok();
    }
    const auto sent = transferBlock(&next.command, nullptr, 1);
    if (!sent.ok()) return sent;

    // AN187 v1.1 Table 3. Follow the old prefix, take the pending one,
    // then explore zero first. Only the triplet path chooses a wire bit.
    for (unsigned i = 0; i < 64; ++i) {
        const auto position = static_cast<std::uint8_t>(i + 1);
        const auto mask = std::uint64_t{1} << i;
        const bool preferred = position < path.lastDiscrepancy ? romBit(path.rom, i)
                                                              : position == path.lastDiscrepancy;
        Triplet bits{};
        const auto status = call.triplet(preferred, bits);
        if (!status.ok()) return status;
        const bool split = !bits.first && !bits.complement;
        // A changed pair in the shared prefix could skip a subtree or
        // revisit a previously returned ROM, even with a valid CRC.
        if (position <= path.lastDiscrepancy &&
            (bits.direction != preferred || split != bool(path.discrepancies & mask))) return stale;
        if (split) {
            next.discrepancies |= mask;
            if (!bits.direction) {
                next.lastDiscrepancy = position;
                if (position <= 8) next.lastFamilyDiscrepancy = position;
            }
        }
        if (bits.direction) next.rom[i / 8] |= static_cast<std::uint8_t>(1u << (i % 8));
    }
    next.lastDevice = !next.lastDiscrepancy;
    path = next;
    return Status::Ok();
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
        const auto integrity = romIntegrity(path.rom);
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
        cursor = path;
        result.canResume = !path.lastDevice;
        result.complete = path.lastDevice && !path.rejected;
        if (result.canResume) result.transfer.primary = full;
    }
    return result;
}

} // namespace onewireeeprom
