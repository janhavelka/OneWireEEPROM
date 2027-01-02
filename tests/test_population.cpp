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
    Droop, Overshoot, Load, Charging, Duplicate, Missing, Uncompiled, Excess, Zero,
    NoBound, Disjoint, Ceiling, Switch, Cross29, Cross30, ShortBound, FullBound
};
int failures{};

void exercise(Id ec, Id ti, bool reverse, Change change) {
    Time time;
    Upstream upstream;
    FakeBus bridge(time, upstream, Power::Continuous);
    auto& wire = bridge.wires[0];
    Ds28ec20Chip chip;
    wire.devices[0] = {rom, true};
    wire.devices[0].context = &chip;
    wire.devices[0].selectedSlot = Ds28ec20Chip::slot;
    wire.owner.exclusiveRom = rom;
    auto port = bridge.port(0);
    auto line = searchLine(port);
    const bool single = change == Change::Residual;
    if (!single) line.beforeResetNs = line.recoveryNs = 6000;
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
    c.releaseUs = single ? 10011 : 10012;
    if (single) c.floorMv = 2400;
    if (low) c.floorMv = 2600;
    port.envelope = &line;
    port.circuit = &c;
    port.supply = CopySupply{2000, c.floorMv, c.sourceMaxMv, 0, 10006};
    if (change == Change::Disjoint) {
        population.maximumMv = c.sourceMaxMv = 5250;
        port.supply->minimumMv = 5100;
        port.supply->maximumMv = 5200;
    }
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
    TransportBounds recovery{};
    CHECK(driver.estimateCheck(true, false, recovery).ok());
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
    case Change::NoBound:
    case Change::ShortBound:
    case Change::FullBound:
        // Synthetic reviewed maximum is 8 uA per position, not the typical 5.
        parts[1] = change == Change::NoBound ? LinePart{Id::Ds2433, 1} : LinePart{Id::Ds2433, 3, 8};
        population.availableUa = c.sourceUa = change == Change::NoBound ? 905u : 924u;
        population.pullupOhm = 1500;
        population.tolerancePpm = 0;
        c.pullupMilliOhm = 1500000;
        c.peerUa = change == Change::NoBound ? 5u : change == Change::ShortBound ? 23u : 24u;
        break;
    case Change::Ceiling: c.ceilingMv = 4900; break;
    case Change::Switch: c.switched = true; break;
    case Change::Cross29: c.peerUa = 29; break;
    case Change::Disjoint:
        c.sourceMaxMv = 5000;
        break;
    default: break;
    }
    const bool valid = change == Change::None || single || change == Change::Low ||
                       change == Change::Cross30 || change == Change::FullBound;
    const bool shortPeer = change == Change::Cross29;
    if (!valid && !shortPeer) {
        ClaimSlot spare;
        Bus other;
        CHECK(!other.bind({port, &spare, 1, false, clientSelection}).ok());
        CHECK(!driver.recover(job(recovery)).status().ok());
        CHECK(!bus.recover(job(recovery)).status().ok());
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
    const auto writeStart = bridge.trace.total;
    const auto writeQueries = passive();
    auto w = driver.write(job(edit.bounds), q, {q.source, q.operation, data, edit.additional, 1, edit.protectionScope},
                          {&byte, 1, scratch, sizeof scratch, &unit, 1});
    const auto traffic = bridge.trace.total - before;
    std::printf("target=%u case=%u search=%s read=%s write=%s callbacks=%zu wear=%zu\n",
                unsigned(id), unsigned(change), toString(inventory.transfer.status().code),
                toString(r.status().code), toString(w.status().code), traffic, w.wear());
    if (shortPeer) {
        CHECK(inventory.complete && begin.ok() && r.status().ok() && out == 0);
        CHECK(w.status().is(Err::PowerUnavailable) && !w.wear() && !chip.copies);
        CHECK(bridge.trace.total == writeStart && passive() == writeQueries);
    } else if (valid) {
        if (!inventory.complete || !begin.ok() || !r.status().ok() || out != 0 ||
            (reverse ? !w.status().is(Err::UnsupportedProfile) : !w.status().ok() || w.wear() != 1)) ++failures;
    } else if (inventory.transfer.status().ok() || begin.ok() || r.status().ok() || w.status().ok() ||
               traffic || passive() != queries || chip.copies || w.wear() || out != 0xff) ++failures;
    CHECK(driver.end().ok() && bus.end().ok());
}
// Independent standard-speed limits from the sheet table in optional-profiles.md.
void recoveryLimits(LineEnvelope line) {
    line.riseNs = 100;
    line.writeZero = {60000, 60000};
    LinePart member{};
    LinePopulation population{&member, 1, 5000, 5000, 0, 70, 2000, 1500, 0, 1700, true, true, true};
    line.population = &population;
    for (std::size_t i = 0; const auto* part = compiledPart(i); ++i) {
        const auto& p = *part->variants;
        if (p.id == Id::Ds28e04) continue; // test_ds28e04 supplies two independent address records.
        const bool ti = p.manufacturer == Manufacturer::TexasInstruments;
        population.pullupOhm = ti ? 500 : 1500;
        member = {p.id, 1};
        if (!p.idleNa) member.idleUa = 8;
        line.recoveryNs = 5000;
        if (p.id == Id::Ds28e05) {
            CHECK(!line.valid()); // Standard timing. Direct recovery is exercised in test_ds28e05.
            continue;
        }
        CHECK(line.valid());
        if (p.id == Id::Ds2432) {
            line.slot.minNs = 65359;
            CHECK(!line.valid());
            line.slot.minNs = 65360;
            CHECK(line.valid());
            line.slot.minNs = 86000;
        }
        member.count = 2;
        const bool minimum = ti || p.id == Id::Ds2433 || p.id == Id::Ds2502 ||
                             p.id == Id::Ds2505 || p.id == Id::Ds2506 ||
                             p.id == Id::Gx2431 || p.id == Id::Gx2505;
        if (line.valid() != minimum) {
            std::fprintf(stderr, "profile %u: two positions, passive, 5000 ns\n", unsigned(p.id));
            ++failures;
        }
        line.apu = true;
        CHECK(line.valid() == (!ti && p.id != Id::Ds2432));
        line.apu = false;
        line.recoveryNs = 5001;
        CHECK(line.valid());
    }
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
    recoveryLimits(line);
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
            population.pullupOhm = 1500;
            for (auto& part : parts) {
                switch (part.id) {
                case Id::Ds2433: case Id::Ds2432: case Id::Ds2502: case Id::Ds2505: case Id::Ds2506: case Id::Gx2431: case Id::Gx2505:
                    CHECK(!estimate(port, {}, bounds).ok());
                    part.idleUa = 8;
                    break;
                default: break;
                }
            }
#if ONEWIRE_EEPROM_PROFILE_DS28E04
            for (auto& part : parts)
                if (part.id == addressed.identity.profile) part = {part.id, 1, 20, &addressed};
#endif
            const auto limitedSink = [](Id id) {
                return id == Id::Ds2502 || id == Id::Ds2505 || id == Id::Ds2506 || id == Id::Ds2432 || id == Id::Gx2431 ||
                       id == Id::Gxe00 || id == Id::Gx2505 || id == Id::Ds2433;
            };
            const bool sink = limitedSink(parts[0].id) || limitedSink(parts[1].id);
            const bool ti = a->variants->manufacturer == Manufacturer::TexasInstruments ||
                            b->variants->manufacturer == Manufacturer::TexasInstruments;
            const bool standard = parts[0].id != Id::Ds28e05 && parts[1].id != Id::Ds28e05;
            // DS28E07 may not sink more than 10 mA, even with the output at 0 V.
            const bool rated = parts[0].id == Id::Ds28e07 || parts[1].id == Id::Ds28e07;
            population.pullupOhm = 500;
            CHECK(estimate(port, {}, bounds).ok() == (standard && !(sink || rated)));
            if (standard && rated && !sink) {
                population.tolerancePpm = 0;
                CHECK(estimate(port, {}, bounds).ok());
                population.tolerancePpm = 10000;
            }
            if (sink || rated) population.pullupOhm = 1500;
            CHECK(estimate(port, {}, bounds).ok() == (standard && !((sink || rated) && ti)));
            if (parts[1].id == Id::Ds28e54) {
                line.recoveryNs = 5000;
                CHECK(!estimate(port, {}, bounds).ok());
                line.recoveryNs = 6000;
            }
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
    line.beforeResetNs = line.recoveryNs = 6000;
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

void switchedSupply() {
    Time time;
    Upstream upstream;
    FakeBus bridge(time, upstream, Power::ExternalCutoff);
    constexpr RomId target{0x23, 1, 2, 3, 4, 5, 6, 0x28};
    auto& wire = bridge.wires[0];
    Ds24b33Image image{};
    wire.devices[0] = {target, true};
    wire.devices[0].ds24b33 = &image;
    wire.owner.exclusiveRom = target;
    auto port = bridge.port(0);
    auto line = searchLine(port);
    line.riseNs = 2500; // Even the contradictory 2001 ns edge fits the line.
    line.slot = {90000, 90000};
    const LinePart part{Id::Ds24b33, 1};
    const LinePopulation population{&part, 1, 3300, 3300, 0, 70, 2000, 300, 0, 0, true, true, true};
    auto circuit = syntheticCircuit(port.line);
    circuit.edge = {500, 2000};
    port.circuit = &circuit;
    port.callbackUs = 50000;
    port.supply->maximumMv = 3300;
    ClaimSlot slot;
    Bus bus;
    const auto& t = bridge.trace;
    const auto callbacks = [&] { return t.total + t.owners + t.clocks + t.snapshots; };
    const auto refuse = [&] {
        for (auto us : {0u, 1u}) {
            port.supply->activationUs = us;
            CHECK(bus.bind({port, &slot, 1, false, clientSelection}).is(Err::PowerUnavailable));
            CHECK(!callbacks());
        }
    };
    refuse();
    port.envelope = &line;
    refuse();
    line.population = &population;
    refuse();
    // A reversed or too slow device edge contradicts any known activation.
    port.supply->activationUs = 3;
    circuit.edge = {3000, 2000};
    CHECK(bus.bind({port, &slot, 1, false, clientSelection}).is(Err::PowerUnavailable) && !callbacks());
    circuit.edge = {500, 2501};
    CHECK(bus.bind({port, &slot, 1, false, clientSelection}).is(Err::PowerUnavailable) && !callbacks());
    circuit.edge = {500, 2000};
    const Config config{target, {part.id, 19}, {7, part.id, 3300, 3300, 0, 70}, true, 3, clientSelection};
    for (bool known : {false, true}) {
        port.supply->activationUs.reset();
        if (known) port.supply->activationUs = 2;
        CHECK(bus.bind({port, &slot, 1, false, clientSelection}).ok());
        TransportBounds init{}, recovery{};
        CHECK(bus.estimateSearch(1, false, init).ok());
        auto job = [&](TransportBounds b) { return BusRequest{bus.binding(), 1, {time.caller, b.jobUs}, b}; };
        Driver driver;
        CHECK(driver.begin(bus, config, job(init)).status().ok());
        CHECK(driver.estimateCheck(true, false, recovery).ok());
        MemoryRequest q{{bus.binding(), port.line, 1, target, config.identity, config.window, 27},
                        MemoryOp::Read, {RegionKind::Ordinary, {0, 512}}, {0, 1}};
        MemoryPlan plan{};
        CHECK(planMemory(q, plan).ok());
        std::uint8_t out{}, scratch[64]{};
        auto read = [&] { return driver.read(job(plan.bounds), q, {q.source, q.operation, q.region},
                                             {&out, 1, scratch, sizeof scratch}).status(); };
        CHECK(read().ok());
        if (known) {
            // Recheck the borrowed circuit at each entry, even after successful admission.
            const auto before = callbacks();
            circuit.edge.maxNs = 2001;
            SearchCursor cursor{};
            RomObservation found{};
            CHECK(!bus.search(job(init), cursor, &found, 1).transfer.status().ok());
            CHECK(!driver.bind(bus, config).ok());
            CHECK(read().is(Err::PowerUnavailable));
            CHECK(!driver.recover(job(recovery)).status().ok());
            CHECK(!bus.recover(job(recovery)).status().ok());
            CHECK(callbacks() == before);
        }
        CHECK(driver.end().ok() && bus.end().ok());
    }
}

// Two live drivers prove two positions. Neither the declared count nor the
// legacy circuit without a declaration may leave the second one out.
void claimedPositions() {
    Time time;
    Upstream upstream;
    FakeBus bridge(time, upstream, Power::Continuous);
    auto port = bridge.port(0);
    port.callbackUs = 50000;
    auto line = searchLine(port);
    line.startupUs = 15000;
    line.slot = {86000, 86000};
    line.beforeResetNs = line.recoveryNs = 6000;
    port.envelope = &line;
    port.supply = CopySupply{2000, 2800, 5000, 0, 10006};
    LinePart part{};
    LinePopulation population{&part, 1, 5000, 5000, 0, 70, 2000, 500, 0, 1700, true, true, true};
    const auto& t = bridge.trace;
    for (std::size_t i = 0; const auto* compiled = compiledPart(i); ++i) {
        const auto& p = *compiled->variants;
        if (p.externalAddress) continue; // Its address records already limit the claims.
        if (p.id == Id::Ds28e05) continue; // test_ds28e05 uses its overdrive line.
        const auto device = [&](std::uint8_t serial) {
            RomId result{p.family, serial, 2, 3, 4, 5, 6, 0};
            result.back() = crc8(result.data(), 7);
            return result;
        };
        const auto config = [&](std::uint8_t serial) {
            return Config{device(serial), {p.id, serial}, {line.id, p.id, 5000, 5000, 0, 70},
                          true, 3, clientSelection};
        };
        part = {p.id, 1, static_cast<std::uint16_t>(p.idleNa ? 0u : 8u)};
        population.pullupOhm = p.sinkMa ? 1500 : 500;
        line.population = &population;
        ClaimSlot slots[3];
        Bus bus;
        Driver first, second, third;
        CHECK(bus.bind({port, slots, 3, false, clientSelection}).ok());
        CHECK(first.bind(bus, config(1)).ok() && first.bind(bus, config(1)).ok());
        CHECK(second.bind(bus, config(2)).is(Err::UnsupportedProfile) && !second.isBound() && first.isBound());
        CHECK(first.bind(bus, config(2)).ok()); // A replacement keeps one position.
        CHECK(first.end().ok() && second.bind(bus, config(2)).ok());
        CHECK(second.end().ok() && bus.end().ok());
        part.count = 2;
        CHECK(bus.bind({port, slots, 3, false, clientSelection}).ok());
        CHECK(first.bind(bus, config(1)).ok() && second.bind(bus, config(2)).ok());
        CHECK(third.bind(bus, config(3)).is(Err::UnsupportedProfile) && !third.isBound());
        CHECK(first.end().ok() && second.end().ok() && bus.end().ok());
        line.population = nullptr;
        if (!p.idleNa || p.requiresPopulation || p.supplyTable || !p.copy) continue;
        auto circuit = syntheticCircuit(port.line);
        circuit.switched = false;
        const auto peer = (p.idleNa + 999) / 1000;
        for (auto budget : {peer - 1, peer}) {
            circuit.peerUa = budget;
            port.circuit = &circuit;
            CHECK(bus.bind({port, slots, 3, false, clientSelection}).ok());
            CHECK(first.bind(bus, config(1)).ok());
            const auto status = second.bind(bus, config(2));
            CHECK(budget == peer ? status.ok() : status.is(Err::PowerUnavailable) && !second.isBound());
            CHECK(first.end().ok() && (!second.isBound() || second.end().ok()) && bus.end().ok());
        }
        port.circuit = nullptr;
        // One bound driver may use the single-device row, two may not.
        for (auto fault : {0, 1, 2}) {
            auto shared = line;
            if (fault == 1) shared.recoveryNs = 5000;
            if (fault == 2) shared.presenceWidth.maxNs = 284999;
            port.envelope = &shared;
            CHECK(bus.bind({port, slots, 3, false, clientSelection}).ok());
            CHECK(first.bind(bus, config(1)).ok());
            const auto status = second.bind(bus, config(2));
            CHECK(fault ? status.is(Err::UnsupportedProfile) && !second.isBound() : status.ok());
            CHECK(first.end().ok() && (!second.isBound() || second.end().ok()) && bus.end().ok());
        }
        port.envelope = &line;
    }
    // Two different parts also exclude the shorter reset high.
    line.population = nullptr;
    line.singleTiming = true;
    line.presenceEndNs = 360000;
    for (auto high : {479999u, 480000u}) {
        line.resetHighNs = high;
        ClaimSlot slots[2];
        Bus bus;
        Driver row, page;
        CHECK(bus.bind({port, slots, 2, false, clientSelection}).ok());
        CHECK(row.bind(bus, {{0x2d, 1, 2, 3, 4, 5, 6, 0x57}, {Id::Ds2431A2Plus, 1},
                             {line.id, Id::Ds2431A2Plus, 5000, 5000, 0, 70}, true, 3, clientSelection}).ok());
        const auto status = page.bind(bus, {{0x23, 1, 2, 3, 4, 5, 6, 0x28}, {Id::Ds24b33, 2},
                                            {line.id, Id::Ds24b33, 5000, 5000, 0, 70}, true, 3, clientSelection});
        CHECK(high == 480000 ? status.ok() : status.is(Err::UnsupportedProfile));
        CHECK(row.end().ok() && (!page.isBound() || page.end().ok()) && bus.end().ok());
    }
    CHECK(!t.total);
}

// A raw plan supplies no exact target. Cover the worst peer set.
void rawCopy() {
    Time time;
    Upstream upstream;
    FakeBus bridge(time, upstream, Power::Continuous);
    auto port = bridge.port(0);
    auto line = searchLine(port);
    line.beforeResetNs = line.recoveryNs = 6000;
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
    c.releaseUs = 10012;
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
    // No target or copy plan is needed to detect contradictory guarantees.
    population.maximumMv = 5250;
    port.supply->maximumMv = 5200;
    port.supply->minimumMv = 5100;
    CHECK(estimate(port, {}, bounds).is(Err::PowerUnavailable));
    port.supply->minimumMv = 2800;
    port.supply->maximumMv = 5000;
    c.ceilingMv = 5000;
    c.overshootMv = 1;
    CHECK(estimate(port, {}, bounds).is(Err::PowerUnavailable));
    c.overshootMv = 0;
    c.switched = true;
    CHECK(estimate(port, {}, bounds).is(Err::PowerUnavailable));
    c.switched = false;
    population.maximumMv = 5000;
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
    port.circuit = nullptr;
    port.supply->availableUa = 11;
    CHECK(estimate(port, {}, bounds).is(Err::PowerUnavailable));
    port.supply->availableUa = 12;
    CHECK(estimate(port, {}, bounds).ok());
    parts[0].idleUa = 1;
    CHECK(!estimate(port, {}, bounds).ok()); // No downward override.
    CHECK(!bridge.trace.total && !bridge.trace.owners && !bridge.trace.clocks && !bridge.trace.snapshots);
}
} // namespace

int main() {
    inventoryPairs();
    claimedPositions();
    rawCopy();
    switchedSupply();
    // These parts share a first page and ROM family in the wire simulator.
    constexpr struct { Id ec, ti; } pairs[]{
        {Id::Ds28ec20, Id::Tmf0020}, {Id::Ds28ec20A, Id::Tmf0020}
    };
    for (const auto& pair : pairs) {
        if (!resolveProfile({pair.ec, 1}, rom)) continue;
        exercise(pair.ec, Id::Unknown, false, Change::Residual);
#if ONEWIRE_EEPROM_PROFILE_DS2433
        for (auto change : {Change::NoBound, Change::ShortBound, Change::FullBound})
            exercise(pair.ec, Id::Ds2431A2Plus, false, change);
#endif
        if (!resolveProfile({pair.ti, 1}, rom)) continue;
        for (bool reverse : {false, true})
            for (auto c : {Change::None, Change::Gap, Change::Resistance, Change::Below, Change::Low,
                           Change::Temperature, Change::Startup, Change::Reset, Change::Droop, Change::Overshoot,
                           Change::Load, Change::Charging, Change::Duplicate, Change::Missing, Change::Uncompiled,
                           Change::Excess, Change::Zero, Change::Ceiling, Change::Switch, Change::Disjoint})
                exercise(pair.ec, pair.ti, reverse, c);
    }
    constexpr struct { Id target, peer; } cross[]{{Id::Ds28ec20, Id::Ds28ec20A}};
    for (auto pair : cross)
        if (resolveProfile({pair.target, 1}, rom) && resolveProfile({pair.peer, 1}, rom))
            for (auto change : {Change::Cross29, Change::Cross30})
                exercise(pair.target, pair.peer, false, change);
    return failures != 0;
}
