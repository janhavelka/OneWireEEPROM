// SPDX-License-Identifier: MIT
#include "Ds28e04.h"

#if defined(ONEWIRE_EEPROM_SELECTED_SOURCE) && !ONEWIRE_EEPROM_CONFIG_DS28E04
#error "Apply onewireeeprom_definitions PUBLIC to the target owning the selected sources"
#endif

#if OWE_DS28E04
#include "Session.h"
#include "OneWireEEPROM/Driver.h"
#include "OneWireEEPROM/Crc.h"
#include <algorithm>

namespace onewireeeprom {
namespace {
constexpr auto unsupported = Status::Error(Err::UnsupportedProfile, "No address-pin profile");
constexpr auto stale = Status::Error(Err::StaleBinding, "Address or declaration changed");
constexpr auto denied = Status::Error(Err::Protected, "Insufficient PIO permission");
constexpr auto supply = Status::Error(Err::PowerUnavailable, "Supply continuity unproved");
constexpr auto invalid = Status::Error(Err::InvalidArgument, "Invalid PIO request");
constexpr auto protocol = Status::Error(Err::Protocol, "Invalid PIO response");

// Fig. 3. Ignore only the seven pins when detecting a changed address.
bool sameSerial(RomId a, RomId b) noexcept {
    a[1] |= 0x7f;
    b[1] |= 0x7f;
    return a == b;
}

bool validFactory(std::uint8_t code) noexcept {
    return code == 0xaa || code == 0x55;
}
} // namespace

bool validExternalRom(const Profile& profile, RomId rom) noexcept {
    if (familyCode(rom) != profile.family || (rom[1] & 0x80)) return false;
    rom[1] |= 0x7f;
    return romCrcValid(rom);
}

// pp. 2-3. The shorter reset and earlier sample both require strictly above 4.5 V.
// tMSP starts at the threshold crossing (Fig. 15, p. 27), the envelope's sample at release.
bool fitsExternalTiming(const LineEnvelope& e, std::uint32_t minimumMv) noexcept {
    const bool high = minimumMv > 4500;
    return e.speed == WireSpeed::Standard && e.resetLow.minNs >= (high ? 480000u : 504000u) &&
           e.resetLow.maxNs <= 640000 &&
           e.presenceSample.minNs >= std::uint64_t{high ? 64000u : 67000u} + e.riseNs &&
           e.presenceSample.maxNs <= 75000 && e.writeZero.minNs >= 60000 && e.writeOne.minNs >= 5000;
}

namespace {
const LinePart* addressed(const LineEnvelope* line) noexcept {
    const auto* pop = line ? line->population : nullptr;
    if (!pop || !pop->parts || pop->size > 255) return nullptr;
    for (std::size_t i = 0; i < pop->size; ++i)
        if (pop->parts[i].id == e04.id) return &pop->parts[i];
    return nullptr;
}
} // namespace

Status checkExternalList(const LineEnvelope* line) noexcept {
    const auto* part = addressed(line);
    if (!part) return Status::Ok();
    if (!part->external || !part->count || part->count > 255) return invalid;
    const auto& pop = *line->population;
    if (!fitsRecovery(e04, *line)) return unsupported;
    for (unsigned i = 0; i < part->count; ++i) {
        const auto& item = part->external[i];
        const auto* p = resolveProfile(item.identity, item.rom);
        if (!p || p->id != part->id || item.minimumMv < p->minimumMv ||
            item.minimumMv > pop.minimumMv || !fitsExternalTiming(*line, item.minimumMv)) return unsupported;
        if (item.pins != item.rom[1]) return stale;
        // Only the open-pin wiring has a tabulated input current.
        if (item.pins == 0x7f && part->idleUa < (item.vcc.value_or(false) ? 9u : 11u)) return supply;
        for (unsigned j = 0; j < i; ++j)
            if (sameSerial(item.rom, part->external[j].rom)) return invalid;
    }
    return Status::Ok();
}

bool fitsExternalLine(const LineEnvelope& line) noexcept {
    return fitsExternalTiming(line, e04.maximumMv) && checkExternalList(&line).ok();
}

const ExternalRom* Session::externalRom(BusBinding binding, const RomId& rom) noexcept {
    const auto* port = transport(binding);
    const auto* part = addressed(port ? port->envelope : nullptr);
    if (part)
        for (unsigned i = 0; i < part->count; ++i)
            if (part->external[i].rom == rom) return &part->external[i];
    return nullptr;
}

Status checkExternal(BusBinding binding, Identity identity, const RomId& rom,
                     OperatingWindow window, bool program) noexcept {
    const auto* p = resolveProfile(identity, rom);
    if (!p || !p->externalAddress) return Status::Ok();
    const auto* item = Session::externalRom(binding, rom);
    if (!item || item->identity.profile != identity.profile || item->identity.provenance != identity.provenance ||
        item->pins != rom[1] || window.minimumMv < item->minimumMv) return stale;
    // Even on a VCC board require the full parasite margin on IO (p. 13).
    // The independent VCC guarantee belongs to the reviewed route.
    if (program && !item->vcc.has_value()) return supply;
    return Status::Ok();
}

// Losing the raw target also loses its independently established address.
// Do not let a later recovery silently migrate the claim to another socket.
void Session::retireExternal(const RomId& rom) noexcept {
    auto& config = bus_->config_;
    for (std::size_t i = 0; i < config.capacity; ++i)
        if (config.slots[i].rom_ == rom) config.slots[i].owner_ = nullptr;
    call.sourceLost_ = true;
}

Status Session::observeExternal(const RomId& rom) noexcept {
    const auto* part = addressed(bus_->config_.transport.envelope);
    if (!part) return Status::Ok();
    for (unsigned i = 0; i < part->count; ++i) {
        const auto& expected = part->external[i].rom;
        if (rom != expected && sameSerial(rom, expected)) {
            retireExternal(expected);
            return stale;
        }
    }
    return Status::Ok();
}

// Fig. 5. The register lock inhibits protected refresh, not ordinary
// copies to open pages. Refuse both protected and emulated pages.
Status checkPageControls(const MemoryPlan& plan, const std::uint8_t* bytes) noexcept {
    if (!validFactory(bytes[17])) return Status::Error(Err::Protocol, "Invalid factory byte");
    return checkOpenBlocks(plan, bytes, "Closed EEPROM page");
}

PageControls Driver::readPageControls(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                                      std::array<std::uint8_t, 32>& workspace) noexcept {
    PageControls view{};
    const auto* p = resolveProfile(request.source.identity, request.source.rom);
    if (!p || !p->externalAddress) {
        view.read.source = request.source;
        view.read.result.requested = request.span.length;
        view.read.result.transfer.primary = unsupported;
        return view;
    }
    view.read = runRead(job, request, grant, {view.raw.data(), view.raw.size(), workspace.data(), workspace.size()}, true);
    if (view.read.status().ok()) {
        if (!validFactory(view.raw[17])) {
            view.read.result.transfer.primary = Status::Error(Err::Protocol, "Invalid factory byte");
            return view;
        }
        for (unsigned i = 0; i < view.pages.size(); ++i) view.pages[i] = permission(view.raw[i]);
        view.copyLocked = permission(view.raw[16]) != Protection::Open;
    }
    return view;
}

namespace {
// pp. 9-11, 20-24, 30. A directed EC miss is not evidence of absence.
// Every F0 acquisition includes two independent participation checks.
Status pioPlan(const Transport& port, PioRequest q, bool borrowed, TransportPlan& plan) noexcept {
    if (q.value > 3 || (q.operation != PioOp::Samples && (q.frames || q.count))) return invalid;
    TransportPlan pass{};
    const auto status = searchPlan(port, 1, borrowed, pass);
    if (!status.ok()) return status;
    const auto tx = [&](unsigned n) { return callbacks(n, port.maxTxBytes); };
    const auto rx = [&](unsigned n) { return callbacks(n, port.maxRxBytes); };
    const auto selected = 2 * pass.commands + 1 + tx(9);
    const auto read = [&](unsigned n) {
        const auto blocks = port.maxRxBytes ? 1 + (n - 1) / port.maxRxBytes : rx(n);
        return selected + tx(3) + static_cast<std::uint32_t>(blocks);
    };
    plan.borrowed = borrowed;
    switch (q.operation) {
    case PioOp::Samples:
        if (!q.count || !q.frames) return invalid;
        plan.commands = selected + tx(1) + q.count * (rx(32) + rx(2));
        break;
    case PioOp::Conditional: plan.commands = 2 * pass.commands + 2 * read(1); break;
    case PioOp::Settings: plan.commands = 2 * read(3); break;
    case PioOp::Activity: plan.commands = read(1); break;
    case PioOp::ResetActivity: plan.commands = selected + tx(1) + rx(1); break;
    case PioOp::WriteOutputs:
        plan.commands = selected + tx(3) + rx(2) + 2 * read(1);
        return Status::Ok();
    case PioOp::Pulse:
        plan.commands = 4 * read(1) + selected + tx(3) + rx(2);
        return q.value ? Status::Ok() : invalid;
    case PioOp::ClearPorl:
    case PioOp::WriteMask:
    case PioOp::WritePolarity:
    case PioOp::WriteControl:
        plan.commands = 4 * read(3) + selected + tx(4);
        return q.operation == PioOp::ClearPorl && q.value ? invalid : Status::Ok();
    default: return invalid;
    }
    return q.value ? invalid : Status::Ok();
}

Status authorize(PioRequest q, const PioGrant& grant, const ExternalRom& item, PioResult& out) noexcept {
    if (grant.operation != q.operation) return denied;
    switch (q.operation) {
    case PioOp::WriteOutputs: out.outputs = out.activity = 3; break;
    case PioOp::Pulse:
        out.outputs = out.activity = q.value;
        if (!grant.continuousVcc || !item.vcc.value_or(false)) return supply;
        break;
    case PioOp::ResetActivity: out.activity = 3; break;
    case PioOp::WriteMask: out.writtenRegister = 0x223; break;
    case PioOp::WritePolarity: out.writtenRegister = 0x224; break;
    case PioOp::WriteControl:
    case PioOp::ClearPorl:
        out.writtenRegister = 0x225;
        if (!grant.clearPorl) return denied;
        break;
    default: break;
    }
    if ((grant.outputs & out.outputs) != out.outputs || (grant.activity & out.activity) != out.activity)
        return denied;
    return Status::Ok();
}
} // namespace

Status Driver::estimatePio(PioRequest request, bool borrowed, TransportBounds& bounds) const noexcept {
    if (!isBound()) return stale;
    const auto& config = settings_.config;
    const auto* p = resolveProfile(config.identity, config.rom);
    if (!p || !p->externalAddress) return unsupported;
    const auto& port = *Session::transport(claim_.bus->binding());
    TransportPlan plan{};
    const auto status = pioPlan(port, request, borrowed, plan);
    return status.ok() ? estimate(port, plan, bounds) : status;
}

PioResult Driver::pio(BusRequest job, PioRequest request, PioGrant grant) noexcept {
    PioResult out{};
    const auto& source = grant.source;
    const auto* p = resolveProfile(source.identity, source.rom);
    if (!p || !p->externalAddress) return {{unsupported}};
    auto status = checkBinding(source);
    if (!status.ok()) return {{status}};
    if (!same(job.binding, source.binding) || job.connection != source.connection) return {{stale}};
    const auto* item = Session::externalRom(source.binding, source.rom);
    if (!item) return {{stale}};
    TransportPlan plan{};
    status = pioPlan(*Session::transport(job.binding), request, job.lease.has_value(), plan);
    if (status.ok()) status = authorize(request, grant, *item, out);
    if (!status.ok()) {
        out.transfer.primary = status;
        return out;
    }
    Guard guard(busy_);
    Session session;
    status = session.openSession(*claim_.bus, job, plan, source.rom, settings_.generation);
    const auto entry = session.stamp();
    if (status.ok() && !isCurrent(source, entry.generation)) status = stale;
    if (status.ok()) status = session.runPio(*p, source, request, out);
    out.transfer = session.finishSession(status);
    const bool miss = request.operation == PioOp::Conditional && !out.responded && !session.sourceLost() &&
                      out.transfer.primary.is(Err::NoDevice) && isBound() &&
                      (!out.transfer.cleanup || out.transfer.cleanup->ok());
    if (!miss) session.track(settings_, entry);
    if (out.transfer.status().ok()) {
        if (out.effect == PioEffect::Possible) out.effect = PioEffect::Confirmed;
        if (out.responded && out.control) out.unfiltered = (*out.control & 8) != 0;
    } else {
        out.control.reset();
        out.sample.reset();
    }
    return out;
}

Status Session::runPio(const Profile& profile, const MemorySource& source, const PioRequest& q,
                       PioResult& out) noexcept {
    MemoryRead evidence{};
    evidence.source = source;
    const auto op = q.operation;
    const auto statusByte = [&]() {
        std::uint8_t a{}, b{};
        auto status = readEvidence(profile, evidence, {0x225, 1}, &a, &b);
        if (!status.ok()) return status;
        if (a & 0x34) return protocol;
        out.control = a;
        return Status::Ok();
    };
    if (op == PioOp::Conditional) {
        // Establish the raw address separately. Silence on EC alone cannot
        // distinguish a changed address from a non-qualifying device.
        const auto present = checkTarget(source.rom);
        if (!present.ok()) return present;
        const auto hit = checkTarget(source.rom, true);
        if (!hit.ok()) return hit;
        out.responded = true;
        return statusByte();
    }
    if (op == PioOp::Activity) {
        std::uint8_t value{0xff};
        const auto status = acquireRead(profile, evidence, {0x222, 1}, &value);
        if (!status.ok()) return status;
        if (value > 3) return protocol;
        out.sample = value;
        return status;
    }
    std::array<std::uint8_t, 3> settings{};
    const auto readSettings = [&]() {
        auto comparison = settings;
        const auto status = readEvidence(profile, evidence, {0x223, 3}, settings.data(), comparison.data());
        if (!status.ok()) return status;
        if (settings[0] > 3 || settings[1] > 3 || (settings[2] & 0x34)) return protocol;
        out.mask = settings[0];
        out.polarity = settings[1];
        out.control = settings[2];
        return status;
    };
    if (op == PioOp::Settings || out.writtenRegister) {
        const auto status = readSettings();
        if (!status.ok() || !out.writtenRegister) return status;
    }
    if (op == PioOp::Pulse) {
        const auto status = statusByte();
        if (!status.ok()) return status;
        if (!(*out.control & 0x80)) return supply;
    }

    Selection token{};
    auto status = checkTarget(source.rom);
    if (status.ok()) status = selectRom(source.rom, token);
    if (!status.ok()) return status;
    if (op == PioOp::Samples) {
        constexpr std::uint8_t command = 0xf5;
        status = transferSelected(token, &command, nullptr, 1);
        auto seed = crc16(&command, 1);
        for (unsigned i = 0; status.ok() && i < q.count; ++i) {
            auto& data = q.frames[i].samples;
            data.fill(0);
            status = transferSelected(token, nullptr, data.data(), data.size());
            if (!status.ok()) return status;
            status = receiveCrc(token, crc16(data.data(), data.size(), seed), "PIO sample CRC", false);
            if (!status.ok()) return status;
            for (auto byte : data)
                if (byte < 0xfc) return protocol;
            ++out.checkedFrames;
            seed = 0;
        }
        return status.ok() ? confirmTarget(token) : status;
    }

    if (out.writtenRegister) {
        const auto i = static_cast<unsigned>(out.writtenRegister - 0x223);
        const auto value = op == PioOp::ClearPorl ? static_cast<std::uint8_t>(settings[2] & 3) : q.value;
        settings[i] = i == 2 ? static_cast<std::uint8_t>((settings[2] & 0xc0) | value) : value;
        const auto expected = settings;
        const std::uint8_t command[]{0xcc, static_cast<std::uint8_t>(out.writtenRegister), 2, value};
        out.effect = PioEffect::Possible;
        status = transferSelected(token, command, nullptr, sizeof command);
        if (status.ok()) status = confirmTarget(token);
        if (status.ok()) status = readSettings();
        if (status.ok() && expected != settings)
            return Status::Error(Err::VerifyMismatch, "Conditional settings differ");
        return status;
    }

    const bool reset = op == PioOp::ResetActivity;
    const bool pulse = op == PioOp::Pulse;
    if (!reset && !pulse && op != PioOp::WriteOutputs) return invalid;
    const auto value = static_cast<std::uint8_t>(0xfc | q.value);
    const std::uint8_t command[]{static_cast<std::uint8_t>(reset ? 0xc3 : pulse ? 0xa5 : 0x5a),
                                 value, static_cast<std::uint8_t>(~value)};
    out.effect = PioEffect::Possible;
    status = transferSelected(token, command, nullptr, reset ? 1 : 3);
    std::uint8_t reply[2]{};
    if (status.ok()) status = transferSelected(token, nullptr, reply, reset ? 1 : 2);
    if (!status.ok()) return status;
    if (reply[0] != 0xaa || (!reset && reply[1] < 0xfc)) return protocol;
    if (!reset) out.sample = reply[1];
    status = confirmTarget(token);
    if (!status.ok() || reset) return status;
    if (pulse) {
        const auto before = out.control;
        status = statusByte();
        if (status.ok() && out.control != before) return supply;
        return status;
    }
    // A pin can be held low externally even when the latch releases it.
    std::uint8_t latch{}, comparison{};
    status = readEvidence(profile, evidence, {0x221, 1}, &latch, &comparison, &value);
    if (status.ok() && latch != value) return Status::Error(Err::VerifyMismatch, "Output latch differs");
    return status;
}
} // namespace onewireeeprom
#endif
