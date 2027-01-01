// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/OneWireEEPROM.h>
#include "FakeBus.h"
#include "TestLine.h"
#include <cstdio>
#include <cstdlib>

#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); std::exit(1); \
} } while (false)
#include "Ds28ec20Chip.h"

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::test;
using Id = ProfileId;
constexpr RomId rom{0x43, 1, 2, 3, 4, 5, 6, 0};

enum class Change {
    None, Gap, Resistance, Below, Residual, Low, Temperature, Startup, Reset,
    Droop, Overshoot, Load, Charging, Duplicate, Missing, Uncompiled, Excess, Zero
};
int failures{};

void exercise(Id ec, Id ti, bool reverse, Change change) {
    Time time;
    Upstream upstream;
    FakeBus bridge(time, upstream, Power::Continuous);
    auto& wire = bridge.wires[0];
    Chip chip;
    wire.devices[0] = {rom, true};
    wire.devices[0].context = &chip;
    wire.devices[0].selectedSlot = Chip::slot;
    wire.owner.exclusiveRom = rom;
    auto port = bridge.port(0);
    auto line = searchLine(port);
    const bool single = change == Change::Residual;
    line.startupUs = 15000;
    const bool low = change == Change::Low || change == Change::Below || change == Change::Temperature;
    const auto mv = single ? 3300u : (low ? 3135u : 5000u);
    LinePart parts[]{{ec, 1}, {ti, 1}};
    LinePopulation population{parts, single ? 1u : 2u, mv, mv, 0, 70, 2000,
                              single ? 1000u : 500u, single ? 0u : 10000u, 1700, true, true, true};
    line.population = &population;
    auto c = syntheticCircuit(port.line);
    c.switched = false;
    c.sourceMinMv = c.sourceMaxMv = mv;
    c.pullupMilliOhm = single ? 1000000u : 505000u;
    c.sourceUa = 2000;
    c.peerUa = single ? 0u : 30u;
    c.edge = {500, 1000};
    c.releaseUs = 10011;
    if (single) c.floorMv = 2400;
    if (low) c.floorMv = 2600;
    port.envelope = &line;
    port.circuit = &c;
    port.supply = CopySupply{2000, c.floorMv, c.sourceMaxMv, 0, 10006};
    port.callbackUs = 50000;
    ClaimSlot slot;
    Bus bus;
    Driver driver;
    CHECK(bus.bind({port, &slot, 1, false, clientSelection}).ok());
    TransportBounds init{};
    CHECK(bus.estimateSearch(1, false, init).ok());
    auto job = [&](TransportBounds b) { return BusRequest{bus.binding(), 1, {time.caller, b.jobUs}, b}; };
    const auto id = reverse ? ti : ec;
    Config config{rom, {id, 19}, {7, id, c.sourceMinMv, c.sourceMaxMv, 0, 70}, true, 3, clientSelection};
    CHECK(driver.begin(bus, config, job(init)).status().ok());
    const Region data{RegionKind::Ordinary, {0, 2560}};
    MemoryRequest q{{bus.binding(), port.line, 1, rom, config.identity, config.window, 27},
                    MemoryOp::Read, data, {0, 1}};
    MemoryPlan read{}, edit{};
    CHECK(planMemory(q, read).ok());
    q.operation = MemoryOp::Edit;
    const auto planned = planMemory(q, edit);
    if (!reverse) CHECK(planned.ok());
    else CHECK(planned.is(Err::UnsupportedProfile));
    if (single) {
        TransportPlan raw{};
        raw.copy = edit.copy;
        TransportBounds bounds{};
        CHECK(estimate(port, raw, bounds).is(Err::PowerUnavailable));
    }
    const auto before = bridge.trace.total;
    const auto passive = [&] { return bridge.trace.owners + bridge.trace.clocks + bridge.trace.snapshots; };
    const auto queries = passive();
    switch (change) {
    case Change::Gap: population.minimumMv = c.sourceMinMv = 4500; break;
    case Change::Below: population.minimumMv = c.sourceMinMv = 3130; break;
    case Change::Temperature: population.minimumC = -1; break;
    case Change::Resistance: c.pullupMilliOhm = 300000; break;
    case Change::Startup: line.startupUs = 9999; break;
    case Change::Reset: line.resetLow.maxNs = 550001; break;
    case Change::Droop: c.droopMv = 1; break;
    case Change::Overshoot: c.overshootMv = 1; break;
    case Change::Load: c.peerUa = 0; break;
    case Change::Charging: c.chargingUa = UINT32_MAX; break;
    case Change::Duplicate: parts[1] = parts[0]; break;
    case Change::Missing: population.parts = nullptr; break;
    case Change::Uncompiled: parts[1].id = static_cast<Id>(255); break;
    case Change::Excess: parts[1].count = UINT16_MAX; break;
    case Change::Zero: parts[0].count = 0; break;
    default: break;
    }
    const bool valid = change == Change::None || single || change == Change::Low;
    if (!valid) {
        ClaimSlot spare;
        Bus other;
        CHECK(!other.bind({port, &spare, 1, false, clientSelection}).ok());
    }
    SearchCursor cursor{};
    RomObservation found{};
    auto inventory = bus.search(job(init), cursor, &found, 1);
    auto begin = driver.begin(bus, config, job(init)).status();
    std::uint8_t out = 0xff, scratch[165]{}, byte = 0xa5;
    q.operation = MemoryOp::Read;
    auto r = driver.read(job(read.bounds), q, {q.source, q.operation, data}, {&out, 1, scratch, sizeof scratch});
    q.operation = MemoryOp::Edit;
    UnitResult unit{};
    auto w = driver.write(job(edit.bounds), q, {q.source, q.operation, data, edit.additional, 1, edit.protectionScope},
                          {&byte, 1, scratch, sizeof scratch, &unit, 1});
    const auto traffic = bridge.trace.total - before;
    std::printf("target=%u case=%u search=%s read=%s write=%s callbacks=%zu wear=%zu\n",
                unsigned(id), unsigned(change), toString(inventory.transfer.status().code),
                toString(r.status().code), toString(w.status().code), traffic, w.wear());
    if (valid) {
        if (!inventory.complete || !begin.ok() || !r.status().ok() || out != 0 ||
            (reverse ? !w.status().is(Err::UnsupportedProfile) : !w.status().ok() || w.wear() != 1)) ++failures;
    } else if (inventory.transfer.status().ok() || begin.ok() || r.status().ok() || w.status().ok() ||
               traffic || passive() != queries || chip.copies || w.wear() || out != 0xff) ++failures;
    CHECK(driver.end().ok() && bus.end().ok());
}
// Every compiled pair, including the default parts, must pass the same
// inventory gate even when no chip responds and there is no copy circuit.
void inventoryPairs() {
    Time time;
    Upstream upstream;
    FakeBus bridge(time, upstream);
    auto port = bridge.port(0);
    port.callbackUs = 50000;
    auto line = searchLine(port);
    line.startupUs = 15000;
    line.slot = {86000, 86000};
    line.beforeResetNs = line.recoveryNs = 6000;
#if ONEWIRE_EEPROM_PROFILE_DS28E04
    const ExternalRom addressed{{0x1c, 1, 2, 3, 4, 5, 6, 0xf5}, {Id::Ds28e04, 42}, 1, 2800, false};
#endif
    LinePart parts[2]{};
    LinePopulation population{parts, 2, 5000, 5000, 0, 70, 2000, 500, 10000, 1700, true, true, true};
    line.population = &population;
    port.envelope = &line;
    TransportBounds bounds{};
    for (std::size_t i = 0; const auto* a = compiledPart(i); ++i) {
        for (std::size_t j = i + 1; const auto* b = compiledPart(j); ++j) {
            parts[0] = {a->variants->id, 1};
            parts[1] = {b->variants->id, 1};
#if ONEWIRE_EEPROM_PROFILE_DS28E04
            for (auto& part : parts)
                if (part.id == addressed.identity.profile) part = {part.id, 1, 20, &addressed};
#endif
            const auto limitedSink = [](Id id) {
                return id == Id::Ds2502 || id == Id::Ds2505 || id == Id::Ds2506 || id == Id::Ds2432;
            };
            const bool sink = limitedSink(parts[0].id) || limitedSink(parts[1].id);
            const bool ti = a->variants->manufacturer == Manufacturer::TexasInstruments ||
                            b->variants->manufacturer == Manufacturer::TexasInstruments;
            population.pullupOhm = 500;
            CHECK(estimate(port, {}, bounds).ok() == !sink);
            if (sink) population.pullupOhm = 1500;
            CHECK(estimate(port, {}, bounds).ok() == !(sink && ti));
            population.maximumC = 86;
            CHECK(!estimate(port, {}, bounds).ok());
            population.maximumC = 70;
            parts[1].id = Id::Unknown;
            CHECK(!estimate(port, {}, bounds).ok());
        }
    }
    parts[0] = {Id::Ds2431A2Plus, 1};
    parts[1] = {Id::Ds24b33, 1};
    line = testLine(port);
    line.population = &population;
    CHECK(line.singleTiming && line.resetHighNs < 480000 && !line.valid());
    line.resetHighNs = 480000;
    CHECK(!line.valid()); // Two positions can stretch the aggregate presence low.
    line.singleTiming = false;
    line.presenceWidth.maxNs = 285000;
    CHECK(line.valid());
    parts[0].count = 2;
    population.size = 1;
    line.presenceWidth.maxNs = 240000;
    CHECK(!line.valid());
    CHECK(!bridge.trace.total && !bridge.trace.owners && !bridge.trace.clocks && !bridge.trace.snapshots);
}
// A raw plan supplies no exact target. Cover the worst peer set.
void rawCopy() {
    Time time;
    Upstream upstream;
    FakeBus bridge(time, upstream, Power::Continuous);
    auto port = bridge.port(0);
    auto line = searchLine(port);
    LinePart parts[]{{Id::Ds2431A2Plus, 1}, {Id::Ds24b33, 1}};
    LinePopulation population{parts, 2, 5000, 5000, 0, 70, 2000, 500, 0, 0, true, true, true};
    line.population = &population;
    auto c = syntheticCircuit(port.line);
    c.switched = false;
    c.sourceMinMv = c.sourceMaxMv = 5000;
    c.pullupMilliOhm = 500000;
    c.sourceUa = 2000;
    c.peerUa = 7;
    c.edge = {500, 1000};
    c.releaseUs = 10011;
    port.envelope = &line;
    port.circuit = &c;
    port.supply = CopySupply{2000, 2800, 5000, 0, 10006};
    port.callbackUs = 50000;
    TransportPlan plan{};
    plan.copy = CopyRequirement{800, 2800, 5250, 5, 10000};
    TransportBounds bounds{};
    CHECK(estimate(port, plan, bounds).ok());
    const auto refuse = [&] {
        TransportCall call;
        CHECK(call.open(port, plan, bounds, {time.caller, bounds.jobUs}, 1, &call).is(Err::PowerUnavailable));
        CHECK(!bridge.trace.total && !bridge.trace.owners && !bridge.trace.clocks && !bridge.trace.snapshots);
    };
    population.availableUa = 806;
    refuse();
    population.availableUa = 807;
    CHECK(estimate(port, plan, bounds).ok());
    population.insertionControlled = false;
    refuse();
    population.insertionControlled = true;
    c.peerUa = 6;
    refuse();
    c.peerUa = 2001;
    CHECK(estimate(port, {}, bounds).is(Err::PowerUnavailable));
}
} // namespace

int main() {
    inventoryPairs();
    rawCopy();
    // These parts share a first page and ROM family in the wire simulator.
    constexpr struct { Id ec, ti; } pairs[]{
        {Id::Ds28ec20, Id::Tmf0020}, {Id::Ds28ec20A, Id::Tmf0020}
    };
    for (const auto& pair : pairs) {
        if (!resolveProfile({pair.ec, 1}, rom)) continue;
        exercise(pair.ec, Id::Unknown, false, Change::Residual);
        if (!resolveProfile({pair.ti, 1}, rom)) continue;
        for (bool reverse : {false, true})
            for (auto c : {Change::None, Change::Gap, Change::Resistance, Change::Below, Change::Low,
                           Change::Temperature, Change::Startup, Change::Reset, Change::Droop, Change::Overshoot,
                           Change::Load, Change::Charging, Change::Duplicate, Change::Missing, Change::Uncompiled,
                           Change::Excess, Change::Zero})
                exercise(pair.ec, pair.ti, reverse, c);
    }
    return failures != 0;
}
