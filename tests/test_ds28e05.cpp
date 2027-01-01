// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/OneWireEEPROM.h>
#include "FakeBus.h"
#include "TestSession.h"
#include "overdrive/Timing.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>

bool rejectsOppositeDS28E05(onewireeeprom::Bus&, onewireeeprom::Driver&,
                            onewireeeprom::BusConfig, onewireeeprom::Config);

#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); std::exit(1); \
} } while (false)

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::test;

constexpr RomId rom{0x0d, 1, 2, 3, 4, 5, 6, 0xb8};
constexpr auto id = ProfileId::Ds28e05;
constexpr Config config{rom, {id, 1}, {7, id, 3300, 3300, -40, 85}, true, 3, clientSelection};
constexpr Region data{RegionKind::Ordinary, {0, 112}};
constexpr Region admin{RegionKind::Control, {112, 16}};

void selection() {
    CHECK(clientSelection.matches());
    Time time;
    Upstream upstream;
    FakeBus bridge(time, upstream);
    auto port = bridge.port(0);
    Bus bus;
    ClaimSlot slot;
    Driver driver;
    CHECK(bus.bind({port, &slot, 1, false, clientSelection}).ok());
    CHECK(rejectsOppositeDS28E05(bus, driver, {port, &slot, 1}, config));
    const auto* p = resolveProfile(config.identity, rom);
    CHECK(bool(p) == bool(clientSelection.optional & 64));
#if ONEWIRE_EEPROM_PROFILE_DS28E05
    CHECK(p && p->unitBytes == 2 && p->pageBytes == 16 && p->capacity == 112);
    CHECK(!scratchpadFrame(*p, {0, 2}) && !supportsOperation(*p, MemoryOp::EditEmulated));
    CHECK(supportsOperation(*p, MemoryOp::Edit) && supportsOperation(*p, MemoryOp::ProtectPage));
    CHECK(!resolveProfile({id, 0}, rom));
#else
    CHECK(!p && driver.bind(bus, config).is(Err::UnsupportedProfile));
    MemoryRequest q{{bus.binding(), port.line, 1, rom, config.identity, config.window}, MemoryOp::Read, data, {1, 1}};
    std::array<std::uint8_t, 16> work{};
    CHECK(driver.read({}, q, {}, {}).status().is(Err::UnsupportedProfile));
    CHECK(driver.readDs28e05Admin({}, q, {}, work).read.status().is(Err::UnsupportedProfile));
    CHECK(driver.write({}, q, {}, {}).status().is(Err::UnsupportedProfile));
#endif
    CHECK(!bridge.trace.total && bus.end().ok());
}

#if ONEWIRE_EEPROM_PROFILE_DS28E05
// Rev 3 pp. 6-10, Figures 5 and 6. Independent bit stream after Match.
struct Chip {
    std::uint8_t bytes[128]{};
    unsigned frame[6]{};
    unsigned reads{}, programs{}, releases{}, completions{}, rejectParameter{}, deny{}, corruptEcho{};
    unsigned damageRead{}, corruptStore{};
    unsigned parameters[56]{};
    static bool slot(void* context, unsigned n, bool high) {
        auto& self = *static_cast<Chip*>(context);
        const auto mask = 1u << (n % 8);
        auto* f = self.frame;
        if (!n) std::fill_n(f, 6, 0u);
        if (n < 24 || (f[0] == 0x55 && n < 40)) {
            if (high) f[n / 8] |= mask;
            if (n == 23) {
                if (f[0] == 0xf0) {
                    CHECK(f[1] < 128 && f[2] == 0);
                    ++self.reads;
                } else {
                    CHECK(f[0] == 0x55 && !(f[1] & 0x81) && f[1] <= 0x72 && f[2] == 0xff);
                    CHECK(self.programs < 56);
                    self.parameters[self.programs++] = f[1];
                }
            }
            return true;
        }
        CHECK(high);
        if (f[0] == 0xf0) {
            const auto address = f[1] + n / 8 - 3;
            CHECK(address < 128);
            return bool(self.bytes[address] & mask) != (self.reads == self.damageRead && n == 24);
        }
        if (self.programs == self.rejectParameter) return true;
        if (n < 56) return bool(f[n / 8 - 2] & mask) != (self.corruptEcho == self.programs && n == 55);
        if (n < 64) {
            if (n == 63) {
                ++self.releases;
                if (self.releases != self.deny) {
                    self.bytes[f[1]] = static_cast<std::uint8_t>(f[3] ^ (self.corruptStore == self.releases));
                    self.bytes[f[1] + 1] = static_cast<std::uint8_t>(f[4]);
                }
            }
            return true;
        }
        CHECK(n < 72);
        if (n == 71) ++self.completions;
        return ((self.releases == self.deny ? 0x33u : 0xaau) & mask) != 0;
    }
};

// Check the complete release sequence even outside FakeBus's retained window.
struct Monitor {
    unsigned speed{}, tail{}, final{}, holds{}, aborts{}, withdrawn{};
    std::size_t echo{}, lastFinal{}, lastArm{}, lastSpeed{};
    static void event(void* context, const Event& e) {
        auto& m = *static_cast<Monitor*>(context);
        if (e.op == Op::Speed) {
            ++m.speed;
            m.lastSpeed = e.sequence;
        }
        if (e.fault == Fault::BridgeReset) {
            CHECK(m.tail == 2 && e.op == Op::Read && e.leaseBefore);
            return;
        }
        if (m.tail == 11 && e.op == Op::Disarm) {
            ++m.withdrawn;
            m.tail = 0;
            return;
        }
        if (m.tail == 3 && e.op == Op::Reset) {
            ++m.aborts;
            m.tail = 0;
        }
        if (e.op == Op::Reset || e.op == Op::Triplet || e.op == Op::Read || e.op == Op::Write)
            CHECK(e.speed == WireSpeed::Overdrive && e.leaseBefore);
        if (e.op == Op::Write && e.requested == 3 && e.data[0] == 0x55) {
            CHECK(!m.tail && e.data[2] == 0xff);
            m.tail = 1;
        } else if (m.tail && e.op != Op::Speed && e.op != Op::Quarantine && e.op != Op::Unlock) {
            CHECK(e.leaseBefore && e.speed == WireSpeed::Overdrive);
            if (m.tail == 1) CHECK(e.op == Op::Write && e.requested == 2);
            if (m.tail == 2) {
                CHECK(e.op == Op::Read && e.requested == 2);
                m.echo = e.sequence;
            }
            if (m.tail >= 3 && m.tail <= 9) CHECK(e.op == Op::WriteBit && e.argument);
            if (m.tail == 10) {
                CHECK(e.op == Op::Arm && e.argument && e.duration >= 16001);
                m.lastArm = e.sequence;
            }
            if (m.tail == 11) {
                CHECK(e.op == Op::Final && e.data[0] == 1);
                ++m.final;
                m.lastFinal = e.sequence;
            }
            if (m.tail == 12) {
                CHECK(e.op == Op::Complete && e.reply.heldUs >= 16001);
                ++m.holds;
            }
            if (m.tail == 13) CHECK(e.op == Op::Read && e.requested == 1);
            if (++m.tail == 14) m.tail = 0;
        }
    }
};

struct Fixture {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream, Power::Continuous};
    Wire& wire{bridge.wires[0]};
    Transport port{bridge.port(0)};
    CopyCircuit circuit{syntheticCircuit(port.line)};
    LinePart parts[2]{{id, 1}, {ProfileId::Ds2431A2Plus, 1}};
    LinePopulation population{parts, 1, 3300, 3300, -40, 85, 800, 1000, 0, 0, true, true, true};
    LineEnvelope line{};
    Chip chip;
    Monitor monitor;
    Bus bus;
    ClaimSlot slot;
    Driver driver;
    MemoryRequest q{};
    MemoryGrant grant{};
    std::uint8_t input[112]{};
    std::uint8_t work[592]{};
    OwnerQuery live{port.owner};
    void* record{port.ownerContext};
    std::size_t queries{}, cancelAt{};
    UnitResult records[56]{};

    explicit Fixture(bool start = true, Power power = Power::Continuous) : bridge(time, upstream, power) {
        const auto review = od::Review(port.line, 7).evaluate(rom);
        CHECK(review);
        line = review->fast;
        line.id = 7;
        line.population = &population;
        port.envelope = &line;
        port.callbackUs = 10000;
        circuit.switched = port.switched;
        circuit.speed = WireSpeed::Overdrive;
        circuit.edge = {50, 100};
        circuit.pullupMilliOhm = 1000000;
        circuit.floorMv = 1690;
        circuit.ceilingMv = 3300;
        circuit.releaseUs = 16020;
        port.supply = CopySupply{800, 1690, 3300, port.switched ? 1u : 0u, 16001, WireSpeed::Overdrive};
        port.circuit = &circuit;
        wire.owner.exclusiveRom = rom;
        wire.devices[0] = {rom, true};
        wire.devices[0].context = &chip;
        wire.devices[0].selectedSlot = Chip::slot;
        for (unsigned i = 0; i < 112; ++i) chip.bytes[i] = static_cast<std::uint8_t>(i);
        std::copy(rom.begin(), rom.end(), chip.bytes + 120);
        port.ownerContext = this;
        port.owner = [](void* context) {
            auto& f = *static_cast<Fixture*>(context);
            if (++f.queries == f.cancelAt) f.wire.owner.cancelled = true;
            return f.live(f.record);
        };
        bridge.trace.observer = &monitor;
        bridge.trace.observe = Monitor::event;
        if (!start) return;
        CHECK(bind().ok());
        CHECK(driver.bind(bus, config).ok());
        TransportBounds init{};
        CHECK(driver.estimateCheck(false, false, init).ok());
        CHECK(driver.initialize(job(init)).status().ok());
        CHECK(monitor.speed == 2);
        bridge.trace.total = bridge.trace.size = 0;
        monitor = {};
        queries = 0;
        q = {{bus.binding(), port.line, 1, rom, config.identity, config.window, 1}, MemoryOp::Edit, data, {1, 1}};
        grant = {q.source, q.operation, data, admin, 56, {{0, 112}, {}}};
        std::fill_n(input, 112, std::uint8_t{0x8e});
    }

    Status bind() { return bus.bind({port, &slot, 1, false, clientSelection}); }
    BusRequest job(TransportBounds b) { return {bus.binding(), 1, {time.caller, b.jobUs}, b}; }
    MemoryPlan plan() {
        MemoryPlan p{};
        const auto s = planMemory(q, p);
        if (!s.ok()) std::fprintf(stderr, "plan %s\n", s.msg);
        CHECK(s.ok() && p.workspaceBytes <= sizeof work);
        return p;
    }
    WriteResult edit() {
        const auto p = plan();
        return driver.write(job(p.bounds), q, grant, {input, q.span.length, work, p.workspaceBytes, records, p.records});
    }
    Ds28e05Admin inspect() {
        std::array<std::uint8_t, 16> second{};
        q = {q.source, MemoryOp::ReadControls, admin, {0, 16}};
        return driver.readDs28e05Admin(job(plan().bounds), q, {q.source, q.operation, admin}, second);
    }
};

// Every line limit on its own, with the rest of the declaration valid.
void limits() {
    const auto* p = resolveProfile(config.identity, rom);
    const auto fits = [p](auto change) {
        Fixture f(false);
        change(f.line, f.population);
        return fitsProfile(*p, f.line);
    };
    CHECK(fits([](auto&, auto&) {}));
    CHECK(fits([](auto& e, auto&) { e.writeZero = {8000, 16000}; e.slot = {24000, 24000}; }));
    CHECK(!fits([](auto& e, auto&) { e.writeZero.minNs = 7999; }));
    CHECK(!fits([](auto& e, auto&) { e.writeZero.maxNs = 16001; e.slot = {24000, 24000}; }));
    CHECK(!fits([](auto&, auto& line) { line.minimumMv = 3299; }));
    CHECK(!fits([](auto&, auto& line) { line.maximumMv = 3301; }));
    // Rev 3 p. 3 note 3. Several chips on a passive line need more than 5 us.
    CHECK(fits([](auto& e, auto&) { e.recoveryNs = 5000; }));
    CHECK(!fits([](auto& e, auto&) { e.recoveryNs = 4999; }));
    const auto two = [](std::uint32_t recovery) {
        return [recovery](auto& e, auto& line) {
            static constexpr LinePart pair{id, 2};
            line.parts = &pair;
            e.recoveryNs = recovery;
        };
    };
    CHECK(fits(two(5001)) && !fits(two(5000)));
    // A dedicated fast line admits no standard-speed part.
    Fixture f(false);
    const auto* other = resolveProfile({ProfileId::Ds2431A2Plus, 1}, {0x2d, 1, 2, 3, 4, 5, 6, 0x57});
    CHECK(other && fitsProfile(*p, f.line) && !fitsProfile(*other, f.line));
    f.population.parts = f.parts + 1;
    CHECK(!fitsPopulation(f.line));
}

void segment() {
    for (auto offset : {1u, 15u, 16u, 111u}) {
        Fixture f;
        f.q.span = {offset, 1};
        const auto p = f.plan();
        CHECK(p.risk && p.risk->offset == (offset & ~1u) && p.risk->length == 2);
        CHECK(p.copy && p.copy->loadUa == 400 && p.copy->floorMv == 1690 && p.copy->offsetUs == 0 &&
              p.copy->holdUs == 16000 && p.copy->speed == WireSpeed::Overdrive);
        const auto r = f.edit();
        CHECK(r.status().ok() && r.verified == 1 && r.confirmedCopies == 1);
        CHECK(f.chip.bytes[offset] == 0x8e && f.chip.bytes[offset ^ 1] == (offset ^ 1));
        CHECK(f.chip.parameters[0] == (offset & ~1u) && f.chip.reads == 6);
        CHECK(f.monitor.speed == 2 && f.monitor.final == 1 && f.monitor.holds == 1 && !f.monitor.tail);
        const auto skip = f.edit();
        CHECK(skip.status().ok() && skip.skipped == 1 && !skip.wear() && f.chip.reads == 10);
        f.q.operation = MemoryOp::Read;
        std::uint8_t actual{};
        const auto read = f.driver.read(f.job(f.plan().bounds), f.q, {f.q.source, f.q.operation, data}, {&actual, 1});
        CHECK(read.status().ok() && actual == 0x8e && read.acquisitions == 1);
    }
    Fixture f;
    f.q.span = {15, 2};
    const auto both = f.edit();
    CHECK(both.status().ok() && both.verified == 2 && both.confirmedCopies == 2);
    CHECK(f.chip.parameters[0] == 14 && f.chip.parameters[1] == 16 && f.chip.reads == 10);
    CHECK(f.chip.bytes[14] == 14 && f.chip.bytes[15] == 0x8e &&
          f.chip.bytes[16] == 0x8e && f.chip.bytes[17] == 17);
    CHECK(f.records[0].verify->ok() && f.records[1].verify->ok());
    f.chip.programs = 0;
    f.q.span = {1, 111};
    const auto whole = f.edit();
    CHECK(whole.status().ok() && whole.verified == 111 && whole.wear() == 56 && !whole.skipped);
    CHECK(!f.chip.bytes[0] && f.chip.bytes[111] == 0x8e);
}

void admission() {
    for (unsigned i = 0; i < 10; ++i) {
        Fixture f(false);
        switch (i) {
        case 0: f.line.population = nullptr; break;
        case 1: f.population.size = 2; break;
        case 2: f.line.speed = WireSpeed::Standard; break;
        case 3: f.port.overdrive = false; f.port.speed = nullptr; f.port.supply.reset(); f.port.autonomous = false;
                f.port.arm = nullptr; f.port.disarm = f.port.complete = f.port.finalSlot = nullptr; break;
        case 4: f.line.slot.minNs = 12999; break;
        case 5: f.line.readSample.maxNs = 2001; break;
        case 6: f.line.startupUs = 1999; break;
        case 7: f.parts[0].count = 2; f.line.recoveryNs = 5000; break;
        case 8: f.population.pullupOhm = 1501; f.circuit.pullupMilliOhm = 1501000; break;
        case 9: f.population.pullupOhm = 724; f.circuit.pullupMilliOhm = 724000; break;
        }
        CHECK(!f.bind().ok() && !f.bridge.trace.total);
    }
    Fixture peers(false);
    peers.parts[0].count = 2;
    peers.line.beforeResetNs = peers.line.recoveryNs = 6000;
    peers.circuit.peerUa = 19;
    CHECK(!peers.bind().ok());
    peers.circuit.peerUa = 20;
    CHECK(peers.bind().ok() && !peers.bridge.trace.total);
    auto second = rom;
    second[1] = 2;
    second[7] = crc8(second.data(), 7);
    peers.wire.devices[1] = {second, true};
    peers.wire.owner.exclusiveRom.reset();
    TransportBounds bounds{};
    CHECK(peers.bus.estimateSearch(1, false, bounds).ok());
    SearchCursor cursor{};
    RomObservation seen[2]{};
    const auto one = peers.bus.search(peers.job(bounds), cursor, seen, 1);
    CHECK(one.canResume && one.valid == 1 && cursor.speed == WireSpeed::Overdrive);
    const auto two = peers.bus.search(peers.job(bounds), cursor, seen + 1, 1);
    CHECK(two.complete && two.valid == 1 && seen[0].rom != seen[1].rom);

    // Two live drivers need two declared positions on the dedicated line too.
    for (std::uint16_t count : {std::uint16_t{1}, std::uint16_t{2}}) {
        Fixture line(false);
        line.parts[0].count = count;
        line.line.beforeResetNs = line.line.recoveryNs = 6000;
        line.circuit.peerUa = 20;
        ClaimSlot slots[2];
        Bus bus;
        Driver first, other;
        auto next = config;
        next.rom = second;
        next.identity.provenance = 2;
        CHECK(bus.bind({line.port, slots, 2, false, clientSelection}).ok());
        CHECK(first.bind(bus, config).ok());
        const auto status = other.bind(bus, next);
        CHECK(count == 2 ? status.ok() : status.is(Err::UnsupportedProfile) && !other.isBound());
        CHECK(first.end().ok() && (!other.isBound() || other.end().ok()) && bus.end().ok());
        CHECK(!line.bridge.trace.total);
    }

    Fixture f;
    const auto plan = f.plan();
    f.grant.allowed.physical = {1, 1};
    auto result = f.edit();
    CHECK(result.status().is(Err::Protected) && result.risk && result.risk->length == 2);
    f.grant.allowed = data;
    f.grant.protectionScope.blocks = {0, 15};
    CHECK(f.edit().status().is(Err::Protected));
    f.grant.protectionScope.blocks = {0, 16};
    f.circuit.floorMv = 1689;
    result = f.driver.write(f.job(plan.bounds), f.q, f.grant, {});
    CHECK(result.status().is(Err::PowerUnavailable) && result.risk && !f.bridge.trace.total);
    f.circuit.floorMv = 1690;
    MemoryPlan denied{};
    // The 100 ns edge bound costs a full tick beyond tPROG.
    Fixture shortHold(false);
    shortHold.port.supply->capacityUs = 16000;
    CHECK(shortHold.bind().ok());
    auto q = f.q;
    q.source.binding = shortHold.bus.binding();
    q.source.route = shortHold.port.line;
    CHECK(planMemory(q, denied).is(Err::PowerUnavailable) && !shortHold.bridge.trace.total);
    Fixture late(true, Power::ExternalCutoff);
    CHECK(planMemory(late.q, denied).is(Err::PowerUnavailable) && !late.bridge.trace.total);
    CHECK(denied.risk && denied.risk->offset == 0 && denied.risk->length == 2);
    f.q.span = {112, 1};
    CHECK(planMemory(f.q, denied).is(Err::OutOfRange));
    f.q = {f.q.source, MemoryOp::Read, {RegionKind::Ordinary, {256, 1}}, {0, 1}};
    CHECK(planMemory(f.q, denied).is(Err::OutOfRange) && !f.bridge.trace.total);
    BusTest test;
    Selection selection{};
    std::uint8_t byte{};
    CHECK(test.readFrame(*plan.profile, selection, {256, 1}, &byte).is(Err::OutOfRange));
    CHECK(!f.bridge.trace.total);
}

void faults() {
    Fixture control;
    CHECK(control.edit().status().ok());
    for (unsigned i = 0; i < 12; ++i) {
        Fixture f;
        switch (i) {
        case 0: f.chip.rejectParameter = 1; break;
        case 1: f.chip.corruptEcho = 1; break;
        case 2: f.chip.damageRead = 2; break;
        case 3: f.chip.damageRead = 4; break;
        case 4: f.bridge.faults[0] = {control.monitor.echo, Fault::Replace}; break;
        case 5: f.chip.deny = 1; break;
        case 6: f.bridge.faults[0] = {control.monitor.lastFinal, Fault::LostTrigger}; break;
        case 7: f.chip.damageRead = 6; break;
        case 8: f.chip.corruptStore = 1; break;
        case 9: f.bridge.faults[0] = {control.monitor.lastFinal + 1, Fault::Remove}; break;
        case 11: f.bridge.faults[0] = {control.monitor.echo, Fault::BridgeReset}; break;
        case 10: f.bridge.faults[0] = {control.monitor.echo, Fault::ShortSuccess, 1}; break;
        }
        const auto r = f.edit();
        CHECK(!r.status().ok() && !r.verified);
        if (i < 5 || i >= 10) {
            CHECK(!r.wear() && !f.monitor.final && !f.chip.releases && !f.monitor.lastArm);
            if (i == 2 || i == 3) CHECK(r.status().is(Err::ConflictingReads) && !f.chip.programs);
            if (i <= 1) CHECK(r.status().is(Err::Protocol) && f.monitor.aborts == 1);
            if (i == 4 || i == 11) CHECK(r.status().is(Err::StaleBinding));
        } else {
            CHECK(r.wear() == 1 && f.monitor.holds == 1);
            if (i == 8) CHECK(r.status().is(Err::VerifyMismatch) && !r.uncertain);
            else CHECK(r.uncertain && !r.uncertain->offset && r.uncertain->length == 2);
            if (i == 5) CHECK(r.status().is(Err::Protected) && f.chip.reads == 4);
            if (i == 7) CHECK(r.status().is(Err::ConflictingReads) && r.confirmedCopies == 1);
        }
    }
    Fixture f;
    f.q.span = {12, 5};
    f.chip.deny = 2;
    const auto partial = f.edit();
    CHECK(partial.status().is(Err::Protected) && partial.verified == 2 && partial.wear() == 2);
    CHECK(partial.uncertain && partial.uncertain->offset == 14 && partial.uncertain->length == 2);
    CHECK(f.chip.programs == 2 && f.chip.reads == 10);

    // An ignored parameter can leave the line high for an all-ones image.
    // Matching echo alone is insufficient even when the owner remains live.
    Fixture idle;
    idle.q.span = {0, 2};
    idle.input[0] = idle.input[1] = 0xff;
    idle.chip.rejectParameter = 1;
    const auto missing = idle.edit();
    CHECK(missing.status().is(Err::Protocol) && missing.wear() == 1 && !missing.confirmedCopies);
    CHECK(missing.uncertain && missing.uncertain->length == 2 && idle.chip.reads == 4);
}

// docs/architecture.md, write contract 3. Cancellation alone finishes the
// current pair, parks the controller and never needs recovery.
void cancellation() {
    Fixture control;
    control.q.span = {15, 2};
    CHECK(control.edit().status().ok() && control.chip.reads == 10);
    unsigned previous{}, withdrawn{};
    // At every owner check in turn, then after the second trigger and hold.
    for (std::size_t i = 1; i <= control.queries + 2; ++i) {
        Fixture f;
        f.q.span = {15, 2};
        const auto trigger = control.monitor.lastFinal;
        if (i <= control.queries) f.cancelAt = i;
        else f.bridge.faults[0] = i % 2 ? Injection{trigger, Fault::Cancel} :
                                          Injection{trigger + 1, Fault::CancelAtCutoff};
        const auto r = f.edit();
        const auto done = f.monitor.final;
        CHECK(r.status().is(Err::Cancelled));
        CHECK(!r.transfer.cleanup || r.transfer.cleanup->ok());
        CHECK(!r.uncertain && r.verified == done && r.wear() == done && r.confirmedCopies == done);
        CHECK(f.monitor.holds == done && f.chip.releases == done && f.chip.completions == done);
        CHECK(f.monitor.speed == 2 || (!f.monitor.speed && !f.chip.reads));
        const auto state = f.port.master(f.port.context);
        CHECK(!state.lease && state.assist == Assist::Off && state.speed == WireSpeed::Standard);
        CHECK(done >= previous && done <= 2 && (done < 2 || f.chip.reads == 10));
        previous = done;
        withdrawn += f.monitor.withdrawn;
        CHECK(!f.monitor.withdrawn || r.transfer.phase == ProtocolPhase::Copy);
        f.wire.owner.cancelled = false;
        f.monitor = {};
        const auto rest = f.edit();
        CHECK(rest.status().ok() && rest.wear() == 2 - done && rest.skipped == done);
        CHECK(f.chip.bytes[14] == 14 && f.chip.bytes[15] == 0x8e && f.chip.bytes[16] == 0x8e && f.chip.bytes[17] == 17);
    }
    CHECK(previous == 2 && withdrawn); // Some cancellations withdraw an unused arm.

    // A backend can report the cancellation itself, with the failed byte.
    static BlockReader whole;
    static bool shorten;
    Fixture cut;
    whole = cut.port.readBlock;
    cut.port.readBlock = [](void* context, const Dispatch& request, std::uint8_t* bytes, std::size_t length) {
        auto reply = whole(context, request, bytes, length);
        if (length != 16 || !shorten) return reply;
        shorten = false;
        reply.status = Status::Error(Err::Cancelled, "Cancelled by backend");
        reply.index = length - 1;
        return reply;
    };
    CHECK(cut.bind().ok() && cut.driver.bind(cut.bus, config).ok());
    TransportBounds start{};
    CHECK(cut.driver.estimateCheck(false, false, start).ok() && cut.driver.initialize(cut.job(start)).status().ok());
    cut.q.source.binding = cut.bus.binding();
    cut.q.operation = MemoryOp::Read;
    cut.q.span = {0, 16};
    std::uint8_t bytes[16]{};
    const auto read = [&] {
        return cut.driver.read(cut.job(cut.plan().bounds), cut.q, {cut.q.source, cut.q.operation, data},
                               {bytes, sizeof bytes}).result.transfer;
    };
    shorten = true;
    const auto partial = read();
    CHECK(partial.status().is(Err::Cancelled) && partial.phase == ProtocolPhase::Read && partial.index == 15);
    CHECK(partial.cleanup && partial.cleanup->ok() && !cut.port.master(cut.port.context).lease);
    CHECK(!shorten && read().status().ok());
    // A lost source or a failed switch after the same cancellation keeps the
    // first cause, withdraws the last comparison and holds the reservation.
    for (auto later : {Fault::Fail, Fault::Replace}) {
        Fixture f;
        f.q.span = {15, 2};
        f.bridge.faults[0] = {control.monitor.lastFinal, Fault::Cancel};
        f.bridge.faults[1] = {control.monitor.lastSpeed, later};
        const auto r = f.edit();
        CHECK(r.status().is(Err::Cancelled) && r.transfer.cleanup && !r.transfer.cleanup->ok());
        CHECK(r.verified == 1 && r.wear() == 2 && r.uncertain);
        CHECK(r.uncertain->offset == 16 && r.uncertain->length == 2);
        CHECK(f.port.master(f.port.context).lease);
    }
}

// Any other bus failure leaves the controller fast and reserved.
void recovery() {
    Fixture f;
    f.q.span = {15, 2};
    f.bridge.faults[0] = {20, Fault::Fail};
    const auto failed = f.edit();
    CHECK(!failed.status().ok() && !failed.wear() && !f.chip.programs);
    CHECK(failed.transfer.cleanup && !failed.transfer.cleanup->ok());
    CHECK(f.port.master(f.port.context).lease && f.monitor.speed == 1);
    const auto before = f.bridge.trace.total;
    CHECK(!f.edit().status().ok() && f.bridge.trace.total == before);
    TransportBounds bounds{};
    CHECK(f.driver.estimateCheck(true, false, bounds).ok());
    CHECK(f.driver.recover(f.job(bounds)).status().ok() && f.monitor.speed == 3);
    const auto state = f.port.master(f.port.context);
    CHECK(!state.lease && state.speed == WireSpeed::Standard);
    const auto r = f.edit();
    CHECK(r.status().ok() && r.verified == 2 && r.wear() == 2);
}

ProtectionResult protect(Fixture& f, std::uint8_t page, bool filler = false, bool fakeCode = false) {
    const bool lock = page == 7;
    const auto op = lock ? MemoryOp::LockCopies : MemoryOp::ProtectPage;
    f.q = {f.q.source, op, admin, {page / 2u, 1}};
    if (!lock) f.q.protectionPage = page;
    const auto p = f.plan();
    ProtectionPermit permit;
    permit.grant = {f.q.source, op, {RegionKind::Control, p.extent}, admin, 1, p.protectionScope};
    permit.generation = f.driver.getSettings().generation;
    permit.authorized = true;
    std::copy_n(f.chip.bytes + 112, 8, permit.expected.data());
    if (filler) permit.expected.fill(0xff);
    MemoryStorage storage{nullptr, 0, f.work, p.workspaceBytes, f.records, 1};
    if (lock) {
        CopyLock change{f.q, static_cast<std::uint8_t>(fakeCode ? 0x55 : 1), 0, true};
        return f.driver.permanentlyLockCopies(f.job(p.bounds), change, permit, storage);
    }
    return f.driver.permanentlyProtectPage(f.job(p.bounds), {f.q, true}, permit, storage);
}

void controls() {
    Fixture f;
    f.q = {f.q.source, MemoryOp::Edit, admin, {1, 2}};
    const std::uint8_t filler[]{0xff, 0xff};
    const auto refused = f.driver.write({}, f.q, {f.q.source, f.q.operation, admin}, {filler, 2});
    CHECK(refused.status().is(Err::UnsupportedProfile) && !f.bridge.trace.total);
    CHECK(refused.risk && refused.risk->offset == 112 && refused.risk->length == 4);
    auto* a = f.chip.bytes + 112;
    a[6] = 0xa9;
    a[7] = 0xc3;
    for (auto v = 0u; v < 16; ++v) {
        std::fill_n(a, 4, static_cast<std::uint8_t>(v * 17));
        const auto view = f.inspect();
        CHECK(view.read.status().ok() && view.rom == rom && view.copyLocked == (v != 0));
        CHECK(view.field == UserField::UserBytes);
        for (auto mode : view.pages)
            CHECK(mode == (!v ? Protection::Open : v == 10 ? Protection::Emulated : Protection::Protected));
    }
    a[6] = 0x56;
    a[7] = 0x3c;
    CHECK(f.inspect().field == UserField::ManufacturerId);
    a[6] = 0;
    CHECK(f.inspect().field == UserField::Unknown);
    a[8] ^= 1;
    CHECK(f.inspect().read.status().is(Err::ConflictingReads));
    for (auto page = 0u; page < 7; ++page) {
        for (auto value : {1u, 5u, 10u, 15u}) {
            Fixture g;
            g.q.span = {page * 16 + 3, 1};
            g.chip.bytes[112 + page / 2] = static_cast<std::uint8_t>(value << (4 * (page % 2)));
            CHECK(g.edit().status().is(Err::Protected) && g.chip.reads == 2 && !g.chip.programs);
            g.q.span.offset = (page + 1) % 7 * 16 + 3;
            CHECK(g.edit().status().ok() && g.chip.programs == 1);
        }
    }
    Fixture both;
    both.q.span = {15, 2};
    both.chip.bytes[112] = 0x50; // Page 1 closes the second pair only.
    CHECK(both.edit().status().is(Err::Protected) && both.chip.reads == 2 && !both.chip.programs);
    Fixture g;
    auto* c = g.chip.bytes + 112;
    c[0] = 0xa2;
    c[1] = 0x03;
    c[2] = 0x4a;
    CHECK(protect(g, 7, false, true).write.status().is(Err::Protected) && !g.bridge.trace.total);
    CHECK(protect(g, 3, true).write.status().is(Err::StalePreimage) && !g.chip.programs);
    const auto page = protect(g, 3);
    CHECK(page.write.status().ok() && page.write.wear() == 1 && page.additional);
    CHECK(page.additional->physical.offset == 48 && page.additional->physical.length == 16);
    CHECK(c[0] == 0xa2 && c[1] == 0x13 && g.chip.parameters[0] == 0x70);
    CHECK(protect(g, 3).write.status().is(Err::Protected));
    const auto lock = protect(g, 7);
    CHECK(lock.write.status().ok() && lock.copyLock && lock.copyLock->length == 4);
    CHECK(c[2] == 0x4a && c[3] == 0x10 && g.chip.parameters[1] == 0x72);
    CHECK(protect(g, 6).write.status().is(Err::Protected) && g.chip.programs == 2);
}
#endif
} // namespace

int main() {
    selection();
#if ONEWIRE_EEPROM_PROFILE_DS28E05
    limits();
    segment();
    admission();
    faults();
    cancellation();
    recovery();
    controls();
#endif
}
