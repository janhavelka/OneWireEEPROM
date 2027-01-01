// SPDX-License-Identifier: MIT
#include "OneWireEEPROM/Driver.h"
#include "OneWireEEPROM/Crc.h"

#include "Session.h"
#include "Ds2430a.h"
#include "Tmf.h"
#include "EpromRead.h"
#include "Ds28ec20.h"
#include "Ds28e04.h"
#include "Ds28e05.h"
#include <algorithm>

namespace onewireeeprom {

// Only the dedicated Driver entries can populate this context. Neither
// the ordinary write nor staging-only path can request a register copy.
struct Provision {
    ProtectionPermit& permit;
    MemoryOp operation;
    bool confirmed{true};
    std::uint8_t code{};
    std::uint8_t refreshPages{};
    const Preparation* prior{};
    Preparation* output{};

    bool needsRevision() const noexcept {
        return operation == MemoryOp::Prepare || operation == MemoryOp::Activate;
    }

    ControlCheck history() const noexcept {
        return {permit.grant.source, permit.generation, permit.expected, {0, 128}};
    }

    AttemptKind attempt() const noexcept {
        if (operation == MemoryOp::Prepare) return AttemptKind::Preparation;
        if (operation == MemoryOp::EditUser) return AttemptKind::UserBytes;
        if (operation == MemoryOp::EditEmulated) return AttemptKind::Emulated;
        return AttemptKind::Protection;
    }
};

namespace {
constexpr auto invalid = Status::Error(Err::InvalidArgument, "Invalid memory request");
constexpr auto outside = Status::Error(Err::OutOfRange, "Outside memory region");
constexpr auto unsupported = Status::Error(Err::UnsupportedProfile, "Unsupported exact profile or operation");
constexpr auto stale = Status::Error(Err::StaleBinding, "Stale memory source");
constexpr auto denied = Status::Error(Err::Protected, "Insufficient physical authority");
constexpr auto power = Status::Error(Err::PowerUnavailable, "Unproved programming conditions");
constexpr auto timeout = Status::Error(Err::Timeout, "Insufficient staging budget");
constexpr Range registers{0x80, 8};

constexpr bool registerPage(const Profile& profile) noexcept {
    return profile.protectionBlockBytes != 0;
}

constexpr Range controlUnit(const Profile& profile) noexcept {
    return registerPage(profile) ? Range{profile.capacity, profile.pageBytes} : registers;
}

bool contains(Range outer, Range inner) noexcept {
    if (inner.offset < outer.offset) return false;
    const auto offset = inner.offset - outer.offset;
    return offset <= outer.length && inner.length <= outer.length - offset;
}
} // namespace

bool supportsOperation(const Profile& profile, MemoryOp operation) noexcept {
    if (!knownProfile(profile)) return false;
    switch (operation) {
    case MemoryOp::Read:
    case MemoryOp::Corroborate: return profile.readImplemented;
    case MemoryOp::ReadTmex: return profile.readImplemented && isEprom(profile);
    case MemoryOp::ReadControls: return profile.readImplemented && profile.controls;
    case MemoryOp::Edit: return profile.writeImplemented;
    case MemoryOp::ReadLock:
    case MemoryOp::ReadApplication:
    case MemoryOp::Capture:
    case MemoryOp::CopyAndLock: return profile.id == ProfileId::Ds2430a;
    case MemoryOp::ProtectBlock: return blockControls(profile) && profile.writeImplemented;
    case MemoryOp::Recover: return profile.writeImplemented && profile.id == ProfileId::Ds24b33;
    case MemoryOp::EditUser: return profile.writeImplemented && profile.userByteEdit;
    case MemoryOp::ProtectPage:
    case MemoryOp::LockCopies:
        if (segmentRelease(profile)) return profile.writeImplemented;
        [[fallthrough]];
    case MemoryOp::Prepare:
    case MemoryOp::Activate:
    case MemoryOp::EditEmulated:
        return profile.writeImplemented && profile.pageProvisioning;
    }
    return false;
}

Status checkRange(const Profile& profile, Region region, std::size_t offset,
                  std::size_t length, Range& physical) noexcept {
    if (!knownProfile(profile)) return unsupported;
    if (clientSelection.optional && !profile.readImplemented && !profile.writeImplemented) return unsupported;
    Range space{0, profile.capacity};
    if (region.kind == RegionKind::Control && profile.controls) {
        space = controlUnit(profile);
#if OWE_EPROM
        if (profile.eprom) space = epromStatusSpace(*profile.eprom, region.physical.offset);
#endif
#ifdef OWE_TMF
        if (isTmf(profile)) space = tmfStatusSpace(profile.id, region.physical.offset);
#endif
    }
#ifdef OWE_DS2430A
    else if (profile.id == ProfileId::Ds2430a && region.kind == RegionKind::Otp)
        space = ds2430aRegister.physical;
    else if (profile.id == ProfileId::Ds2430a && region.kind == RegionKind::Lock)
        space = ds2430aLock.physical;
#endif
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

#ifdef OWE_TMF
    if (isTmf(profile) && region.kind == RegionKind::Control) {
        if (boundary != Boundary::Page) return unsupported;
        const auto fields = tmfStatusSpace(profile.id, slice.offset);
        const auto start = slice.offset - slice.offset % profile.pageBytes;
        const auto width = std::min(profile.pageBytes, fields.offset + fields.length - start);
        slice.length = std::min(slice.length, width - (slice.offset - start));
        unit = slice.length ? Unit{{start, width}, profile.pageBytes, slice} : Unit{};
        return Status::Ok();
    }
#endif
#if OWE_EPROM
    if (profile.eprom && region.kind == RegionKind::Control && boundary != Boundary::Page) return unsupported;
#endif
    std::size_t width{};
    switch (boundary) {
    case Boundary::Page: width = region.kind == RegionKind::Control ? controlUnit(profile).length : profile.pageBytes; break;
    case Boundary::Scratchpad: width = profile.scratchpadBytes; break;
    case Boundary::Programming: width = profile.unitBytes; break;
    case Boundary::Protection:
        if (registerPage(profile) && region.kind == RegionKind::Ordinary) width = profile.protectionBlockBytes;
#ifdef OWE_TMF
        if (isTmf(profile)) width = tmfMap(profile.id).blockBytes;
#endif
        break;
    }
    if (!width) return invalid;
#ifdef OWE_DS2430A
    if (region.kind == RegionKind::Otp) width = ds2430aRegister.physical.length;
    if (region.kind == RegionKind::Lock) width = ds2430aLock.physical.length;
#endif
    const auto within = slice.offset % width;
    slice.length = std::min(slice.length, width - within);
    unit = slice.length ? Unit{{slice.offset - within, width}, width, slice} : Unit{};
#ifdef OWE_TMF
    if (boundary == Boundary::Protection && slice.length)
        unit.physical.length = std::min(width, profile.capacity - unit.physical.offset);
#endif
    return Status::Ok();
}

Status checkWindow(const Transport& port, const Profile& profile, OperatingWindow w) noexcept {
    if (!port.envelope || w.envelopeId != port.envelope->id) return stale;
    if (!admitsTarget(profile, *port.envelope, w)) return unsupported;
    if (!linePower(port)) return power;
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

// Only these exact parts share aligned 0F/AA/55 framing. DS2433 has
// no production copy requirement. Its staging is tested with a private registry.
constexpr bool pageProtocol(ProfileId id) noexcept {
#if defined(ONEWIRE_EEPROM_PROFILE_DS2433) && ONEWIRE_EEPROM_PROFILE_DS2433
    if (id == ProfileId::Ds2433) return true;
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_DS24B33A) && ONEWIRE_EEPROM_PROFILE_DS24B33A
    if (id == ProfileId::Ds24b33A) return true;
#endif
    return id == ProfileId::Ds24b33;
}

constexpr bool hasBlockControls(const Profile& profile) noexcept {
    return isTmf(profile) || registerPage(profile);
}

// DS28EC20/A allow a raw F0 slice. TI always requires addressed A5
// evidence for data. Status and register reads use paired F0 frames.
constexpr bool usesPageCrc(const Profile& profile, MemoryOp operation = MemoryOp::Corroborate) noexcept {
#if defined(OWE_TMF) || OWE_DS28EC20
    return profile.commands.memoryCrc == FrameCrc::Inverted16 &&
           (operation != MemoryOp::Read || isTmf(profile));
#else
    (void)profile;
    (void)operation;
    return false;
#endif
}

Status footprint(const MemoryRequest& request, MemoryPlan& plan) noexcept {
    const auto& profile = *plan.profile;
    const auto part = request.region;
    const auto span = request.span;
    const auto op = request.operation;
    const auto checked = checkRange(profile, part, span.offset, span.length, plan.physical);
    if (!checked.ok()) return checked;
#if OWE_EPROM
    if (profile.eprom) return epromFootprint(request, plan);
#endif

#ifdef OWE_DS2430A
    if (part.kind == RegionKind::Otp || part.kind == RegionKind::Lock)
        return applicationFootprint(request, plan);
#endif
#ifdef OWE_TMF
    if (isTmf(profile)) {
        if (op == MemoryOp::ReadControls && part.kind == RegionKind::Control) {
            if (!span.length) return invalid;
            plan.extent = plan.physical;
            plan.risk = Range{};
            plan.acquisitions = 2;
            plan.workspaceBytes = span.length;
            plan.first = {plan.extent, 1, plan.extent};
            return Status::Ok();
        }
        if (op != MemoryOp::Read && op != MemoryOp::Corroborate && op != MemoryOp::Edit)
            return unsupported;
    }
#endif
#if ONEWIRE_EEPROM_PROFILE_DS28E05
    if (segmentRelease(profile) && part.kind == RegionKind::Control)
        return planSegmentControl(request, plan);
#endif
    const bool blockChange = op == MemoryOp::ProtectBlock;
    if (blockChange && !blockControls(profile)) return unsupported;
    const bool pageControl = op == MemoryOp::Activate || op == MemoryOp::ProtectPage || blockChange;
    const bool control = op == MemoryOp::ReadControls || pageControl ||
                         op == MemoryOp::LockCopies || op == MemoryOp::EditUser;
    if (control != (part.kind == RegionKind::Control) || (op > MemoryOp::EditEmulated && !blockChange) ||
        ((op == MemoryOp::Prepare || op == MemoryOp::EditEmulated) && !profile.controls) ||
        (op == MemoryOp::Recover && profile.id != ProfileId::Ds24b33)) {
        // Report a known whole page even though D036 is original-only.
        if (op == MemoryOp::Recover && part.kind == RegionKind::Ordinary && pageProtocol(profile.id) &&
            plan.physical.length == profile.pageBytes && plan.physical.offset % profile.pageBytes == 0)
            plan.risk = plan.extent = plan.physical;
        return unsupported;
    }

    plan.extent = plan.physical;
    const auto start = plan.physical.offset;
    const auto admin = controlUnit(profile);
    if (op == MemoryOp::ReadControls && span.length != admin.length) return invalid;
    const auto controlWidth = registerPage(profile) ? profile.protectionBlockBytes : profile.pageBytes;
    const auto controlCount = profile.capacity / controlWidth;
    if (pageControl && (span.length != 1 || start - admin.offset >= controlCount)) return invalid;
    if (op == MemoryOp::LockCopies && blockControls(profile)) return unsupported;
    if (op == MemoryOp::LockCopies && (span.length != 1 || start - admin.offset != controlCount)) return invalid;
    if (registerPage(profile) && op == MemoryOp::EditUser) return unsupported;
    if (op == MemoryOp::EditUser && (!span.length || start < 0x86)) return invalid;
    if (op == MemoryOp::EditEmulated &&
        (!span.length || span.length > profile.pageBytes - start % profile.pageBytes)) return invalid;
    if ((op == MemoryOp::Prepare || op == MemoryOp::Recover) &&
        (start % profile.pageBytes || span.length != profile.pageBytes)) return invalid;

    const auto first = nextUnit(profile, part, span.offset, span.length, Boundary::Programming, plan.first);
    if (!first.ok()) return first;
    plan.risk = Range{};
    if (!span.length) return Status::Ok();
    if (op == MemoryOp::ReadControls || (op == MemoryOp::Read && !profile.pairedReads && !usesPageCrc(profile, op))) {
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
    if (op == MemoryOp::Read || op == MemoryOp::Corroborate) {
        const auto frames = usesPageCrc(profile, op) ? 1u : 2u;
        plan.acquisitions = frames * units;
        plan.workspaceBytes = frames * profile.unitBytes;
        return contains(part.physical, extent) ? Status::Ok() : denied;
    }

    plan.risk = extent;
    plan.copies = op == MemoryOp::Recover ? 2 : units;
    plan.records = plan.copies;
    if (op == MemoryOp::Recover)
        plan.recoveryBytes = sizeof(InterruptedPage) + sizeof(PageRecovery) + sizeof(RecoveryPermit) +
                             sizeof(std::uint64_t); // Live owner continuity counter.
    plan.copy = profile.copy;
    if (hasBlockControls(profile) && !control) {
        // Count full blocks in chip coordinates, including a short final TI block.
        Unit firstBlock{}, lastBlock{};
        auto status = nextUnit(profile, part, span.offset, span.length, Boundary::Protection, firstBlock);
        if (status.ok())
            status = nextUnit(profile, part, span.offset + span.length - 1, 1, Boundary::Protection, lastBlock);
        if (!status.ok()) return status;
        const auto begin = firstBlock.physical.offset;
        const auto end = lastBlock.physical.offset + lastBlock.physical.length;
        plan.protectionScope.blocks = {begin, end - begin};
#ifdef OWE_TMF
        if (isTmf(profile)) {
            const auto map = tmfMap(profile.id);
            plan.protectionScope.lock = {map.lock, 1};
            plan.additional = Region{RegionKind::Control, {map.controls.offset + begin / map.blockBytes,
                                     1 + (lastBlock.physical.offset - begin) / map.blockBytes}};
            // Both status pairs reuse the comparison pages.
            plan.acquisitions = 4 + 2 * plan.copies;
            plan.workspaceBytes = extent.length + 2 * profile.pageBytes;
            if (!contains(part.physical, extent)) return denied;
            return plan.copy ? Status::Ok() : unsupported;
        }
#endif
        plan.additional = Region{RegionKind::Control, admin};
    } else if (pageControl) {
        const Range affected{(start - admin.offset) * controlWidth, controlWidth};
        if (blockControls(profile)) plan.protectionScope.blocks = affected;
        plan.additional = Region{RegionKind::Ordinary, affected};
    } else if (profile.controls && !control) {
        plan.additional = Region{RegionKind::Control, registers};
    }

    const auto extra = plan.additional && op != MemoryOp::ProtectPage && !blockChange
                           ? plan.additional->physical.length : 0;
    plan.acquisitions = (usesPageCrc(profile) && !control ? 2 : 4) * plan.copies + (extra ? 2 : 0);
    // Retain every preimage once. Reuse the comparison buffers for
    // staging, TA/E/S, CRC and verification. Recovery reuses the page.
    plan.workspaceBytes = extent.length + extra + std::max(extra, profile.unitBytes) + profile.unitBytes + 5;
#ifdef OWE_DS2430A
    if (profile.id == ProfileId::Ds2430a) plan.workspaceBytes = 3 * profile.unitBytes;
#endif
#if ONEWIRE_EEPROM_PROFILE_DS28E05
    // A segment cannot hold a spent 64-bit arm ticket. Keep all tickets
    // beyond the paired control buffers and the live data preimages.
    if (segmentRelease(profile))
        plan.workspaceBytes = extent.length + 2 * extra + units * sizeof(std::uint64_t);
#endif
    if (!contains(part.physical, extent)) return denied;
    if (!plan.copy) return unsupported;
    return Status::Ok();
}

// F0 and A5 carry TA1/TA2 unless the selected protocol uses one address byte.
constexpr std::size_t readHeaderBytes(const Profile& profile) noexcept {
    return clientSelection.optional && profile.commands.addressOrder == AddressOrder::Single ? 2 : 3;
}


Status budgetMemory(const Transport& port, const MemoryRequest& request, MemoryPlan& plan) noexcept {
    TransportPlan pass{};
    const auto status = searchPlan(port, 1, request.borrowed, pass);
    if (!status.ok()) return status;
    const auto tx = [&](std::size_t bytes) { return callbacks(bytes, port.maxTxBytes); };
    const auto rx = [&](std::size_t bytes) { return callbacks(bytes, port.maxRxBytes); };
    const auto match = 1u + tx(9);
    const auto headerBytes = readHeaderBytes(*plan.profile);
    const auto read = [&](std::size_t bytes) {
        // A nonempty F0 stream can span multiple RX blocks under one
        // Match. Other commands still use the unsplit fallback above.
        const auto blocks = port.maxRxBytes
            ? static_cast<std::uint32_t>(1 + (bytes - 1) / port.maxRxBytes) : rx(bytes);
        return 2 * pass.commands + match + tx(headerBytes) + blocks;
    };

    const bool pageCrc = plan.regionKind == RegionKind::Ordinary &&
                         usesPageCrc(*plan.profile, request.operation);
    // The largest current profile has 256 pages.
    // Count wire callbacks before applying the backend time multiplier.
    TransportPlan call{};
    call.borrowed = request.borrowed;
#ifdef OWE_DS2430A
    if (plan.profile->id == ProfileId::Ds2430a && (plan.copies || plan.regionKind != RegionKind::Ordinary)) {
        // Register reads use the same split RX blocks as F0. Staging
        // uses one unsplit TX and echo, then one opcode and seven key slots.
        const auto state = 2u * read(1) + (request.operation == MemoryOp::ReadLock ? 0u : 2u * read(8));
        if (plan.copies) {
            const auto width = plan.extent.length;
            call.copy = plan.copy;
            call.commands = (request.operation == MemoryOp::Edit ? 4u * read(width) : 2u * state) +
                pass.commands + 3u * match + 2u * tx(2) + tx(width) + rx(width) + tx(1) + 7u;
        } else {
            call.commands = state + (request.operation == MemoryOp::Capture ? 2u * read(32) : 0u);
        }
    } else
#endif
#if OWE_EPROM
    if (plan.profile->eprom) {
        call.commands = epromCommands(request, plan, read, rx);
    } else
#endif
#if ONEWIRE_EEPROM_PROFILE_DS28E05
    if (plan.copies && segmentRelease(*plan.profile)) {
        const auto stage = pass.commands + match + tx(3) + tx(2) + rx(2);
        const auto pairs = plan.regionKind == RegionKind::Control ? 1u : 2u;
        call.copy = plan.copy;
        call.commands = 2 * read(plan.profile->pageBytes) + static_cast<std::uint32_t>(plan.copies) *
                        (pairs * 2 * read(2) + stage + 7 + rx(1));
    } else
#endif
    if (!plan.copies) {
        const auto bytes = pageCrc || plan.profile->pairedReads || request.operation == MemoryOp::Corroborate
                               ? plan.profile->unitBytes : plan.extent.length;
        call.commands = static_cast<std::uint32_t>(plan.acquisitions) * (read(bytes) + (pageCrc ? rx(2) : 0u));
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
        const auto evidence = pageCrc ? read(width) + rx(2) : 2u * read(width);
        // Only TI reinspects TA, AA, E/S and the echo after completion.
        call.commands = units * (2u * evidence + stage + inspect + copy);
#ifdef OWE_TMF
        if (isTmf(*plan.profile)) call.commands += units * inspect + 2u * read(1);
#endif
        if (plan.additional && request.operation != MemoryOp::ProtectPage && request.operation != MemoryOp::ProtectBlock)
            call.commands += 2u * read(plan.additional->physical.length);
    }
    plan.commandsPerCall = call.commands;
    return estimateJob(port, call, plan.copies / call.calls, plan.bounds, true);
}
} // namespace

Status planMemory(const MemoryRequest& request, MemoryPlan& plan,
                  const ControlObservation* observation) noexcept {
    plan = {};
    plan.regionKind = request.region.kind;
    const auto& source = request.source;
    plan.profile = resolveProfile(source.identity, source.rom);
    if (!plan.profile) return unsupported;
    const auto& profile = *plan.profile;
    if (!profile.controls) plan.protection = Protection::NoControls;
    const auto status = footprint(request, plan);
    if (!status.ok()) return status;
    // Keep known exposure on refusal. Even an empty edit needs a writable profile.
    if (!supportsOperation(profile, request.operation)) return unsupported;
    if (request.operation == MemoryOp::Recover ? !request.borrowed : request.gapUs != 0) return invalid;
    const auto* port = Session::transport(source.binding);
    const auto& w = source.window;
    if (!port || !source.connection || !matches(source.route, port->line)) return stale;
    const auto window = checkWindow(*port, profile, w);
    if (!window.ok()) return window;
#if OWE_DS28E04
    if (profile.externalAddress) {
        const auto declared = checkExternal(source.binding, source.identity, source.rom, w, plan.copies != 0);
        if (!declared.ok()) return declared;
    }
#endif
    if (!request.span.length) return Status::Ok();
    if (profile.controls && !isTmf(profile) && observation && source.content && sameSource(source, observation->source) &&
        observation->state >= Protection::Open && observation->state <= Protection::Locked &&
        covers(profile, observation->region, {plan.regionKind, plan.extent}))
        plan.protection = observation->state;

    // A window can be narrower than the absolute limits for the part.
    if (plan.copy) {
        if (!port->circuit || (port->switched && !plan.copy->offsetUs)) return power;
        if (!linePower(*port, &profile)) return power;
#if ONEWIRE_EEPROM_PROFILE_DS28E05
        if (segmentRelease(profile)) {
            // Rev 3 p. 3 note 18 defines a distinct loaded floor.
            if (port->circuit->floorMv < plan.copy->floorMv) return power;
            plan.copy->residualProof = true;
        } else
#endif
        if (clientSelection.optional && profile.residual) {
            if (!profile.residual(*port->circuit)) return power;
            plan.copy->floorMv = port->circuit->floorMv;
            plan.copy->residualProof = true;
        } else {
            plan.copy->floorMv = w.minimumMv;
        }
        plan.copy->ceilingMv = w.maximumMv;
    }
    return budgetMemory(*port, request, plan);
}

namespace {
Status checkScope(const MemoryRequest& request, const MemoryPlan& plan, const MemoryGrant& grant,
                  std::optional<Trigger> trigger) noexcept {
    const auto& source = request.source;
    if (!sameSource(source, grant.source)) return stale;
    const Region primary{plan.regionKind, plan.extent};
    if (grant.operation != request.operation || grant.copies < plan.copies ||
        !covers(*plan.profile, grant.allowed, primary)) return denied;
    if (plan.additional && (!grant.additional ||
        !covers(*plan.profile, *grant.additional, *plan.additional))) return denied;

    if (request.operation == MemoryOp::EditUser &&
        (grant.copies != plan.copies || grant.additional || grant.protectionScope.blocks.length ||
         grant.protectionScope.lock.length)) return denied;
    const auto& need = plan.protectionScope;
    if (hasBlockControls(*plan.profile) && need.blocks.length) {
        const auto& have = grant.protectionScope;
        if (!contains({0, plan.profile->capacity}, have.blocks) || !contains(have.blocks, need.blocks) ||
            need.lock.offset != have.lock.offset || need.lock.length != have.lock.length) return denied;
        if ((request.operation == MemoryOp::ProtectBlock ||
             (segmentRelease(*plan.profile) && plan.regionKind == RegionKind::Control)) &&
            (have.blocks.length != need.blocks.length || grant.allowed.physical.length != plan.extent.length ||
             grant.additional->physical.length != plan.additional->physical.length)) return denied;
    }
#if OWE_EPROM
    if (request.operation == MemoryOp::ReadTmex) {
        const auto needed = plan.protectionScope.lock;
        const auto allowed = grant.protectionScope.lock;
        if (needed.offset != allowed.offset || needed.length != allowed.length) return denied;
    }
#endif
    if (trigger) {
        const auto width = plan.first.physical.length;
        const auto unit = trigger->physical;
        if (trigger->charged >= plan.copies || !width || unit.length != width ||
            unit.offset % width || !contains(*plan.risk, unit)) return denied;
        // An ordinary equal skip can advance without a wear charge.
        // Preparation never skips. Only D036 can repeat the same page.
        const auto ordinal = (unit.offset - plan.risk->offset) / width;
        if (request.operation != MemoryOp::Edit && request.operation != MemoryOp::EditEmulated &&
            trigger->skipped) return denied;
        if (request.operation != MemoryOp::Recover &&
            (trigger->charged > ordinal || trigger->skipped != ordinal - trigger->charged)) return denied;
    }
    return Status::Ok();
}
} // namespace

#ifdef OWE_DS2430A
Status checkApplicationScope(const MemoryRequest& request, const MemoryPlan& plan,
                             const MemoryGrant& grant, const MemoryGrant* eeprom) noexcept {
    const auto status = checkScope(request, plan, grant, {});
    if (!status.ok() || !eeprom) return status;
    const Region memory{RegionKind::Ordinary, {0, 32}};
    if (!sameSource(request.source, eeprom->source)) return stale;
    if (eeprom->operation != MemoryOp::Corroborate || !covers(*plan.profile, eeprom->allowed, memory))
        return denied;
    return Status::Ok();
}
#endif

Status checkGrant(const MemoryRequest& request, const MemoryGrant& grant,
                  std::optional<Trigger> trigger) noexcept {
    MemoryPlan plan{};
    auto status = planMemory(request, plan);
    if (status.ok()) status = checkScope(request, plan, grant, trigger);
    if (!status.ok()) return status;
    const auto& source = request.source;
    const auto* port = Session::transport(source.binding);
    if (!port) return stale;
    Dispatch dispatch{};
    dispatch.line = port->line;
    dispatch.envelope = port->envelope;
    dispatch.circuit = plan.copy ? port->circuit : nullptr;
    return checkOwner(port->owner(port->ownerContext), dispatch, source.connection, source.rom);
}

namespace {
// Compare byte intervals without dereferencing, indexing across
// unrelated objects or forming an unchecked end pointer.
struct Buffer { const void* data; std::size_t length; };

// An untouched receive byte must disagree with the comparison reference.
void primeComparison(std::uint8_t* bytes, const std::uint8_t* reference, std::size_t count) noexcept {
    for (std::size_t i = 0; i < count; ++i) bytes[i] = static_cast<std::uint8_t>(~reference[i]);
}

template<std::size_t N>
Status checkBuffers(const Buffer (&buffers)[N]) noexcept {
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

Status checkStorage(const MemoryRequest& request, const MemoryPlan& plan, MemoryStorage storage,
                    const MemoryGrant* grant = nullptr, const ControlCheck* history = nullptr,
                    const Provision* provision = nullptr, bool omitPayload = false, Buffer output = {}) noexcept {
    const auto op = request.operation;
    const auto payload = omitPayload || op == MemoryOp::Prepare || op == MemoryOp::Activate ||
                         op == MemoryOp::ProtectPage || op == MemoryOp::ProtectBlock || op == MemoryOp::LockCopies ? 0 : request.span.length;
    if (!payload && request.span.length && storage.payloadBytes) return invalid;
    const bool expected = storage.expected || storage.expectedBytes || op == MemoryOp::Recover;
    if (op == MemoryOp::ProtectBlock && storage.expectedBytes != ecRegisters.length) return invalid;
    if (expected && op != MemoryOp::ProtectBlock && op != MemoryOp::Edit && op != MemoryOp::EditEmulated && op != MemoryOp::Recover)
        return invalid;
    if (storage.payloadBytes < payload || storage.workspaceBytes < plan.workspaceBytes ||
        storage.count < plan.records || (expected && storage.expectedBytes < plan.risk->length))
        return Status::Error(Err::BufferTooSmall, "Incomplete memory storage");
    if (storage.count > SIZE_MAX / sizeof(UnitResult) ||
        reinterpret_cast<std::uintptr_t>(storage.records) % plan.recordAlignment) return invalid;

    const Buffer buffers[]{{storage.payload, storage.payloadBytes},
                           {storage.workspace, storage.workspaceBytes},
                           {storage.records, storage.count * sizeof(UnitResult)},
                           {storage.expected, storage.expectedBytes},
                           {&request, sizeof request},
                           {grant, grant && !provision ? sizeof *grant : 0},
                           {history, history ? sizeof *history : 0},
                           {provision ? &provision->permit : nullptr, provision ? sizeof(ProtectionPermit) : 0},
                           {provision ? provision->prior : nullptr, provision && provision->prior ? sizeof(Preparation) : 0},
                           {provision ? provision->permit.pageRevision : nullptr,
                            provision && provision->permit.pageRevision ? sizeof(std::uint64_t) : 0},
                           output};
    return checkBuffers(buffers);
}

} // namespace

Status checkStorage(const MemoryRequest& request, MemoryStorage storage) noexcept {
    MemoryPlan plan{};
    const auto status = planMemory(request, plan);
#ifdef OWE_DS2430A
    // Dedicated fixed-size results own their images and unit evidence.
    if (status.ok() && plan.profile->id == ProfileId::Ds2430a && plan.regionKind != RegionKind::Ordinary)
        return storage.payload || storage.payloadBytes || storage.workspace || storage.workspaceBytes ||
               storage.records || storage.count || storage.expected || storage.expectedBytes ? invalid : Status::Ok();
#endif
    return status.ok() ? checkStorage(request, plan, storage) : status;
}

Status checkPreparation(const MemoryRequest& activation, const Preparation& preparation) noexcept {
    if (activation.operation != MemoryOp::Activate) return invalid;
    MemoryPlan plan{};
    const auto status = planMemory(activation, plan);
    if (!status.ok()) return status;
    if (!activation.source.content || !sameSource(activation.source, preparation.source)) return stale;
    const auto page = plan.additional->physical;
    if (!preparation.generation || preparation.page.offset != page.offset || preparation.page.length != page.length)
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

// Fig. 7b in DS2431 Rev 16, original DS24B33 Rev 6 and DS28E07 Rev 7.
// One addressed frame, TA1 first. Never mask a caller address.
Status Session::readFrame(const Profile& profile, Selection& selection, Range extent,
                          std::uint8_t* bytes, bool pageCrc) noexcept {
#if ONEWIRE_EEPROM_PROFILE_DS28E05
    // Rev 3 p. 10 Table 4. TA2 and bit 7 must both be zero.
    if (segmentRelease(profile) && (!extent.length || !contains({0, profile.capacity + profile.pageBytes}, extent)))
        return call.fail(outside);
#endif
    if (profile.commands.readEffect != ReadEffect::Preserve) {
        // DS2433 changes TA, DS24B33/A also load pages, DS2430A reloads
        // the entire scratchpad. TI invalidates Copy and DS28EC20/A sets
        // internal BS even with an unchanged echo. Retire staging
        // even if the transfer fails. Only this read keeps the live Match.
        const auto live = requireSelection(selection);
        if (!live.ok()) return live;
        invalidateSelection();
        selection.wire_ = stamp();
    }
#if OWE_EPROM
    if (profile.eprom) return readEpromFrame(profile, selection, extent, bytes);
#endif
#if defined(OWE_TMF) || OWE_DS28EC20
    const std::uint8_t opcode = pageCrc ? 0xa5 : 0xf0;
#else
    (void)pageCrc;
    constexpr std::uint8_t opcode = 0xf0;
#endif
    const std::uint8_t header[]{opcode, static_cast<std::uint8_t>(extent.offset),
                               static_cast<std::uint8_t>(extent.offset >> 8)};
    const auto length = readHeaderBytes(profile);
    auto status = readPayload(selection, header, length, extent, bytes);
#if defined(OWE_TMF) || OWE_DS28EC20
    // TI first pass and ADI Rev 10 p. 25. Never credit a data-only
    // continuation. Each page starts a new command and address.
    if (status.ok() && pageCrc) {
        const auto raw = crc16(bytes, extent.length, crc16(header, length));
        return receiveCrc(selection, raw, "Extended Read Memory CRC", false);
    }
#endif
    return status;
}

Status Session::readPayload(Selection selection, const std::uint8_t* header, std::size_t length,
                            Range extent, std::uint8_t* bytes) noexcept {
#if OWE_EPROM
    const auto sent = readHeader(selection, header, length);
    return sent.ok() ? readBytes(selection, extent, bytes) : sent;
}

Status Session::readHeader(Selection selection, const std::uint8_t* header, std::size_t length) noexcept {
#endif
    auto status = transferSelected(selection, header, nullptr, length);
    if (!status.ok()) {
        // A failed read header belongs to the acquisition.
        if (call.result_.phase == ProtocolPhase::Stage) call.result_.phase = ProtocolPhase::Read;
        return status;
    }
#if OWE_EPROM
    return status;
}

Status Session::readBytes(Selection selection, Range extent, std::uint8_t* bytes) noexcept {
    auto status = Status::Ok();
#endif
    const auto maximum = call.port_->maxRxBytes;
    for (std::size_t done = 0; done < extent.length;) {
        const auto left = extent.length - done;
        const auto count = maximum ? std::min(maximum, left) : left;
        status = transferSelected(selection, nullptr, bytes + done, count);
        if (!status.ok()) {
            if (call.result_.index) *call.result_.index += done;
            return status;
        }
        done += count;
    }
    return status;
}

// Each call starts and consumes its own participation evidence. Every
// callback checks the same lease, generations and live ROM assurance.
Status Session::acquireRead(const Profile& profile, MemoryRead& read, Range extent,
                            std::uint8_t* bytes, bool evidence) noexcept {
    read.origin = ReadOrigin::Unknown;
    if (resolveProfile(read.source.identity, read.source.rom) != &profile || !profile.readImplemented)
        return call.fail(unsupported);
    if (!bytes || !extent.length) return call.fail(invalid);
    // TI status reads may cover a defined span. Other controls require
    // the complete register unit. Never use A5 in either control space.
    const auto admin = controlUnit(profile);
    const bool ordinary = extent.offset < profile.capacity;
    const bool pageCrc = ordinary && usesPageCrc(profile, evidence ? MemoryOp::Corroborate : MemoryOp::Read);
    if (pageCrc && (extent.length != profile.pageBytes || extent.offset % profile.pageBytes))
        return call.fail(invalid);
#ifdef OWE_TMF
    if (isTmf(profile) && !ordinary) {
        if (!contains(tmfStatusSpace(profile.id, extent.offset), extent)) return call.fail(outside);
    } else
#endif
#if OWE_DS28E04
    if (profile.externalAddress && pioFields(extent)) {
        // Dedicated PIO calls only. Never expose these through checkRange.
    } else
#endif
#if OWE_EPROM
    if (profile.eprom) {
        const auto valid = checkEpromFrame(profile, epromOp, extent);
        if (!valid.ok()) return call.fail(valid);
    } else
#endif
#if ONEWIRE_EEPROM_PROFILE_DS28E05
    if (segmentRelease(profile) && extent.length == profile.unitBytes &&
        contains({admin.offset, profile.copyLockBytes}, extent)) {
        // Verification of one protection segment after Release.
    } else
#endif
    if (!(profile.controls && extent.offset == admin.offset && extent.length == admin.length) &&
        !contains({0, profile.capacity}, extent)) return call.fail(outside);
    Selection selection{};
    auto status = checkTarget(read.source.rom);
    if (status.ok()) status = selectRom(read.source.rom, selection);
    if (status.ok()) status = readFrame(profile, selection, extent, bytes, pageCrc);
    if (status.ok()) status = confirmTarget(selection);
    if (status.ok()) {
        read.origin = ReadOrigin::Targeted;
        ++read.acquisitions;
    }
    return status;
}

Status Session::readEvidence(const Profile& profile, MemoryRead& read, Range extent,
                             std::uint8_t* first, std::uint8_t* second,
                             const std::uint8_t* expected) noexcept {
    // D034 requires independently addressed whole units. A DS2431
    // activation may additionally require its complete 32-byte page.
    if (!knownProfile(profile)) return call.fail(unsupported);
    bool pageCrc = usesPageCrc(profile) && extent.offset < profile.capacity;
#if OWE_EPROM
    if (profile.eprom) {
        const auto valid = checkEpromFrame(profile, epromOp, extent);
        if (!valid.ok()) return call.fail(valid);
        pageCrc = epromOp != MemoryOp::Read || endsEprom(profile, extent);
    } else
#endif
    {
        bool statusFields = isTmf(profile) && !pageCrc;
#if OWE_DS28E04
        statusFields |= profile.externalAddress && pioFields(extent);
#endif
        if (!extent.length || (!statusFields && ((extent.length != profile.unitBytes &&
            extent.length != profile.pageBytes) || extent.offset % extent.length))) return call.fail(invalid);
#ifdef OWE_TMF
        if (isTmf(profile) && statusFields && !contains(tmfStatusSpace(profile.id, extent.offset), extent)) return call.fail(outside);
#endif
    }
    // These are slices of preflighted storage. Neither acquisition may
    // overwrite the other image or the preimage/verification reference.
    const Buffer images[]{{first, extent.length}, {second, pageCrc ? 0 : extent.length},
                          {expected, expected ? extent.length : 0}};
    auto status = checkBuffers(images);
    if (!status.ok()) return call.fail(status);
    // An untouched first byte must not satisfy a known precondition
    // or verify the intended image by coinciding with a fixed fill.
    // Without a reference only the second frame has a comparison seed.
    if (expected) primeComparison(first, expected, extent.length);
    else std::fill_n(first, extent.length, std::uint8_t{0xa5});
    status = acquireRead(profile, read, extent, first, true);
    if (!status.ok() || pageCrc) return status;
#if OWE_EPROM
    if (!second) return call.fail(invalid);
#endif
    // A reused comparison buffer cannot stand in for another response.
    primeComparison(second, first, extent.length);
    status = acquireRead(profile, read, extent, second);
    if (!status.ok()) return status;
    for (std::size_t i = 0; i < extent.length; ++i) {
        if (first[i] != second[i]) {
            call.request_.phase = ProtocolPhase::Compare;
            call.result_.index = i;
            return call.fail(Status::Error(Err::ConflictingReads, "Independent reads differ"));
        }
    }
#if ONEWIRE_EEPROM_PROFILE_DS28E05
    if (segmentRelease(profile) && extent.offset == profile.capacity && extent.length == profile.pageBytes &&
        !std::equal(read.source.rom.begin(), read.source.rom.end(), first + 8))
        return call.fail(Status::Error(Err::ConflictingReads, "Alternate ROM differs from selected target"));
#endif
    return status;
}

struct ReadSink {
    Buffer external{};
    std::optional<Mismatch>* mismatch{};
    std::uint32_t* checksum{};
#if OWE_EPROM
    TmexTrace* trace{};
#endif
};

namespace {
Status readRange(Session& session, const MemoryPlan& plan, ReadBuffer buffer, MemoryRead& read,
                 ReadSink* sink, MemoryOp operation) noexcept {
    auto& result = read.result;
    const bool controls = plan.regionKind == RegionKind::Control;
    const bool pageCrc = !controls && usesPageCrc(*plan.profile, operation);
    const bool checked = operation != MemoryOp::Read || plan.profile->pairedReads || pageCrc;
    auto unit = plan.first;
    while (result.validPrefix < result.requested) {
        const auto done = result.validPrefix;
        const auto extent = checked ? unit.physical : plan.physical;
        const auto slice = checked ? unit.slice : plan.physical;
        // The entire control span is the result. Ordinary reads must
        // instead hide corroborated neighbors outside the caller slice.
        auto* first = controls ? buffer.data : buffer.workspace;
#if OWE_EPROM
        std::size_t expectedRx{};
#endif
        auto status =
#if OWE_EPROM
            plan.profile->eprom ? readEpromSlice(session, plan, read, operation, extent, buffer,
                                                 sink ? sink->trace : nullptr, expectedRx) :
#endif
            checked ? session.readEvidence(*plan.profile, read, extent, first,
                                           controls ? buffer.workspace : first + extent.length)
                    : session.acquireRead(*plan.profile, read, extent, buffer.data);

        const auto* sliceBytes = checked ? first + (slice.offset - extent.offset) : buffer.data;
        if (status.ok() && sink && sink->mismatch) {
            const auto* expected = static_cast<const std::uint8_t*>(sink->external.data) + done;
            const auto compared = std::mismatch(sliceBytes, sliceBytes + slice.length, expected);
            if (compared.first != sliceBytes + slice.length) {
                const auto offset = static_cast<std::size_t>(compared.first - sliceBytes);
                *sink->mismatch = Mismatch{done + offset, *compared.second, *compared.first};
                status = Status::Error(Err::VerifyMismatch, "Corroborated bytes differ from expected");
            }
        }
        // recordChunk expects just this slice's traffic. The session keeps
        // cumulative counts through the one terminal cleanup.
        auto observed = session.progress();
        observed.txBytes -= result.transfer.txBytes;
        observed.rxBytes -= result.transfer.rxBytes;
        if (!status.ok()) observed.primary = status;
        const auto expected =
#if OWE_EPROM
            plan.profile->eprom ? expectedRx :
#endif
            pageCrc ? extent.length + 2 : extent.length * (checked ? 2u : 1u);
        const auto credited = result.recordChunk({done, slice.length}, expected, observed);
        if (!credited.ok()) return credited;
#if OWE_EPROM
        if (plan.profile->eprom)
            read.integrity = operation == MemoryOp::Read && plan.acquisitions == 2
                ? ReadIntegrity::Corroborated : ReadIntegrity::PageCrc;
#endif
        if (!checked) break;
        if (sink && sink->checksum)
            *sink->checksum = crc32Update(*sink->checksum, sliceBytes, slice.length);
        else if (!controls && !(sink && sink->mismatch))
            std::copy_n(sliceBytes, slice.length, buffer.data + done);

#if OWE_EPROM
        if (!plan.profile->eprom)
#endif
            read.integrity = pageCrc ? ReadIntegrity::PageCrc : ReadIntegrity::Corroborated;
        if (result.validPrefix == result.requested) break;
        const auto next = nextUnit(*plan.profile, {RegionKind::Ordinary, plan.extent},
                                   plan.physical.offset - plan.extent.offset + result.validPrefix,
                                   result.requested - result.validPrefix, Boundary::Programming, unit);
        if (!next.ok()) return next;
    }
    return Status::Ok();
}

// DS2431 and DS28E07 Fig. 5, DS28E54 Rev 2 Table 3. Decode only a complete
// corroborated row. No register pattern establishes identity or history.
void decodeControls(ControlRead& row) noexcept {
    const auto& raw = row.raw;
    for (std::size_t page = 0; page < row.pages.size(); ++page) {
        row.pages[page] = raw[page] == 0x55 ? Protection::Protected :
                          raw[page] == 0xaa ? Protection::Emulated : Protection::Open;
    }
    row.copyLocked = raw[4] == 0x55 || raw[4] == 0xaa;
    row.field = raw[5] == 0x55 ? UserField::UserBytes :
                raw[5] == 0xaa ? UserField::ManufacturerId : UserField::Unknown;
    const auto* profile = resolveProfile(row.read.source.identity, row.read.source.rom);
    row.userWritable = row.field == UserField::UserBytes && !row.copyLocked && profile &&
                       !(profile->lastUserByteLocks && (raw[7] == 0x55 || raw[7] == 0xaa));
}

// Check the owner's declaration before acquisition, then bind it to
// the live session generation before reading the controls.
Status checkHistory(const MemoryRequest& request, const MemoryPlan& plan,
                    const ControlCheck& history, std::uint64_t generation) noexcept {
    if (plan.regionKind == RegionKind::Ordinary) {
        if (!contains({0, plan.profile->capacity}, history.ordinary)) return outside;
        if (!contains(history.ordinary, plan.physical)) return denied;
    }
    if (!request.source.content || !sameSource(request.source, history.source) ||
        generation != history.generation) return stale;
    return Status::Ok();
}

// Protection only. A final copy lock does not close an open data page.
Status checkOrdinary(const ControlRead& row, const ControlCheck& check) noexcept {
    const auto& source = row.read.source;
    if (!source.content || !sameSource(source, check.source) || check.generation != row.read.generation)
        return stale;
    if (row.raw != check.expected) return Status::Error(Err::StalePreimage, "Control history differs");
    const auto* profile = resolveProfile(source.identity, source.rom);
    if (!profile || !profile->copy) return unsupported;
    if (row.field == UserField::Unknown) return Status::Error(Err::Protected, "Unknown factory byte");
    const auto span = check.ordinary;
    if (!span.length) return invalid;
    if (!contains({0, profile->capacity}, span)) return outside;
    const auto last = (span.offset + span.length - 1) / profile->pageBytes;
    for (auto page = span.offset / profile->pageBytes; page <= last; ++page)
        if (row.pages[page] != Protection::Open)
            return Status::Error(Err::Protected, "Ordinary edit denied", static_cast<std::int32_t>(page));
    return Status::Ok();
}

using Row = std::array<std::uint8_t, 8>;

std::uint8_t protectedPages(const Row& controls) noexcept {
    unsigned mask = 0;
    for (unsigned page = 0; page < 4; ++page)
        if (controls[page] == 0x55) mask |= 1u << page;
    return static_cast<std::uint8_t>(mask);
}

// DS2431 Rev 16 pp. 7-8 and DS28E07 Rev 7 pp. 8-9. Never interpret a frozen byte as a
// writable setting. An already-applied code permits only an equal skip.
Status checkTransition(const ControlRead& row, const MemoryPlan& plan,
                       const Provision& change) noexcept {
    if (row.raw != change.permit.expected)
        return Status::Error(Err::StalePreimage, "Control history differs");
    if (row.field == UserField::Unknown) return denied;
    const auto offset = plan.physical.offset;
    switch (change.operation) {
    case MemoryOp::EditEmulated:
        return row.pages[offset / plan.profile->pageBytes] == Protection::Emulated ? Status::Ok() : denied;
    case MemoryOp::Prepare:
        return !row.copyLocked && row.pages[offset / plan.profile->pageBytes] == Protection::Open
                   ? Status::Ok() : denied;
    case MemoryOp::EditUser:
        return row.userWritable ? Status::Ok() : denied;
    case MemoryOp::LockCopies:
        return !row.copyLocked || row.raw[4] == change.code ? Status::Ok() : denied;
    case MemoryOp::Activate:
    case MemoryOp::ProtectPage: {
        const auto page = offset - registers.offset;
        if (row.raw[page] == change.code) return Status::Ok();
        return !row.copyLocked && row.pages[page] == Protection::Open ? Status::Ok() : denied;
    }
    default: return unsupported;
    }
}

constexpr std::uint8_t readScratchpad = 0xaa;

std::size_t scratchpadAddress(const std::array<std::uint8_t, 3>& fields) noexcept {
    return std::size_t{fields[1]} << 8 | fields[0];
}
} // namespace

bool mergeUnit(const std::uint8_t* preimage, const Unit& unit, const std::uint8_t* input,
               std::uint8_t* intended, std::optional<std::uint8_t> fillByte) noexcept {
    std::copy_n(preimage, unit.physical.length, intended);
    auto* slice = intended + (unit.slice.offset - unit.physical.offset);
    if (fillByte) std::fill_n(slice, unit.slice.length, *fillByte);
    else std::copy_n(input, unit.slice.length, slice);
    return std::equal(preimage, preimage + unit.physical.length, intended);
}

Status Session::prepareOrdinary(const MemoryRequest& request, const MemoryGrant& grant,
                                const ControlCheck& history, const std::uint8_t* input,
                                std::size_t inputBytes, PreparedRows& prepared) noexcept {
    return prepareEdit(request, grant, history, input, inputBytes, prepared);
}

Status Session::preparePages(const MemoryRequest& request, const MemoryGrant& grant,
                             const std::uint8_t* input, std::size_t inputBytes,
                             PreparedPages& prepared) noexcept {
    return prepareEdit(request, grant, {}, input, inputBytes, prepared);
}

template <std::size_t Width, std::size_t Capacity, std::size_t Controls>
Status Session::prepareEdit(const MemoryRequest& request, const MemoryGrant& grant,
                            const ControlCheck& history, const std::uint8_t* input,
                            std::size_t inputBytes, PreparedEdit<Width, Capacity, Controls>& prepared) noexcept {
    prepared.session_ = nullptr;
    preparedSelection_ = 0;
    MemoryPlan plan{};
    auto status = planMemory(request, plan);
    if (!status.ok()) return call.fail(status);
    if (plan.profile->unitBytes != Width ||
        (Controls ? !plan.profile->controls || !plan.profile->writeImplemented
                  : !pageProtocol(plan.profile->id))) return call.fail(unsupported);
    if (plan.workspaceBytes > prepared.workspace_.size()) return call.fail(invalid);
    if (!input || inputBytes < request.span.length) return call.fail(invalid);
    MemoryStorage storage{input, inputBytes, prepared.workspace_.data(), prepared.workspace_.size()};
    const Buffer buffers[]{{input, inputBytes}, {storage.workspace, storage.workspaceBytes}};
    status = checkBuffers(buffers);
    if (status.ok()) status = readPreimages(request, plan, grant, history, storage);
    if (!status.ok()) return call.fail(status);

    // The staging-only caller retains the intended units. The programming
    // path merges each row in writeUnit after remembering every preimage.
    std::array<std::uint8_t, Width> intended{};
    for (std::size_t done = 0; done < request.span.length;) {
        Unit unit{};
        status = nextUnit(*plan.profile, request.region, request.span.offset + done,
                          request.span.length - done, Boundary::Programming, unit);
        if (!status.ok()) return call.fail(status);
        auto* image = storage.workspace + (unit.physical.offset - plan.extent.offset);
        mergeUnit(image, unit, input + done, intended.data());
        std::copy(intended.begin(), intended.end(), image);
        done += unit.slice.length;
    }
    prepared.wire_ = stamp();
    if (!prepared.wire_.selection) return call.fail(stale);
    preparedSelection_ = prepared.wire_.selection;
    prepared.session_ = this;
    prepared.rom_ = request.source.rom;
    prepared.profile_ = plan.profile;
    prepared.extent_ = plan.extent;
    return Status::Ok();
}

Status Session::readPreimage(const Profile& profile, const MemorySource& source, Range unit,
                             std::uint8_t* image, std::uint8_t* comparison,
                             const std::uint8_t* expected) noexcept {
    MemoryRead evidence{};
    evidence.source = source;
    const auto status = readEvidence(profile, evidence, unit, image, comparison, expected);
    if (!status.ok() || !expected || std::equal(image, image + unit.length, expected)) return status;
    call.request_.phase = ProtocolPhase::Compare;
    return call.fail(Status::Error(Err::StalePreimage, "Expected unit changed"));
}

Status Session::readPreimages(const MemoryRequest& request, const MemoryPlan& plan,
                              const MemoryGrant& grant, const ControlCheck& history,
                              MemoryStorage storage, Provision* provision) noexcept {
    const auto& source = request.source;
    if (request.operation != (provision ? provision->operation : MemoryOp::Edit))
        return call.fail(unsupported);
    auto status = checkScope(request, plan, grant, {});
    if (!status.ok()) return call.fail(status);
    // Empty plans have no control-row grant or staging sequence.
    if (!request.span.length) return call.fail(invalid);
    const auto entry = stamp();
    if (plan.profile->controls && (!hasBlockControls(*plan.profile) || provision)) {
        status = checkHistory(request, plan, history, entry.generation);
        if (!status.ok()) return call.fail(status);
    }
    if (!entry.binding.bus || !same(entry.binding, source.binding) ||
        entry.connection != source.connection || call.requiredRom_ != source.rom ||
        call.plan_.borrowed != request.borrowed)
        return call.fail(stale);

    // The reservation must still cover every ordinary callback in the
    // edit and closing cleanup, even if the first row alone would fit.
    status = call.checkSession();
    if (!status.ok()) return status;
    const auto powerUs = call.plan_.copy ? plan.bounds.power.totalUs : 0u;
    if (call.plan_.commands < plan.commandsPerCall || call.request_.remainingUs < powerUs ||
        (call.request_.remainingUs - powerUs) / call.port_->callbackUs <= plan.commandsPerCall)
        return call.fail(timeout);

    auto* comparison = storage.workspace + plan.extent.length;
#ifdef OWE_TMF
    if (isTmf(*plan.profile)) {
        status = checkTmfControls(plan, source, *this, comparison);
        if (!status.ok()) return call.fail(status);
    } else
#endif
    if (registerPage(*plan.profile)) {
        const auto admin = controlUnit(*plan.profile);
        const bool control = plan.regionKind == RegionKind::Control;
        auto* raw = control ? storage.workspace : comparison;
        comparison = raw + admin.length;
        // Check the entire pair before any data staging, even for an
        // equal skip or when only the last block is closed.
        status = readPreimage(*plan.profile, source, admin, raw, comparison,
                              control ? storage.expected : nullptr);
        if (status.ok()) {
            call.request_.phase = ProtocolPhase::Compare;
            status = plan.profile->checkRegisters ? plan.profile->checkRegisters(plan, raw) : unsupported;
        }
#if ONEWIRE_EEPROM_PROFILE_DS28E05
        if (segmentRelease(*plan.profile)) {
            if (status.ok() && control)
                status = provision ? mergeProtection(plan, history, raw, provision->code) : unsupported;
            if (control) storage.records[0].compare = status;
            if (control || !status.ok()) return status;
        }
#endif
        if (control) storage.records[0].compare = status;
        if (!status.ok()) return call.fail(status);
        if (control) return status;
    } else if (plan.profile->controls) {
        ControlRead controls{};
        controls.read.source = source;
        controls.read.generation = entry.generation;
        const bool control = plan.regionKind == RegionKind::Control;
        auto* savedControls = control ? storage.workspace : comparison;
        comparison = savedControls + registers.length;
        status = readEvidence(*plan.profile, controls.read, registers, savedControls, controls.raw.data());
        if (!status.ok()) {
            if (control) storage.records[0].compare = status;
            return status;
        }
        decodeControls(controls);
        // Derive the history range from every touched row in the request.
        auto check = history;
        check.ordinary = plan.extent;
        call.request_.phase = ProtocolPhase::Compare;
        status = provision ? checkTransition(controls, plan, *provision) : checkOrdinary(controls, check);
        // For ordinary edits this row is only a prerequisite, not the unit being compared.
        if (control) storage.records[0].compare = status;
        if (!status.ok()) return call.fail(status);

        if (control) {
            // Only activation additionally requires two complete page reads.
            if (request.operation == MemoryOp::Activate &&
                controls.raw[plan.physical.offset - registers.offset] != 0xaa) {
                const auto page = plan.additional->physical;
                status = readEvidence(*plan.profile, controls.read, page, comparison, comparison + page.length);
                if (!status.ok()) return status;
                call.request_.phase = ProtocolPhase::Compare;
                if (!std::all_of(comparison, comparison + page.length, [](std::uint8_t b) { return b == 0xff; }))
                    return call.fail(Status::Error(Err::StalePreimage, "Prepared page changed"));
            }
            return Status::Ok();
        }
    }

    std::size_t index = 0;
    for (std::size_t done = 0; done < request.span.length; ++index) {
        Unit unit{};
        status = nextUnit(*plan.profile, request.region, request.span.offset + done,
                          request.span.length - done, Boundary::Programming, unit);
        if (!status.ok()) return call.fail(status);
        const auto offset = unit.physical.offset - plan.extent.offset;
        auto* preimage = storage.workspace + offset;
        status = readPreimage(*plan.profile, source, unit.physical, preimage, comparison,
                              storage.expected ? storage.expected + offset : nullptr);
        if (status.ok() && request.operation == MemoryOp::EditEmulated) {
            // Reject an impossible requested image across the entire edit
            // before staging even the first row. The device loads old AND input.
            for (std::size_t i = 0; i < unit.slice.length; ++i) {
                const auto old = preimage[unit.slice.offset - unit.physical.offset + i];
                const auto desired = storage.payload[done + i];
                if ((old & desired) != desired) {
                    call.request_.phase = ProtocolPhase::Compare;
                    status = call.fail(Status::Error(Err::Protected, "Emulation cannot set a bit"));
                    break;
                }
            }
        }
        if (storage.records) storage.records[index].compare = status;
        if (!status.ok()) return status;
        done += unit.slice.length;
    }
    return Status::Ok();
}

Status Session::stageOrdinary(const PreparedRows& prepared, Range row, StagedRow& staged) noexcept {
    staged.session_ = nullptr;
    const std::uint8_t* intended{};
    const auto status = preparedImage(prepared, row, intended);
    std::size_t accepted{};
    return status.ok() ? stageUnit(*prepared.profile_, prepared.rom_, row, intended, staged, accepted) : status;
}

Status Session::stagePage(const PreparedPages& prepared, Range page, StagedPage& staged) noexcept {
    staged.session_ = nullptr;
    const std::uint8_t* intended{};
    const auto status = preparedImage(prepared, page, intended);
    std::size_t accepted{};
    if (!status.ok()) return status;
    return stageUnit(*prepared.profile_, prepared.rom_, page, intended, staged, accepted);
}

template <std::size_t Width, std::size_t Capacity, std::size_t Controls>
Status Session::preparedImage(const PreparedEdit<Width, Capacity, Controls>& prepared, Range unit,
                              const std::uint8_t*& intended) noexcept {
    if (prepared.session_ != this || prepared.wire_.selection != preparedSelection_ ||
        !matchesStamp(prepared.wire_, false) ||
        call.requiredRom_ != prepared.rom_) return call.fail(stale);
    if (unit.length != Width || unit.offset % Width ||
        !contains(prepared.extent_, unit)) return call.fail(invalid);
    intended = prepared.workspace_.data() + (unit.offset - prepared.extent_.offset);
    return Status::Ok();
}

Status Session::receiveScratchpad(Selection selection, std::uint8_t* bytes, std::size_t count) noexcept {
    const auto status = transferSelected(selection, nullptr, bytes, count);
    // Attribute truncated responses and subsequent validation to staging.
    if (status.ok()) call.request_.phase = ProtocolPhase::Stage;
    else if (call.result_.phase == ProtocolPhase::Read) call.result_.phase = ProtocolPhase::Stage;
    return status;
}

Status Session::receiveCrc(Selection selection, std::uint16_t raw, const char* error, bool staging) noexcept {
    // Both wire bytes must replace their initial values, even for a 00 00 CRC.
    std::uint8_t wire[]{static_cast<std::uint8_t>(raw), static_cast<std::uint8_t>(raw >> 8)};
    const auto status = staging ? receiveScratchpad(selection, wire, sizeof wire)
                                : transferSelected(selection, nullptr, wire, sizeof wire);
    if (!status.ok()) return status;
    if (!staging) call.request_.phase = ProtocolPhase::Read;
    const auto inverted = static_cast<std::uint16_t>(~raw);
    if (wire[0] != static_cast<std::uint8_t>(inverted) || wire[1] != (inverted >> 8))
        return call.fail(Status::Error(Err::Crc, error));
    return Status::Ok();
}

Status Session::writeScratchpad(RomId rom, Range span, const std::uint8_t* intended,
                                Selection& selection, std::size_t& accepted) noexcept {
    // Callers supply a frame that reaches the part's CRC position.
    const std::uint8_t write[]{0x0f, static_cast<std::uint8_t>(span.offset),
                               static_cast<std::uint8_t>(span.offset >> 8)};
    auto status = stageData(rom, write, intended, span.length, selection, accepted);
    if (!status.ok()) return status;
    const auto sent = crc16(intended, span.length, crc16(write, sizeof write));
    return receiveCrc(selection, sent, "Write Scratchpad CRC");
}

Status Session::readScratchpadHeader(Selection& selection, Range span, std::uint8_t expectedStatus,
                                     std::array<std::uint8_t, 3>& fields) noexcept {
    auto status = reselectRom(selection);
    if (status.ok()) status = transferSelected(selection, &readScratchpad, nullptr, 1);
    // FF is invalid for each TA byte and E/S on either aligned unit.
    fields.fill(0xff);
    if (status.ok()) status = receiveScratchpad(selection, fields.data(), fields.size());
    if (!status.ok()) return status;
    if (scratchpadAddress(fields) != span.offset || fields[2] != expectedStatus)
        return call.fail(Status::Error(Err::Protocol, "Unexpected Scratchpad TA/E/S"));
    return Status::Ok();
}

template <std::size_t Width>
Status Session::verifyScratchpad(Selection selection, const std::array<std::uint8_t, 3>& fields,
                                 const std::uint8_t* intended, StagedScratchpad<Width>& staged,
                                 std::optional<std::uint16_t> readCrc) noexcept {
    std::array<std::uint8_t, Width> echoed{};
    primeComparison(echoed.data(), intended, Width);
    auto status = receiveScratchpad(selection, echoed.data(), echoed.size());
    if (status.ok() && readCrc) {
        const auto raw = crc16(echoed.data(), echoed.size(), *readCrc);
        status = receiveCrc(selection, raw, "Read Scratchpad CRC");
    }
    if (!status.ok()) return status;
    if (!std::equal(echoed.begin(), echoed.end(), intended))
        return call.fail(Status::Error(Err::Protocol, "Scratchpad differs from intended bytes"));

    staged.session_ = this;
    staged.selection_ = selection;
    staged.fields_ = fields;
    staged.remainingCommands_ = call.plan_.commands;
    return Status::Ok();
}

Status Session::stageUnit(const Profile& profile, RomId rom, Range row, const std::uint8_t* intended, StagedRow& staged,
                          std::size_t& accepted) noexcept {
    const auto limit = profile.pageProvisioning || profile.userByteEdit
                           ? registers.offset + registers.length : profile.capacity;
    if (profile.commands.scratchpadCrc != FrameCrc::Inverted16 || profile.commands.endingMask != 7 ||
        row.length != Row{}.size() || row.offset % row.length || !contains({0, limit}, row)) return call.fail(invalid);

    // DS28E07 Rev 7 Fig. 7a and DS2431 Rev 16 pp. 19–21. E[2:0]=7, PF=AA=0,
    // fixed bits zero. ROM framing stays outside both CRC domains.
    Selection selection{};
    std::array<std::uint8_t, 3> fields{};
    auto status = writeScratchpad(rom, row, intended, selection, accepted);
    if (status.ok()) status = readScratchpadHeader(selection, row, 0x07, fields);
    if (!status.ok()) return status;
    const auto header = crc16(fields.data(), fields.size(), crc16(&readScratchpad, 1));
    return verifyScratchpad(selection, fields, intended, staged, header);
}

Status Session::stageUnit(const Profile& profile, RomId rom, Range page, const std::uint8_t* intended,
                          StagedPage& staged, std::size_t& accepted) noexcept {
    // DS2433 10/10 pp. 6-10, 19 and DS24B33/A Rev 6 pp. 9–10, 20–22. Silicon can copy
    // T[4:0] through E[4:0], inclusive. The write CRC arrives only
    // when E reaches 31 and covers 0F, the supplied TA and transmitted
    // bytes. Even a one-byte write at 31 gets a CRC. Here we require
    // the complete aligned page. Require E=31, PF=AA=0 and bit 6=0.
    const auto frame = scratchpadFrame(profile, page);
    if (!(pageProtocol(profile.id) || (hasBlockControls(profile) && profile.writeImplemented)) ||
        !frame || !frame->fullUnit ||
        frame->writeCrc != FrameCrc::Inverted16) return call.fail(invalid);
    Selection selection{};
    std::array<std::uint8_t, 3> fields{};
    auto status = writeScratchpad(rom, page, intended, selection, accepted);
    if (status.ok()) status = readScratchpadHeader(selection, page, frame->endingOffset, fields);
    if (!status.ok()) return status;
    if (profile.commands.scratchpadCrc == FrameCrc::Inverted16) {
        const auto header = crc16(fields.data(), fields.size(), crc16(&readScratchpad, 1));
        return verifyScratchpad(selection, fields, intended, staged, header);
    }
    return verifyScratchpad(selection, fields, intended, staged, std::nullopt);
}

Status Session::takeStagedRow(StagedRow& staged, Range row, Selection& selection,
                              std::array<std::uint8_t, 3>& fields) noexcept {
    return takeStaged(staged, row, selection, fields);
}

Status Session::takeStagedPage(StagedPage& staged, Range page, Selection& selection,
                               std::array<std::uint8_t, 3>& fields) noexcept {
    return takeStaged(staged, page, selection, fields);
}

template <std::size_t Width>
Status Session::takeStaged(StagedScratchpad<Width>& staged, Range unit, Selection& selection,
                           std::array<std::uint8_t, 3>& fields) noexcept {
    selection = {};
    fields = {};
    const auto belongs = staged.session_ == this;
    staged.session_ = nullptr;
    if (!belongs || staged.remainingCommands_ != call.plan_.commands || unit.length != Width ||
        unit.offset != scratchpadAddress(staged.fields_))
        return call.fail(stale);
    auto status = requireSelection(staged.selection_);
    if (status.ok()) status = call.checkSession();
    if (!status.ok()) return status;
    if (call.request_.remainingUs <= call.port_->callbackUs) return call.fail(timeout);
    selection = staged.selection_;
    fields = staged.fields_;
    return Status::Ok();
}

// DS2431 Rev 16 Fig. 7b and original DS24B33 Rev 6 pp. 9-12, 22.
// Only the exact part's staging checks may supply TA and E/S. After
// that both parts require Match, 55h, the three returned bytes and AAh.
Status Session::stageAndCopy(const MemoryRequest& request, const MemoryPlan& plan,
                             const MemoryGrant& grant, Trigger trigger, const std::uint8_t* intended,
                             UnitResult& record, AttemptKind kind) noexcept {
    Selection selection{};
    std::array<std::uint8_t, 3> fields{};
    const auto unit = trigger.physical;
    auto status = unsupported;
#ifdef OWE_DS2430A
    const bool keyed = plan.profile->id == ProfileId::Ds2430a;
    if (keyed) {
        const bool lock = request.operation == MemoryOp::CopyAndLock;
        if (unit.offset || unit.length != (lock ? 8u : 32u) ||
            (!lock && request.operation != MemoryOp::Edit)) return call.fail(invalid);
        kind = lock ? AttemptKind::ApplicationLock : AttemptKind::KeyedEdit;
        status = stageDs2430a(request.source.rom, lock, intended, selection, record.stagedBytes);
    } else
#endif
#if ONEWIRE_EEPROM_PROFILE_DS28E05
    if (segmentRelease(*plan.profile)) {
        status = stageSegment(request.source.rom, unit, intended, selection, record.stagedBytes);
        fields[2] = 0xff; // Release on the current selection, with no intermediate command.
    } else
#endif
    if (pageProtocol(plan.profile->id) || hasBlockControls(*plan.profile)) {
        StagedPage staged{};
        status = stageUnit(*plan.profile, request.source.rom, unit, intended, staged, record.stagedBytes);
        if (status.ok()) status = takeStagedPage(staged, unit, selection, fields);
    } else if (plan.profile->controls) {
        StagedRow staged{};
        status = stageUnit(*plan.profile, request.source.rom, unit, intended, staged, record.stagedBytes);
        if (status.ok()) status = takeStagedRow(staged, unit, selection, fields);
    }
    if (!status.ok()) return status;
    if (!segmentRelease(*plan.profile)) {
        status = reselectRom(selection);
        if (!status.ok()) return status;
        const std::uint8_t header[]{0x55, fields[0], fields[1]};
#ifdef OWE_DS2430A
        if (keyed) {
            const auto opcode = request.operation == MemoryOp::CopyAndLock ? ds2430aCopyAndLock : ds2430aCopy;
            status = transferSelected(selection, &opcode, nullptr, 1);
        } else
#endif
        status = transferSelected(selection, header, nullptr, sizeof header);
        if (!status.ok()) {
            if (call.result_.phase == ProtocolPhase::Stage) call.result_.phase = ProtocolPhase::Copy;
            return status;
        }
    }
    call.request_.phase = ProtocolPhase::Copy;
    status = checkGrant(request, grant, trigger);
    if (!status.ok()) return call.fail(status);
    status = record.recordAttempt(kind, CopyState::Unsent);
    if (!status.ok()) return call.fail(status);
    // The trigger consumes this allowance. Never inherit sent-byte or
    // dispatch evidence from a preceding row.
    call.effect_ = CopyState::Unsent;
    call.sent_ = false;
    auto authorization = fields[2];
#ifdef OWE_DS2430A
    if (keyed) authorization = ds2430aKey;
#endif
    const auto slot = finishPoweredSlot(selection, authorization);
    status = record.recordAttempt(kind, slot.effect);
    if (!slot.status.ok()) {
        // A release failure alone stops this row. Preserve an earlier
        // trigger failure and its phase when both operations failed.
        if (call.result_.primary.ok()) call.result_.phase = ProtocolPhase::Cleanup;
        return slot.status;
    }
    if (!status.ok()) return call.fail(status);
    if (!slot.sent || !slot.release || !slot.release->ok()) return call.fail(power);

#ifdef OWE_DS2430A
    if (keyed) return Status::Ok(); // No response slots. Still Possible until readback.
#endif
    std::uint8_t completion{};
    status = transferSelected(selection, nullptr, &completion, 1);
    call.request_.phase = ProtocolPhase::Copy;
    if (!status.ok()) {
        call.result_.phase = ProtocolPhase::Copy;
        return status;
    }
#if ONEWIRE_EEPROM_PROFILE_DS28E05
    if (segmentRelease(*plan.profile) && completion != plan.profile->commands.completion)
        return completion == 0x33 ? Status::Error(Err::Protected, "Segment programming denied") :
                                    Status::Error(Err::Protocol, "Missing segment completion");
#endif
    if (completion != plan.profile->commands.completion)
        return call.fail(Status::Error(Err::Protocol, "Missing Copy Scratchpad completion"));
#ifdef OWE_TMF
    if (isTmf(*plan.profile)) {
        // TI pp. 15-19. Completion alone cannot establish authorization.
        // Match again after the hold. Require AA set, PF clear, exact TA
        // and a second CRC-protected echo before reading FRAM.
        status = readScratchpadHeader(selection, unit, 0x9f, fields);
        if (status.ok()) {
            StagedPage echo{};
            const auto seed = crc16(fields.data(), fields.size(), crc16(&readScratchpad, 1));
            status = verifyScratchpad(selection, fields, intended, echo, seed);
        }
        if (!status.ok()) {
            if (call.result_.phase == ProtocolPhase::Stage) call.result_.phase = ProtocolPhase::Copy;
            return status;
        }
    }
#endif
    return record.recordAttempt(kind, CopyState::Confirmed);
}

Status Session::writeUnit(const MemoryRequest& request, const MemoryPlan& plan,
                          const MemoryGrant& grant, const Unit& unit, Trigger trigger,
                          const std::uint8_t* preimage, const std::uint8_t* input,
                          std::uint8_t* scratch, UnitResult& record, Provision* provision,
                          std::optional<std::uint8_t> fillByte) noexcept {
    const auto row = unit.physical;
    auto* intended = scratch + row.length;
    call.request_.phase = ProtocolPhase::Compare;
    auto status = call.checkSession();
    if (status.ok() && call.request_.remainingUs <= call.port_->callbackUs) status = call.fail(timeout);
    if (!status.ok()) {
        record.write = status;
        return status;
    }
    if (mergeUnit(preimage, unit, input, intended, fillByte) && request.operation != MemoryOp::Prepare) {
        record.skipped = true;
        return Status::Ok();
    }

    call.plan_.copy = plan.copy;
    const auto kind = provision ? provision->attempt() : AttemptKind::Ordinary;
    status = stageAndCopy(request, plan, grant, trigger, intended, record, kind);
    record.write = status;
    if (!status.ok()) return status;

    // DS2431 can reuse the spent control row. Page edits use separate
    // storage to keep the readback away from later preimages and arm IDs.
    std::array<std::uint8_t, 32> page{};
    auto* actual = plan.profile->controls && !hasBlockControls(*plan.profile) ? scratch - row.length : page.data();
    status = verifyUnit(*plan.profile, request.source, record, intended, actual, scratch);
    if (status.ok() && provision && provision->output)
        std::copy_n(actual, row.length, provision->output->verified.data() + (row.offset - plan.extent.offset));
    return status;
}

Status Session::verifyUnit(const Profile& profile, const MemorySource& source, UnitResult& record,
                           const std::uint8_t* intended, std::uint8_t* actual,
                           std::uint8_t* comparison) noexcept {
    MemoryRead evidence{};
    evidence.source = source;
    const auto status = readEvidence(profile, evidence, record.physical, actual, comparison, intended);
    if (!status.ok()) {
        if (call.result_.phase == ProtocolPhase::Read || call.result_.phase == ProtocolPhase::Compare)
            call.result_.phase = ProtocolPhase::Verify;
        record.verify = status;
        return status;
    }
    call.request_.phase = ProtocolPhase::Verify;
#ifdef OWE_DS2430A
    if (profile.id == ProfileId::Ds2430a)
        return verifyKeyedCopy(record, intended, actual, true);
#endif
    return record.recordReadback(intended, actual, record.physical.length);
}

Status Session::writeRange(const MemoryRequest& request, const MemoryPlan& plan,
                           const MemoryGrant& grant, const ControlCheck& history,
                           MemoryStorage storage, Provision* provision, std::optional<std::uint8_t> fillByte) noexcept {
    if (!plan.profile || !plan.profile->writeImplemented) return call.fail(unsupported);
    if (!call.plan_.copy || !plan.copies || call.copiesLeft_ != plan.copies ||
        (!segmentRelease(*plan.profile) && plan.profile->unitBytes < sizeof(std::uint64_t))) return call.fail(invalid);
    if (provision) {
        // Keep the admitted counter and permit live through E/S, the
        // powered slot, verification and unlock under this one lease.
        call.authorized_ = &provision->permit.authorized;
        if (provision->needsRevision()) {
            call.liveRevision_ = provision->permit.pageRevision;
            call.expectedRevision_ = request.source.content;
        }
    }
    auto status = readPreimages(request, plan, grant, history, storage, provision);
    if (!status.ok()) return status;
    // All remaining rows have identical wire costs. Retire a skipped
    // row's reservation without spending an attempt or touching the wire.
    const auto park = segmentRelease(*plan.profile) ? 1u : 0u;
    const auto perRow = static_cast<std::uint32_t>((call.plan_.commands - park) / plan.copies);
    // Each arm follows a complete row merge into separate scratch.
    // Store one ID per arm in the spent prefix. Skips need no ID, so
    // this never reaches a preimage that writeUnit still needs.
    call.armIds_ = storage.workspace;
#if ONEWIRE_EEPROM_PROFILE_DS28E05
    if (segmentRelease(*plan.profile))
        call.armIds_ += plan.workspaceBytes - plan.copies * sizeof(std::uint64_t);
#endif
    const auto extra = !plan.profile->controls || isTmf(*plan.profile) ? 0 :
                       plan.regionKind == RegionKind::Ordinary ? controlUnit(*plan.profile).length :
                       request.operation == MemoryOp::Activate ? plan.additional->physical.length : 0;
    auto* scratch = storage.workspace + plan.extent.length + extra;
    constexpr Row erased{0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
    Trigger trigger{};
    for (std::size_t done = 0; done < request.span.length;) {
        Unit unit{};
        status = nextUnit(*plan.profile, request.region, request.span.offset + done,
                          request.span.length - done, Boundary::Programming, unit);
        if (!status.ok()) return call.fail(status);
        trigger.physical = unit.physical;
        auto& record = storage.records[trigger.charged + trigger.skipped];
        const auto* preimage = storage.workspace + (unit.physical.offset - plan.extent.offset);
        const auto* input = fillByte ? nullptr : request.operation == MemoryOp::Prepare ? erased.data() :
                            provision && provision->attempt() == AttemptKind::Protection ? &provision->code :
                            storage.payload + done;
        status = writeUnit(request, plan, grant, unit, trigger, preimage, input, scratch, record, provision, fillByte);
        call.completing_ = false;
        if (!status.ok()) return segmentRelease(*plan.profile) ? status : call.fail(status);
        if (call.cancelled_) return call.fail(Status::Error(Err::Cancelled, "Cancelled during copy"));
        if (record.skipped) {
            ++trigger.skipped;
            call.plan_.commands -= perRow;
            --call.copiesLeft_;
        } else ++trigger.charged;
        done += unit.slice.length;
    }
    return status;
}

WriteResult Driver::write(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                          const ControlCheck& history, MemoryStorage storage) noexcept {
    return runWrite(job, request, grant, &history, storage, nullptr).write;
}

WriteResult Driver::write(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                          MemoryStorage storage) noexcept {
    return runWrite(job, request, grant, nullptr, storage, nullptr).write;
}

WriteResult Driver::update(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                           MemoryStorage storage, const ControlCheck* history) noexcept {
    return history ? write(job, request, grant, *history, storage) : write(job, request, grant, storage);
}

WriteResult Driver::writeVerify(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                                MemoryStorage storage, const ControlCheck* history) noexcept {
    return update(job, request, grant, storage, history);
}

WriteResult Driver::writeOnce(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                              MemoryStorage storage, const ControlCheck* history) noexcept {
    return runWrite(job, request, grant, history, storage, nullptr, true).write;
}

WriteResult Driver::writeByte(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                              std::uint8_t value, MemoryStorage storage, const ControlCheck* history) noexcept {
    return writeValue<ByteOrder::Little>(job, request, grant, value, storage, history);
}

WriteResult Driver::updateByte(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                               std::uint8_t value, MemoryStorage storage, const ControlCheck* history) noexcept {
    return writeByte(job, request, grant, value, storage, history);
}

WriteResult Driver::fill(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                         std::uint8_t value, MemoryStorage storage, const ControlCheck* history) noexcept {
    return runWrite(job, request, grant, history, storage, nullptr, false, value).write;
}

WriteResult Driver::fillVerify(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                               std::uint8_t value, MemoryStorage storage, const ControlCheck* history) noexcept {
    return fill(job, request, grant, value, storage, history);
}

namespace {
// A late source loss invalidates a conclusive comparison. Retain the
// original cause when the verification itself already failed.
void invalidateReadback(UnitResult& unit) noexcept {
    if (unit.verify && (unit.verify->ok() || unit.verify->is(Err::VerifyMismatch))) {
        unit.verify = stale;
#ifdef OWE_DS2430A
        if (unit.attempt == AttemptKind::KeyedEdit) unit.copy = CopyState::Possible;
#endif
    }
}

bool stagedPage(const UnitResult& unit, Range page) noexcept {
    return unit.physical.offset == page.offset && unit.physical.length == page.length &&
           unit.compare && unit.compare->msg && unit.compare->ok() && !unit.compare->detail && !unit.skipped &&
           unit.stagedBytes == page.length && unit.write && unit.write->msg && !unit.mismatch;
}

bool firstMismatch(const UnitResult& unit, Range page) noexcept {
    return stagedPage(unit, page) && unit.attempt == AttemptKind::Recovery &&
           unit.copy == CopyState::Confirmed && unit.write->ok() && !unit.write->detail &&
           unit.verify && unit.verify->msg && unit.verify->is(Err::VerifyMismatch) && !unit.verify->detail;
}

// Rev 6 p. 10 applies to interruption during an actual programming
// cycle. Missing status alone cannot supply that history. Reject a
// recovery of a recovery and preserve every unedited neighbor.
Status checkInterrupted(const InterruptedPage& prior, const InterruptedPage& live,
                        Range page, MemoryStorage storage) noexcept {
    const auto valid = [page](const InterruptedPage& entry) {
        const auto& unit = entry.original;
        if (!entry.interrupted || !entry.backupVerified || !stagedPage(unit, page) ||
            unit.attempt != AttemptKind::Ordinary || unit.copy != CopyState::Possible || unit.verify)
            return false;
        // Target search and preimage failures precede the trigger.
        // Readback outcomes require confirmed completion.
        const auto cause = unit.write->code;
        return cause != Err::Ok && cause <= Err::Uncertain && cause != Err::NoDevice &&
               cause != Err::StalePreimage && cause != Err::ConflictingReads && cause != Err::VerifyMismatch;
    };
    // The durable reservation may advance. It must still describe the
    // exact interruption captured before the first reservation.
    if (!prior.id || prior.reserved || !valid(prior) || !valid(live) ||
        live.id != prior.id || !sameSource(live.source, prior.source) || live.generation != prior.generation ||
        live.original.write->code != prior.original.write->code ||
        live.original.write->detail != prior.original.write->detail ||
        live.edit.offset != prior.edit.offset || live.edit.length != prior.edit.length ||
        live.backup != prior.backup || live.intended != prior.intended ||
        !prior.edit.length || !contains(page, prior.edit) || prior.backup == prior.intended) return denied;
    for (std::size_t i = 0; i < page.length; ++i) {
        if (storage.payload[i] != prior.intended[i] ||
            (!contains(prior.edit, {page.offset + i, 1}) && prior.backup[i] != prior.intended[i]))
            return denied;
    }
    return Status::Ok();
}
} // namespace

Status Session::recoverPage(const MemoryRequest& request, const MemoryPlan& plan,
                            const RecoveryPermit& permit, PageRecovery& recovery,
                            MemoryStorage storage) noexcept {
    const bool second = recovery.firstId_ != 0;
    // Opening advances selection exactly once. Even a reset or unrelated
    // session on this same Bus during the owner's wait breaks continuity.
    if (second && (!bus_->selection_ || bus_->selection_ - 1 != recovery.selection_))
        return call.fail(stale);
    if (second && call.call_.startUs - recovery.endedUs_ > recovery.gapUs_)
        return call.fail(timeout);

    call.authorized_ = &permit.authorized;
    call.liveRevision_ = permit.continuity;
    call.expectedRevision_ = request.source.content;
    call.armIds_ = recovery.arms_.data();
    call.armCount_ = second ? 1u : 0u;
    auto& record = storage.records[call.armCount_];
    auto* actual = storage.workspace;
    auto* comparison = actual + plan.extent.length;
    const auto* expected = second ? recovery.mismatch_.data() : storage.expected;
    auto status = readPreimage(*plan.profile, request.source, plan.extent, actual, comparison, expected);
    record.compare = status;
    if (!status.ok()) return status;

    // D036 never merges damaged bytes and never skips an equal page.
    const auto* intended = recovery.original_.intended.data();
    const Trigger trigger{plan.extent, call.armCount_};
    status = stageAndCopy(request, plan, permit.grant, trigger, intended, record, AttemptKind::Recovery);
    record.write = status;
    if (!status.ok()) return status;
    status = verifyUnit(*plan.profile, request.source, record, intended, actual, comparison);
    if (!second && status.is(Err::VerifyMismatch))
        std::copy_n(actual, plan.extent.length, recovery.mismatch_.begin());
    return status;
}

Transfer Session::finishPage(Status status, PageRecovery& recovery, UnitResult& record) noexcept {
    // Defer a conclusive mismatch until the closing checks have passed.
    // An earlier primary error would mask a failed deadline or cancellation
    // at the end of the borrowed call.
    const bool mismatch = status.is(Err::VerifyMismatch);
    call.completing_ = false;
    const auto selection = bus_ ? bus_->selection_ : 0;
    finishSession(mismatch ? Status::Ok() : status);
    if (sourceLost()) invalidateReadback(record);
    if (mismatch && result_.status().ok()) {
        result_.primary = status;
        result_.phase = ProtocolPhase::Verify;
        if (!recovery.firstId_ && !call.cancelled_ && selection) {
            recovery.selection_ = selection;
            recovery.endedUs_ = call.lastUs_;
            recovery.stopped_ = false;
        }
    }
    return result_;
}

WriteResult Driver::recoverPage(BusRequest job, const MemoryRequest& request, const RecoveryPermit& permit,
                                PageRecovery& recovery, MemoryStorage storage) noexcept {
    MemoryPlan plan{};
    auto status = planMemory(request, plan);
    const auto& source = request.source;
    const auto& prior = recovery.original_;
    const auto& grant = permit.grant;
    const bool second = recovery.firstId_ != 0;
    const auto index = second ? 1u : 0u;
    // Consume a debit even on refusal or missing acknowledgement. Another
    // sequence may also have captured the record before the reservation.
    if (recovery.stopped_ || recovery.live_.spent_ != second) status = denied;
    else if (!second && recovery.live_.reserved == 1) recovery.live_.spent_ = true;
    recovery.stopped_ = true;
    if (status.ok() && request.operation != MemoryOp::Recover) status = unsupported;
    if (status.ok()) status = checkBinding(source);
    if (status.ok() && (!job.lease || !same(job.binding, source.binding) ||
                        job.connection != source.connection || !sameSource(source, prior.source) ||
                        prior.generation != settings_.generation || !source.content)) status = stale;
    if (status.ok()) status = checkScope(request, plan, grant, {});
    if (status.ok()) status = checkStorage(request, plan, storage);
    if (status.ok()) {
        const Buffer buffers[]{{storage.payload, storage.payloadBytes}, {storage.expected, storage.expectedBytes},
                               {storage.workspace, storage.workspaceBytes},
                               {storage.records, storage.count * sizeof(UnitResult)}, {&request, sizeof request},
                               {&permit, sizeof permit}, {&recovery, sizeof recovery},
                               {&recovery.live_, sizeof recovery.live_}, {permit.continuity, sizeof(std::uint64_t)}};
        status = checkBuffers(buffers);
    }
    if (status.ok()) status = checkInterrupted(prior, recovery.live_, plan.extent, storage);
    if (status.ok() && (!permit.authorized || permit.interruption != prior.id ||
                        !permit.requestId || permit.requestId == recovery.firstId_ ||
                        permit.requestId == prior.id || permit.reservationAck != permit.requestId ||
                        permit.resultAck != recovery.firstId_ ||
                        recovery.live_.reserved != index + 1 || grant.copies != 2 ||
                        grant.allowed.physical.length != 32 || *permit.continuity != source.content))
        status = denied;
    if (status.ok() && second) {
        const auto& lease = recovery.lease_;
        if (job.lease->key != lease.key || job.lease->generation != lease.generation ||
            job.deadline.startUs != lease.deadline.startUs || job.deadline.budgetUs != lease.deadline.budgetUs ||
            request.gapUs != recovery.gapUs_ || permit.continuity != recovery.continuity_ ||
            storage.records != recovery.records_ || !firstMismatch(storage.records[0], plan.extent) ||
            !std::equal(recovery.mismatch_.begin(), recovery.mismatch_.end(), storage.expected))
            status = stale;
    }
    if (!status.ok()) return {plan.risk ? plan.physical : request.span, plan.risk, {status}};

    Guard guard(busy_);
    if (!second) {
        recovery.lease_ = *job.lease;
        recovery.gapUs_ = request.gapUs;
        recovery.continuity_ = permit.continuity;
        recovery.records_ = storage.records;
        storage.records[1] = UnitResult{plan.extent};
    }
    auto& record = storage.records[index];
    record = UnitResult{plan.extent};
    // Admit the entire two-call job on entry. Only one powered slot is
    // available per call, even when both reservations would fit.
    Session session;
    TransportPlan wire{second ? 1u : 2u, request.gapUs, plan.commandsPerCall, 0, plan.copy};
    status = session.openSession(*claim_.bus, job, wire, source.rom, settings_.generation);
    const auto entry = session.stamp();
    if (status.ok() && !isCurrent(source, entry.generation)) status = stale;
    if (status.ok()) status = session.recoverPage(request, plan, permit, recovery, storage);
    const auto transfer = session.finishPage(status, recovery, record);
    session.track(settings_, entry);
    if (!recovery.stopped_) recovery.firstId_ = permit.requestId;
    return summarizeWrite(plan.physical, plan.risk, &record, 1, transfer);
}

PreparedPage Driver::prepareEmulation(BusRequest job, const MemoryRequest& request,
                                      ProtectionPermit& permit, MemoryStorage storage) noexcept {
    PreparedPage page{};
    Provision change{permit, MemoryOp::Prepare};
    change.output = &page.evidence;
    page.result = runWrite(job, request, permit.grant, nullptr, storage, &change);
    if (page.result.outcome == ProtectionOutcome::Verified) {
        auto& evidence = page.evidence;
        evidence.source = request.source;
        evidence.page = page.result.write.request;
        evidence.generation = permit.generation;
        evidence.controls = permit.expected;
        evidence.transfer = page.result.write.transfer;
        std::copy_n(storage.records, evidence.rows.size(), evidence.rows.begin());
    }
    return page;
}

ProtectionResult Driver::permanentlyActivateEmulation(BusRequest job, const EmulationActivation& change,
                                                       ProtectionPermit& permit, MemoryStorage storage) noexcept {
    Provision op{permit, MemoryOp::Activate, change.permanent, 0xaa, 0, change.preparation};
    return runWrite(job, change.request, permit.grant, nullptr, storage, &op);
}

ProtectionResult Driver::permanentlyProtectPage(BusRequest job, const PageProtection& change,
                                                 ProtectionPermit& permit, MemoryStorage storage) noexcept {
    Provision op{permit, MemoryOp::ProtectPage, change.permanent, 0x55};
    return runWrite(job, change.request, permit.grant, nullptr, storage, &op);
}

ProtectionResult Driver::permanentlyProtectBlock(BusRequest job, const BlockProtection& change,
                                                  ProtectionPermit& permit, MemoryStorage storage) noexcept {
    Provision op{permit, MemoryOp::ProtectBlock, change.permanent, 0x55};
    return runWrite(job, change.request, permit.grant, nullptr, storage, &op);
}

ProtectionResult Driver::permanentlyLockCopies(BusRequest job, const CopyLock& change,
                                                ProtectionPermit& permit, MemoryStorage storage) noexcept {
    Provision op{permit, MemoryOp::LockCopies, change.finalized, change.code, change.refreshPages};
    return runWrite(job, change.request, permit.grant, nullptr, storage, &op);
}

ProtectionResult Driver::editUserBytes(BusRequest job, const MemoryRequest& request,
                                        ProtectionPermit& permit, MemoryStorage storage) noexcept {
    Provision op{permit, MemoryOp::EditUser};
    return runWrite(job, request, permit.grant, nullptr, storage, &op);
}

ProtectionResult Driver::editEmulated(BusRequest job, const MemoryRequest& request,
                                       ProtectionPermit& permit, MemoryStorage storage) noexcept {
    Provision op{permit, MemoryOp::EditEmulated};
    return runWrite(job, request, permit.grant, nullptr, storage, &op);
}

namespace {
Status checkProvision(const MemoryRequest& request, const MemoryPlan& plan,
                      const Provision& change) noexcept {
    const auto& permit = change.permit;
    if (!change.confirmed || !permit.authorized) return denied;
    if (change.needsRevision() && (!permit.pageRevision || *permit.pageRevision != request.source.content))
        return stale;
    // checkScope established containment. A destructive operation needs
    // one exact exposure, even when the owner's partition is larger.
    if (permit.grant.allowed.physical.length != plan.extent.length) return denied;
#if ONEWIRE_EEPROM_PROFILE_DS28E05
    if (segmentRelease(*plan.profile)) {
        if (permit.grant.copies != 1 || (change.operation == MemoryOp::LockCopies &&
            (change.code != 1 || change.refreshPages))) return denied;
        return Status::Ok();
    }
#endif
    if (change.operation == MemoryOp::LockCopies &&
        ((change.code != 0x55 && change.code != 0xaa) ||
         change.refreshPages != protectedPages(permit.expected))) return denied;
    if (change.operation == MemoryOp::ProtectPage || change.operation == MemoryOp::Activate) {
        // Scope admission proved containment. Require an exact page grant
        // so the same intent cannot be redirected to a different control.
        if (permit.grant.additional->physical.length != plan.additional->physical.length) return denied;
    }
    if (change.operation == MemoryOp::Activate && permit.expected[plan.physical.offset - registers.offset] != 0xaa) {
        if (!change.prior) return denied;
        if (change.prior->generation != permit.generation || change.prior->controls != permit.expected)
            return stale;
        return checkPreparation(request, *change.prior);
    }
    return Status::Ok();
}
} // namespace

ProtectionResult Driver::runWrite(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                                   const ControlCheck* history, MemoryStorage storage, Provision* provision,
                                   bool once, std::optional<std::uint8_t> fillByte) noexcept {
    const auto controls = provision ? provision->history() : ControlCheck{};
    if (provision) history = &controls;
    MemoryPlan plan{};
    const auto& source = request.source;
    auto status = planMemory(request, plan);
    ProtectionResult result{};
    result.additional = plan.additional;
#if ONEWIRE_EEPROM_PROFILE_DS28E05
    if (provision && plan.profile && segmentRelease(*plan.profile) && plan.protectionScope.blocks.length)
        result.additional = Region{RegionKind::Ordinary, plan.protectionScope.blocks};
#endif
    if (provision && provision->operation == MemoryOp::LockCopies && plan.profile && plan.profile->copyLockBytes) {
        result.copyLock = Range{controlUnit(*plan.profile).offset, plan.profile->copyLockBytes};
        if (plan.profile->protectedRefresh)
            result.refreshPages = protectedPages(controls.expected);
    }
    const auto operation = provision ? provision->operation : MemoryOp::Edit;
    const bool needsHistory = plan.profile && plan.profile->controls &&
                              (!hasBlockControls(*plan.profile) || operation == MemoryOp::ProtectBlock ||
                               (provision && segmentRelease(*plan.profile)));
    if (status.ok() && (request.operation != operation || needsHistory != (history != nullptr)))
        status = unsupported;
    if (status.ok() && once) status = checkSingleUnit(*plan.profile, request.region, request.span);
    if (status.ok()) status = checkBinding(source);
    if (status.ok() && (!same(job.binding, source.binding) || job.connection != source.connection ||
                        job.lease.has_value() != request.borrowed)) status = stale;
    if (status.ok()) status = checkScope(request, plan, grant, {});
    if (status.ok() && fillByte && (storage.payload || storage.payloadBytes)) status = invalid;
    if (status.ok()) status = checkStorage(request, plan, storage, &grant, history, provision, fillByte.has_value());
    if (status.ok() && history && request.span.length)
        status = checkHistory(request, plan, *history, settings_.generation);
    if (status.ok() && provision)
        status = provision->permit.spent_ ? denied : checkProvision(request, plan, *provision);
    if (!status.ok() || !request.span.length) {
        // Keep the original span even when no chip coordinates can be established.
        const auto span = plan.risk ? plan.physical : request.span;
        result.write = {span, plan.risk, {status}};
        return result;
    }

    if (provision) provision->permit.spent_ = true;
    for (std::size_t i = 0; i < plan.records; ++i) {
        const auto width = plan.profile->unitBytes;
        storage.records[i] = UnitResult{{plan.extent.offset + i * width, width}};
    }
    status = checkUnits(plan.physical, plan.risk, storage.records, plan.records);
    if (!status.ok()) {
        result.write = {plan.physical, plan.risk, {status}};
        return result;
    }

    Guard guard(busy_);
    Session session;
    TransportPlan wire{};
    wire.commands = plan.commandsPerCall;
    wire.copy = plan.copy;
    status = session.openSession(*claim_.bus, job, wire, source.rom, settings_.generation, plan.copies);
    const auto entry = session.stamp();
    if (status.ok() && !isCurrent(source, entry.generation)) status = stale;
    if (status.ok())
        status = session.writeRange(request, plan, grant, history ? *history : controls, storage, provision, fillByte);
    const auto transfer = session.finishSession(status);
    session.track(settings_, entry);
    if (session.sourceLost()) {
        // Even a prior cancellation can mask a lost source at unlock.
        // Find the last row reached, ignoring later preflight-only slots.
        // Keep earlier progress, the original primary cause and all wear.
        for (auto i = plan.records; i; --i) {
            auto& last = storage.records[i - 1];
            if (!last.skipped && !last.write) continue;
            if (last.skipped) {
                last.skipped = false;
                last.compare = stale;
            } else invalidateReadback(last);
            break;
        }
    }
    auto& write = result.write;
    write = summarizeWrite(plan.physical, plan.risk, storage.records, plan.records, transfer);
    if (write.uncertain) result.outcome = ProtectionOutcome::Indeterminate;
    else if (write.status().is(Err::VerifyMismatch)) result.outcome = ProtectionOutcome::Mismatch;
    else if (write.status().ok()) result.outcome = write.wear() ? ProtectionOutcome::Verified :
                                                                ProtectionOutcome::AlreadyApplied;
    return result;
}

Ds2430aRead Driver::readLock(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant) noexcept {
    return inspectDs2430a(job, request, grant, MemoryOp::ReadLock, nullptr);
}

Ds2430aRead Driver::readApplication(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant) noexcept {
    return inspectDs2430a(job, request, grant, MemoryOp::ReadApplication, nullptr);
}

Ds2430aRead Driver::captureDs2430a(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                                  const MemoryGrant& eeprom) noexcept {
    return inspectDs2430a(job, request, grant, MemoryOp::Capture, &eeprom);
}

#ifndef OWE_DS2430A
Ds2430aRead Driver::inspectDs2430a(BusRequest, const MemoryRequest& request, const MemoryGrant&,
                                  MemoryOp, const MemoryGrant*) noexcept {
    return {request.source, 0, {unsupported}};
}

ApplicationResult Driver::copyAndLock(BusRequest, const MemoryRequest& request, ApplicationPermit&) noexcept {
    return {{request.span, {}, {unsupported}}};
}
#endif

#if !OWE_DS28EC20
Status BlockControls::status() const noexcept { return unsupported; }

BlockControls Driver::readBlockControls(BusRequest, const MemoryRequest& request, const MemoryGrant&,
                                         std::array<std::uint8_t, 32>&) noexcept {
    BlockControls view{};
    view.read.source = request.source;
    view.read.result.requested = request.span.length;
    view.read.result.transfer.primary = unsupported;
    return view;
}
#endif

Status ControlRead::status() const noexcept {
    const auto status = read.status();
    if (!status.ok()) return status;
    // MemoryRead permits an empty success. Inspection always needs the full pair.
    if (read.physical.offset != registers.offset || read.physical.length != registers.length ||
        read.result.validPrefix != registers.length || read.result.transfer.rxBytes != 2 * registers.length ||
        read.acquisitions != 2 || read.origin != ReadOrigin::Targeted ||
        read.integrity != ReadIntegrity::Corroborated)
        return Status::Error(Err::Protocol, "Incomplete control evidence");
    return Status::Ok();
}

bool ControlRead::refreshPossible(std::size_t page) const noexcept {
    const auto* profile = resolveProfile(read.source.identity, read.source.rom);
    if (!profile || !profile->protectedRefresh) return false;
    return status().ok() && field != UserField::Unknown && !copyLocked &&
           page < pages.size() && pages[page] == Protection::Protected;
}

ControlRead Driver::readControls(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                                 std::array<std::uint8_t, 8>& workspace, const ControlCheck* check) noexcept {
    ControlRead row{};
    if (check) row.ordinary = check->ordinary;
    // runRead checks the request and grant. The optional control
    // precondition has two more arrays that must survive the receive.
    if (check && (&workspace == &check->expected || &workspace == &check->source.rom)) {
        row.read.source = request.source;
        row.read.result.requested = request.span.length;
        row.read.result.transfer.primary = row.editStatus = invalid;
        return row;
    }
    row.read = runRead(job, request, grant, {row.raw.data(), row.raw.size(),
                                            workspace.data(), workspace.size()}, true);
    const auto status = row.status();
    if (!status.ok()) {
        if (!row.read.result.validPrefix) row.raw = {};
        row.editStatus = status;
        return row;
    }
    decodeControls(row);
    if (check) row.editStatus = checkOrdinary(row, *check);
    return row;
}

MemoryRead Driver::read(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                        ReadBuffer buffer) noexcept {
    return runRead(job, request, grant, buffer, false);
}

#if OWE_EPROM
MemoryRead Driver::readTmex(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                            ReadBuffer buffer, TmexTrace& trace) noexcept {
    ReadSink sink{{&trace, sizeof trace}, nullptr, nullptr, &trace};
    return runRead(job, request, grant, buffer, false, false, &sink);
}
#endif

MemoryRead Driver::readOnce(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                            ReadBuffer buffer) noexcept {
    return runRead(job, request, grant, buffer, false, true);
}

MemoryRead Driver::readByte(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                            std::uint8_t& value, ReadWorkspace workspace) noexcept {
    return readValue<ByteOrder::Little>(job, request, grant, value, workspace);
}

MemoryRead Driver::readScalar(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                              ReadBuffer buffer, void* output, std::size_t outputBytes, bool supported) noexcept {
    if (!supported || request.span.length != buffer.capacity)
        return {{request.span.length, 0, {supported ? invalid : unsupported}}, request.source};
    ReadSink sink{{output, outputBytes}};
    return runRead(job, request, grant, buffer, false, false, &sink);
}

MemoryVerify Driver::verify(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                            const std::uint8_t* expected, std::size_t length, ReadWorkspace workspace) noexcept {
    return runVerify(job, request, grant, expected, length, workspace, false);
}

MemoryVerify Driver::verifyOnce(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                                const std::uint8_t* expected, std::size_t length, ReadWorkspace workspace) noexcept {
    return runVerify(job, request, grant, expected, length, workspace, true);
}

MemoryVerify Driver::runVerify(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                               const std::uint8_t* expected, std::size_t length, ReadWorkspace workspace,
                               bool once) noexcept {
    MemoryVerify result{};
    ReadSink sink{{expected, length}, &result.mismatch};
    result.read = runRead(job, request, grant, {nullptr, 0, workspace.data, workspace.capacity}, false, once, &sink);
    return result;
}

MemoryRead Driver::crc32(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                         std::uint32_t& value, ReadWorkspace workspace) noexcept {
    std::uint32_t state = 0xffffffffu;
    ReadSink sink{{&value, sizeof value}, nullptr, &state};
    const auto read = runRead(job, request, grant, {nullptr, 0, workspace.data, workspace.capacity}, false, false, &sink);
    if (read.status().ok()) value = state ^ 0xffffffffu;
    return read;
}

MemoryRead Driver::runRead(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                           ReadBuffer buffer, bool controls, bool once, ReadSink* sink) noexcept {
    MemoryRead read{};
    read.source = request.source;
    auto& result = read.result;
    result.requested = request.span.length;

    // Share passive validation with the public planning queries. The
    // opening checkpoint does the live part of checkAccess inside the
    // original budget, before acquisition or any other wire callback.
    MemoryPlan plan{};
    auto status = planMemory(request, plan);
    read.physical = plan.physical;
    read.extent = plan.extent;
    if (plan.profile && request.region.kind == RegionKind::Ordinary) read.erasedByte = plan.profile->erasedByte;
    const bool rawControls = plan.profile && (isTmf(*plan.profile) || isEprom(*plan.profile));
    const bool appropriate =
#if OWE_EPROM
        sink && sink->trace ? request.operation == MemoryOp::ReadTmex :
#endif
        request.operation == MemoryOp::ReadControls ? controls != rawControls && !sink && !once :
        !controls && (request.operation == MemoryOp::Read || request.operation == MemoryOp::Corroborate);
    if (status.ok() && (!appropriate || (controls && buffer.capacity != controlUnit(*plan.profile).length)))
        status = unsupported;
    const bool compare = sink && sink->mismatch;
    const bool checksum = sink && sink->checksum;
    if (status.ok() && (compare || checksum) && request.operation != MemoryOp::Corroborate) status = unsupported;
    if (status.ok() && once) status = checkSingleUnit(*plan.profile, request.region, request.span);
    if (status.ok()) status = checkBinding(read.source);
    if (status.ok() && (!same(job.binding, read.source.binding) || job.connection != read.source.connection ||
                        job.lease.has_value() != request.borrowed)) status = stale;
    if (status.ok()) status = checkScope(request, plan, grant, {});
    if (status.ok()) {
        const auto* payload = compare ? sink->external.data : buffer.data;
        const auto capacity = compare ? sink->external.length : buffer.capacity;
        status = checkStorage(request, plan, {static_cast<const std::uint8_t*>(payload), capacity,
                                               buffer.workspace, buffer.workspaceBytes}, &grant, nullptr, nullptr,
                              checksum, sink && !compare ? sink->external : Buffer{});
    }
#if OWE_EPROM
    if (status.ok() && sink && sink->trace) sink->trace->count = 0;
#endif
    if (!status.ok() || !result.requested) {
        result.transfer.primary = status;
        return read;
    }

    Guard guard(busy_);
    Session session;
    TransportPlan wire{};
    wire.commands = plan.commandsPerCall;
    status = session.openSession(*claim_.bus, job, wire, read.source.rom, settings_.generation);
    const auto entry = session.stamp();
    read.generation = entry.generation;
    if (status.ok() && !isCurrent(read.source, read.generation)) status = stale;
    if (status.ok()) status = readRange(session, plan, buffer, read, sink, request.operation);
    result.transfer = session.finishSession(status);
    session.track(settings_, entry);

#if ONEWIRE_EEPROM_PROFILE_DS28E05
    if (segmentRelease(*plan.profile) && result.transfer.status().ok()) read.generation = settings_.generation;
#endif
    // The comparison happened even if source loss now suppresses its details.
    if (compare && *sink->mismatch) result.transfer.phase = ProtocolPhase::Compare;
    // Cleanup alone can fail after a checked prefix. Lost authority or
    // identity invalidates the source, including at the final unlock.
    if (session.sourceLost() || (status.ok() && !result.transfer.primary.ok())) {
        result.validPrefix = 0;
        read.origin = ReadOrigin::Unknown;
        read.integrity = ReadIntegrity::None;
        if (entry.binding.bus) result.failed = Range{0, result.requested};
        if (compare) sink->mismatch->reset();
    }
    if (compare && *sink->mismatch) result.transfer.index = (*sink->mismatch)->offset;
    return read;
}

// Keep disabled calls linkable without compiling the optional protocols.
#if !ONEWIRE_EEPROM_PROFILE_DS28E05
Ds28e05Admin Driver::readDs28e05Admin(BusRequest, const MemoryRequest& request, const MemoryGrant&,
                                       std::array<std::uint8_t, 16>&) noexcept {
    Ds28e05Admin view{};
    view.read.source = request.source;
    view.read.result.requested = request.span.length;
    view.read.result.transfer.primary = unsupported;
    return view;
}
#endif
#if !OWE_DS28E04
PageControls Driver::readPageControls(BusRequest, const MemoryRequest& request, const MemoryGrant&,
                                       std::array<std::uint8_t, 32>&) noexcept {
    PageControls view{};
    view.read.source = request.source;
    view.read.result.requested = request.span.length;
    view.read.result.transfer.primary = unsupported;
    return view;
}

Status Driver::estimatePio(PioRequest, bool, TransportBounds&) const noexcept { return unsupported; }
PioResult Driver::pio(BusRequest, PioRequest, PioGrant) noexcept { return {{unsupported}}; }
#endif
#if !OWE_EPROM
MemoryRead Driver::readTmex(BusRequest, const MemoryRequest& request, const MemoryGrant&,
                                   ReadBuffer, TmexTrace&) noexcept {
    return {{request.span.length, 0, {unsupported}}, request.source};
}
#endif

} // namespace onewireeeprom
