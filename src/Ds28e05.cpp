// SPDX-License-Identifier: MIT
#include "Ds28e05.h"
#include "OneWireEEPROM/Driver.h"
#include "Session.h"
#include <algorithm>

#if defined(ONEWIRE_EEPROM_SELECTED_SOURCE) && !ONEWIRE_EEPROM_CONFIG_DS28E05
#error "Apply onewireeeprom_definitions PUBLIC to the target owning the selected sources"
#endif

#if ONEWIRE_EEPROM_PROFILE_DS28E05
namespace onewireeeprom {
namespace {
constexpr Range admin{0x70, 16};
constexpr auto invalid = Status::Error(Err::InvalidArgument, "Invalid segment or page");
constexpr auto closed = Status::Error(Err::Protected, "Permanent page permission or copy lock");

// Rev 3 p. 7, Fig. 5. All nonzero nibbles are permanent.
Protection permissionAt(const std::uint8_t* bytes, std::size_t page) noexcept {
    const auto value = (bytes[page / 2] >> (4 * (page % 2))) & 15;
    return !value ? Protection::Open : value == 10 ? Protection::Emulated : Protection::Protected;
}
} // namespace

bool fitsSegmentTiming(const LineEnvelope& e) noexcept {
    // Stage 45 reviews only the 3.3 V direct line. Rev 3 pp. 2-3
    // notes 3, 12 and 15-17. No separate presence edges specified.
    return e.population && e.population->minimumMv == 3300 && e.population->maximumMv == 3300 &&
           !e.presenceEndNs && !e.presenceDelay.minNs && !e.presenceDelay.maxNs &&
           !e.presenceWidth.minNs && !e.presenceWidth.maxNs &&
           e.writeZero.minNs >= 8000 && e.writeZero.maxNs <= 16000 &&
           e.writeOne.minNs >= 250 && e.writeOne.maxNs <= 2000 &&
           e.readLow.minNs >= 250 && e.readSample.maxNs <= 2000;
}

Ds28e05Admin Driver::readDs28e05Admin(BusRequest job, const MemoryRequest& request,
                                       const MemoryGrant& grant,
                                       std::array<std::uint8_t, 16>& workspace) noexcept {
    Ds28e05Admin view{};
    const auto* p = resolveProfile(request.source.identity, request.source.rom);
    if (!p || !segmentRelease(*p)) {
        view.read.source = request.source;
        view.read.result.requested = request.span.length;
        view.read.result.transfer.primary = Status::Error(Err::UnsupportedProfile, "No DS28E05 controls");
        return view;
    }
    view.read = runRead(job, request, grant, {view.raw.data(), view.raw.size(),
                                              workspace.data(), workspace.size()}, true);
    if (view.read.status().ok()) {
        for (std::size_t i = 0; i < view.pages.size(); ++i)
            view.pages[i] = permissionAt(view.raw.data(), i);
        view.copyLocked = (view.raw[3] & 0xf0) != 0;
        const auto word = view.raw[6] | (view.raw[7] << 8);
        if (word == 0xc3a9) view.field = UserField::UserBytes;
        if (word == 0x3c56) view.field = UserField::ManufacturerId;
        std::copy_n(view.raw.data() + 8, 8, view.rom.begin());
    }
    return view;
}

Status planSegmentControl(const MemoryRequest& request, MemoryPlan& plan) noexcept {
    const auto op = request.operation;
    if (op == MemoryOp::ReadControls) {
        if (plan.physical.length != admin.length) return invalid;
        plan.first = {admin, admin.length, admin};
        plan.extent = admin;
        plan.risk = Range{};
        plan.acquisitions = 2;
        plan.workspaceBytes = admin.length;
        return Status::Ok();
    }
    const auto& p = *plan.profile;
    const auto first = nextUnit(p, request.region, request.span.offset, request.span.length,
                                Boundary::Programming, plan.first);
    if (!first.ok()) return first;
    plan.extent = plan.first.physical;
    if (request.span.length > plan.first.slice.length) {
        Unit last{};
        const auto end = request.span.offset + request.span.length;
        const auto status = nextUnit(p, request.region, end - 1, 1, Boundary::Programming, last);
        if (!status.ok()) return status;
        plan.extent.length = last.physical.offset + last.physical.length - plan.extent.offset;
    }
    plan.risk = plan.extent;
    if (op != MemoryOp::ProtectPage && op != MemoryOp::LockCopies)
        return Status::Error(Err::UnsupportedProfile, "No administrative data edits");
    const bool lock = op == MemoryOp::LockCopies;
    const auto page = request.protectionPage;
    if (plan.physical.length != 1 || (lock ? page != 0xff : page >= 7) ||
        plan.physical.offset != admin.offset + (lock ? 3u : page / 2u)) return invalid;
    plan.additional = Region{RegionKind::Control, admin};
    plan.protectionScope.blocks = lock ? Range{0, p.capacity} : Range{page * p.pageBytes, p.pageBytes};
    if (lock) plan.protectionScope.lock = {admin.offset, p.copyLockBytes};
    plan.copies = plan.records = 1;
    plan.copy = p.copy;
    plan.acquisitions = 4;
    plan.workspaceBytes = 2 * admin.length + sizeof(std::uint64_t);
    if (request.region.physical.offset > plan.extent.offset ||
        request.region.physical.offset + request.region.physical.length < plan.extent.offset + p.unitBytes)
        return Status::Error(Err::Protected, "Partial protection segment");
    return Status::Ok();
}

Status checkSegmentControls(const MemoryPlan& plan, const std::uint8_t* bytes) noexcept {
    const auto blocks = plan.protectionScope.blocks;
    const auto width = plan.profile->protectionBlockBytes;
    if (plan.regionKind == RegionKind::Control) {
        if (bytes[3] & 0xf0) return closed;
        if (plan.protectionScope.lock.length) return Status::Ok();
    }
    for (auto page = blocks.offset / width; page < (blocks.offset + blocks.length) / width; ++page)
        if (permissionAt(bytes, page) != Protection::Open) return closed;
    return Status::Ok();
}

Status mergeProtection(const MemoryPlan& plan, const ControlCheck& history,
                       std::uint8_t* raw, std::uint8_t& code) noexcept {
    if (!std::equal(history.expected.begin(), history.expected.end(), raw))
        return Status::Error(Err::StalePreimage, "Administrative preimage changed");
    const auto page = plan.protectionScope.lock.length ? 7u :
                      plan.protectionScope.blocks.offset / plan.profile->pageBytes;
    // Set just one previously open nibble to 1 (Rev 3 p. 7).
    code = static_cast<std::uint8_t>(raw[page / 2] | (1u << (4 * (page % 2))));
    // Move the unmodified preimage to the first workspace unit for mergeUnit.
    if (plan.extent.offset != admin.offset) std::copy_n(raw + 2, 2, raw);
    return Status::Ok();
}

Status Session::stageSegment(RomId rom, Range unit, const std::uint8_t* intended,
                             Selection& selection, std::size_t& accepted) noexcept {
    // Rev 3 pp. 8-9, Fig. 6 and Table 3. Exclude user/factory/ROM edits.
    if (unit.length != 2 || unit.offset >= 0x74 || unit.offset % 2) return call.fail(invalid);
    const auto page = unit.offset / 16;
    const auto segment = (unit.offset % 16) / 2;
    const auto parameter = static_cast<std::uint8_t>((page << 4) | (segment << 1));
    const std::uint8_t header[]{0x55, parameter, 0xff}; // Fixed byte, no power transition.
    auto status = stageData(rom, header, intended, unit.length, selection, accepted);
    std::uint8_t echo[]{static_cast<std::uint8_t>(~intended[0]), static_cast<std::uint8_t>(~intended[1])};
    if (status.ok()) status = receiveScratchpad(selection, echo, sizeof echo);
    if (status.ok() && !std::equal(echo, echo + 2, intended)) {
        // Abort instead of clocking Release (Rev 3 pp. 8-9).
        bool present{};
        status = resetLine(present);
        if (!status.ok()) return status;
        call.request_.phase = ProtocolPhase::Stage;
        return Status::Error(Err::Protocol, "Segment echo mismatch");
    }
    return status;
}
} // namespace onewireeeprom
#endif
