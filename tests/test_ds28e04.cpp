// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/OneWireEEPROM.h>
#include "FakeBus.h"
#include "TestLine.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>

bool rejectsOppositeDS28E04(onewireeeprom::Bus&, onewireeeprom::Driver&,
                            onewireeeprom::BusConfig, onewireeeprom::Config);

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::test;

#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); std::exit(1); \
} } while (false)

constexpr ProfileId part = ProfileId::Ds28e04;
constexpr Identity identity{part, 42};
constexpr OperatingWindow window{7, part, 2800, 5250, -40, 85};
constexpr RomId raw{0x1c, 1, 2, 3, 4, 5, 6, 0xf5}; // CRC at pins = 7Fh.
constexpr Region data{RegionKind::Ordinary, {0, 512}};
constexpr Region admin{RegionKind::Control, {512, 32}};
using Page = std::array<std::uint8_t, 32>;

void registry() {
    CHECK(static_cast<unsigned>(part) == 13 && !romCrcValid(raw));
    CHECK(bool(clientSelection.optional & 32) == bool(ONEWIRE_EEPROM_PROFILE_DS28E04));
    CHECK(!resolveProfile({part, 0}, raw));
    CHECK(!resolveProfile({ProfileId::Unknown, 42}, raw));
    CHECK(bool(resolveProfile(identity, raw)) == bool(ONEWIRE_EEPROM_PROFILE_DS28E04));
    Time time;
    Upstream upstream;
    FakeBus bridge(time, upstream);
    auto port = bridge.port(0);
    auto line = searchLine(port);
    port.envelope = &line;
    port.callbackUs = 50000;
    ExternalRom item{raw, identity, 1, 2800, false};
    ClaimSlot slot;
    Bus bus;
    Driver driver;
    Config config{raw, identity, window, true, 3, clientSelection};
    BusConfig b{port, &slot, 1, false, clientSelection};
    CHECK(bus.bind(b).ok());
    CHECK(rejectsOppositeDS28E04(bus, driver, b, config));
    CHECK(!driver.bind(bus, config).ok()); // No independent evidence.
    CHECK(bus.checkTarget({}, raw).status().is(Err::Crc));
    LinePart member{part, 1};
    LinePopulation population{&member, 1, 2800, 5250, -40, 85, 1000, 300, 0, 0, true, true, true};
    line.population = &population;
#if ONEWIRE_EEPROM_PROFILE_DS28E04
    member.external = &item;
    member.idleUa = 66; // 66000 nA must not wrap on a narrow unsigned int.
    population.availableUa = 65;
    CHECK(!line.valid());
    population.availableUa = 66;
    CHECK(line.valid());
    item.pins.reset();
    CHECK(bus.bind(b).is(Err::StaleBinding));
    item.pins = 0;
    CHECK(bus.bind(b).is(Err::StaleBinding));
    item.pins = 1;
    auto bad = raw;
    bad[1] |= 0x80;
    CHECK(!resolveProfile(identity, bad));
    bad = raw;
    bad[3] ^= 0x40;
    CHECK(!resolveProfile(identity, bad));
    item.rom = bad;
    CHECK(!bus.bind(b).ok());
    item.rom = raw;
    line.resetLow = {480000, 500000};
    // Both sheet minima start at the threshold, the sample at release.
    line.presenceSample = {64000 + line.riseNs, 64000 + line.riseNs};
    population.minimumMv = item.minimumMv = 4500;
    CHECK(!bus.bind(b).ok());
    population.minimumMv = item.minimumMv = 4501;
    --line.presenceSample.minNs;
    CHECK(!bus.bind(b).ok());
    ++line.presenceSample.minNs;
    CHECK(bus.bind(b).ok());
    const auto reset = line.resetLow;
    line.resetLow = {504000, 520000};
    population.minimumMv = item.minimumMv = 4500;
    line.presenceSample = {66999 + line.riseNs, 67000 + line.riseNs};
    CHECK(!line.valid());
    ++line.presenceSample.minNs;
    CHECK(line.valid());
    line.resetLow = reset;
    line.presenceSample = {64000 + line.riseNs, 64000 + line.riseNs};
    population.minimumMv = item.minimumMv = 4501;
    CHECK(bus.bind(b).ok());
    CHECK(!driver.bind(bus, config).ok());
    config.window.minimumMv = 4501;
    config.identity.provenance++;
    CHECK(!driver.bind(bus, config).ok());
    config.identity = identity;
    CHECK(driver.bind(bus, config).ok());
#else
    (void)item;
    CHECK(bus.bind(b).is(Err::InvalidArgument));
    config.rom[1] = 127;
    CHECK(driver.bind(bus, config).is(Err::UnsupportedProfile));
    MemoryRequest q{{bus.binding(), port.line, 1, raw, identity, window}, MemoryOp::Read, data, {0, 1}};
    MemoryGrant grant{q.source, q.operation, data};
    Page scratch{};
    CHECK(driver.read({}, q, grant, {scratch.data(), 1}).status().is(Err::UnsupportedProfile));
    CHECK(driver.write({}, q, grant, {}).status().is(Err::UnsupportedProfile));
    CHECK(driver.readPageControls({}, q, grant, scratch).read.status().is(Err::UnsupportedProfile));
    CHECK(driver.pio({}, {PioOp::Pulse, 1}, {}).transfer.status().is(Err::UnsupportedProfile));
#endif
    CHECK(!bridge.trace.total && driver.end().ok() && bus.end().ok());
}

#if ONEWIRE_EEPROM_PROFILE_DS28E04
// Independent slot fixture. The fake owns all resets, search decisions,
// Matches and powered slots. CRC vectors for F5 + eight FC FD FE FF
// groups and just the eight groups are DC 46 and 40 61 respectively.
struct Chip {
    std::array<std::uint8_t, 550> bytes{};
    std::array<std::uint8_t, 38> frame{}, echo{};
    unsigned rawReads{}, stages{}, copies{}, pulses{}, outputs{}, resets{}, registers{}, streams{};
    unsigned conflict{}, badFrame{};
    bool loseVcc{}, ignoreRegister{}, badAck{}, badEcho{}, badWriteCrc{}, missingCompletion{};
    Responder* changeAddress{};

    Chip() {
        for (unsigned i = 0; i < 512; ++i) bytes[i] = static_cast<std::uint8_t>(i);
        bytes[529] = 0x55;
        bytes[544] = bytes[545] = 0xff;
        bytes[546] = 3;
        bytes[549] = 8;
    }

    static bool conditional(void* context) {
        const auto& b = static_cast<Chip*>(context)->bytes;
        const auto status = b[549];
        const auto inputs = (status & 1) ? b[546] : b[544];
        const auto matched = b[547] & ~(inputs ^ b[548]);
        return (status & 8) || ((status & 2) ? matched == b[547] : matched != 0);
    }

    static bool slot(void* context, unsigned at, bool released) {
        return static_cast<Chip*>(context)->step(at, released);
    }

    void crc(unsigned end) {
        unsigned r{};
        for (unsigned i = 0; i < end * 8; ++i) {
            const unsigned dataBit = (unsigned(frame[i / 8]) >> (i % 8)) & 1;
            r = (r >> 1) ^ ((dataBit ^ (r & 1)) ? 0xa001u : 0u);
        }
        frame[end] = static_cast<std::uint8_t>(~r);
        frame[end + 1] = static_cast<std::uint8_t>(~r >> 8);
    }

    bool step(unsigned at, bool released) {
        if (!at) frame.fill(0);
        const auto i = at / 8;
        const auto bit = at % 8;
        const auto mask = 1u << bit;
        const auto op = frame[0];
        const auto address = unsigned(frame[1]) + 256u * frame[2];
        if (op == 0xf0 && i >= 3) {
            CHECK(address + i - 3 < bytes.size());
            if (changeAddress && i == 3 && !bit) changeAddress->rom[1] ^= 1;
            const auto flip = rawReads == conflict && i == 3 ? 1u : 0u;
            return ((bytes[address + i - 3] ^ flip) & mask) != 0;
        }
        if (op == 0xf5 && i) {
            const auto block = (i - 1) / 34;
            const auto pos = (i - 1) % 34;
            const unsigned crcBytes[2][2]{{0xdc, 0x46}, {0x40, 0x61}};
            unsigned v = pos < 32 ? 0xfc + pos % 4 : crcBytes[block != 0][pos - 32];
            if (block + 1 == badFrame && pos == 33) v ^= 0x80;
            return (v & mask) != 0;
        }
        CHECK(i < frame.size());
        const unsigned length = op == 0x0f ? 35u : op == 0x55 || op == 0xcc ? 4u :
                                op == 0xc3 || op == 0xaa ? 1u : 3u;
        if (i >= length) return (frame[i] & mask) != 0;
        if (released) frame[i] |= static_cast<std::uint8_t>(mask);
        if (bit != 7) return released;
        if (!i) {
            switch (frame[0]) {
            case 0x0f: ++stages; break;
            case 0xf0: ++rawReads; break;
            case 0xf5: ++streams; break;
            case 0x55: case 0xcc: case 0x5a: case 0xa5: break;
            case 0xaa:
                frame = echo;
                crc(36);
                if (badEcho) frame[37] ^= 1;
                break;
            case 0xc3:
                ++resets;
                bytes[546] = 0;
                frame[1] = 0xaa;
                break;
            default: CHECK(false);
            }
        } else if (i + 1 == length) {
            if (op == 0x0f) {
                CHECK(address < 512 && address % 32 == 0);
                crc(35);
                if (badWriteCrc) frame[35] ^= 1;
                echo[0] = 0xaa;
                echo[1] = frame[1];
                echo[2] = frame[2];
                echo[3] = 31;
                std::copy_n(frame.data() + 3, 32, echo.data() + 4);
            } else if (op == 0x55) {
                CHECK(std::equal(frame.begin() + 1, frame.begin() + 4, echo.begin() + 1));
                ++copies;
                std::copy_n(echo.data() + 4, 32, bytes.data() + address);
                frame[4] = missingCompletion ? 0xff : 0xaa;
            } else if (op == 0x5a || op == 0xa5) {
                CHECK(frame[1] >= 0xfc && (frame[1] ^ frame[2]) == 255);
                if (op == 0x5a) {
                    ++outputs;
                    bytes[545] = frame[1];
                } else {
                    CHECK(bytes[549] & 0x80);
                    ++pulses;
                    if (loseVcc) bytes[549] &= 0x7f;
                }
                frame[3] = badAck ? 0xff : 0xaa;
                frame[4] = 0xfc; // Sample need not equal the output latches.
            } else if (op == 0xcc) {
                CHECK(address >= 547 && address <= 549 && frame[3] <= 3);
                ++registers;
                if (!ignoreRegister)
                    bytes[address] = static_cast<std::uint8_t>((bytes[address] & 0xc0) | frame[3]);
            }
        }
        return released;
    }
};

struct Fixture {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream, Power::Continuous};
    Wire& wire{bridge.wires[0]};
    Transport port{bridge.port(0)};
    CopyCircuit circuit{syntheticCircuit(port.line)};
    LineEnvelope line{searchLine(port)};
    Chip chip, peer;
    LinePart members[2]{};
    LinePopulation population{members, 1, 2800, 5250, -40, 85, 1050, 300, 0, 0, true, true, true};
    ExternalRom list[2]{{raw, identity, 1, 2800, false},
                        {{0x1c, 7, 3, 3, 4, 5, 6, 0x38}, {part, 43}, 7, 2800, true}};
    Bus bus;
    Driver driver;
    ClaimSlot slot;
    MemoryRequest q{};
    MemoryGrant grant{};
    std::array<std::uint8_t, 165> scratch{};
    Page buffer{};
    UnitResult records[2]{};
    MemoryStorage storage{buffer.data(), 2, scratch.data(), scratch.size(), records, 2};

    explicit Fixture(std::uint8_t pins = 1, std::optional<bool> vcc = false, bool second = false, bool mixed = false) {
        list[0].pins = list[0].rom[1] = pins;
        list[0].vcc = vcc;
        if (vcc.value_or(false)) chip.bytes[549] |= 0x80;
        circuit.switched = false;
        circuit.sourceUa = 1000;
        circuit.edge = {500, 1000};
        circuit.releaseUs = 10011;
        port.envelope = &line;
        port.circuit = &circuit;
        port.supply = CopySupply{1000, 2800, 5250, 0, 10006};
        port.callbackUs = 50000;
        const std::uint8_t count = second ? 2 : 1;
        members[0] = {part, count, 20, list};
        line.population = &population;
        if (second) circuit.peerUa = 20;
        for (unsigned i = 0; i < count; ++i) {
            auto& d = wire.devices[i];
            d = {list[i].rom, true};
            d.context = i ? &peer : &chip;
            d.selectedSlot = Chip::slot;
            d.conditional = Chip::conditional;
        }
        if (mixed) {
            members[1] = {ProfileId::Ds28ec20A, 1};
            population.size = 2;
            population.minimumMv = 4000;
            circuit.sourceUa = 1050;
            circuit.sourceMinMv = circuit.sourceMaxMv = 4500;
            circuit.releaseUs = 10012;
            circuit.peerUa = 50;
            port.supply = CopySupply{1050, 4000, 5250, 0, 10006};
        }
        if (second) {
            line.recoveryNs = 5000;
            CHECK(bus.bind({port, &slot, 1, false, clientSelection}).is(Err::UnsupportedProfile));
            line.recoveryNs = 6000;
            line.beforeResetNs = std::max(line.beforeResetNs, line.recoveryNs);
        }
        CHECK(bus.bind({port, &slot, 1, false, clientSelection}).ok());
        bind(0);
    }

    void bind(unsigned i) {
        const auto& item = list[i];
        wire.owner.exclusiveRom = item.rom;
        q = {{bus.binding(), port.line, 1, item.rom, item.identity, window, 9}, MemoryOp::Edit, data, {255, 2}};
        grant = {q.source, q.operation, {RegionKind::Ordinary, {224, 64}}, admin, 2, {{224, 64}, {}}};
        CHECK(driver.bind(bus, {item.rom, item.identity, window, true, 3, clientSelection}).ok());
        CHECK(driver.initialize(searchJob()).status().ok());
        bridge.trace.total = bridge.trace.size = 0;
    }

    BusRequest searchJob(unsigned count = 1) {
        TransportBounds bounds{};
        CHECK(bus.estimateSearch(count, false, bounds).ok());
        return {bus.binding(), 1, {time.caller, bounds.jobUs}, bounds};
    }

    BusRequest job() {
        MemoryPlan plan{};
        CHECK(planMemory(q, plan).ok());
        return {bus.binding(), 1, {time.caller, plan.bounds.jobUs}, plan.bounds};
    }

    MemoryRead read(MemoryOp op = MemoryOp::Corroborate) {
        grant.operation = q.operation = op;
        return driver.read(job(), q, grant, {buffer.data(), buffer.size(), scratch.data(), scratch.size()});
    }

    PioResult pio(PioRequest req, std::uint8_t outputs = 0, std::uint8_t activity = 0,
                  bool clear = false, bool continuous = false) {
        TransportBounds bounds{};
        CHECK(driver.estimatePio(req, false, bounds).ok());
        return driver.pio({bus.binding(), 1, {time.caller, bounds.jobUs}, bounds}, req,
                          {q.source, req.operation, outputs, activity, clear, continuous});
    }

    ~Fixture() {
        CHECK(!bridge.powered() && !bridge.armed() && !upstream.lease && !port.master(port.context).lease);
        CHECK(driver.end().ok() && bus.end().ok());
    }
};

void addresses() {
    for (unsigned pins = 0; pins < 128; ++pins) {
        Fixture f(static_cast<std::uint8_t>(pins));
        const auto& rom = f.q.source.rom;
        CHECK(romCrcValid(rom) == (pins == 127));
        SearchCursor cursor{};
        RomObservation found{};
        const auto scan = f.bus.search(f.searchJob(), cursor, &found, 1);
        CHECK(scan.complete && scan.valid == 1 && found.rom == rom && found.status.ok());
        CHECK(f.driver.probe(f.searchJob()).status().ok());
        f.bridge.trace.size = f.bridge.trace.total = 0;
        const auto result = f.read(MemoryOp::Read);
        CHECK(result.status().ok() && result.result.validPrefix == 2);
        CHECK(f.buffer[0] == 255 && !f.buffer[1] && f.chip.rawReads == 1);
        unsigned matches{};
        for (const auto& event : f.bridge.trace.events)
            if (event.op == Op::Write && event.requested == 9) {
                CHECK(event.data[0] == 0x55 && std::equal(rom.begin(), rom.end(), event.data.begin() + 1));
                ++matches;
            }
        CHECK(matches == 1 && !f.chip.pulses && !f.chip.outputs && !f.chip.registers && !f.chip.resets);
    }
    {
        Fixture f;
        f.wire.devices[1] = {{0x2d, 1, 2, 3, 4, 5, 6, 0x56}, true};
        f.wire.devices[2] = {{0x1c, 7, 3, 3, 4, 5, 6, 0x38}, true}; // Undeclared, even though CRC at 7Fh fits.
        f.wire.devices[3] = {raw, true};
        f.wire.devices[3].rom[2] ^= 8;
        RomObservation found[4]{};
        SearchCursor cursor{};
        const auto scan = f.bus.search(f.searchJob(4), cursor, found, 4);
        CHECK(!scan.complete && scan.valid == 1 && scan.stored == 4);
        for (const auto& obs : found) CHECK(obs.rom == raw ? obs.status.ok() : obs.status.is(Err::Crc));
    }
    {
        Fixture f;
        f.chip.changeAddress = &f.wire.devices[0];
        const auto read = f.read();
        CHECK(!read.status().ok() && !read.result.validPrefix && !f.driver.isBound());
    }
    {
        Fixture f;
        auto& changed = f.wire.devices[0].rom;
        changed[1] = 127;
        CHECK(f.bus.checkTarget(f.searchJob(), changed).status().is(Err::StaleBinding));
        CHECK(!f.driver.isBound());
    }
    {
        Fixture f;
        f.wire.devices[0].rom[1] = 127; // Ordinary CRC now passes.
        RomObservation found{};
        SearchCursor cursor{};
        CHECK(!f.bus.search(f.searchJob(), cursor, &found, 1).complete);
        CHECK(found.status.is(Err::StaleBinding) && !f.driver.isBound());
    }
}

void memory() {
    Fixture f;
    const auto* p = resolveProfile(identity, raw);
    CHECK(p && p->commands.memoryCrc == FrameCrc::None && p->commands.scratchpadCrc == FrameCrc::Inverted16);
    CHECK(p->protectedRefresh && !p->pageProvisioning);
    CHECK(p->copy && p->copy->loadUa == 1000 && p->copy->offsetUs == 5 && p->copy->holdUs == 10000);
    for (auto op : {MemoryOp::ProtectPage, MemoryOp::ProtectBlock, MemoryOp::EditUser, MemoryOp::Activate,
                    MemoryOp::Recover, MemoryOp::Prepare, MemoryOp::EditEmulated, MemoryOp::LockCopies})
        CHECK(!supportsOperation(*p, op));
    const auto read = f.read();
    CHECK(read.status().ok() && read.acquisitions == 4 && read.result.transfer.rxBytes == 128);
    CHECK(read.integrity == ReadIntegrity::Corroborated && !f.chip.pulses && !f.chip.outputs);
    // A caller asking for the same corroboration as on an A5 part
    // must use the exact bound identity. Neither route may pulse.
    auto other = f.q;
    other.source.identity.profile = ProfileId::Ds28ec20;
    const auto before = f.bridge.trace.total;
    CHECK(!f.driver.read({}, other, f.grant, {}).status().ok());
    CHECK(f.bridge.trace.total == before && !f.chip.pulses);
    f.q.span = {511, 2};
    CHECK(f.driver.read({}, f.q, f.grant, {}).status().is(Err::OutOfRange));
    f.q = {f.q.source, MemoryOp::ReadControls, admin, {0, 32}};
    f.grant = {f.q.source, f.q.operation, admin};
    f.chip.bytes[527] = 0x55;
    f.chip.bytes[525] = 0xaa;
    f.chip.bytes[528] = 0xaa;
    Page work{};
    const auto view = f.driver.readPageControls(f.job(), f.q, f.grant, work);
    CHECK(view.read.status().ok() && view.read.acquisitions == 2 && view.copyLocked);
    CHECK(view.pages[15] == Protection::Protected && view.pages[13] == Protection::Emulated);
    CHECK(!f.chip.stages && !f.chip.registers && !f.chip.pulses && !f.chip.outputs);
}

// 10 ms plus 5 us from the last rise. Here it takes up to 1 us. The chip
// model commits at once, so check the timer itself.
void watchHolds(Trace& trace, unsigned& holds) {
    trace.observer = &holds;
    trace.observe = [](void* context, const Event& e) {
        if (e.op == Op::Arm) CHECK(e.duration >= 10006);
        if (e.op != Op::Complete) return;
        CHECK(e.reply.heldUs >= 10006);
        ++*static_cast<unsigned*>(context);
    };
}

void edits() {
#if ONEWIRE_EEPROM_PROFILE_DS28EC20A
    {
        Fixture mixed(1, false, true, true);
        // Even a single external declaration shares recovery with the EC peer.
        auto line = mixed.line;
        auto population = mixed.population;
        LinePart members[]{mixed.members[0], mixed.members[1]};
        members[0].count = 1;
        population.parts = members;
        line.population = &population;
        auto port = mixed.port;
        port.envelope = &line;
        Bus candidate;
        line.recoveryNs = 5000;
        CHECK(candidate.bind({port, nullptr, 0, false, clientSelection}).is(Err::UnsupportedProfile));
        line.recoveryNs = 6000;
        CHECK(candidate.bind({port, nullptr, 0, false, clientSelection}).ok());
        CHECK(candidate.end().ok());
        mixed.q.source.window = {7, part, 4000, 5250, -40, 85};
        MemoryPlan plan{};
        mixed.circuit.peerUa = 30;
        CHECK(planMemory(mixed.q, plan).is(Err::PowerUnavailable)); // 20 + 30 cannot share the same 30.
        mixed.circuit.peerUa = 49;
        TransportBounds bounds{};
        CHECK(mixed.bus.estimateSearch(1, false, bounds).ok()); // A 30 uA target could fit.
        CHECK(planMemory(mixed.q, plan).is(Err::PowerUnavailable)); // This target needs both 20 and 30.
        mixed.circuit.peerUa = 50;
        CHECK(planMemory(mixed.q, plan).ok());
        mixed.circuit.sourceUa = 1049;
        CHECK(planMemory(mixed.q, plan).is(Err::PowerUnavailable)); // Transport sees the full aggregate.
    }
#endif
    for (bool vcc : {false, true}) {
        Fixture f(1, vcc);
        MemoryPlan plan{};
        CHECK(planMemory(f.q, plan).ok() && plan.workspaceBytes == 165 && plan.acquisitions == 10);
        CHECK(plan.protectionScope.blocks.offset == 224 && plan.protectionScope.blocks.length == 64);
        f.grant.protectionScope.blocks.length = 32;
        CHECK(f.driver.write(f.job(), f.q, f.grant, f.storage).status().is(Err::Protected));
        CHECK(!f.bridge.trace.total);
        f.grant.protectionScope.blocks.length = 64;
        f.buffer[0] = 77;
        f.buffer[1] = 88;
        unsigned holds{};
        watchHolds(f.bridge.trace, holds);
        const auto edit = f.driver.write(f.job(), f.q, f.grant, f.storage);
        CHECK(holds == 2);
        CHECK(edit.status().ok() && edit.wear() == 2 && edit.verified == 2);
        CHECK(f.chip.copies == 2 && f.chip.rawReads == 10 && !f.chip.pulses);
        CHECK(f.chip.bytes[255] == 77 && f.chip.bytes[256] == 88 && f.chip.bytes[257] == 1);
        const auto skip = f.driver.write(f.job(), f.q, f.grant, f.storage);
        CHECK(skip.status().ok() && !skip.wear() && skip.skipped == 2 && f.chip.rawReads == 16);
    }
    for (unsigned fault = 0; fault < 9; ++fault) {
        Fixture f;
        f.buffer[0] = 5;
        f.buffer[1] = 6;
        if (fault == 0) f.chip.bytes[520] = 0x55;
        if (fault == 1) f.chip.bytes[520] = 0xaa;
        if (fault == 2) f.chip.conflict = 2;
        if (fault == 3) f.chip.conflict = 6;
        if (fault == 4) f.chip.badEcho = true;
        if (fault == 5) f.chip.badWriteCrc = true;
        if (fault == 6) f.chip.missingCompletion = true;
        if (fault == 7) f.chip.conflict = 8;
        if (fault == 8) f.chip.conflict = 10;
        const auto r = f.driver.write(f.job(), f.q, f.grant, f.storage);
        CHECK(!r.status().ok() && r.risk && r.risk->offset == 224 && r.risk->length == 64);
        if (fault < 4) CHECK(!f.chip.stages);
        if (fault < 6) CHECK(!f.chip.copies && !r.wear());
        else CHECK(r.uncertain && r.uncertain->length == 32 && r.wear() == (fault == 8 ? 2u : 1u));
        if (fault == 8) CHECK(r.verified == 1 && r.uncertain->offset == 256);
    }
    for (auto mode : {std::optional<bool>{false}, std::optional<bool>{}}) {
        Fixture f(1, mode);
        if (mode) f.circuit.sourceUa = 999;
        CHECK(f.driver.write({}, f.q, f.grant, f.storage).status().is(Err::PowerUnavailable));
        CHECK(!f.bridge.trace.total);
    }
}

void samples() {
    for (unsigned bad = 0; bad < 3; ++bad) {
        Fixture f;
        PioFrame blocks[2]{};
        f.chip.badFrame = bad;
        const auto result = f.pio({PioOp::Samples, 0, blocks, 2});
        CHECK(result.transfer.status().ok() == !bad && result.checkedFrames == (bad ? bad - 1 : 2));
        if (bad) CHECK(result.transfer.status().is(Err::Crc));
        CHECK(result.transfer.rxBytes == (bad == 1 ? 34u : 68u));
        if (bad != 1) CHECK(blocks[0].samples[0] == 0xfc && blocks[0].samples[31] == 0xff);
        CHECK(f.chip.streams == 1 && !f.chip.rawReads && !f.chip.pulses && !f.chip.outputs);
        if (!bad) {
            f.chip.conflict = 4;
            f.buffer[0] = 255;
            const auto r = f.driver.write(f.job(), f.q, f.grant, f.storage);
            CHECK(r.status().is(Err::ConflictingReads) && !r.skipped && !r.wear());
        }
    }
}

void outputs() {
    {
        Fixture f;
        CHECK(f.pio({PioOp::WriteOutputs, 1}, 1, 3).transfer.status().is(Err::Protected));
        CHECK(f.pio({PioOp::ResetActivity}, 0, 1).transfer.status().is(Err::Protected));
        CHECK(f.pio({PioOp::Pulse, 2}, 2, 2, false, true).transfer.status().is(Err::PowerUnavailable));
        CHECK(!f.bridge.trace.total);
        const auto write = f.pio({PioOp::WriteOutputs, 1}, 3, 3);
        CHECK(write.transfer.status().ok() && write.effect == PioEffect::Confirmed && write.sample == 0xfc);
        CHECK(f.chip.outputs == 1 && f.chip.bytes[545] == 0xfd && !f.chip.pulses);
        CHECK(f.pio({PioOp::Activity}).sample == 3 && f.chip.bytes[546] == 3);
        CHECK(f.pio({PioOp::ResetActivity}, 0, 3).transfer.status().ok());
        CHECK(f.chip.resets == 1 && !f.chip.bytes[546]);
    }
    for (unsigned fault = 0; fault < 5; ++fault) {
        Fixture f(1, true);
        if (fault == 1) f.chip.bytes[549] &= 0x7f;
        if (fault == 2) f.chip.loseVcc = true;
        if (fault == 3) f.chip.badAck = true;
        const auto pulse = f.pio({PioOp::Pulse, 2}, 2, 2, false, fault != 4);
        CHECK(pulse.transfer.status().ok() == !fault);
        CHECK(pulse.outputs == 2 && pulse.activity == 2);
        if (fault == 1 || fault == 4) {
            CHECK(!f.chip.pulses && pulse.effect == PioEffect::Unsent);
            CHECK(pulse.transfer.status().is(Err::PowerUnavailable));
        } else {
            CHECK(f.chip.pulses == 1 && !f.chip.outputs);
            CHECK(pulse.effect == (fault ? PioEffect::Possible : PioEffect::Confirmed));
        }
    }
}

void conditional() {
    {
        Fixture lost;
        lost.bridge.trace.observer = &lost.wire;
        lost.bridge.trace.observe = [](void* context, const Event& event) {
            if (event.op == Op::Triplet && event.mode == Wire::Mode::Selected)
                static_cast<Wire*>(context)->devices[0].present = false;
        };
        const auto result = lost.pio({PioOp::Conditional});
        CHECK(result.transfer.status().is(Err::NoDevice) && !result.responded);
        CHECK(!lost.driver.isBound());
    }
    {
        Fixture unknown;
        unknown.chip.conflict = 2;
        const auto hit = unknown.pio({PioOp::Conditional});
        CHECK(hit.transfer.status().is(Err::ConflictingReads));
        CHECK(hit.responded && hit.unfiltered && !hit.control && !unknown.chip.registers);
    }
    Fixture f(1, false, true);
    MemoryPlan plan{};
    CHECK(planMemory(f.q, plan).is(Err::PowerUnavailable)); // Unbudgeted peer.
    f.peer.bytes[549] = 0x80;
    f.peer.bytes[547] = f.peer.bytes[548] = 1;
    const auto first = f.pio({PioOp::Conditional});
    CHECK(first.transfer.status().ok() && first.responded && first.unfiltered && first.control == 8);
    f.bind(1);
    const auto second = f.pio({PioOp::Conditional});
    CHECK(second.transfer.status().ok() && second.responded && !second.unfiltered && second.control == 0x80);
    f.peer.bytes[548] = 0;
    CHECK(f.pio({PioOp::Conditional}).transfer.status().is(Err::NoDevice));
    CHECK(f.driver.isOnline());
    f.bind(0);
    CHECK(f.chip.bytes[549] == 8 && !f.chip.registers && !f.peer.registers && !f.chip.resets);
    CHECK(f.pio({PioOp::ClearPorl}).transfer.status().is(Err::Protected));
    CHECK(f.pio({PioOp::WriteControl, 3}).transfer.status().is(Err::Protected));
    CHECK(f.pio({PioOp::WriteMask, 2}).transfer.status().ok());
    CHECK(f.pio({PioOp::WritePolarity, 2}).transfer.status().ok());
    CHECK(f.chip.bytes[549] == 8);
    const auto cleared = f.pio({PioOp::ClearPorl}, 0, 0, true);
    CHECK(cleared.transfer.status().ok() && cleared.control == 0 && cleared.writtenRegister == 549);
    CHECK(f.pio({PioOp::WriteControl, 3}, 0, 0, true).transfer.status().ok());
    const auto settings = f.pio({PioOp::Settings});
    CHECK(settings.mask == 2 && settings.polarity == 2 && settings.control == 3);
    f.chip.ignoreRegister = true;
    const auto ignored = f.pio({PioOp::WriteMask, 1});
    CHECK(ignored.transfer.status().is(Err::VerifyMismatch) && ignored.effect == PioEffect::Possible);
    CHECK(!f.chip.pulses && !f.chip.outputs && !f.chip.resets);
}
#endif
} // namespace

int main() {
    registry();
#if ONEWIRE_EEPROM_PROFILE_DS28E04
    addresses();
    memory();
    edits();
    samples();
    outputs();
    conditional();
#endif
}
