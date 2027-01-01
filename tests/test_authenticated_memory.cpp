// SPDX-License-Identifier: MIT
#include "Ds2431Fixture.h"

using MismatchCheck = bool(onewireeeprom::Bus&, onewireeeprom::Driver&,
                           onewireeeprom::BusConfig, onewireeeprom::Config);
MismatchCheck rejectsOppositeDS28E54, rejectsOppositeDS2432;

namespace {
constexpr auto legacy = ProfileId::Ds28e54;
constexpr auto romOnly = ProfileId::Ds2432;
constexpr RomId serial{0x33, 1, 2, 3, 4, 5, 6, 0xd3};
static_assert(static_cast<unsigned>(legacy) == 22 && static_cast<unsigned>(romOnly) == 23);

// Rev 2 Tables 3, 9 and 13. Keep two frozen controls and two other
// page codes intact. Inverted CRCs cover 0F 80 00 and AA 80 00 07
// respectively, each followed by the same full configuration row.
constexpr CopyReply users{{{0xd3, 0x47}, {128, 0, 7, 0x55, 0xaa, 0x42, 0, 0xff, 0x55, 0xa5, 0x5a, 0xf0, 0x90}},
                           {0x55, 0xaa, 0x42, 0, 0xff, 0x55, 0xa5, 0x5a}};

// Rev 2 Tables 10, 12, 14 and 16. The shared fixture's literal row
// vectors have the same TA1, TA2, E/S and inverted low-first CRCs.
// Accept only these exact frames. Any other function fails the test.
struct Chip {
    std::array<std::uint8_t, 128> bytes{};
    Row admin{open};
    std::array<std::uint8_t, 11> incoming{};
    const CopyReply* staged{};
    unsigned reads{}, stages{}, echoes{}, copies{};

    Chip() {
        for (unsigned i = 0; i < bytes.size(); ++i) bytes[i] = original[i % 8];
    }

    static bool slot(void* context, unsigned at, bool released) {
        return static_cast<Chip*>(context)->step(at, released);
    }

    bool step(unsigned at, bool released) {
        if (!at) incoming.fill(0);
        const auto i = at / 8;
        const auto mask = 1u << (at % 8);
        const auto op = incoming[0];
        const auto address = incoming[1];
        if (i && op == 0xaa) {
            CHECK(staged && i <= 13 && released);
            if (at == 111) ++echoes;
            return staged && i <= 13 && (staged->scratchpad.readFrame[i - 1] & mask);
        }
        if (i >= 3 && op == 0xf0) {
            CHECK(i < 11 && released);
            if (i >= 11) return false;
            const auto value = address == 128 ? admin[i - 3] : bytes.at(address + i - 3);
            return (value & mask) != 0;
        }
        if (i >= 11 && op == 0x0f) {
            CHECK(staged && i < 13 && released);
            return staged && i < 13 && (staged->scratchpad.writeCrc[i - 11] & mask);
        }
        if (i >= 4 && op == 0x55) {
            CHECK(i == 4 && released && copies);
            return (0xaa & mask) != 0;
        }
        if (released) incoming.at(i) |= static_cast<std::uint8_t>(mask);
        if (at == 7) CHECK(incoming[0] == 0xf0 || incoming[0] == 0x0f ||
                           incoming[0] == 0xaa || incoming[0] == 0x55);
        if (at == 23) {
            CHECK(!incoming[2] && address % 8 == 0);
            if (op == 0xf0) {
                CHECK(address <= 128);
                ++reads;
                staged = nullptr;
            } else CHECK(address == 24 || address == 32 || address == 128);
        }
        if (op == 0x0f && at == 87) {
            ++stages;
            staged = address == 128 ? &users : address == 24 ? &left : incoming[3] == 0x6b ? &right : &edit;
            CHECK(std::equal(staged->stored.begin(), staged->stored.end(), incoming.begin() + 3));
        }
        if (op == 0x55 && at == 31) {
            CHECK(staged && echoes == stages && incoming[3] == 7 &&
                  staged->scratchpad.readFrame[0] == address);
            if (staged && address <= 120)
                std::copy(staged->stored.begin(), staged->stored.end(), bytes.begin() + address);
            if (staged && address == 128) admin = staged->stored;
            ++copies;
            staged = nullptr;
        }
        return released;
    }
};

struct Rig {
    Time time;
    Upstream upstream;
    FakeBus bridge;
    Wire& wire{bridge.wires[0]};
    Trace& trace{bridge.trace};
    Transport port{bridge.port(0)};
    CopyCircuit circuit{syntheticCircuit(port.line)};
    LineEnvelope line{searchLine(port)};
    LinePart member{};
    LinePopulation population{&member, 1, 2800, 5250, -40, 85, 2000, 300, 0, 0, true, true, true};
    Chip chip;
    Bus bus;
    ClaimSlot slot;
    Driver driver;
    Config config{};
    MemoryRequest q{};
    MemoryGrant grant{};
    ControlCheck history{};
    Row payload{0xa5};
    std::array<std::uint8_t, 45> work{};
    UnitResult records[2]{};
    MemoryStorage storage{payload.data(), payload.size(), work.data(), work.size(), records, 2};

    explicit Rig(ProfileId id, bool enabled, unsigned load = 1200, unsigned hold = 10001,
                 Power supply = Power::Continuous) : bridge(time, upstream, supply) {
        const auto rom = id == romOnly ? serial : target;
        line.slot = {86000, 86000};
        member = {id, 1};
        if (enabled) line.population = &population;
        if (id == romOnly) {
            member.idleUa = 8; // Synthetic owner upper bound.
            population.pullupOhm = 1500;
            circuit.pullupMilliOhm = 1500000;
        }
        circuit.switched = port.switched;
        circuit.sourceUa = load;
        circuit.edge = {500, 1000};
        circuit.releaseUs = 10006;
        port.envelope = &line;
        port.circuit = &circuit;
        port.supply = CopySupply{load, 2800, 5250, port.switched ? 5u : 0u, hold};
        port.callbackUs = 50000;
        wire.devices[0] = {rom, true};
        wire.devices[0].context = &chip;
        wire.devices[0].selectedSlot = Chip::slot;
        wire.owner.exclusiveRom = rom;
        CHECK(bus.bind({port, &slot, 1, false, clientSelection}).ok());
        config = {rom, {id, 19}, {7, id, 2800, 5250, -40, 85}, true, 3, clientSelection};
        CHECK(rejectsOppositeDS28E54(bus, driver, {port, &slot, 1}, config));
        CHECK(rejectsOppositeDS2432(bus, driver, {port, &slot, 1}, config));
        CHECK(!trace.total);
        TransportBounds init{};
        CHECK(bus.estimateSearch(1, false, init).ok());
        const auto start = driver.begin(bus, config, {bus.binding(), 1, {time.caller, init.jobUs}, init});
        CHECK(start.status().is(enabled ? Err::Ok : Err::UnsupportedProfile));
        CHECK(trace.total == (enabled ? 69u : 0u));
        CHECK(!chip.reads && !chip.stages);
        trace.size = trace.total = 0;
        q = {{bus.binding(), port.line, 1, rom, config.identity, config.window, 27},
             MemoryOp::Edit, data, {39, 1}};
        grant = {q.source, q.operation, data, controls, 2};
        history = {q.source, driver.getSettings().generation, open, data.physical};
    }

    BusRequest job() const {
        MemoryPlan plan{};
        CHECK(planMemory(q, plan).ok());
        return {bus.binding(), 1, {time.caller, plan.bounds.jobUs}, plan.bounds};
    }

    WriteResult write() { return driver.write(job(), q, grant, history, storage); }
    ReadBuffer buffer() { return {payload.data(), payload.size(), work.data(), work.size()}; }

    ~Rig() {
        CHECK(!upstream.lease && !bridge.powered());
        if (port.master(port.context).assist == Assist::Uncertain) CHECK(!bus.end().ok());
        else CHECK(driver.end().ok() && bus.end().ok());
    }
};

void selection(ProfileId id, bool enabled, unsigned bit) {
    Rig f(id, enabled);
    CHECK(bool(clientSelection.optional & (1u << bit)) == enabled);
    const auto* p = resolveProfile(f.config.identity, f.config.rom);
    CHECK(bool(p) == enabled);
    CHECK(!resolveProfile({id, 0}, f.config.rom));
    CHECK(!resolveProfile({id, 19}, id == legacy ? serial : target));
    if (p && id == legacy) {
        CHECK(p->copy && p->copy->loadUa == 1200 && p->copy->floorMv == 1710 &&
              p->copy->holdUs == 10000 && !p->copy->offsetUs);
        CHECK(p->startupUs == 2000 && p->pairedReads);
        CHECK(!supportsOperation(*p, MemoryOp::ProtectPage));
        CHECK(supportsOperation(*p, MemoryOp::EditUser));
        CHECK(!p->pageProvisioning);
        CHECK(p->commands.scratchpadCrc == FrameCrc::Inverted16 && p->commands.fixedZeroMask == 0x58);
        CHECK(scratchpadFrame(*p, {120, 8}) && !scratchpadFrame(*p, {120, 7}));
        CHECK(!scratchpadFrame(*p, {128, 8}));
        auto line = f.line;
        line.population = nullptr; // Isolate the waveform check from the population check.
        line.slot.minNs = 85470;
        CHECK(line.valid() && !fitsProfile(*p, line) && fitsProfile(*resolveProfile({a2, 1}, target), line));
        line.slot.minNs++;
        CHECK(fitsProfile(*p, line));
        line.startupUs = 1999;
        CHECK(!fitsProfile(*p, line));
        return;
    }
    if (p) {
        CHECK(p->family == 0x33 && !p->copy && !scratchpadFrame(*p, {0, 8}));
        // Refusing a lock must not report refresh rights on a ROM-only part.
        f.q.operation = f.grant.operation = MemoryOp::LockCopies;
        ProtectionPermit permit;
        permit.grant = f.grant;
        permit.expected[0] = 0x55;
        const auto lock = f.driver.permanentlyLockCopies({}, {f.q, 0x55, 1, true}, permit, {});
        CHECK(lock.write.status().is(Err::UnsupportedProfile) && !lock.refreshPages);
        for (unsigned i = 0; i <= 255; ++i) CHECK(!supportsOperation(*p, static_cast<MemoryOp>(i)));
    }
    for (auto op : {MemoryOp::Read, MemoryOp::Corroborate, MemoryOp::ReadControls, MemoryOp::Edit}) {
        f.q.operation = f.grant.operation = op;
        f.q.region = f.grant.allowed = op == MemoryOp::ReadControls ? controls : data;
        f.q.span = {0, 8};
        MemoryPlan plan{};
        CHECK(planMemory(f.q, plan).is(Err::UnsupportedProfile));
        if (op == MemoryOp::Edit)
            CHECK(f.driver.write({}, f.q, f.grant, f.storage).status().is(Err::UnsupportedProfile));
        else if (op == MemoryOp::ReadControls)
            CHECK(f.driver.readControls({}, f.q, f.grant, f.payload).status().is(Err::UnsupportedProfile));
        else CHECK(f.driver.read({}, f.q, f.grant, f.buffer()).status().is(Err::UnsupportedProfile));
    }
    CHECK(!f.trace.total && !f.chip.reads && !f.chip.stages && !f.chip.copies);
}

#if ONEWIRE_EEPROM_PROFILE_DS28E54
void reads() {
    for (auto op : {MemoryOp::Read, MemoryOp::Corroborate}) {
        Rig f(legacy, true);
        f.q.operation = f.grant.operation = op;
        f.q.span = {127, 2};
        CHECK(f.driver.read({}, f.q, f.grant, f.buffer()).status().is(Err::OutOfRange));
        f.q.span = {127, SIZE_MAX};
        CHECK(f.driver.read({}, f.q, f.grant, f.buffer()).status().is(Err::OutOfRange));
        f.q.span = {127, 1};
        f.grant.allowed.physical = {127, 1};
        CHECK(f.driver.read(f.job(), f.q, f.grant, f.buffer()).status().is(Err::Protected));
        f.grant.allowed = data;
        CHECK(f.driver.read(f.job(), f.q, f.grant, {f.payload.data(), 1}).status().is(Err::BufferTooSmall));
        CHECK(!f.trace.total);
        const auto end = f.driver.read(f.job(), f.q, f.grant, f.buffer());
        CHECK(end.status().ok() && end.integrity == ReadIntegrity::Corroborated && f.payload[0] == 7);
        CHECK(end.extent.offset == 120 && end.extent.length == 8 && end.acquisitions == 2);
        CHECK(end.result.transfer.rxBytes == 16 && end.result.validPrefix == 1);
        for (auto i : {70u, 206u}) {
            const auto& header = f.trace.events[i];
            CHECK(header.data[0] == 0xf0 && header.data[1] == 120 && !header.data[2]);
            CHECK(f.trace.events[i + 1].transferred == 8);
        }
        f.q.span = {31, 2};
        MemoryPlan plan{};
        CHECK(planMemory(f.q, plan).ok() && plan.workspaceBytes == 16 && plan.acquisitions == 4);
        const auto cross = f.driver.read(f.job(), f.q, f.grant, f.buffer());
        CHECK(cross.status().ok() && cross.result.transfer.rxBytes == 32 && cross.extent.length == 16);
        CHECK(f.payload[0] == 7 && !f.payload[1]);
        f.bridge.faults[0] = {f.trace.total + 71 + acquisition, Fault::Flip, 0};
        const auto bad = f.driver.read(f.job(), f.q, f.grant, f.buffer());
        CHECK(bad.status().is(Err::ConflictingReads) && !bad.result.validPrefix && f.chip.reads == 8);
    }
    Rig f(legacy, true);
    f.q.operation = f.grant.operation = MemoryOp::ReadControls;
    f.q.region = f.grant.allowed = controls;
    f.q.span = {0, 8};
    const auto row = f.driver.readControls(f.job(), f.q, f.grant, f.payload, &f.history);
    CHECK(row.status().ok() && row.raw == open && row.editStatus.ok() && f.chip.reads == 2);
    f.chip.admin[0] = 0x55;
    const auto protectedRow = f.driver.readControls(f.job(), f.q, f.grant, f.payload);
    CHECK(protectedRow.status().ok() && protectedRow.pages[0] == Protection::Protected);
    CHECK(!protectedRow.copyLocked && !protectedRow.refreshPossible(0));
    const auto before = f.trace.total;
    f.q.operation = f.grant.operation = MemoryOp::LockCopies;
    f.q.span = {4, 1};
    ProtectionPermit permit;
    permit.grant = f.grant;
    permit.expected = protectedRow.raw;
    permit.authorized = true;
    const auto locked = f.driver.permanentlyLockCopies({}, {f.q, 0x55, 1, true}, permit, {});
    CHECK(locked.write.status().is(Err::UnsupportedProfile) && !locked.refreshPages);
    CHECK(f.trace.total == before && !f.chip.stages);
}

void refusals() {
    Rig f(legacy, true);
    const auto& p = *resolveProfile(f.config.identity, target);
    f.grant.allowed.physical = {39, 1};
    const auto denied = f.write();
    CHECK(denied.status().is(Err::Protected) && denied.risk && denied.risk->offset == 32 && denied.risk->length == 8);
    f.grant.allowed = data;
    f.grant.additional.reset();
    CHECK(f.write().status().is(Err::Protected));
    f.grant.additional = controls;
    ++f.history.generation;
    CHECK(f.write().status().is(Err::StaleBinding));
    --f.history.generation;
    f.grant.source.identity.profile = a2;
    CHECK(f.write().status().is(Err::StaleBinding));
    f.grant.source = f.q.source;
    ++f.grant.source.connection;
    CHECK(f.write().status().is(Err::StaleBinding));
    f.grant.source = f.q.source;
    f.q.span = {127, 2};
    CHECK(f.driver.write({}, f.q, f.grant, f.history, f.storage).status().is(Err::OutOfRange));
    for (auto op : {MemoryOp::Prepare, MemoryOp::Activate, MemoryOp::ProtectPage, MemoryOp::LockCopies,
                    MemoryOp::EditEmulated, MemoryOp::Recover, MemoryOp::ProtectBlock,
                    MemoryOp::CopyAndLock, static_cast<MemoryOp>(255)}) {
        CHECK(!supportsOperation(p, op));
        f.q.operation = f.grant.operation = op;
        f.q.span = {0, 1};
        CHECK(!checkGrant(f.q, f.grant).ok());
    }
    f.q.operation = f.grant.operation = MemoryOp::ProtectPage;
    f.q.region = f.grant.allowed = controls;
    ProtectionPermit permit;
    permit.grant = f.grant;
    permit.authorized = true;
    CHECK(f.driver.permanentlyProtectPage({}, {f.q, true}, permit, {}).write.status().is(Err::UnsupportedProfile));
    for (auto address : {0x8eu, 0xa0u, 0x140u}) {
        f.q.operation = f.grant.operation = MemoryOp::Read;
        f.q.region = f.grant.allowed = {RegionKind::Ordinary, {address, 1}};
        CHECK(f.driver.read({}, f.q, f.grant, f.buffer()).status().is(Err::OutOfRange));
        f.q.operation = f.grant.operation = MemoryOp::ReadControls;
        f.q.region = f.grant.allowed = {RegionKind::Control, {address, 8}};
        CHECK(f.driver.readControls({}, f.q, f.grant, f.payload).status().is(Err::OutOfRange));
        f.q.source.identity.profile = ProfileId::Unknown;
        CHECK(f.driver.readControls({}, f.q, f.grant, f.payload).status().is(Err::UnsupportedProfile));
        f.q.source = f.grant.source;
    }
    CHECK(!f.trace.total && !f.chip.reads && !f.chip.copies);
}

struct UserEdit : Rig {
    ProtectionPermit permit;

    explicit UserEdit(Range span = {6, 2}) : Rig(legacy, true) {
        q.operation = MemoryOp::EditUser;
        q.region = controls;
        q.span = span;
        permit.grant = {q.source, q.operation, controls, {}, 1};
        permit.generation = history.generation;
        permit.authorized = true;
        chip.admin = users.stored;
        for (std::size_t i = 0; i < span.length; ++i) {
            payload[i] = chip.admin[span.offset + i];
            chip.admin[span.offset + i] ^= 0xff;
        }
        permit.expected = chip.admin;
        storage = {payload.data(), span.length, work.data(), 29, records, 1};
        trace.skip = 2 + 2 * acquisition;
    }

    ProtectionResult run() { return driver.editUserBytes(job(), q, permit, storage); }
};

void userBytes() {
    for (auto span : {Range{6, 1}, Range{7, 1}, Range{6, 2}}) {
        UserEdit f(span);
        MemoryPlan plan{};
        CHECK(planMemory(f.q, plan).ok() && plan.workspaceBytes == 29 && plan.records == 1 &&
              plan.acquisitions == 4 && plan.copies == 1 && !plan.additional);
        const auto result = f.run();
        const auto& w = result.write;
        CHECK(w.status().ok() && result.outcome == ProtectionOutcome::Verified && w.verified == span.length);
        CHECK(w.request.offset == 128 + span.offset && w.risk && w.risk->offset == 128 && w.risk->length == 8);
        CHECK(f.records[0].attempt == AttemptKind::UserBytes && w.confirmedCopies == 1);
        CHECK(f.chip.reads == 4 && f.chip.copies == 1 && f.chip.admin == users.stored);
        const auto end = f.trace.total;
        CHECK(f.run().write.status().is(Err::Protected) && f.trace.total == end);
    }
    UserEdit equal;
    equal.chip.admin = equal.permit.expected = users.stored;
    const auto skip = equal.run();
    CHECK(skip.outcome == ProtectionOutcome::AlreadyApplied && skip.write.status().ok());
    CHECK(equal.chip.reads == 2 && !equal.chip.stages && !skip.write.wear());
}

void userRefusals() {
    UserEdit f;
    MemoryPlan plan{};
    for (auto span : {Range{4, 1}, Range{5, 2}, Range{6, 0}, Range{7, 2}})
        CHECK(!planMemory({f.q.source, MemoryOp::EditUser, controls, span}, plan).ok());
    CHECK(!planMemory({f.q.source, MemoryOp::Edit, controls, {6, 1}}, plan).ok());
    CHECK(!f.driver.write(f.job(), f.q, f.permit.grant, f.history, f.storage).status().ok());
    CHECK(!f.trace.total);
    for (unsigned i = 0; i < 9; ++i) {
        UserEdit g;
        auto& p = g.permit;
        switch (i) {
        case 0: p.authorized = false; break;
        case 1: ++p.generation; break;
        case 2: ++p.grant.source.connection; break;
        case 3: p.grant.operation = MemoryOp::Edit; break;
        case 4: p.grant.allowed.physical = {134, 2}; break;
        case 5: p.grant.copies = 0; break;
        case 6: ++p.grant.copies; break;
        case 7: p.grant.additional = data; break;
        case 8: --g.storage.workspaceBytes; break;
        }
        CHECK(!g.run().write.status().ok() && !g.trace.total);
    }
    for (unsigned i = 0; i < 6; ++i) {
        UserEdit g;
        if (i < 2) g.chip.admin[4] = i == 0 ? 0x55 : 0xaa;
        if (i == 2 || i == 3) g.chip.admin[5] = i == 2 ? 0xaa : 0xff;
        g.permit.expected = g.chip.admin;
        if (i == 4) g.permit.expected[2] ^= 1;
        if (i == 5) g.bridge.faults[0] = {2 + acquisition + 69, Fault::Flip, 0};
        const auto w = g.run().write;
        CHECK(w.status().is(i < 4 ? Err::Protected : i == 4 ? Err::StalePreimage : Err::ConflictingReads));
        CHECK(!w.wear() && !g.chip.stages && g.chip.reads == 2);
    }
}

void userInterruptions() {
    for (auto event : {finalBit, completion, second, first}) {
        UserEdit f;
        const auto fault = event == finalBit ? Fault::LostTrigger : event == completion ? Fault::Fail : Fault::Flip;
        f.bridge.faults[0] = {f.trace.skip + event, fault, 0};
        // A consistent but changed neighboring control must fail verification too.
        if (event == first) f.bridge.faults[1] = {f.trace.skip + second, Fault::Flip, 0};
        const auto result = f.run();
        const auto& w = result.write;
        CHECK(!w.status().ok() && !w.verified && w.wear() == 1 && f.chip.copies == 1);
        if (event == first) {
            CHECK(w.status().is(Err::VerifyMismatch) && result.outcome == ProtectionOutcome::Mismatch);
        } else {
            CHECK(result.outcome == ProtectionOutcome::Indeterminate);
            CHECK(w.uncertain && w.uncertain->offset == 128 && w.uncertain->length == 8);
            if (event == second) CHECK(w.status().is(Err::ConflictingReads));
        }
    }
}

void power() {
    for (bool shortTime : {false, true}) {
        Rig f(legacy, true, shortTime ? 1200 : 1199, shortTime ? 10000 : 10001);
        const auto w = f.driver.write({}, f.q, f.grant, f.history, f.storage);
        CHECK(w.status().is(Err::PowerUnavailable) && !w.wear() && !f.trace.total);
    }
    // Switched power has no documented handoff limit, even with ample current.
    Rig switched(legacy, true, 3500, 10010, Power::ExternalCutoff);
    MemoryPlan plan{};
    CHECK(planMemory(switched.q, plan).is(Err::PowerUnavailable) && !switched.trace.total);
}

void programming() {
    Rig f(legacy, true);
    MemoryPlan plan{};
    CHECK(planMemory(f.q, plan).ok() && plan.acquisitions == 6 && plan.workspaceBytes == 37);
    CHECK(plan.copy && plan.copy->loadUa == 1200 && plan.copy->floorMv == 2800);
    CHECK(plan.additional && plan.additional->physical.offset == 128 && plan.additional->physical.length == 8);
    f.trace.skip = 2 + 4 * acquisition;
    const auto w = f.write();
    CHECK(w.status().ok() && w.verified == 1 && w.confirmedCopies == 1 && !w.uncertain);
    CHECK(f.chip.reads == 6 && f.chip.copies == 1 && f.chip.bytes[39] == 0xa5 && f.chip.bytes[38] == 6);
    CHECK(f.trace.events[arm].duration == 10001 && f.trace.events[completion].data[0] == 0xaa);
    CHECK(f.trace.events[completion].start >= f.bridge.safeAt());
    const auto before = f.trace.total;
    CHECK(f.driver.update(f.job(), f.q, f.grant, f.storage).status().is(Err::UnsupportedProfile));
    CHECK(f.trace.total == before);
    CHECK(f.driver.update(f.job(), f.q, f.grant, f.storage, &f.history).verified == 1);
    const auto skip = f.write();
    CHECK(skip.status().ok() && skip.skipped == 1 && !skip.wear() && f.chip.copies == 1);
    for (auto state : {0x55u, 0xaau, 0xffu}) {
        Rig g(legacy, true);
        g.q.span = {31, 2};
        g.payload = {0x9a, 0x6b};
        g.chip.admin[1] = g.history.expected[1] = static_cast<std::uint8_t>(state);
        const auto cross = g.write();
        CHECK(cross.risk && cross.risk->offset == 24 && cross.risk->length == 16);
        if (state == 0xff) CHECK(cross.status().ok() && cross.verified == 2 && g.chip.copies == 2);
        else CHECK(cross.status().is(Err::Protected) && !g.chip.stages && !cross.wear());
    }
}

void faults() {
    for (auto cause : {Fault::Flip, Fault::LostTrigger, Fault::Fail, Fault::Replace}) {
        Rig f(legacy, true);
        f.trace.skip = 2 + 4 * acquisition;
        const auto event = cause == Fault::Flip ? 76u : cause == Fault::LostTrigger ? finalBit :
                           cause == Fault::Fail ? completion : second;
        f.bridge.faults[0] = {f.trace.skip + event, cause};
        if (cause == Fault::LostTrigger) f.bridge.faults[1] = {f.trace.skip + release, Fault::LostRelease};
        const auto w = f.write();
        CHECK(!w.status().ok() && !w.verified && f.chip.stages == 1);
        if (cause == Fault::Flip) {
            CHECK(w.status().is(Err::Crc) && !w.wear() && !f.chip.copies);
            continue;
        }
        CHECK(w.wear() == 1 && f.chip.copies == 1 && w.uncertain && w.uncertain->offset == 32 &&
              w.uncertain->length == 8 && f.chip.bytes[39] == 0xa5);
        if (cause == Fault::LostTrigger) {
            CHECK(w.transfer.primary.is(Err::Transport) && w.transfer.cleanup && !w.transfer.cleanup->ok());
            CHECK(f.driver.state() == DriverState::Offline && f.trace.events[release].leaseAfter);
        }
        if (cause == Fault::Fail) CHECK(w.possibleCopies == 1 && f.chip.reads == 4);
    }
}
#endif
} // namespace

int main() {
    selection(legacy, ONEWIRE_EEPROM_PROFILE_DS28E54, 14);
    selection(romOnly, ONEWIRE_EEPROM_PROFILE_DS2432, 15);
#if ONEWIRE_EEPROM_PROFILE_DS28E54
    reads();
    refusals();
    userBytes();
    userRefusals();
    userInterruptions();
    power();
    programming();
    faults();
#endif
    return failures != 0;
}
