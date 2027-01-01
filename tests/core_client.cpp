// SPDX-License-Identifier: MIT
// External C++17 client. Only the simulator and synthetic line are test support.
#include <OneWireEEPROM/OneWireEEPROM.h>
#include "FakeBus.h"
#include "TestLine.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <type_traits>

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::test;

#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); std::exit(1); \
} } while (false)

constexpr RomId rowRom{0x2d, 1, 2, 3, 4, 5, 6, 0x57};
constexpr RomId pageRom{0x23, 1, 2, 3, 4, 5, 6, 0x28};
static_assert(familyCode(rowRom) == 0x2d && familyCode(pageRom) == 0x23);
static_assert(!std::is_copy_constructible_v<Bus> && !std::is_move_constructible_v<Driver>);
static_assert(std::is_same_v<decltype(&Driver::getSettings), SettingsSnapshot (Driver::*)() const>);
static_assert(std::is_same_v<decltype(&Status::Error), Status (*)(Err, const char*, std::int32_t)>);
static_assert(Status::Ok().ok() && Status::Error(Err::Busy, "busy").is(Err::Busy));
static_assert(Status::Error(Err::Transport, "fault", -7).detail == -7);

constexpr auto baseline = clientSelection;
constexpr ProfileId disabled = static_cast<ProfileId>(250); // Test client only.
constexpr ProfileSelection incompatible{{ProfileId::Ds2431A1, ProfileId::Ds2431A2Plus,
                                          ProfileId::Ds2431Unmarked, disabled}};
constexpr ProfileSelection duplicate{{ProfileId::Ds2431A1, ProfileId::Ds2431A2Plus,
                                       ProfileId::Ds2431Unmarked, ProfileId::Ds2431A1}};
constexpr ProfileSelection fast{baseline.ids, WireSpeed::Overdrive};
constexpr ProfileId ids[]{ProfileId::Unknown, ProfileId::Ds2431A1, ProfileId::Ds2431A2Plus,
                          ProfileId::Ds2431Unmarked, ProfileId::Ds24b33, ProfileId::Ds2431Automotive,
                          ProfileId::Ds24b33A, ProfileId::Ds24b33Unresolved, ProfileId::Ds28e07,
                          ProfileId::Ds2433, ProfileId::Ds2430a, ProfileId::Ds28ec20, ProfileId::Ds28ec20A,
                          ProfileId::Ds28e04, ProfileId::Ds28e05};

constexpr ProfileId laterIds[]{ProfileId::Tmf0008, ProfileId::Tmf0020, ProfileId::Tmf0064,
                               ProfileId::Ds2502, ProfileId::Ds2505, ProfileId::Ds2506,
                               ProfileId::Ds28e54, ProfileId::Ds2432, ProfileId::Gx2431};

void registry() {
    for (std::size_t i = 0; i < std::size(laterIds); ++i) CHECK(static_cast<unsigned>(laterIds[i]) == 16 + i);
    constexpr auto count = 2 + ONEWIRE_EEPROM_PROFILE_DS28E07 + ONEWIRE_EEPROM_PROFILE_DS2433 +
                           ONEWIRE_EEPROM_PROFILE_DS24B33A + ONEWIRE_EEPROM_PROFILE_DS2430A +
                           ONEWIRE_EEPROM_PROFILE_DS28EC20 + ONEWIRE_EEPROM_PROFILE_DS28EC20A +
                           ONEWIRE_EEPROM_PROFILE_DS28E04 + ONEWIRE_EEPROM_PROFILE_DS28E05 +
                           ONEWIRE_EEPROM_PROFILE_TMF0008 + ONEWIRE_EEPROM_PROFILE_TMF0020 +
                           ONEWIRE_EEPROM_PROFILE_TMF0064 + ONEWIRE_EEPROM_PROFILE_DS2502 +
                           ONEWIRE_EEPROM_PROFILE_DS2505 + ONEWIRE_EEPROM_PROFILE_DS2506 +
                           ONEWIRE_EEPROM_PROFILE_DS28E54 +
                           ONEWIRE_EEPROM_PROFILE_DS2432 + ONEWIRE_EEPROM_PROFILE_GX2431 + ONEWIRE_EEPROM_PROFILE_GXE00 +
                           ONEWIRE_EEPROM_PROFILE_GX2505;
    CHECK(baseline.matches() && compiledPart(count - 1) && !compiledPart(count) && !compiledPart(SIZE_MAX));
    for (std::size_t i = 0; i < std::size(ids); ++i) CHECK(static_cast<unsigned>(ids[i]) == i);
    for (std::size_t i = 0; i < 4; ++i) {
        const auto* part = compiledPart(i == 3 ? 1 : 0);
        CHECK(part && part->mode == WireSpeed::Standard && part->count == (i == 3 ? 1u : 3u));
        const auto* p = resolveProfile({ids[i + 1], 19}, i == 3 ? pageRom : rowRom);
        CHECK(p && p == part->variants + (i == 3 ? 0 : i));
        CHECK(supportsOperation(*p, MemoryOp::Read) && supportsOperation(*p, MemoryOp::Corroborate));
        CHECK(supportsOperation(*p, MemoryOp::Edit) == (i != 2));
        CHECK(supportsOperation(*p, MemoryOp::Recover) == (i == 3));
        CHECK(supportsOperation(*p, MemoryOp::Prepare) == (i < 2));
        auto custom = *p;
        custom.capacity = 256;
        CHECK(!supportsOperation(custom, MemoryOp::Read));
    }
}

// One reset, Search ROM and 64 (sample, complement, direction) triples.
// Each acquisition adds a separate reset, Match ROM, F0 + TA1 + TA2.
constexpr unsigned probe = 1 + 8 + 64 * 3;
constexpr unsigned frame(unsigned bytes) { return 2 * probe + 1 + 8 * (12 + bytes); }
constexpr unsigned cap = 1200; // Microseconds per callback, including reset.

void bounds(const TransportBounds& b, unsigned commands, unsigned copies = 0, unsigned interval = 0) {
    const auto ordinary = commands + 3; // acquire, route, unlock
    const auto us = ordinary * cap + copies * interval;
    CHECK(b.jobUs == us && b.blockingUs == us);
    for (auto use : {b.wire, b.master, b.cpu}) CHECK(use.totalUs == us && use.longestUs == us);
    CHECK(b.upstream.totalUs == 4 * (ordinary + 4 * copies) && b.upstream.longestUs == 4);
    CHECK(b.power.totalUs == copies * interval && b.power.longestUs == (copies ? interval : 0));
}

struct Client {
    Time time;
    Upstream upstream;
    FakeBus fake;
    Wire& wire{fake.wires[0]};
    Trace& trace{fake.trace};
    Transport port{fake.port(0)};
    CopyCircuit circuit{syntheticCircuit(port.line)};
    LineEnvelope line{};
    LinePart legacy{ProfileId::Ds2433, 1, 8}; // Synthetic per-position maximum.
    LinePopulation population{&legacy, 1, 2800, 5250, -40, 85, 2000, 1500, 0, 0, true, true, true};
    ReadImage row{};
    CopyScript script{};
    Ds24b33Image page{};
    ClaimSlot slot;
    Bus bus;
    Driver driver;
    MemorySource source{};
    const bool large;
    const unsigned interval;
    unsigned width, capacity;
    Region data;
    std::uint8_t* image;
    std::array<std::uint8_t, 512> bytes{};
    std::array<std::uint8_t, 160> scratch{};
    unsigned resets{}, arms{}, finals{}, completions{}, locks{}, unlocks{};
    std::uint64_t started{}, armedAt{};
    bool failSecond{};

    Client(ProfileId id, bool programming)
        : fake(time, upstream, programming ? Power::Continuous : Power::HostOnly),
          large(id == ProfileId::Ds24b33 || id == ProfileId::Ds2433),
          // Arm, final, disarm contingency, completion and autonomous cutoff.
          interval(4 * cap + 10 + (id == ProfileId::Ds2431A1 ? 12511u : 10011u)),
          width(large ? 32u : 8u), capacity(large ? 512u : 128u),
          data{RegionKind::Ordinary, {0, capacity}}, image(large ? page.bytes.data() : row.bytes.data()) {
        port.maxRxBytes = port.maxTxBytes = 0;
        port.readBlock = nullptr;
        port.writeBlock = nullptr;
        port.triplet = port.overdrive = port.activePullup = false;
        port.search = nullptr;
        port.speed = nullptr;
        port.apu = nullptr;
        port.callbackUs = cap;
        if (programming) {
            circuit.switched = false;
            circuit.sourceUa = 2500;
            circuit.sourceMinMv = 3600;
            circuit.sourceMaxMv = 5250;
            circuit.edge = {500, 1000};
            circuit.releaseUs = id == ProfileId::Ds2431A1 ? 12511u : 10011u;
            port.circuit = &circuit;
            port.supply = CopySupply{2500, 2800, 5250, 0, circuit.releaseUs - 5};
            line = copyLine(circuit, large);
        } else {
            CHECK(!port.supply && !port.arm && !port.finalSlot && !port.switched);
            line = searchLine(port);
            page.ds2433 = id == ProfileId::Ds2433;
            if (page.ds2433) line.population = &population;
        }
        port.envelope = &line;
        const auto rom = large ? pageRom : rowRom;
        wire.devices[0] = {rom, true};
        if (large) wire.devices[0].ds24b33 = &page;
        else {
            wire.devices[0].image = &row;
            wire.devices[0].script = &script;
            script.modelProtection = true;
            row.controls = {0xff, 0xff, 0xff, 0xff, 0xff, 0x55, 0x12, 0x34};
        }
        for (unsigned i = 0; i < capacity; ++i) image[i] = static_cast<std::uint8_t>(i ^ 0x5a);
        trace.observer = this;
        trace.observe = [](void* ctx, const Event& e) { static_cast<Client*>(ctx)->observe(e); };
        CHECK(bus.bind({port, &slot, 1, false, baseline}).ok());
        TransportBounds cost{};
        CHECK(bus.estimateSearch(1, false, cost).ok());
        SearchCursor cursor{};
        RomObservation found{};
        const auto scan = bus.search(job(cost), cursor, &found, 1);
        CHECK(scan.complete && scan.valid == 1 && scan.stored == 1 && scan.transfer.status().ok());
        CHECK(found.status.ok() && found.rom == rom);
        wire.owner.exclusiveRom = rom; // Owner supplies identity and assurance separately.
        Config config{found.rom, {id, 19}, {line.id, id, 2800, 5250, -40, 85}, true, 3, clientSelection};
        resetTrace();
        const auto before = activity();
        CHECK(driver.bind(bus, config).ok());
        const auto token = bus.binding();
        for (auto selection : {incompatible, duplicate, fast}) {
            CHECK(!selection.matches());
            CHECK(bus.bind({port, &slot, 1, false, selection}).is(Err::UnsupportedProfile));
            config.selection = selection;
            CHECK(driver.bind(bus, config).is(Err::UnsupportedProfile));
            CHECK(driver.begin(bus, config, job(cost)).status().is(Err::UnsupportedProfile));
            CHECK(bus.binding().epoch == token.epoch && driver.isBound());
        }
        config.selection = baseline;
        config.identity.profile = config.window.participant = disabled;
        CHECK(!resolveProfile(config.identity, config.rom));
        CHECK(driver.bind(bus, config).is(Err::UnsupportedProfile));
        CHECK(driver.estimateCheck(false, false, cost).ok());
        bounds(cost, probe);
        CHECK(activity() == before);
        CHECK(driver.initialize(job(cost)).status().ok());
        checkTrace(cost, probe, 1);
        const auto passive = activity();
        const auto snapshot = driver.getSettings();
        CHECK(snapshot.available && snapshot.initialized && snapshot.config.selection.matches());
        CHECK(snapshot.config.identity.profile == id && snapshot.generation == 1 && snapshot.totalSuccess == 1);
        source = {token, port.line, 1, rom, snapshot.config.identity, snapshot.config.window, 27};
        CHECK(driver.isCurrent(source, snapshot.generation) && activity() == passive);
    }

    ~Client() {
        const auto saved = driver.getSettings();
        CHECK(bus.end().is(Err::Busy));
        CHECK(driver.end().ok() && bus.end().ok());
        CHECK(saved.available && saved.config.rom == source.rom && !driver.getSettings().available);
        CHECK(!driver.isCurrent(source, saved.generation) && !fake.powered() && !upstream.lease);
    }

    void resetTrace() {
        trace.size = trace.total = 0;
        locks = unlocks = resets = arms = finals = completions = 0;
        started = time.us;
    }
    std::size_t activity() const { return trace.total + trace.clocks + trace.owners + trace.snapshots; }
    BusRequest job(TransportBounds b) const { return {bus.binding(), 1, {time.caller, b.jobUs}, b}; }
    void observe(const Event& e) {
        CHECK(e.upstreamUs <= 4 && e.end - e.start <= (e.op == Op::Complete ? interval : cap));
        if (e.op != Op::Acquire) CHECK(e.leaseBefore);
        switch (e.op) {
        case Op::Acquire: ++locks; break;
        case Op::Select: case Op::WriteBit: case Op::ReadBit: break;
        case Op::Reset: ++resets; break;
        case Op::Arm: ++arms; armedAt = e.start; break;
        case Op::Final: ++finals; break;
        case Op::Complete:
            ++completions;
            CHECK(e.end - armedAt <= interval && e.after == Assist::Off);
            if (failSecond && completions == 2) fake.faults[0] = {e.sequence + 1, Fault::Fail};
            break;
        case Op::Unlock: CHECK(!e.leaseAfter); ++unlocks; break;
        case Op::Recover: break;
        default: CHECK(false);
        }
    }
    void checkTrace(TransportBounds cost, unsigned commands, unsigned resetCount, unsigned copies = 0) const {
        CHECK(locks == 1 && unlocks == 1 && resets == resetCount);
        CHECK(arms == copies && finals == copies && completions == copies);
        CHECK(trace.total == commands + 3 + 3 * copies && time.us - started <= cost.blockingUs);
    }
    MemoryPlan plan(const MemoryRequest& request) const {
        const auto before = activity();
        MemoryPlan p{};
        CHECK(planMemory(request, p).ok() && before == activity());
        CHECK(p.profile && p.profile->capacity == capacity && p.profile->unitBytes == width);
        CHECK(p.profile->pageBytes == 32 && p.regionKind == RegionKind::Ordinary);
        CHECK(p.protection == (large ? Protection::NoControls : Protection::Unknown));
        CHECK(p.physical.offset == request.span.offset && p.physical.length == request.span.length);
        return p;
    }
    MemoryRead read(MemoryOp op, Range span) {
        const MemoryRequest request{source, op, data, span};
        const MemoryGrant grant{source, op, data};
        const auto p = plan(request);
        resetTrace();
        bytes.fill(0xcc);
        return driver.read(job(p.bounds), request, grant, {bytes.data(), span.length, scratch.data(), p.workspaceBytes});
    }
};

void captures(ProfileId id) {
    Client c(id, false);
    const auto large = c.large;
    const auto n = c.width;
    for (bool paired : {false, true}) {
        const auto op = paired ? MemoryOp::Corroborate : MemoryOp::Read;
        for (auto span : {Range{0, n}, Range{n - 1, 2}, Range{0, c.capacity}}) {
            const bool crossing = span.offset != 0;
            const auto units = crossing ? 2u : static_cast<unsigned>(span.length / n);
            const auto count = paired ? 2 * units : 1u;
            const auto size = paired ? n : static_cast<unsigned>(span.length);
            const auto commands = count * frame(size);
            const auto p = c.plan({c.source, op, c.data, span});
            CHECK(p.first.physical.offset == 0 && p.first.physical.length == n && p.first.alignment == n);
            CHECK(p.first.slice.offset == span.offset && p.first.slice.length == (crossing ? 1u : n));
            CHECK(p.extent.offset == (paired ? 0u : span.offset));
            CHECK(p.extent.length == (paired ? units * n : span.length));
            CHECK(p.workspaceBytes == (paired ? 2 * n : 0u) && !p.records && !p.copy && !p.copies);
            CHECK(p.risk && !p.risk->length && p.commandsPerCall == commands && p.acquisitions == count);
            bounds(p.bounds, commands);
            const auto r = c.read(op, span);
            CHECK(r.status().ok() && r.result.validPrefix == span.length && r.acquisitions == count);
            CHECK(r.result.transfer.txBytes == 14 * count && r.result.transfer.rxBytes == size * count);
            CHECK(r.origin == ReadOrigin::Targeted && c.driver.isCurrent(r.source, r.generation));
            CHECK(r.integrity == (paired ? ReadIntegrity::Corroborated : ReadIntegrity::None));
            CHECK(!r.erasedByte && std::equal(c.image + span.offset, c.image + span.offset + span.length,
                                              c.bytes.begin()));
            c.checkTrace(p.bounds, commands, count * 3);
            std::printf("ID %u %s %zu bytes: %u us\n", static_cast<unsigned>(id),
                        paired ? "paired" : "raw", span.length, p.bounds.jobUs);
        }
        const auto empty = c.read(op, {c.capacity, 0});
        CHECK(empty.status().ok() && !empty.acquisitions && !empty.result.validPrefix && !c.trace.total);
        auto past = MemoryRequest{c.source, op, c.data, {c.capacity, 1}};
        MemoryGrant grant{c.source, op, c.data};
        CHECK(c.driver.read({}, past, grant, {}).status().is(Err::OutOfRange) && !c.trace.total);
        past.span = {128, 1};
        MemoryPlan p{};
        CHECK(planMemory(past, p).ok() == large && !c.trace.total);
    }
    std::fill_n(c.image, c.capacity, std::uint8_t{0xff});
    const auto allHigh = c.read(MemoryOp::Read, {0, c.capacity});
    CHECK(allHigh.status().ok() && !allHigh.erasedByte && allHigh.origin == ReadOrigin::Targeted);
    CHECK(allHigh.integrity == ReadIntegrity::None && allHigh.acquisitions == 1);
    CHECK(c.driver.isCurrent(allHigh.source, allHigh.generation) && allHigh.result.transfer.txBytes == 14);
    CHECK(allHigh.result.validPrefix == c.capacity && allHigh.result.transfer.rxBytes == c.capacity);
    CHECK(std::all_of(c.bytes.begin(), c.bytes.begin() + c.capacity, [](auto b) { return b == 0xff; }));

    // Break the fourth frame after one byte. Only the earlier pair can
    // credit data. Never present its integrity as covering the failed unit.
    const auto fourth = 2 + 3 * frame(n) + probe + 1 + 12 * 8;
    c.fake.faults[0] = {fourth + 8, Fault::Fail};
    const auto partial = c.read(MemoryOp::Corroborate, {n - 1, 2});
    CHECK(partial.status().is(Err::Transport) && partial.result.validPrefix == 1);
    CHECK(partial.result.failed && partial.result.failed->offset == 1 && partial.result.failed->length == 1);
    CHECK(partial.result.transfer.txBytes == 55 && partial.result.transfer.rxBytes == 3 * n + 1);
    CHECK(partial.acquisitions == 3 && partial.origin == ReadOrigin::Unknown && !partial.erasedByte);
    CHECK(partial.integrity == ReadIntegrity::Corroborated && c.bytes[0] == 0xff && c.bytes[1] == 0xcc);
    CHECK(c.driver.isCurrent(partial.source, partial.generation) && c.unlocks == 1);
}

void rawFailure(ProfileId id) {
    // Interrupt a crossing during RX or at the first reset of the closing
    // target check. The adapter needs the received count even on failure.
    constexpr auto payload = 2 + probe + 1 + 12 * 8;
    for (auto received : {1u, 2u}) {
        Client c(id, false);
        c.fake.faults[0] = {payload + 8 * received, Fault::Fail};
        const auto r = c.read(MemoryOp::Read, {c.width - 1, 2});
        const auto& t = r.result.transfer;
        CHECK(r.status().is(Err::Transport) && t.primary.detail == -7 && t.cleanup && t.cleanup->ok());
        CHECK(t.rxBytes == received && !t.rxOverflow && t.txBytes == 13 && !r.result.validPrefix);
        CHECK(r.result.failed && !r.result.failed->offset && r.result.failed->length == 2);
        CHECK(!r.acquisitions && r.origin == ReadOrigin::Unknown && r.integrity == ReadIntegrity::None);
        CHECK(!r.erasedByte && c.driver.isCurrent(r.source, r.generation));
        CHECK(c.locks == 1 && c.unlocks == 1 && !c.arms);
    }
}

enum class Loss { Short, Conflict, Absent, Replaced };
void secondAcquisition(ProfileId id, Loss loss) {
    Client c(id, false);
    const auto n = c.width;
    // At the last TA2 slot of the second F0, replace the data or lose
    // participation. Otherwise interrupt after one complete received byte.
    const auto payload = 2 + frame(n) + probe + 1 + 12 * 8;
    if (loss == Loss::Short) c.fake.faults[0] = {payload + 8, Fault::Fail};
    if (loss == Loss::Replaced) c.fake.faults[0] = {payload + 7, Fault::Replace};
    if (loss == Loss::Absent) {
        // The first real response must match the idle-high second frame.
        std::fill_n(c.image, n, std::uint8_t{0xff});
        c.fake.faults[0] = {payload - 1, Fault::Remove, 0};
    }
    if (loss == Loss::Conflict) {
        c.trace.observe = [](void* ctx, const Event& e) {
            auto& client = *static_cast<Client*>(ctx);
            client.observe(e);
            if (e.sequence == 1 + frame(client.width)) client.image[client.width - 1] ^= 1;
        };
    }
    const auto r = c.read(MemoryOp::Corroborate, {0, 1});
    CHECK(!r.status().ok() && !r.result.validPrefix && r.integrity == ReadIntegrity::None);
    CHECK(!r.erasedByte && c.bytes[0] == 0xcc && r.result.failed && r.result.failed->length == 1);
    CHECK(r.result.transfer.cleanup && r.result.transfer.cleanup->ok());
    CHECK(r.source.connection == 1 && r.source.route.configuration == 1 && r.generation == 1);
    CHECK(r.source.binding.epoch == c.bus.binding().epoch && r.source.rom == c.source.rom);
    CHECK(r.acquisitions == (loss == Loss::Conflict ? 2u : 1u));
    CHECK(r.origin == (loss == Loss::Conflict ? ReadOrigin::Targeted : ReadOrigin::Unknown));
    CHECK(c.locks == 1 && c.unlocks == 1 && !c.arms);
    const auto& t = r.result.transfer;
    if (loss == Loss::Conflict) {
        CHECK(r.status().is(Err::ConflictingReads) && t.rxBytes == 2 * n && t.txBytes == 28);
        CHECK(t.index && *t.index == n - 1);
    } else if (loss == Loss::Absent) {
        CHECK(r.status().is(Err::NoDevice) && t.txBytes == 27 && t.rxBytes == 2 * n && c.driver.state() == DriverState::Offline);
        CHECK(std::all_of(c.scratch.begin(), c.scratch.begin() + 2 * n, [](auto b) { return b == 0xff; }));
    } else if (loss == Loss::Short) {
        CHECK(t.primary.is(Err::Transport) && t.primary.detail == -7 && t.rxBytes == n + 1 && t.txBytes == 27);
        CHECK(c.driver.lastError().detail == -7 && t.cleanup && t.cleanup->ok());
    } else {
        CHECK(r.status().is(Err::StaleBinding) && c.wire.owner.connection == 2);
        CHECK(t.rxBytes == n + 1 && t.txBytes == 27);
    }
}

void emptyEdit(ProfileId id) {
    Client c(id, false);
    const MemoryRequest req{c.source, MemoryOp::Edit, c.data, {c.capacity, 0}};
    const MemoryGrant grant{c.source, MemoryOp::Edit, c.data};
    const ControlCheck history{c.source, 1, c.row.controls, {0, 128}};
    const auto expected = id == ProfileId::Ds2431Unmarked ? Err::UnsupportedProfile : Err::Ok;
    MemoryPlan plan{};
    c.resetTrace();
    const auto before = c.activity();
    const auto planned = planMemory(req, plan);
    const auto storage = checkStorage(req, {});
    const auto access = c.driver.checkAccess(req, grant);
    const auto result = c.large ? c.driver.write(c.job({}), req, grant, {})
                                : c.driver.write(c.job({}), req, grant, history, {});
    CHECK(result.status().is(expected) && !result.wear() && !c.trace.total);
    CHECK(plan.risk && !plan.risk->length && !plan.copies && !plan.workspaceBytes);
    CHECK(planned.is(expected) && storage.is(expected) && access.is(expected));
    if (expected == Err::UnsupportedProfile) CHECK(before == c.activity());
}

void conditional(ProfileId id) {
    Client c(id, true);
    const auto large = c.large;
    const auto a1 = id == ProfileId::Ds2431A1;
    const auto n = c.width;
    MemoryRequest req{c.source, MemoryOp::Edit, c.data, {n - 1, 1}};
    MemoryGrant grant{c.source, MemoryOp::Edit, c.data, {}, 1};
    if (!large) grant.additional = Region{RegionKind::Control, {128, 8}};
    ControlCheck history{c.source, 1, c.row.controls, {0, 128}};
    UnitResult records[2]{};
    std::array<std::uint8_t, 64> previous{};
    std::copy_n(c.image, 2 * n, previous.begin());
    std::uint8_t payload[]{previous[n - 1], 0x37};
    MemoryStorage storage{payload, 2, c.scratch.data(), c.scratch.size(), records, 2, previous.data(), n};
    const auto run = [&] {
        const auto p = c.plan(req);
        c.resetTrace();
        return large ? c.driver.write(c.job(p.bounds), req, grant, storage)
                     : c.driver.write(c.job(p.bounds), req, grant, history, storage);
    };

    const auto p = c.plan(req);
    // F0 frames plus a fresh search, three selections and the scratchpad,
    // copy and completion bytes. Final E/S bit uses its own powered callback.
    const auto frames = large ? 4u : 6u;
    const auto staging = 3 + n + 2; // 0F + TA, data, CRC
    const auto inspect = 1 + 3 + n + (large ? 0u : 2u); // AA, TA/E/S, data, optional CRC
    const auto copy = 4u + 1u; // 55 + TA/E/S, completion
    const auto commands = frames * frame(n) + probe + 3 * (1 + 9 * 8)
                        + 8 * (staging + inspect + copy) - 1;
    CHECK(p.extent.offset == 0 && p.extent.length == n && p.risk && p.risk->length == n);
    CHECK(p.first.slice.offset == n - 1 && p.first.slice.length == 1 && p.first.alignment == n);
    CHECK(p.records == 1 && p.recordAlignment == alignof(UnitResult) && p.copies == 1);
    CHECK(p.copy && p.copy->holdUs == (large ? 5000u : a1 ? 12500u : 10000u));
    CHECK(p.copy->loadUa == (large ? 2000u : 800u));
    CHECK(p.copy->offsetUs == (large ? 0u : 5u) && p.additional.has_value() == !large);
    CHECK(p.workspaceBytes == (large ? 101u : 37u) && p.acquisitions == frames);
    CHECK(p.commandsPerCall == commands);
    bounds(p.bounds, commands, 1, c.interval);
    std::printf("%s conditional: %u us\n", large ? "B33" : a1 ? "2431 A1" : "2431 A2+", p.bounds.jobUs);
    storage.workspaceBytes = p.workspaceBytes - 1;
    CHECK(run().status().is(Err::BufferTooSmall) && !c.trace.total);
    storage.workspaceBytes++;
    grant.allowed.physical = req.span;
    CHECK(run().status().is(Err::Protected) && !c.trace.total);
    grant.allowed = c.data;
    if (!large) {
        history.expected[0] = c.row.controls[0] = 0x55;
        CHECK(run().status().is(Err::Protected) && !c.arms && !c.script.stages);
        history.expected[0] = c.row.controls[0] = 0xff;
    }

    previous[0] ^= 1;
    for (auto value : {previous[n - 1], std::uint8_t{0xa5}}) {
        payload[0] = value;
        const auto stale = run();
        CHECK(stale.status().is(Err::StalePreimage) && !stale.skipped && !stale.wear());
        CHECK(!c.arms && !c.script.stages && !c.page.stages);
    }
    previous[0] ^= 1;
    payload[0] = previous[n - 1];
    const auto equal = run();
    CHECK(equal.status().ok() && equal.skipped == 1 && equal.verified == 1 && !equal.wear());
    CHECK(equal.transfer.rxBytes == (frames - 2) * n && !c.arms && !c.script.stages && !c.page.stages);
    payload[0] = 0xa5;
    const auto edited = run();
    CHECK(edited.status().ok() && edited.verified == 1 && edited.confirmedCopies == 1 && edited.wear() == 1);
    CHECK(edited.transfer.txBytes == (large ? 124u : 128u) && edited.transfer.rxBytes == (large ? 166u : 64u));
    CHECK(c.image[n - 1] == payload[0] && std::equal(c.image, c.image + n - 1, previous.begin()));
    c.checkTrace(p.bounds, commands, frames * 3 + 4, 1);

    req.span.length = grant.copies = 2;
    storage.expectedBytes = 2 * n;
    storage.workspaceBytes += n;
    previous[n - 1] = 0xa5;
    payload[0] = 0x71;
    c.failSecond = true;
    const auto failed = run();
    CHECK(failed.status().is(Err::Transport) && failed.status().detail == -7);
    CHECK(failed.accepted == 2 && failed.completed == 1 && failed.verified == 1 && failed.wear() == 2);
    CHECK(failed.confirmedCopies == 1 && failed.possibleCopies == 1 && !failed.skipped);
    CHECK(failed.risk && failed.risk->offset == 0 && failed.risk->length == 2 * n);
    CHECK(failed.failed && failed.failed->offset == n && failed.failed->length == n);
    CHECK(failed.uncertain && failed.uncertain->offset == n && failed.uncertain->length == n);
    CHECK(failed.transfer.cleanup && failed.transfer.cleanup->ok() && c.locks == 1 && c.unlocks == 1);
    CHECK(c.finals == 2 && c.completions == 2 && !c.fake.powered());

    // A healthy responder with another serial cannot clear target lockout.
    c.wire.devices[0].present = false;
    TransportBounds check{};
    CHECK(c.driver.estimateCheck(false, false, check).ok());
    CHECK(c.driver.initialize(c.job(check)).status().is(Err::NoDevice));
    CHECK(c.driver.state() == DriverState::Offline);
    CHECK(run().status().is(Err::Protected) && !c.trace.total);
    auto& other = c.wire.devices[0];
    other.present = true;
    other.rom[6] ^= 0x80;
    other.rom[7] ^= 0x8c;
    CHECK(romCrcValid(other.rom) && c.bus.checkTarget(c.job(check), other.rom).status().ok());
    CHECK(c.driver.estimateCheck(true, false, check).ok());
    CHECK(c.driver.recover(c.job(check)).status().is(Err::NoDevice));
    CHECK(c.driver.state() == DriverState::Offline && run().status().is(Err::Protected) && !c.trace.total);
}
} // namespace

int main() {
    registry();
    if (ONEWIRE_EEPROM_PROFILE_DS2433) captures(ProfileId::Ds2433);
    for (auto id : baseline.ids) {
        emptyEdit(id);
        captures(id);
        rawFailure(id);
        for (auto loss : {Loss::Short, Loss::Conflict, Loss::Absent, Loss::Replaced})
            secondAcquisition(id, loss);
        if (id != ProfileId::Ds2431Unmarked) conditional(id);
    }
}
