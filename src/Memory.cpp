// SPDX-License-Identifier: MIT
#include "OneWireEEPROM/Memory.h"

#include "Session.h"
#include <algorithm>

namespace onewireeeprom {
namespace {
constexpr auto invalid = Status::Error(Err::InvalidArgument, "Invalid memory request");
constexpr auto outside = Status::Error(Err::OutOfRange, "Outside memory region");
constexpr auto unsupported = Status::Error(Err::UnsupportedProfile, "Unsupported exact profile or operation");
constexpr auto stale = Status::Error(Err::StaleBinding, "Stale memory source");
constexpr auto denied = Status::Error(Err::Protected, "Insufficient physical authority");
constexpr auto power = Status::Error(Err::PowerUnavailable, "Unproved programming conditions");
constexpr Range registers{0x80, 8};

bool contains(Range outer, Range inner) noexcept {
    if (inner.offset < outer.offset) return false;
    const auto offset = inner.offset - outer.offset;
    return offset <= outer.length && inner.length <= outer.length - offset;
}
} // namespace

Status checkRange(const Profile& profile, Region region, std::size_t offset,
                  std::size_t length, Range& physical) noexcept {
    if (!knownProfile(profile)) return unsupported;
    Range space{0, profile.capacity};
    if (region.kind == RegionKind::Control && profile.controls) space = registers;
    else if (region.kind != RegionKind::Ordinary) return unsupported;

    const auto part = region.physical;
    if (!contains(space, part) || offset > part.length || length > part.length - offset)
        return outside;
    physical = {part.offset + offset, length};
    return Status::Ok();
}

Status nextUnit(const Profile& profile, Region region, std::size_t offset,
                std::size_t remainingBytes, Boundary boundary, Unit& unit) noexcept {
    Range slice{};
    const auto checked = checkRange(profile, region, offset, remainingBytes, slice);
    if (!checked.ok()) return checked;

    std::size_t width{};
    switch (boundary) {
    case Boundary::Page: width = region.kind == RegionKind::Control ? registers.length : profile.pageBytes; break;
    case Boundary::Scratchpad: width = profile.scratchpadBytes; break;
    case Boundary::Programming: width = profile.unitBytes; break;
    }
    if (!width) return invalid;
    const auto within = slice.offset % width;
    slice.length = std::min(slice.length, width - within);
    unit = slice.length ? Unit{{slice.offset - within, width}, width, slice} : Unit{};
    return Status::Ok();
}

Status checkWindow(const Transport& port, const Profile& profile, OperatingWindow w) noexcept {
    if (!port.envelope || w.envelopeId != port.envelope->id) return stale;
    if (w.participant != profile.id || !fitsProfile(profile, *port.envelope) ||
        w.minimumC > w.maximumC || w.minimumC < profile.minimumC || w.maximumC > profile.maximumC ||
        w.minimumMv > w.maximumMv || w.minimumMv < profile.minimumMv || w.maximumMv > profile.maximumMv)
        return unsupported;
    return Status::Ok();
}

bool sameDeclaration(Identity a, const OperatingWindow& x, Identity b, const OperatingWindow& y) noexcept {
    return a.profile == b.profile && a.provenance == b.provenance &&
           x.envelopeId == y.envelopeId && x.participant == y.participant &&
           x.minimumMv == y.minimumMv && x.maximumMv == y.maximumMv &&
           x.minimumC == y.minimumC && x.maximumC == y.maximumC;
}

bool sameSource(const MemorySource& a, const MemorySource& b) noexcept {
    return same(a.binding, b.binding) && matches(a.route, b.route) &&
           a.connection == b.connection && a.rom == b.rom && a.content == b.content &&
           sameDeclaration(a.identity, a.window, b.identity, b.window);
}

namespace {
bool covers(const Profile& profile, Region allowed, Region needed) noexcept {
    Range checked{};
    return allowed.kind == needed.kind && checkRange(profile, allowed, 0, allowed.physical.length, checked).ok()
           && contains(checked, needed.physical);
}

Status footprint(const MemoryRequest& request, MemoryPlan& plan) noexcept {
    const auto& profile = *plan.profile;
    const auto part = request.region;
    const auto span = request.span;
    const auto op = request.operation;
    const auto checked = checkRange(profile, part, span.offset, span.length, plan.physical);
    if (!checked.ok()) return checked;

    const bool control = op == MemoryOp::ReadControls || op == MemoryOp::Activate;
    if (control != (part.kind == RegionKind::Control) || op > MemoryOp::Recover ||
        (op == MemoryOp::Prepare && !profile.controls) ||
        (op == MemoryOp::Recover && profile.id != ProfileId::Ds24b33)) return unsupported;

    plan.extent = plan.physical;
    const auto start = plan.physical.offset;
    if (op == MemoryOp::ReadControls && span.length != registers.length) return invalid;
    if (op == MemoryOp::Activate && (span.length != 1 || start - registers.offset >=
                                    profile.capacity / profile.pageBytes)) return invalid;
    if ((op == MemoryOp::Prepare || op == MemoryOp::Recover) &&
        (start % profile.pageBytes || span.length != profile.pageBytes)) return invalid;

    const auto first = nextUnit(profile, part, span.offset, span.length, Boundary::Programming, plan.first);
    if (!first.ok()) return first;
    plan.risk = Range{};
    if (!span.length) return Status::Ok();
    if (op == MemoryOp::Read || op == MemoryOp::ReadControls) {
        plan.acquisitions = op == MemoryOp::Read ? 1u : 2u;
        if (plan.acquisitions == 2) plan.workspaceBytes = span.length;
        return Status::Ok();
    }

    auto unit = plan.first;
    auto& extent = plan.extent;
    extent = unit.physical;
    for (auto done = unit.slice.length; done < span.length; done += unit.slice.length) {
        const auto next = nextUnit(profile, part, span.offset + done, span.length - done,
                                   Boundary::Programming, unit);
        if (!next.ok()) return next;
        extent.length += unit.physical.length;
    }
    const auto units = extent.length / profile.unitBytes;
    if (op == MemoryOp::Corroborate) {
        plan.acquisitions = 2 * units;
        plan.workspaceBytes = 2 * profile.unitBytes;
        return contains(part.physical, extent) ? Status::Ok() : denied;
    }

    plan.risk = extent;
    plan.copies = op == MemoryOp::Recover ? 2 : units;
    plan.records = plan.copies;
    plan.copy = profile.copy;
    // Keep collateral permission changes distinct from bytes programmed.
    if (op == MemoryOp::Activate) {
        const auto page = (start - registers.offset) * profile.pageBytes;
        plan.additional = Region{RegionKind::Ordinary, {page, profile.pageBytes}};
    } else if (profile.controls) {
        plan.additional = Region{RegionKind::Control, registers};
    }

    const auto extra = plan.additional ? plan.additional->physical.length : 0;
    plan.acquisitions = 4 * plan.copies + (extra ? 2 : 0);
    // Retain every preimage once. Reuse the comparison buffers for
    // staging, TA/E/S, CRC and verification. Recovery reuses the page.
    plan.workspaceBytes = extent.length + extra + std::max(extra, profile.unitBytes) + profile.unitBytes + 5;
    if (!contains(part.physical, extent)) return denied;
    if (!plan.copy) return unsupported;
    return Status::Ok();
}

// Match Session::transferBlock. A frame beyond the block maximum can
// always fall back to individual slots. Splitting it cannot cost more.
std::uint32_t callbacks(std::size_t length, std::size_t maximum) noexcept {
    return length <= maximum ? 1u : static_cast<std::uint32_t>(8 * length);
}

Status budgetMemory(const Transport& port, const MemoryRequest& request, MemoryPlan& plan) noexcept {
    TransportPlan pass{};
    const auto status = searchPlan(port, 1, request.borrowed, pass);
    if (!status.ok()) return status;
    const auto tx = [&](std::size_t bytes) { return callbacks(bytes, port.maxTxBytes); };
    const auto rx = [&](std::size_t bytes) { return callbacks(bytes, port.maxRxBytes); };
    const auto match = 1u + tx(9);
    const auto read = [&](std::size_t bytes) {
        return 2 * pass.commands + match + tx(3) + rx(bytes);
    };

    // Both compiled profiles have at most 16 units and 512 bytes.
    // Count wire callbacks before applying the backend time multiplier.
    TransportPlan call{};
    call.borrowed = request.borrowed;
    if (!plan.copies) {
        const auto bytes = request.operation == MemoryOp::Corroborate
                               ? plan.profile->unitBytes : plan.extent.length;
        call.commands = static_cast<std::uint32_t>(plan.acquisitions) * read(bytes);
    } else {
        const auto width = plan.profile->unitBytes;
        const auto crc = plan.profile->commands.scratchpadCrc == FrameCrc::Inverted16;
        // Write Scratchpad, Read Scratchpad, Copy with seven ordinary
        // E/S slots, completion. Only the powered callback emits bit 8.
        // confirmTarget consumes the preceding observation. Obtain a fresh
        // one before staging, then use reselectRom until completion.
        const auto stage = pass.commands + match + tx(3) + tx(width) + rx(2);
        const auto inspect = match + tx(1) + rx(3) + rx(width) + (crc ? rx(2) : 0u);
        const auto copy = match + tx(3) + 7u + rx(1);
        call.copy = plan.copy;
        call.calls = request.operation == MemoryOp::Recover ? 2u : 1u;
        call.gapUs = request.gapUs;
        const auto units = static_cast<std::uint32_t>(plan.copies / call.calls);
        call.commands = units * (4u * read(width) + stage + inspect + copy);
        if (plan.additional) call.commands += 2u * read(plan.additional->physical.length);
    }
    plan.commandsPerCall = call.commands;
    return estimateJob(port, call, plan.copies / call.calls, plan.bounds);
}
} // namespace

Status planMemory(const MemoryRequest& request, MemoryPlan& plan,
                  const ControlObservation* observation) noexcept {
    plan = {};
    const auto& source = request.source;
    plan.profile = resolveProfile(source.identity, source.rom);
    if (!plan.profile) return unsupported;
    const auto& profile = *plan.profile;
    if (!profile.controls) plan.protection = Protection::NoControls;
    const auto status = footprint(request, plan);
    if (!status.ok()) return status;
    if (request.operation == MemoryOp::Recover ? !request.borrowed : request.gapUs != 0) return invalid;
    const auto* port = Session::transport(source.binding);
    const auto& w = source.window;
    if (!port || !source.connection || !matches(source.route, port->line)) return stale;
    const auto window = checkWindow(*port, profile, w);
    if (!window.ok()) return window;
    if (!request.span.length) return Status::Ok();
    if (profile.controls && observation && source.content && sameSource(source, observation->source) &&
        observation->state >= Protection::Open && observation->state <= Protection::Locked &&
        covers(profile, observation->region, {request.region.kind, plan.extent}))
        plan.protection = observation->state;

    // A window can be narrower than the absolute limits for the part.
    if (plan.copy) {
        if (!port->circuit || (port->switched && !plan.copy->offsetUs)) return power;
        plan.copy->floorMv = w.minimumMv;
        plan.copy->ceilingMv = w.maximumMv;
    }
    return budgetMemory(*port, request, plan);
}

Status checkGrant(const MemoryRequest& request, const MemoryGrant& grant,
                  std::optional<Trigger> trigger) noexcept {
    MemoryPlan plan{};
    const auto status = planMemory(request, plan);
    if (!status.ok()) return status;
    const auto& source = request.source;
    if (!sameSource(source, grant.source)) return stale;
    const Region primary{request.region.kind, plan.extent};
    if (grant.operation != request.operation || grant.copies < plan.copies ||
        !covers(*plan.profile, grant.allowed, primary)) return denied;
    if (plan.additional && (!grant.additional ||
        !covers(*plan.profile, *grant.additional, *plan.additional))) return denied;

    if (trigger) {
        const auto width = plan.profile->unitBytes;
        const auto unit = trigger->physical;
        if (trigger->charged >= plan.copies || unit.length != width ||
            unit.offset % width || !contains(*plan.risk, unit)) return denied;
        // An ordinary equal skip can advance without a wear charge.
        // Preparation never skips. Only D036 can repeat the same page.
        const auto ordinal = (unit.offset - plan.risk->offset) / width;
        if (request.operation != MemoryOp::Edit && trigger->skipped) return denied;
        if (request.operation != MemoryOp::Recover &&
            (trigger->charged > ordinal || trigger->skipped != ordinal - trigger->charged)) return denied;
    }
    const auto* port = Session::transport(source.binding);
    if (!port) return stale;
    Dispatch dispatch{};
    dispatch.line = port->line;
    dispatch.envelope = port->envelope;
    dispatch.circuit = plan.copy ? port->circuit : nullptr;
    return checkOwner(port->owner(port->ownerContext), dispatch, source.connection, source.rom);
}

Status checkStorage(const MemoryRequest& request, MemoryStorage storage) noexcept {
    MemoryPlan plan{};
    const auto status = planMemory(request, plan);
    if (!status.ok()) return status;
    const auto op = request.operation;
    const auto payload = op == MemoryOp::Prepare || op == MemoryOp::Activate ? 0 : request.span.length;
    const bool expected = storage.expected || storage.expectedBytes || op == MemoryOp::Recover;
    if (expected && op != MemoryOp::Edit && op != MemoryOp::Recover) return invalid;
    if (storage.payloadBytes < payload || storage.workspaceBytes < plan.workspaceBytes ||
        storage.count < plan.records || (expected && storage.expectedBytes < plan.risk->length))
        return Status::Error(Err::BufferTooSmall, "Incomplete memory storage");
    if (storage.count > SIZE_MAX / sizeof(UnitResult) ||
        reinterpret_cast<std::uintptr_t>(storage.records) % plan.recordAlignment) return invalid;

    // Compare byte intervals without dereferencing, indexing across
    // unrelated objects or forming an unchecked end pointer.
    struct Buffer { const void* data; std::size_t length; };
    const Buffer buffers[]{{storage.payload, storage.payloadBytes},
                           {storage.workspace, storage.workspaceBytes},
                           {storage.records, storage.count * sizeof(UnitResult)},
                           {storage.expected, storage.expectedBytes}};
    for (const auto& current : buffers) {
        if (!current.length) continue;
        const auto start = reinterpret_cast<std::uintptr_t>(current.data);
        if (!current.data || current.length > UINTPTR_MAX - start) return invalid;
        for (const auto& previous : buffers) {
            if (&previous == &current) break;
            const auto prior = reinterpret_cast<std::uintptr_t>(previous.data);
            if (previous.length && prior < start + current.length && start < prior + previous.length)
                return invalid;
        }
    }
    return Status::Ok();
}

Status checkPreparation(const MemoryRequest& activation, const Preparation& preparation) noexcept {
    if (activation.operation != MemoryOp::Activate) return invalid;
    MemoryPlan plan{};
    const auto status = planMemory(activation, plan);
    if (!status.ok()) return status;
    if (!activation.source.content || !sameSource(activation.source, preparation.source)) return stale;
    const auto page = plan.additional->physical;
    if (preparation.page.offset != page.offset || preparation.page.length != page.length)
        return denied;
    const auto& rows = preparation.rows;
    // D027. Two control reads and four acquisitions per row. Each
    // acquisition sends two search opcodes, Match and F0/TA. Each row
    // adds a new search and three selected scratchpad commands.
    const auto& transfer = preparation.transfer;
    const auto reads = 2 + 4 * rows.size();
    const auto tx = reads * (2 + 9 + 3) + rows.size() * (1 + 20 + 10 + 13);
    const auto rx = reads * 8 + rows.size() * (2 + 13 + 1);
    if (!transfer.cleanup || transfer.txBytes != tx || transfer.rxBytes != rx) return denied;
    const auto history = summarizeWrite(page, page, rows.data(), rows.size(), transfer);
    if (!history.status().ok() || history.confirmedCopies != rows.size()) return denied;
    for (const auto& row : rows)
        if (row.physical.length != plan.profile->unitBytes || row.attempt != AttemptKind::Preparation)
            return denied;
    for (const auto byte : preparation.verified)
        if (byte != 0xff) return denied;
    return Status::Ok();
}

} // namespace onewireeeprom
