// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/OneWireEEPROM.h>
#include "FakeBus.h"
#include "TestLine.h"
#ifndef ONEWIRE_TEST_PACKED
#include "TestSession.h"
#endif
#include <algorithm>
#include <cstdio>
#include <cstdlib>

using EcMismatch = bool(onewireeeprom::Bus&, onewireeeprom::Driver&,
                        onewireeeprom::BusConfig, onewireeeprom::Config);
EcMismatch rejectsOppositeDS28EC20, rejectsOppositeDS28EC20A;

#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); std::exit(1); \
} } while (false)

#include "Ds28ec20Chip.h"

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::test;

constexpr RomId rom{0x43, 1, 2, 3, 4, 5, 6, 0};
constexpr Region data{RegionKind::Ordinary, {0, 2560}};
constexpr Region admin{RegionKind::Control, {0xa00, 32}};
constexpr auto original = ProfileId::Ds28ec20;
constexpr auto revision = ProfileId::Ds28ec20A;
using Page = std::array<std::uint8_t, 32>;

void unavailable(ProfileId id) {
    CHECK(!resolveProfile({id, 1}, rom));
    Time time;
    Upstream upstream;
    FakeBus bridge(time, upstream);
    auto port = bridge.port(0);
    auto line = searchLine(port);
    port.callbackUs = 50000;
    port.envelope = &line;
    Bus bus;
    ClaimSlot slot;
    Driver driver;
    CHECK(bus.bind({port, &slot, 1, false, clientSelection}).ok());
    const Config config{rom, {id, 1}, {7, id, 3300, 3300, 0, 70}, true, 3, clientSelection};
    CHECK(rejectsOppositeDS28EC20(bus, driver, {port, &slot, 1}, config));
    CHECK(rejectsOppositeDS28EC20A(bus, driver, {port, &slot, 1}, config));
    CHECK(driver.bind(bus, config).is(Err::UnsupportedProfile));
    MemoryRequest q{{bus.binding(), port.line, 1, rom, config.identity, config.window}, MemoryOp::Read, data, {0, 1}};
    MemoryGrant grant{q.source, q.operation, data};
    Page bytes{};
    CHECK(driver.read({}, q, grant, {bytes.data(), 1}).status().is(Err::UnsupportedProfile));
    CHECK(driver.readBlockControls({}, q, grant, bytes).status().is(Err::UnsupportedProfile));
    CHECK(driver.write({}, q, grant, {}).status().is(Err::UnsupportedProfile));
    CHECK(!bridge.trace.total && bus.end().ok());
}

#if ONEWIRE_EEPROM_PROFILE_DS28EC20 || ONEWIRE_EEPROM_PROFILE_DS28EC20A
struct Fixture {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream, Power::Continuous};
    Wire& wire{bridge.wires[0]};
    Transport port{bridge.port(0)};
    CopyCircuit circuit{syntheticCircuit(port.line)};
    LineEnvelope line{searchLine(port)};
    LinePart parts[2]{};
    LinePopulation population{};
    Ds28ec20Chip chip;
    Bus bus;
    ClaimSlot slot;
    Driver driver;
    MemoryRequest q{};
    MemoryGrant grant{};
    std::array<std::uint8_t, 2560> buffer{};
    std::array<std::uint8_t, 165> scratch{};
    UnitResult records[2]{};
    MemoryStorage storage{buffer.data(), 2, scratch.data(), scratch.size(), records, 2};

    explicit Fixture(ProfileId id, bool low = true, bool start = true, bool slots = false) {
        const OperatingWindow w = low ? OperatingWindow{7, id, 3135, 3465, 0, 70}
                                      : OperatingWindow{7, id, 4000, 5250, -40, 85};
        circuit.switched = false;
        circuit.sourceMinMv = w.minimumMv;
        circuit.sourceMaxMv = circuit.ceilingMv = w.maximumMv;
        circuit.sourceUa = 2000;
        circuit.edge = {500, 1000};
        circuit.releaseUs = 10011;
        parts[0] = {id, 1};
        population = {parts, 1, w.minimumMv, w.maximumMv, w.minimumC, w.maximumC,
                      2000, 300, 0, 0, true, true, true};
        line.population = &population;
        port.envelope = &line;
        port.circuit = &circuit;
        port.supply = CopySupply{2000, 2800, w.maximumMv, 0, 10006};
        port.callbackUs = 50000;
        if (slots) {
            port.maxRxBytes = 0;
            port.readBlock = nullptr;
        }
        wire.devices[0] = {rom, true};
        wire.devices[0].context = &chip;
        wire.devices[0].selectedSlot = Ds28ec20Chip::slot;
        wire.owner.exclusiveRom = rom;
        CHECK(bus.bind({port, &slot, 1, false, clientSelection}).ok());
        q = {{bus.binding(), port.line, 1, rom, {id, 1}, w, 9}, MemoryOp::Edit, data, {255, 2}};
        grant = {q.source, q.operation, {RegionKind::Ordinary, {224, 64}}, admin, 2, {{0, 512}, {}}};
        buffer[0] = 99;
        buffer[1] = 88;
        CHECK(driver.bind(bus, {rom, q.source.identity, w, true, 3, clientSelection}).ok());
        if (start) {
            CHECK(initialize().ok());
            bridge.trace.total = bridge.trace.size = 0;
        }
    }

    Status initialize() {
        TransportBounds init{};
        CHECK(bus.estimateSearch(1, false, init).ok());
        return driver.initialize({bus.binding(), 1, {time.caller, init.jobUs}, init}).status();
    }

    BusRequest job() const {
        MemoryPlan p{};
        CHECK(planMemory(q, p).ok());
        return {bus.binding(), 1, {time.caller, p.bounds.jobUs}, p.bounds};
    }

    MemoryRead read(Range span, MemoryOp op = MemoryOp::Corroborate) {
        q.span = span;
        q.operation = op;
        grant = {q.source, op, data};
        return driver.read(job(), q, grant, {buffer.data(), buffer.size(), scratch.data(), scratch.size()});
    }

    WriteResult write() { return driver.write(job(), q, grant, storage); }

    BlockControls controls() {
        q = {q.source, MemoryOp::ReadControls, admin, {0, 32}};
        grant = {q.source, q.operation, admin};
        Page work{};
        return driver.readBlockControls(job(), q, grant, work);
    }

    ~Fixture() {
        CHECK(!bridge.powered() && !bridge.armed() && !upstream.lease && !port.master(port.context).lease);
        CHECK(driver.end().ok() && bus.end().ok());
    }
};

void limits(ProfileId id) {
    {
        Fixture f(id);
        // Fig. 5: 0A0Ah is a user byte. Neither lock is a row-style CopyLock.
        for (auto index : {10u, 30u, 31u}) {
            MemoryRequest q{f.q.source, MemoryOp::LockCopies, admin, {index, 1}};
            ProtectionPermit permit;
            const auto r = f.driver.permanentlyLockCopies({}, {q, 0x55, 0, true}, permit, {});
            CHECK(!r.write.status().ok() && !r.write.risk && !r.copyLock && !r.refreshPages);
        }
    }
    const auto* p = resolveProfile({id, 1}, rom);
    CHECK(p && p->family == 0x43 && p->capacity == 2560 && p->documentRevision == 10);
    CHECK(p->commands.memoryCrc == FrameCrc::Inverted16);
    CHECK(p->unitBytes == 32 && p->pageBytes == 32 && p->scratchpadBytes == 32);
    CHECK(p->commands.readEffect == ReadEffect::BadSequence && p->commands.scratchpadCrc == FrameCrc::Inverted16);
    CHECK(p->copy && p->copy->loadUa == 900 && !p->copy->floorMv && p->copy->holdUs == 10000 &&
          p->copy->offsetUs == 5 && p->startupUs == 2000);
    CHECK(!resolveProfile({id, 0}, rom));
    for (auto op : {MemoryOp::Prepare, MemoryOp::Activate, MemoryOp::Recover, MemoryOp::ProtectPage,
                    MemoryOp::LockCopies, MemoryOp::EditUser, MemoryOp::EditEmulated})
        CHECK(!supportsOperation(*p, op));
    for (bool low : {false, true}) {
        Fixture f(id, low, false);
        auto line = f.line;
        CHECK(fitsProfile(*p, line));
        f.line.population = nullptr;
        CHECK(fitsProfile(*p, f.line)); // Waveform only, including backend startup.
        const auto configForTarget = f.driver.getSettings().config;
        CHECK(f.driver.bind(f.bus, configForTarget).is(Err::UnsupportedProfile));
        f.line = line;
        line.speed = WireSpeed::Overdrive;
        CHECK(!fitsProfile(*p, line));
        line = f.line;
        f.population.startupVerified = false;
        CHECK(!line.valid());
        f.population.startupVerified = true;
        line = f.line;
        line.startupUs = 1999;
        CHECK(!line.valid());
        line = f.line;
        line.writeZero.minNs = 59999;
        CHECK(!fitsProfile(*p, line));
        line = f.line;
        line.resetLow.maxNs = 640001;
        CHECK(!fitsProfile(*p, line));
        for (unsigned change = 0; change < 4; ++change) {
            auto config = f.driver.getSettings().config;
            if (change == 0) --config.window.minimumMv;
            if (change == 1) ++config.window.maximumMv;
            if (change == 2) --config.window.minimumC;
            if (change == 3) ++config.window.maximumC;
            CHECK(f.driver.bind(f.bus, config).is(Err::UnsupportedProfile));
        }
        f.wire.owner.poweredUs = 1999;
        CHECK(f.initialize().is(Err::Busy) && !f.bridge.trace.total);
        f.wire.owner.poweredUs = 2000;
        CHECK(f.initialize().ok());
        MemoryPlan plan{};
        CHECK(planMemory(f.q, plan).ok() && plan.copies == 2);
        CHECK(plan.protectionScope.blocks.offset == 0 && plan.protectionScope.blocks.length == 512 &&
              !plan.protectionScope.lock.length);
        CHECK(plan.acquisitions == 6 && plan.workspaceBytes == 165 && plan.commandsPerCall == 996);
        CHECK(plan.extent.offset == 224 && plan.extent.length == 64 && plan.risk->length == 64);
        f.bridge.trace.total = 0;
        f.population.insertionControlled = false;
        CHECK(planMemory(f.q, plan).is(Err::PowerUnavailable));
        f.population.insertionControlled = true;
        ++f.parts[0].count;
        f.line.beforeResetNs = f.line.recoveryNs = 6000;
        f.circuit.releaseUs = 10012;
        f.circuit.peerUa = id == revision ? 29u : 3u;
        CHECK(planMemory(f.q, plan).is(Err::PowerUnavailable));
        f.circuit.peerUa = 30;
        CHECK(planMemory(f.q, plan).ok());
        f.circuit.peerUa = UINT32_MAX;
        CHECK(planMemory(f.q, plan).is(Err::PowerUnavailable));
        f.circuit.peerUa = 1101;
        CHECK(planMemory(f.q, plan).is(Err::PowerUnavailable));
        f.circuit.peerUa = 30;
        f.circuit.sourceMinMv--;
        CHECK(planMemory(f.q, plan).is(Err::PowerUnavailable));
        CHECK(!f.bridge.trace.total);
    }
    // The target can also be another family on the same route.
    {
        Fixture f(id);
        f.parts[1] = {ProfileId::Ds2431A2Plus, 1};
        f.population.size = 2;
        f.line.beforeResetNs = f.line.recoveryNs = 6000;
        f.circuit.releaseUs = 10012;
        auto peer = f.q;
        peer.source.rom = {0x2d, 1, 2, 3, 4, 5, 6, 0x57};
        peer.source.identity = {ProfileId::Ds2431A2Plus, 1};
        peer.source.window = {7, ProfileId::Ds2431A2Plus, 2800, 3465, 0, 70};
        peer.region.physical = {0, 128};
        peer.span = {0, 1};
        MemoryPlan plan{};
        f.circuit.peerUa = id == revision ? 29u : 3u;
        CHECK(planMemory(peer, plan).is(Err::PowerUnavailable));
        f.circuit.peerUa = 30;
        CHECK(planMemory(peer, plan).ok());
        peer.source.window.maximumMv = f.circuit.ceilingMv = 5250;
        f.circuit.overshootMv = 1;
        CHECK(planMemory(peer, plan).is(Err::PowerUnavailable));
        f.circuit.overshootMv = 0;
        f.circuit.sourceMinMv = f.circuit.sourceMaxMv = 3600;
        CHECK(planMemory(peer, plan).is(Err::PowerUnavailable));
        f.circuit.sourceMinMv = f.circuit.sourceMaxMv = 3300;
        CHECK(planMemory(peer, plan).ok());
        f.population.insertionControlled = false;
        CHECK(planMemory(peer, plan).is(Err::PowerUnavailable));
    }
    Fixture high(id, false);
    // Compare explicitly against the table loss, separate from the
    // transport's 2.8 V gate and source current ceiling.
    high.q.source.window.minimumMv = 5000;
    high.population.minimumMv = high.circuit.sourceMinMv = 5000;
    high.population.pullupOhm = 2200;
    high.circuit.pullupMilliOhm = 2200000;
    MemoryPlan plan{};
    CHECK(planMemory(high.q, plan).ok());
    high.circuit.loopMilliOhm = 1;
    CHECK(planMemory(high.q, plan).is(Err::PowerUnavailable));
}

void reads(ProfileId id) {
    Fixture f(id);
    const std::uint8_t header[]{0xa5, 0, 1};
    CHECK(crc16(f.chip.bytes.data(), 32, crc16(header, sizeof header)) == (0xef41 ^ 0xffff));
    CHECK(crc16(f.chip.bytes.data(), 32) == (inverted(f.chip.bytes.data(), 32) ^ 0xffff));
    auto raw = f.read({255, 2}, MemoryOp::Read);
    CHECK(raw.status().ok() && raw.acquisitions == 1 && raw.integrity == ReadIntegrity::None);
    CHECK(f.buffer[0] == 31 && !f.buffer[1] && raw.result.transfer.rxBytes == 2);
    f.bridge.trace.total = f.bridge.trace.size = 0;
    auto read = f.read({255, 2});
    CHECK(read.status().ok() && read.acquisitions == 2 && read.integrity == ReadIntegrity::PageCrc);
    CHECK(read.extent.offset == 224 && read.extent.length == 64 && read.result.validPrefix == 2);
    CHECK(read.result.transfer.rxBytes == 68 && read.result.transfer.txBytes == 28);
    CHECK(f.buffer[0] == 31 && !f.buffer[1] && f.chip.pages == 2 && f.chip.raw == 1);
    // Two fresh commands, TA1 first, pages containing 00..1F.
    const auto& events = f.bridge.trace.events;
    for (auto i : {70u, 207u}) {
        CHECK(events[i].op == Op::Write && events[i].data[0] == 0xa5);
        CHECK(events[i].data[1] == (i == 70 ? 0xe0 : 0) && events[i].data[2] == (i == 70 ? 0 : 1));
        CHECK(events[i + 1].transferred == 32 && events[i + 2].transferred == 2);
        CHECK(events[i + 2].data[0] == (i == 70 ? 0x0c : 0x41));
        CHECK(events[i + 2].data[1] == (i == 70 ? 0x4f : 0xef));
    }
    CHECK(f.read({0x9ff, 1}).status().ok() && f.buffer[0] == 31);
    CHECK(f.read({0, 2560}).result.validPrefix == 2560);
    f.bridge.trace.total = 0;
    MemoryPlan plan{};
    for (auto span : {Range{0x9ff, 2}, Range{0xa00, 1}, Range{SIZE_MAX, 2}}) {
        f.q.span = span;
        CHECK(f.driver.read({}, f.q, f.grant, {}).status().is(Err::OutOfRange));
    }
    f.q.span = {0, 32};
    f.q.operation = MemoryOp::ReadControls;
    f.q.region = {RegionKind::Control, {0x1fa0, 32}};
    CHECK(planMemory(f.q, plan).is(Err::OutOfRange));
    f.q.region = {RegionKind::Control, {0xa20, 32}};
    CHECK(planMemory(f.q, plan).is(Err::OutOfRange));
    CHECK(!f.bridge.trace.total && !f.chip.stages);

    for (bool continuation : {false, true}) {
        Fixture broken(id);
        (continuation ? broken.chip.continuation : broken.chip.badCrc) = 2;
        read = broken.read({255, 2});
        CHECK(read.status().is(Err::Crc) && read.result.validPrefix == 1 && read.acquisitions == 1);
        CHECK(read.result.transfer.rxBytes == 68 && read.result.failed->offset == 1);
        CHECK(!broken.chip.raw && broken.chip.pages == 2 && broken.buffer[1] == 88);
    }
    for (auto fault : {Fault::ShortSuccess, Fault::Excess, Fault::Partial, Fault::Flip, Fault::OmitRx}) {
        Fixture broken(id);
        const bool count = fault == Fault::ShortSuccess || fault == Fault::Excess;
        broken.bridge.faults[0] = {count ? 71u : 72u, fault, 1};
        read = broken.read({31, 1});
        CHECK(read.status().is(count ? Err::Protocol : fault == Fault::Partial ? Err::Transport : Err::Crc));
        CHECK(!read.result.validPrefix && !broken.chip.raw && broken.chip.pages == 1);
        if (fault == Fault::Partial) CHECK(read.result.transfer.rxBytes == 33);
    }
}

// Rev 10 pp. 3-6, 10 ms plus 5 us from the last rise. Here it takes up to
// 1 us. The chip model commits at once, so check the timer itself.
#ifndef ONEWIRE_TEST_PACKED
void watchHolds(Trace& trace, unsigned& holds) {
    trace.observer = &holds;
    trace.observe = [](void* context, const Event& e) {
        if (e.op == Op::Arm) CHECK(e.duration >= 10006);
        if (e.op != Op::Complete) return;
        CHECK(e.reply.heldUs >= 10006);
        ++*static_cast<unsigned*>(context);
    };
}

void writes(ProfileId id) {
    {
        Fixture f(id);
        std::array<std::uint8_t, 64> expected{};
        std::copy_n(f.chip.bytes.data() + 224, expected.size(), expected.data());
        f.storage.expected = expected.data();
        f.storage.expectedBytes = expected.size();
        f.chip.bytes[257] ^= 1; // A preserved neighbor on the last page.
        CHECK(f.write().status().is(Err::StalePreimage));
        CHECK(f.chip.pages == 2 && !f.chip.stages && !f.chip.attempts);
    }
    for (bool slots : {false, true}) {
        Fixture f(id, !slots, true, slots);
        unsigned holds{};
        watchHolds(f.bridge.trace, holds);
        const auto w = f.write();
        CHECK(holds == 2);
        CHECK(w.status().ok() && w.verified == 2 && w.confirmedCopies == 2 && w.wear() == 2);
        CHECK(f.chip.bytes[255] == 99 && f.chip.bytes[256] == 88);
        CHECK(f.chip.bytes[254] == 30 && f.chip.bytes[257] == 1);
        CHECK(f.chip.raw == 2 && f.chip.pages == 4 && f.chip.stages == 2 && f.chip.readbacks == 2);
        CHECK(f.chip.copies == 2 && f.chip.attempts == 2);
        if (!slots) CHECK(f.bridge.trace.total == 1005);
        const auto equal = f.write();
        CHECK(equal.status().ok() && equal.skipped == 2 && !equal.wear() && f.chip.stages == 2);
    }
    {
        Fixture f(id);
        f.grant.protectionScope.blocks = {0, 2560};
        CHECK(f.write().status().ok() && f.chip.copies == 2);
    }
    for (unsigned test = 0; test < 5; ++test) {
        Fixture f(id);
        if (!test) f.grant.protectionScope.blocks = {0, 256};
        if (test == 3) f.grant.protectionScope.lock = {0xa1e, 1};
        if (test == 4) f.grant.protectionScope.blocks.length = SIZE_MAX;
        if (test == 1) f.grant.allowed.physical.length = 63;
        if (test == 2) f.grant.additional.reset();
        const auto denied = f.write();
        CHECK(denied.status().is(Err::Protected) && denied.risk && denied.risk->length == 64);
        CHECK(!f.bridge.trace.total);
    }
    for (auto code : {0x55, 0xaa}) {
        Fixture f(id);
        f.chip.bytes[0xa01] = static_cast<std::uint8_t>(code);
        CHECK(f.write().status().is(Err::Protected));
        CHECK(f.chip.raw == 2 && !f.chip.stages && !f.chip.attempts);
    }
    for (unsigned test = 0; test < 4; ++test) {
        Fixture f(id);
        if (test == 0) f.chip.badCrc = 2;
        if (test == 1) f.bridge.faults[0] = {207, Fault::Flip, 0};
        if (test == 2) f.bridge.faults[0] = {624, Fault::Flip, 0};
        if (test == 3) f.bridge.faults[0] = {622, Fault::Flip, 21};
        const auto w = f.write();
        CHECK(w.status().is(test == 1 ? Err::ConflictingReads : test == 3 ? Err::Protocol : Err::Crc));
        CHECK(!w.wear() && !f.chip.attempts && f.chip.raw == 2);
        CHECK(f.chip.stages == (test < 2 ? 0u : 1u));
    }
    for (bool completion : {false, true}) {
        Fixture f(id);
        if (completion) f.chip.missingCompletion = 2;
        else f.chip.badCrc = 4;
        const auto w = f.write();
        CHECK(w.status().is(completion ? Err::Protocol : Err::Crc));
        CHECK(w.verified == 1 && w.wear() == 2 && w.uncertain && w.uncertain->offset == 256 &&
              w.uncertain->length == 32 && f.chip.raw == 2 && f.chip.attempts == 2);
    }
    Fixture changed(id);
    changed.chip.mismatch = 1;
    const auto w = changed.write();
    CHECK(w.status().is(Err::VerifyMismatch) && !w.uncertain && w.wear() == 1 && !w.verified);
}

void protection(ProfileId id) {
    {
        Fixture f(id);
        f.chip.bytes[2560] = 0x55;
        f.chip.bytes[2569] = 0xaa;
        f.chip.bytes[2590] = 0xaa;
        f.chip.bytes[2591] = 0x55;
        const auto view = f.controls();
        CHECK(view.status().ok() && view.registerLock && view.blockLock);
        CHECK(view.blocks[0] == Protection::Protected && view.blocks[1] == Protection::Open &&
              view.blocks[9] == Protection::Emulated && view.read.acquisitions == 2);
        CHECK(f.chip.raw == 2 && !f.chip.pages && !f.chip.stages);
    }
    for (unsigned test = 0; test < 9; ++test) {
        Fixture f(id);
        if (test == 5) f.chip.bytes[2591] = 0x55;
        const auto prior = f.controls();
        CHECK(prior.status().ok());
        f.q.operation = MemoryOp::ProtectBlock;
        f.q.span = {9, 1};
        ProtectionPermit permit;
        permit.generation = prior.read.generation;
        permit.authorized = true;
        permit.grant = {f.q.source, f.q.operation, admin, Region{RegionKind::Ordinary, {2304, 256}}, 1,
                        {{2304, 256}, {}}};
        MemoryStorage storage{nullptr, 0, f.scratch.data(), 101, f.records, 1, prior.raw.data(), 32};
        if (test == 1) permit.grant.additional->physical.length = 255;
        if (test == 2) permit.grant.protectionScope.blocks = {0, 2304};
        if (test == 8) permit.grant.protectionScope.blocks = {2048, 512};
        if (test == 3) permit.grant.allowed.physical.length = 31;
        if (test == 6) f.chip.bytes[2570] = 0x34;
        if (test == 7) f.chip.mismatch = 1;
        const BlockProtection change{f.q, test != 4};
        const auto result = f.driver.permanentlyProtectBlock(f.job(), change, permit, storage);
        const auto& w = result.write;
        CHECK(w.risk && w.risk->offset == 2560 && w.risk->length == 32);
        CHECK(result.additional && result.additional->physical.offset == 2304 &&
              result.additional->physical.length == 256);
        if (!test || test == 7) {
            CHECK(w.status().is(test ? Err::VerifyMismatch : Err::Ok) && w.wear() == 1);
            CHECK(f.chip.raw == 6 && f.chip.bytes[2569] == 0x55 && f.chip.bytes[2570] == 0xff);
            CHECK(!f.driver.permanentlyProtectBlock(f.job(), change, permit, storage).write.status().ok());
            CHECK(f.chip.attempts == 1);
        } else {
            CHECK(w.status().is(test == 6 ? Err::StalePreimage : Err::Protected));
            CHECK(!w.wear() && !f.chip.stages && f.chip.raw == (test < 5 || test == 8 ? 2u : 4u));
        }
    }
}

void invalidation(ProfileId id) {
    for (bool extended : {false, true}) {
        Fixture f(id);
        BusTest session;
        TransportPlan wire{};
        wire.commands = 1000;
        TransportBounds bounds{};
        CHECK(estimate(f.port, wire, bounds).ok());
        CHECK(session.openSession(f.bus, {f.bus.binding(), 1, {f.time.caller, bounds.jobUs}, bounds},
                                  wire, rom, 1).ok());
        const auto& profile = *resolveProfile(f.q.source.identity, rom);
        StagedPage staged;
        Selection selection;
        std::array<std::uint8_t, 3> fields{};
        Page intended{};
        std::size_t sent{};
        const Range unit{256, 32};
        CHECK(session.stageUnit(profile, rom, unit, intended.data(), staged, sent).ok() && !f.chip.bs);
        auto unchanged = f.chip.echo;
        MemoryRead read{};
        read.source = f.q.source;
        Page bytes{}, second{};
        const auto status = extended ? session.readEvidence(profile, read, unit, bytes.data(), second.data())
                                     : session.acquireRead(profile, read, unit, bytes.data());
        CHECK(status.ok() && f.chip.bs && unchanged == f.chip.echo);
        CHECK(session.takeStagedPage(staged, unit, selection, fields).is(Err::StaleBinding));
        CHECK(!session.finishSession().status().ok() && !f.chip.attempts);
        CHECK(f.write().status().ok() && f.chip.stages == 3 && f.chip.copies == 2);
    }
}

void insertion(ProfileId id) {
    Fixture f(id);
    f.bridge.executor = &f;
    f.bridge.duringHold = [](void* ctx) {
        auto& current = *static_cast<Fixture*>(ctx);
        CHECK(current.bridge.powered());
        current.time.advance(5000);
        current.wire.devices[1] = {{0x43, 7, 8, 9, 10, 11, 12, 0x42}, true};
        ++current.wire.owner.configuration;
        ++current.wire.owner.connection;
        current.wire.owner.poweredUs = 0;
        CHECK(current.bridge.powered());
    };
    const auto w = f.write();
    CHECK(w.status().is(Err::StaleBinding) && w.uncertain && w.uncertain->offset == 224 &&
          w.uncertain->length == 32 && w.wear() == 1 && !w.verified && f.chip.copies == 1);
    CHECK(f.time.us >= f.bridge.safeAt() && !f.driver.isInitialized());
    CHECK(w.transfer.cleanup && w.transfer.cleanup->ok());
    // isCurrent compares cached entry generations only. Live access and
    // even standalone target probes must reject this retired route.
    const auto count = f.bridge.trace.total;
    CHECK(f.driver.checkAccess(f.q, f.grant).is(Err::StaleBinding));
    CHECK(f.driver.probe(f.job()).status().is(Err::StaleBinding));
    CHECK(f.bridge.trace.total == count);
}
#endif
#endif

void exercise(ProfileId id, bool enabled) {
    if (!enabled) return unavailable(id);
#if ONEWIRE_EEPROM_PROFILE_DS28EC20 || ONEWIRE_EEPROM_PROFILE_DS28EC20A
    limits(id);
    reads(id);
#ifndef ONEWIRE_TEST_PACKED
    writes(id);
    protection(id);
    invalidation(id);
    insertion(id);
#endif
#endif
}
} // namespace

int main() {
    unavailable(ProfileId::Unknown);
    exercise(original, ONEWIRE_EEPROM_PROFILE_DS28EC20);
    exercise(revision, ONEWIRE_EEPROM_PROFILE_DS28EC20A);
}
