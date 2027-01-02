// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/OneWireEEPROM.h>
#include "FakeBus.h"
#include "TestLine.h"
#include <cstdio>

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::test;

int failures{};
#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); ++failures; \
} } while (false)
} // namespace
#include "Ds28ec20Chip.h"
#include "GxcasProvenance.h"

namespace {
// The registry supplies the pairs. Only a new wire model needs another row.
enum class Model { Row, Page, Block, Single, Stream };
constexpr struct { RomId rom; Model model; } devices[]{
    {{0x2d, 1, 2, 3, 4, 5, 6, 0x57}, Model::Row},
    {{0x23, 1, 2, 3, 4, 5, 6, 0x28}, Model::Page},
    {{0x43, 1, 2, 3, 4, 5, 6, 0x00}, Model::Block},
    {{0x14, 1, 2, 3, 4, 5, 6, 0x8f}, Model::Single},
    {{0x0b, 1, 2, 3, 4, 5, 6, 0x36}, Model::Stream}
};

void exercise(const Profile& prior, const Profile& proposed, RomId rom, Model model, bool fresh) {
    Time time;
    Upstream upstream;
    FakeBus bridge(time, upstream, Power::Continuous);
    auto& wire = bridge.wires[0];
    auto& device = wire.devices[0];
    device = {rom, true};
    wire.owner.exclusiveRom = rom;
    ReadImage row{};
    CopyScript script{};
    Ds24b33Image page{};
    Ds28ec20Chip block;
    CorrectionChip correction{model == Model::Single, proposed.id == ProfileId::Ds2430a};
    const bool limited = model == Model::Single || model == Model::Stream;
    auto port = bridge.port(0);
    auto circuit = syntheticCircuit(port.line);
    circuit.switched = false;
    circuit.sourceUa = 2500;
    circuit.peerUa = 400;
    circuit.sourceMinMv = 4800;
    circuit.sourceMaxMv = 5250;
    // With a 4 mA row device, allow both VOL at 5.25 V and copy headroom at 4.8 V.
    // A 2 mA page copy next to a DS2433 works only at exactly 5.25 V and 1213 ohm.
    const bool sink = prior.sinkMa || proposed.sinkMa;
    const bool rated = prior.ratedSinkMa || proposed.ratedSinkMa; // 10 mA from 5.25 V
    const bool exact = model == Model::Page && sink;
    const auto pullup = limited ? 1500u : exact ? 1213u : sink ? 1230u : rated ? 540u : 500u;
    circuit.pullupMilliOhm = exact ? pullup * 1000 : pullup * 1010;
    if (exact) {
        circuit.sourceMinMv = 5250;
        circuit.peerUa = 8;
    }
    circuit.edge = {500, 1000};
    circuit.releaseUs = 12514;
    auto line = copyLine(circuit, true, 1000, 6000);
    line.startupUs = 15000;
    line.slot = {86000, 86000};
    const bool ti = proposed.manufacturer == Manufacturer::TexasInstruments;
    LinePart parts[]{{prior.id, 1}, {proposed.id, 1}};
    if (!prior.idleNa) parts[0].idleUa = 8;
    if (!proposed.idleNa) parts[1].idleUa = 8;
    const LinePopulation population{parts, prior.id == proposed.id ? 1u : 2u, circuit.sourceMinMv, 5250, 0, 70,
                                    2500, pullup, exact ? 0u : 10000u, 1700, true, true, true};
    line.population = &population;
    switch (model) {
    case Model::Row:
        row.controls = {0xff, 0xff, 0xff, 0xff, 0xff, 0x55, 0x12, 0x34};
        script.modelProtection = true;
        device.image = &row;
        device.script = &script;
        break;
    case Model::Page:
        page.ds2433 = proposed.commands.readEffect == ReadEffect::OverwriteTarget;
        device.ds24b33 = &page;
        break;
    case Model::Block:
        break;
    case Model::Single:
    case Model::Stream:
        device.context = &correction;
        device.selectedSlot = CorrectionChip::slot;
        break;
    }
    // The TI read control uses only the identical first addressed A5 page.
    if (ti || model == Model::Block) {
        device.ds24b33 = nullptr;
        device.context = &block;
        device.selectedSlot = Ds28ec20Chip::slot;
    }
    port.envelope = &line;
    port.circuit = &circuit;
    port.supply = CopySupply{2500, 2800, 5250, 0, 12507};
    port.callbackUs = 50000;
    Bus bus;
    ClaimSlot slot;
    Driver driver;
    if (sink && (ti || prior.manufacturer == Manufacturer::TexasInstruments)) {
        // The TI table fixes 500 ohm, too strong for a 4 mA output. No line holds both.
        CHECK(!bus.bind({port, &slot, 1, false, clientSelection}).ok() && !bridge.trace.total);
        return;
    }
    CHECK(bus.bind({port, &slot, 1, false, clientSelection}).ok());
    TransportBounds init{};
    CHECK(bus.estimateSearch(1, false, init).ok());
    const auto job = [&](TransportBounds b) {
        return BusRequest{bus.binding(), 1, {time.caller, b.jobUs}, b};
    };
    Config config{rom, {prior.id, 19}, {7, prior.id, 4750, 5250, 0, 70}, true, 3, clientSelection};
    CHECK(driver.begin(bus, config, job(init)).status().ok());

    // The line, ROM, connection, grant and buffers are identical in both runs.
    // Only the fresh control supplies a new owner record for the correction.
    config.identity.profile = config.window.participant = proposed.id;
    config.window.minimumMv = ti || model == Model::Block ? 4750u : proposed.minimumMv;
    if (fresh) ++config.identity.provenance;
    const MemorySource source{bus.binding(), port.line, 1, rom, config.identity, config.window, 27};
    const Region data{RegionKind::Ordinary, {0, proposed.capacity}};
    MemoryRequest request{source, MemoryOp::Read, data, {0, 1}};
    MemoryGrant grant{source, request.operation, data};
    const auto before = bridge.trace.total;
    std::uint8_t output = 0xff;
    std::uint8_t input = 0xa5;
    std::uint8_t scratch[165]{};
    UnitResult unit{};
    MemoryStorage storage{&input, 1, scratch, sizeof scratch, &unit, 1};
    const auto read = [&] {
        MemoryPlan plan{};
        CHECK(planMemory(request, plan).ok());
        return driver.read(job(plan.bounds), request, grant, {&output, 1, scratch, sizeof scratch});
    };
    auto edit = request;
    edit.operation = MemoryOp::Edit;
    MemoryPlan plan{};
    const auto planned = planMemory(edit, plan);
    CHECK(proposed.writeImplemented ? planned.ok() : planned.is(Err::UnsupportedProfile));
    const MemoryGrant permit{source, edit.operation, data, plan.additional, 1, plan.protectionScope};
    const auto write = [&] {
        const ControlCheck history{source, driver.getSettings().generation, row.controls, data.physical};
        return model == Model::Row ? driver.write(job(plan.bounds), edit, permit, history, storage)
                                   : driver.write(job(plan.bounds), edit, permit, storage);
    };
    if (!fresh) {
        CHECK(driver.checkAccess(request, grant).is(Err::UnsupportedProfile));
        CHECK(read().status().is(Err::UnsupportedProfile));
        CHECK(write().status().is(Err::UnsupportedProfile));
        CHECK(bridge.trace.total == before);
    }
    const auto second = driver.begin(bus, config, job(init)).status();
    CHECK(fresh ? second.ok() : second.is(Err::UnsupportedProfile));
    CHECK(driver.isOnline() && driver.getSettings().config.identity.profile == (fresh ? proposed.id : prior.id));
    if (!fresh) CHECK(bridge.trace.total == before);
    const auto r = read();
    const auto w = write();
    const auto copies = script.copies + page.copies + block.copies + correction.copies;
    std::printf("%u -> %u fresh=%d begin=%s read=%s write=%s callbacks=%zu copies=%zu wear=%zu\n",
                unsigned(prior.id), unsigned(proposed.id), fresh, toString(second.code),
                toString(r.status().code), toString(w.status().code), bridge.trace.total - before, copies, w.wear());
    if (fresh) {
        CHECK(r.status().ok() && r.result.validPrefix == 1 && output == 0);
        if (proposed.writeImplemented)
            CHECK(w.status().ok() && w.verified == 1 && copies == 1 && w.wear() == 1);
        else
            CHECK(w.status().is(Err::UnsupportedProfile) && !w.wear() && !copies);
    } else {
        CHECK(r.status().is(Err::UnsupportedProfile) && !r.result.validPrefix && output == 0xff);
        CHECK(w.status().is(Err::UnsupportedProfile) && !w.wear() && !copies);
        CHECK(bridge.trace.total == before);
    }
    CHECK(driver.end().ok() && bus.end().ok());
}
} // namespace

int main() {
    const auto* base = resolveProfile({ProfileId::Ds24b33, 19}, devices[1].rom);
    if (!base) return 1;
    exercise(*base, *base, devices[1].rom, Model::Page, true);
    // Exercise both directions, including changes to read-only parts.
    // The registry groups the marking classes of one part together.
    for (std::size_t i = 0; const auto* from = compiledPart(i); ++i) {
        for (std::size_t j = 0; const auto* to = compiledPart(j); ++j) {
            if (from == to || from->variants->family != to->variants->family) continue;
            bool found = false;
            for (const auto& device : devices) {
                if (familyCode(device.rom) != to->variants->family) continue;
                found = true;
                for (std::size_t k = 0; k < from->count; ++k)
                    for (std::size_t l = 0; l < to->count; ++l)
                        for (bool fresh : {false, true})
                            exercise(from->variants[k], to->variants[l], device.rom, device.model, fresh);
            }
            CHECK(found);
        }
    }
    return failures != 0;
}
