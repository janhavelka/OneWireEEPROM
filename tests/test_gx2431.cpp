// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/OneWireEEPROM.h>
#include "FakeBus.h"
#include "TestLine.h"
#ifndef ONEWIRE_TEST_PACKED
#include "TestSession.h"
#endif
#include <cstdio>
#include <cstdlib>

bool rejectsOppositeGX2431(onewireeeprom::Bus&, onewireeeprom::Driver&,
                           onewireeeprom::BusConfig, onewireeeprom::Config);

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::test;

#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); std::exit(1); \
} } while (false)

constexpr auto id = ProfileId::Gx2431;
constexpr bool enabled = ONEWIRE_EEPROM_PROFILE_GX2431;
static_assert(static_cast<unsigned>(id) == 24);
static_assert(bool(clientSelection.optional & (1u << 16)) == enabled);
constexpr RomId rom{0x2d, 1, 2, 3, 4, 5, 6, 0x57};
constexpr Region data{RegionKind::Ordinary, {0, 128}};
constexpr Region controls{RegionKind::Control, {128, 8}};
using Row = std::array<std::uint8_t, 8>;

// V7.3 pp. 7-13, 19-20. Data bytes initially equal their addresses.
// Independent literals for a one-byte change at 23h, reflected A001
// from zero, complemented low byte first. No Copy responder.
struct Chip {
    Row admin{0, 0x55, 0xaa, 0xff, 0, 0xaa, 0xde, 0xad};
    std::array<std::uint8_t, 11> incoming{};
    std::array<std::uint8_t, 2> crc{0xf6, 0x41};
    std::array<std::uint8_t, 13> echo{32, 0, 7, 32, 33, 34, 0xa5, 36, 37, 38, 39, 0xd1, 0x16};
    std::array<unsigned, 12> starts{};
    unsigned reads{}, upset{}, stages{}, echoes{};

    static bool slot(void* context, unsigned at, bool released) {
        return static_cast<Chip*>(context)->step(at, released);
    }

    bool step(unsigned at, bool released) {
        if (!at) incoming.fill(0);
        const auto i = at / 8;
        const auto mask = 1u << (at % 8);
        const auto op = incoming[0];
        if (op == 0xf0 && i >= 3) {
            CHECK(i < 11 && released);
            const auto address = incoming[1] + i - 3;
            const auto value = address < 128 ? address : admin.at(address - 128);
            return ((value ^ (reads == upset && i == 10 ? 1u : 0u)) & mask) != 0;
        }
        if (op == 0x0f && i >= 11) {
            CHECK(stages && released);
            return (crc.at(i - 11) & mask) != 0;
        }
        if (op == 0xaa && i) {
            CHECK(stages && released);
            if (at == 111) ++echoes;
            return (echo.at(i - 1) & mask) != 0;
        }
        if (released) incoming.at(i) |= static_cast<std::uint8_t>(mask);
        if (at == 7) CHECK(incoming[0] == 0xf0 || incoming[0] == 0x0f || incoming[0] == 0xaa);
        if (op == 0xf0 && at == 23) {
            CHECK(!incoming[2] && incoming[1] <= 128 && !(incoming[1] % 8));
            starts.at(reads++) = incoming[1];
        }
        if (op == 0x0f && at == 87) {
            constexpr std::array<std::uint8_t, 11> frame{0x0f, 32, 0, 32, 33, 34, 0xa5, 36, 37, 38, 39};
            CHECK(incoming == frame);
            ++stages;
        }
        return released;
    }
};

struct Rig {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream, Power::Continuous};
    Trace& trace{bridge.trace};
    Transport port{bridge.port(0)};
    LineEnvelope line{searchLine(port)};
    LinePart member{id, 1, 2}; // Synthetic owner bound.
    LinePopulation population{&member, 1, 3300, 3300, 0, 70, 2000, 1000, 0, 0, true, true, true};
    Chip chip;
    Bus bus;
    ClaimSlot slot;
    Driver driver;
    MemoryRequest q{};
    MemoryGrant grant{};
    Row bytes{};
    std::array<std::uint8_t, 48> work{};
    ReadBuffer buffer{bytes.data(), bytes.size(), work.data(), work.size()};

    explicit Rig(unsigned mv = 3300) {
        population.minimumMv = population.maximumMv = mv;
        if (enabled) line.population = &population;
        port.envelope = &line;
        port.supply = CopySupply{2000, mv, mv, 0, 12507};
        port.callbackUs = 50000;
        auto& wire = bridge.wires[0];
        wire.devices[0] = {rom, true};
        wire.devices[0].context = &chip;
        wire.devices[0].selectedSlot = Chip::slot;
        wire.owner.exclusiveRom = rom;
        CHECK(bus.bind({port, &slot, 1, false, clientSelection}).ok());
        Config config{rom, {id, 19}, {7, id, mv, mv, 0, 70}, true, 3, clientSelection};
        CHECK(rejectsOppositeGX2431(bus, driver, {port, &slot, 1}, config));
        TransportBounds init{};
        CHECK(bus.estimateSearch(1, false, init).ok());
        const BusRequest request{bus.binding(), 1, {time.caller, init.jobUs}, init};
        for (auto identity : {Identity{}, Identity{id, 0}, Identity{ProfileId::Ds2431Automotive, 19}}) {
            auto uncertain = config;
            uncertain.identity = identity;
            uncertain.window.participant = identity.profile;
            CHECK(!driver.begin(bus, uncertain, request).status().ok());
            CHECK(!trace.total);
        }
        const auto status = driver.begin(bus, config, request).status();
        CHECK(status.is(enabled ? Err::Ok : Err::UnsupportedProfile));
        CHECK(trace.total == (enabled ? 69u : 0u) && !chip.reads && !chip.stages);
        trace.size = trace.total = 0;
        q = {{bus.binding(), port.line, 1, rom, config.identity, config.window, 27},
             MemoryOp::Read, data, {31, 2}};
        grant = {q.source, q.operation, data};
    }

    BusRequest job() const {
        MemoryPlan plan{};
        CHECK(planMemory(q, plan).ok());
        return {bus.binding(), 1, {time.caller, plan.bounds.jobUs}, plan.bounds};
    }

    ~Rig() {
        CHECK(!upstream.lease && !bridge.powered() && !bridge.armed());
        CHECK(driver.end().ok() && bus.end().ok());
    }
};

void timing(const Profile& p) {
    Rig f;
    auto e = f.line;
    e.population = nullptr;
    CHECK(fitsProfile(p, e));
    CHECK(p.requiresPopulation && p.sinkMa == 4 && !p.idleNa && p.startupUs == 2000);
    auto port = f.port;
    port.envelope = &e;
    Bus empty;
    ClaimSlot slot;
    CHECK(empty.bind({port, &slot, 1, false, clientSelection}).ok());
    Driver driver;
    CHECK(!driver.bind(empty, f.driver.getSettings().config).ok());
    CHECK(empty.end().ok());
    auto trial = e;
    trial.writeZero.minNs = 59999;
    CHECK(fitsProfile(*resolveProfile({ProfileId::Ds2431A2Plus, 19}, rom), trial));
    CHECK(!fitsProfile(p, trial));
    trial = e;
    trial.slot.minNs = 60000;
    CHECK(!fitsProfile(p, trial));
    trial.slot.minNs = trial.writeZero.maxNs + trial.riseNs + trial.recoveryNs;
    trial.slot.maxNs = 120000;
    CHECK(fitsProfile(p, trial));
    ++trial.slot.maxNs;
    CHECK(!fitsProfile(p, trial));
    trial = e;
    trial.readSample.maxNs = 15000;
    CHECK(!fitsProfile(p, trial));
    trial = e;
    trial.writeOne.minNs = 1000;
    CHECK(!fitsProfile(p, trial));
    trial.writeOne = {1001, 14999};
    CHECK(fitsProfile(p, trial));
    ++trial.writeOne.maxNs;
    CHECK(!fitsProfile(p, trial));
    trial = e;
    trial.resetLow.maxNs = 640001;
    CHECK(!fitsProfile(p, trial));
    CHECK(!fitsProfile(p, testLine(f.port))); // Single-drop short high.
    trial = e;
    trial.speed = WireSpeed::Overdrive;
    CHECK(!fitsProfile(p, trial));
    f.member.idleUa = 0;
    CHECK(!f.line.valid());
    f.member.idleUa = 2;
    f.population.pullupOhm = 725; // 2.9 V / 4 mA
    CHECK(f.line.valid());
    --f.population.pullupOhm;
    CHECK(!f.line.valid());
    CHECK(!f.trace.total);
}

void reads(Rig& f) {
    f.grant.allowed.physical = {31, 2};
    CHECK(f.driver.read(f.job(), f.q, f.grant, f.buffer).status().is(Err::Protected));
    f.grant.allowed = data;
    f.q.span = {127, 2};
    CHECK(f.driver.read({}, f.q, f.grant, f.buffer).status().is(Err::OutOfRange));
    CHECK(!f.trace.total);
    f.q.span = {31, 2};
    const auto read = [&] { return f.driver.read(f.job(), f.q, f.grant, f.buffer); };
    const auto pair = read();
    CHECK(pair.status().ok() && pair.acquisitions == 4 && pair.result.transfer.rxBytes == 32);
    CHECK(pair.integrity == ReadIntegrity::Corroborated && pair.result.validPrefix == 2);
    CHECK(f.bytes[0] == 31 && f.bytes[1] == 32);
    CHECK(f.chip.starts[0] == 24 && f.chip.starts[1] == 24 && f.chip.starts[2] == 32 && f.chip.starts[3] == 32);
    f.chip.upset = 8; // Second observation of a neighbor in the second row.
    const auto conflict = read();
    CHECK(conflict.status().is(Err::ConflictingReads) && conflict.result.validPrefix == 1);
}

void registers() {
    Rig f;
    f.q.operation = f.grant.operation = MemoryOp::ReadControls;
    f.q.region = f.grant.allowed = controls;
    f.q.span = {0, 8};
    const auto inspect = [&] { return f.driver.readControls(f.job(), f.q, f.grant, f.bytes); };
    const auto good = inspect();
    CHECK(good.status().ok() && good.raw == f.chip.admin && good.read.acquisitions == 2);
    CHECK(good.pages[0] == Protection::Open && good.pages[1] == Protection::Protected);
    CHECK(good.pages[2] == Protection::Emulated && !good.copyLocked && !good.refreshPossible(1));
    CHECK(good.field == UserField::ManufacturerId && !good.userWritable && !good.editStatus.ok());
    f.chip.admin[5] = 0x55;
    f.chip.admin[6] = 0xaa;
    for (auto last : {0x55, 0xaa, 0x54}) {
        f.chip.admin[7] = static_cast<std::uint8_t>(last);
        const auto users = inspect();
        CHECK(users.status().ok() && !users.copyLocked && users.field == UserField::UserBytes);
        CHECK(users.userWritable == (last == 0x54));
    }
    f.chip.admin[4] = 0x55;
    const auto locked = inspect();
    CHECK(locked.status().ok() && locked.copyLocked && !locked.userWritable && locked.field == UserField::UserBytes);
    f.chip.upset = 12;
    const auto bad = inspect();
    CHECK(bad.status().is(Err::ConflictingReads) && !bad.read.result.validPrefix && bad.field == UserField::Unknown);
    CHECK(!f.chip.stages && f.chip.reads == 12);
}

void refusals(unsigned mv) {
    Rig f(mv);
    f.q.operation = f.grant.operation = MemoryOp::Edit;
    f.q.span = {35, 1};
    f.grant.additional = controls;
    f.grant.copies = 1;
    UnitResult unit{};
    MemoryStorage storage{f.bytes.data(), 1, f.work.data(), f.work.size(), &unit, 1};
    // Even an identical protected row and a plausible AA cannot authorize refresh.
    f.chip.echo[2] = 0x87;
    f.chip.echo[11] = 0xb0;
    f.chip.echo[12] = 0xd0;
    f.bytes[0] = 35;
    for (auto mode : {0x55, 0, 0xaa}) {
        f.chip.admin[1] = static_cast<std::uint8_t>(mode);
        ControlCheck history{f.q.source, f.driver.getSettings().generation, f.chip.admin, data.physical};
        const auto denied = f.driver.write({}, f.q, f.grant, history, storage);
        CHECK(denied.status().is(Err::UnsupportedProfile) && !denied.wear());
        CHECK(denied.risk && denied.risk->offset == 32 && denied.risk->length == 8);
    }
    f.q.operation = f.grant.operation = MemoryOp::LockCopies;
    f.q.region = f.grant.allowed = controls;
    f.q.span = {4, 1};
    ProtectionPermit permit;
    permit.grant = f.grant;
    permit.expected = f.chip.admin;
    permit.authorized = true;
    const auto lock = f.driver.permanentlyLockCopies({}, {f.q, 0x55, 1, true}, permit, {});
    CHECK(lock.write.status().is(Err::UnsupportedProfile) && !lock.refreshPages);
    CHECK(!f.trace.total && !f.chip.reads && !f.chip.stages && !f.bridge.armed());
}

// V7.3 p. 22. Synthetic timing calculation only, no fast transport.
void overdriveRecovery() {
    constexpr ParticipantTiming fast{
        24, {2500, 5500, 400, 300, 2200, 218150, 398150}, 5000, 0, 0, false,
        {2000, 6000}, {8000, 24000}, {7000, 15500}, {1000, 2000}, {1000, 2000},
        2000, 8000, {{{2500, 5500, 5000, UINT32_MAX, {48000, 80000}, {6000, 10000}}}}, 1};
    ReviewedLine review{};
    review.electrical = {3300, 3300, 400, 1000, 1000, 298150, 298150};
    review.beforeResetNs = 5000;
    LineEnvelope e{};
    e.speed = WireSpeed::Overdrive;
    e.riseNs = 100;
    e.resetLow = {49000, 50000};
    e.resetHighNs = 48000;
    e.presenceSample = {8000, 8500};
    e.slot = {13000, 13000};
    e.writeZero = {7000, 7500};
    e.writeOne = e.readLow = {1000, 1200};
    e.readSample = {1500, 1800};
    e.recoveryNs = 5000;
    CHECK(accepts(fast, review, e));
    --e.recoveryNs;
    CHECK(!accepts(fast, review, e));
}

#if ONEWIRE_EEPROM_PROFILE_GX2431 && !defined(ONEWIRE_TEST_PACKED)
void syntheticStaging(const Profile& p) {
    // Exercise only the private transport fixture. Stop at returned
    // authorization fields, never request a power interval or send 55h.
    for (unsigned fault = 0; fault <= 5; ++fault) {
        Rig f;
        f.chip.admin[1] = 0;
        f.q.span = {32, 8};
        CHECK(f.driver.read(f.job(), f.q, f.grant, f.buffer).status().ok());
        Row intended{};
        constexpr std::uint8_t change = 0xa5;
        CHECK(!mergeUnit(f.bytes.data(), {{32, 8}, 8, {35, 1}}, &change, intended.data()));
        auto& echo = f.chip.echo;
        switch (fault) {
        case 1: f.chip.crc[0] ^= 1; break;
        case 2: echo[12] ^= 1; break;
        case 3: echo[2] = 0x87; echo[11] = 0xb0; echo[12] = 0xd0; break; // AA
        case 4: echo[2] = 0x27; echo[11] = 0x48; echo[12] = 0xd7; break; // PF
        case 5: echo[0] = 40; echo[11] = 0xfb; echo[12] = 0x76; break;
        }
        BusTest session;
        TransportPlan wire{};
        wire.commands = 100;
        TransportBounds cost{};
        CHECK(estimate(f.port, wire, cost).ok());
        CHECK(session.openSession(f.bus, {f.bus.binding(), 1, {f.time.caller, cost.jobUs}, cost},
                                  wire, rom, f.driver.getSettings().generation).ok());
        StagedRow staged{};
        std::size_t accepted{};
        const auto status = session.stageUnit(p, rom, {32, 8}, intended.data(), staged, accepted);
        CHECK(status.is(!fault ? Err::Ok : fault <= 2 ? Err::Crc : Err::Protocol));
        CHECK(f.chip.stages == 1 && accepted == 8);
        Selection selection{};
        std::array<std::uint8_t, 3> fields{};
        CHECK(session.takeStagedRow(staged, {32, 8}, selection, fields).ok() == !fault);
        if (!fault) {
            CHECK(f.chip.echoes == 1 && fields[0] == 32 && !fields[1] && fields[2] == 7);
            CHECK(!session.takeStagedRow(staged, {32, 8}, selection, fields).ok());
        }
        session.finishSession(status);
    }
}
#endif
} // namespace

int main() {
    overdriveRecovery();
    Rig f;
    const auto* p = resolveProfile({id, 19}, rom);
    CHECK(bool(p) == enabled);
    if (!p) {
        CHECK(f.driver.read({}, f.q, f.grant, f.buffer).status().is(Err::UnsupportedProfile));
        CHECK(!f.trace.total);
        return 0;
    }
    CHECK(p->manufacturer == Manufacturer::Gxcas && p->documentRevision == 73);
    CHECK(p->minimumMv == 2500 && p->maximumMv == 5500 && p->minimumC == -55 && p->maximumC == 125);
    CHECK(p->capacity == 128 && p->pageBytes == 32 && p->unitBytes == 8 && p->controls && p->pairedReads);
    CHECK(!p->copy && p->commands.origin == CopyOrigin::None && !p->writeImplemented);
    CHECK(p->commands.memoryCrc == FrameCrc::None && p->commands.scratchpadCrc == FrameCrc::Inverted16);
    CHECK(!scratchpadFrame(*p, {32, 7}) && !scratchpadFrame(*p, {33, 8}));
    const auto frame = scratchpadFrame(*p, {120, 8});
    CHECK(frame && frame->fullUnit && frame->endingOffset == 7 && frame->writeCrc == FrameCrc::Inverted16);
    for (auto op : {MemoryOp::Edit, MemoryOp::Prepare, MemoryOp::Activate, MemoryOp::ProtectPage,
                    MemoryOp::LockCopies, MemoryOp::EditEmulated, MemoryOp::EditUser, MemoryOp::Recover})
        CHECK(!supportsOperation(*p, op));
    auto fabricated = *p;
    fabricated.documentRevision = 74;
    fabricated.commands.origin = CopyOrigin::LastEsRisePlusReh;
    fabricated.copy = CopyRequirement{800, 2800, 5250, 0, 10000};
    fabricated.writeImplemented = true;
    CHECK(!knownProfile(fabricated) && !supportsOperation(fabricated, MemoryOp::Edit));
    CHECK(!supportsOperation(fabricated, MemoryOp::Read));
    timing(*p);
    reads(f);
    registers();
    refusals(2700);
    refusals(3300);
#if ONEWIRE_EEPROM_PROFILE_GX2431 && !defined(ONEWIRE_TEST_PACKED)
    syntheticStaging(*p);
#endif
}
