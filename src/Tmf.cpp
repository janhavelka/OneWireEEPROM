// SPDX-License-Identifier: MIT
#include "Tmf.h"

#ifdef OWE_TMF
#include "Session.h"
#include "OneWireEEPROM/Memory.h"

namespace onewireeeprom {
bool fitsTmfWindow(const OperatingWindow& w) noexcept {
    return w.maximumMv <= 3460 || w.minimumMv >= 4750; // p. 5
}

// All three TI sheets pp. 5-6, 26-27. Require independently established
// readiness. Nominal tSTARTUP alone cannot qualify even an isolated line.
bool fitsTmf(const LineEnvelope& e) noexcept {
    return e.population && e.population->pullupOhm == 500 && e.population->tolerancePpm <= 10000 &&
           e.population->cablePf <= 1700 && e.population->noAddedCapacitor && e.population->startupVerified &&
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
