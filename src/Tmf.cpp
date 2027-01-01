// SPDX-License-Identifier: MIT
#include "Tmf.h"

#ifdef OWE_TMF
#include "Session.h"

namespace onewireeeprom {
// All three TI sheets pp. 5-6, 26-27. Require independently established
// readiness. Nominal tSTARTUP alone cannot qualify even an isolated line.
bool fitsTmf(const LineEnvelope& e) noexcept {
    return e.tmf && e.tmf->pullupOhm == 500 && e.tmf->tolerancePpm <= 10000 &&
           e.tmf->cablePf <= 1700 && e.tmf->noAddedCapacitor && e.tmf->startupVerified &&
           e.speed == WireSpeed::Standard && !e.apu && e.startupUs >= 10000 &&
           e.resetLow.minNs >= 480000 && e.resetLow.maxNs <= 550000 &&
           e.presenceDelay.minNs <= 15000 && e.presenceDelay.maxNs >= 60000 &&
           e.presenceWidth.minNs <= 60000 && e.presenceWidth.maxNs >= 240000 &&
           e.presenceEndNs >= 300000 && e.presenceSample.minNs >= 60000 &&
           e.presenceSample.maxNs <= 75000 && e.recoveryNs >= 5000 && e.slot.minNs >= 65000 &&
           e.writeZero.minNs >= 60000 && e.writeZero.maxNs <= 120000 &&
           e.writeOne.minNs >= 1000 && e.writeOne.maxNs <= 15000 &&
           e.readLow.minNs >= 5000 && e.readSample.maxNs <= 15000;
}

TmfMap tmfMap(ProfileId id) noexcept {
    switch (id) {
#if ONEWIRE_EEPROM_PROFILE_TMF0008
    case ProfileId::Tmf0008: return mapTmf0008();
#endif
#if ONEWIRE_EEPROM_PROFILE_TMF0020
    case ProfileId::Tmf0020: return mapTmf0020();
#endif
#if ONEWIRE_EEPROM_PROFILE_TMF0064
    case ProfileId::Tmf0064: return mapTmf0064();
#endif
    default: return {};
    }
}

// Deliberately separate F0 windows. Never bridge the TMF0020 hole or
// include the reserved byte following the two manufacturer ID bytes.
Range tmfStatusSpace(ProfileId id, std::size_t address) noexcept {
    const auto map = tmfMap(id);
    if (id == ProfileId::Tmf0008) return {map.controls.offset, 19}; // Includes six user bytes.
    if (id == ProfileId::Tmf0064) return {map.controls.offset, 37};
    if (address >= map.lock) return {map.lock, 5};
    return map.controls;
}

Status planTmfEdit(const MemoryRequest& request, MemoryPlan& plan) noexcept {
    const auto& p = *plan.profile;
    const auto map = tmfMap(p.id);
    const auto span = request.span;
    Unit first{}, last{};
    auto status = nextUnit(p, request.region, span.offset, span.length, Boundary::Protection, first);
    if (status.ok())
        status = nextUnit(p, request.region, span.offset + span.length - 1, 1, Boundary::Protection, last);
    if (!status.ok()) return status;
    const auto start = first.physical.offset;
    const auto blocks = last.physical.offset + last.physical.length - start;
    plan.protectionScope = {{start, blocks}, {map.lock, 1}};
    plan.additional = Region{RegionKind::Control, {map.controls.offset + start / map.blockBytes,
                            1 + (last.physical.offset - start) / map.blockBytes}};
    // Two pairs of F0 frames, then a fresh A5 preimage and readback
    // per page. Reuse two pages of scratch for the paired status reads.
    plan.acquisitions = 4 + 2 * plan.copies;
    plan.workspaceBytes = plan.extent.length + 2 * p.pageBytes;
    return Status::Ok();
}

Status checkTmfControls(const MemoryPlan& plan, const MemorySource& source,
                        Session& session, std::uint8_t* scratch) noexcept {
    MemoryRead evidence{};
    evidence.source = source;
    const auto bytes = plan.additional->physical;
    auto status = session.readEvidence(*plan.profile, evidence, bytes, scratch, scratch + bytes.length);
    if (!status.ok()) return status;
    std::uint8_t lock{}, second{};
    status = session.readEvidence(*plan.profile, evidence, plan.protectionScope.lock, &lock, &second);
    if (!status.ok()) return status;
    // TI section 6.3.2. The block lock prevents refresh of 55h blocks.
    // It does not lock open blocks. Never refresh or emulate in an edit.
    for (std::size_t i = 0; i < bytes.length; ++i) {
        if (scratch[i] == 0x55)
            return Status::Error(Err::Protected, lock == 0x55 || lock == 0xaa
                ? "TI block copy locked" : "TI block write protected");
        if (scratch[i] == 0xaa) return Status::Error(Err::Protected, "TI block in EPROM mode");
    }
    return Status::Ok();
}
} // namespace onewireeeprom
#endif
