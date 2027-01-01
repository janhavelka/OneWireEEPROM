// SPDX-License-Identifier: MIT
#include "Ds28ec20.h"
#include "OneWireEEPROM/Driver.h"

#if defined(ONEWIRE_EEPROM_SELECTED_SOURCE) && !ONEWIRE_EEPROM_CONFIG_DS28EC20 && !ONEWIRE_EEPROM_CONFIG_DS28EC20A
#error "Apply onewireeeprom_definitions PUBLIC to the target owning the selected sources"
#endif

namespace onewireeeprom {
#if OWE_DS28EC20

// Rev 10 pp. 3-6. Both tables exclude spontaneous presence for 2 ms.
// The same wait covers tOSCWUP for A at 4-5.25 V and both at 3.3 V.
// poweredUs starts only after the selected minimum has been reached.
bool fitsEcTiming(const LineEnvelope& e) noexcept {
    return e.startupUs >= 2000 && e.speed == WireSpeed::Standard &&
           e.resetLow.maxNs <= 640000 && e.writeZero.minNs >= 60000 && e.writeZero.maxNs <= 120000 &&
           e.writeOne.minNs >= 1000 && e.writeOne.maxNs <= 15000 && e.readLow.minNs >= 5000 &&
           e.readSample.maxNs <= 15000 && e.slot.minNs >= 65000 && e.recoveryNs >= 5000 &&
           e.presenceDelay.minNs <= 15000 && e.presenceDelay.maxNs >= 60000 &&
           e.presenceWidth.minNs <= 60000 && e.presenceWidth.maxNs >= 240000 && e.presenceEndNs >= 300000;
}

// Rev 10 pp. 1 and 28 specify +/-5% for the 3.3 V table on pp. 5-6.
bool fitsEcWindow(OperatingWindow w) noexcept {
    return (w.minimumMv >= 4000 && w.maximumMv <= 5250) ||
           (w.minimumMv >= 3135 && w.maximumMv <= 3465 && w.minimumC >= 0 && w.maximumC <= 70);
}

// Notes 19 and 18 guarantee residual voltage for a single part within
// the RPUP range. Require no greater loss than that worst-case path,
// including every peer and transient. Transport independently checks
// the owner's loaded floor, aggregate current and autonomous interval.
bool fitsEcPower(const Transport& port, OperatingWindow w) noexcept {
    const auto& e = *port.envelope;
    const auto& c = *port.circuit;
    if (!e.ds28ec20Count && !e.ds28ec20ACount) return true;
    if (!e.insertionControlled) return false;
    const bool original = w.participant == ProfileId::Ds28ec20;
    const bool a = w.participant == ProfileId::Ds28ec20A;
    // Round 3.5 uA up after summing. The programmed device draws IPROG.
    const auto peers = (7u * (e.ds28ec20Count - unsigned(original)) + 1u) / 2u +
                       30u * (e.ds28ec20ACount - unsigned(a));
    if (c.peerUa < peers) return false;
    // The rail must stay in one supply table even when a peer is programmed.
    const auto peak = std::uint64_t{c.sourceMaxMv} + c.overshootMv;
    if (peak > 5250) return false;
    auto rail = w;
    rail.minimumMv = c.sourceMinMv;
    rail.maximumMv = static_cast<std::uint32_t>(peak);
    if (!fitsEcWindow(rail)) return false;
    if (!original && !a) return true;
    if (c.sourceMinMv < w.minimumMv || c.sourceMaxMv > w.maximumMv ||
        c.pullupMilliOhm < 300000 || c.pullupMilliOhm > 2200000) return false;
    const auto load = 900ULL + c.peerUa + c.chargingUa + c.boardUa;
    const auto losses = (std::uint64_t{c.fixedMv} + c.droopMv) * 1000000;
    const auto path = std::uint64_t{c.sourceMilliOhm} + c.loopMilliOhm +
                      (c.switched ? c.switchMilliOhm : c.pullupMilliOhm);
    constexpr auto limit = 900ULL * 2200000;
    return losses <= limit && path <= (limit - losses) / load;
}

namespace {
Protection permission(std::uint8_t byte) noexcept {
    return byte == 0x55 ? Protection::Protected : byte == 0xaa ? Protection::Emulated : Protection::Open;
}
} // namespace

Status checkEcControls(const MemoryPlan& plan, const std::uint8_t* bytes) noexcept {
    if (plan.regionKind == RegionKind::Control) {
        // An existing 55h can only be an equal skip. Never touch either lock.
        const auto value = bytes[plan.physical.offset - ecRegisters.offset];
        if (value != 0x55 && (value == 0xaa || permission(bytes[31]) != Protection::Open ||
                             permission(bytes[30]) != Protection::Open))
            return Status::Error(Err::Protected, "Block or copy lock already set");
    } else {
        const auto blocks = plan.protectionScope.blocks;
        const auto end = (blocks.offset + blocks.length) / ecBlockBytes;
        for (auto i = blocks.offset / ecBlockBytes; i < end; ++i)
            if (permission(bytes[i]) != Protection::Open)
                return Status::Error(Err::Protected, "Block closed to ordinary edits", static_cast<int>(i));
    }
    return Status::Ok();
}

Status BlockControls::status() const noexcept {
    if (!read.status().ok()) return read.status();
    const auto* p = resolveProfile(read.source.identity, read.source.rom);
    if (!p || !blockControls(*p) || read.physical.offset != ecRegisters.offset ||
        read.physical.length != raw.size() || read.result.validPrefix != raw.size() ||
        read.result.transfer.rxBytes != 2 * raw.size() || read.acquisitions != 2 ||
        read.origin != ReadOrigin::Targeted || read.integrity != ReadIntegrity::Corroborated)
        return Status::Error(Err::Protocol, "Incomplete block controls");
    return Status::Ok();
}

BlockControls Driver::readBlockControls(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                                         std::array<std::uint8_t, 32>& workspace) noexcept {
    BlockControls view{};
    const auto* p = resolveProfile(request.source.identity, request.source.rom);
    if (!p || !blockControls(*p)) {
        view.read.source = request.source;
        view.read.result.requested = request.span.length;
        view.read.result.transfer.primary = Status::Error(Err::UnsupportedProfile, "No block controls");
        return view;
    }
    view.read = runRead(job, request, grant, {view.raw.data(), view.raw.size(),
                                              workspace.data(), workspace.size()}, true);
    if (view.status().ok()) {
        for (std::size_t i = 0; i < view.blocks.size(); ++i) view.blocks[i] = permission(view.raw[i]);
        view.blockLock = permission(view.raw[30]) != Protection::Open;
        view.registerLock = permission(view.raw[31]) != Protection::Open;
    }
    return view;
}

#endif
} // namespace onewireeeprom
