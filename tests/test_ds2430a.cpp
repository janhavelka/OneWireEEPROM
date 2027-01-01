// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/OneWireEEPROM.h>
#include "FakeBus.h"
#include "TestLine.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <string_view>

bool rejectsOppositeDS2430A(onewireeeprom::Bus&, onewireeeprom::Driver&,
                     onewireeeprom::BusConfig, onewireeeprom::Config);

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::test;
int failures{};
#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); ++failures; \
} } while (false)

constexpr auto id = ProfileId::Ds2430a;
constexpr RomId target{0x14, 1, 2, 3, 4, 5, 6, 0x8f};
constexpr Region data{RegionKind::Ordinary, {0, 32}};

void selection() {
    constexpr bool enabled = ONEWIRE_TEST_EXPECT_DS2430A;
    static_assert(static_cast<unsigned>(id) == 10);
    CHECK(bool(ONEWIRE_EEPROM_PROFILE_DS2430A) == enabled);
    CHECK(clientSelection.matches() && bool(clientSelection.optional & 4u) == enabled);
    CHECK(bool(resolveProfile({id, 1}, target)) == enabled && !resolveProfile({id, 0}, target));
    CHECK(!resolveProfile({ProfileId::Unknown, 1}, target));
    Time time;
    Upstream upstream;
    FakeBus bridge(time, upstream);
    auto port = bridge.port(0);
    auto line = searchLine(port);
    port.callbackUs = 50000;
    port.envelope = &line;
    ClaimSlot slot;
    Bus bus;
    Driver driver;
    const BusConfig binding{port, &slot, 1, false, clientSelection};
    CHECK(bus.bind(binding).ok());
    Config config{target, {id, 19}, {7, id, 2800, 5250, -40, 85}, true, 3, clientSelection};
    CHECK(rejectsOppositeDS2430A(bus, driver, binding, config));
    if (!enabled) {
        CHECK(driver.bind(bus, config).is(Err::UnsupportedProfile));
        UnitResult foreign{{0, 32}};
        foreign.compare = Status::Ok();
        foreign.stagedBytes = 32;
        CHECK(!foreign.recordAttempt(AttemptKind::KeyedEdit, CopyState::Possible).ok());
        foreign.write = foreign.verify = Status::Ok();
        foreign.attempt = AttemptKind::KeyedEdit;
        foreign.copy = CopyState::Confirmed;
        Transfer transfer{};
        transfer.addBytes(118, 64);
        const auto rejected = summarizeWrite({0, 1}, foreign.physical, &foreign, 1, transfer);
        CHECK(!rejected.status().ok() && !rejected.verified && rejected.uncertain);
        MemoryRequest request{{bus.binding(), port.line, 1, target, config.identity, config.window},
                              MemoryOp::Read, data, {0, 1}};
        CHECK(driver.read({}, request, {}, {}).status().is(Err::UnsupportedProfile));
        request.operation = MemoryOp::Edit;
        CHECK(driver.write({}, request, {}, {}).status().is(Err::UnsupportedProfile));
        request.operation = MemoryOp::ReadLock;
        request.region = {RegionKind::Lock, {0, 1}};
        CHECK(driver.readLock({}, request, {}).status().is(Err::UnsupportedProfile));
        request.operation = MemoryOp::ReadApplication;
        request.region = {RegionKind::Otp, {0, 8}};
        request.span = {0, 8};
        CHECK(driver.readApplication({}, request, {}).status().is(Err::UnsupportedProfile));
        request.operation = MemoryOp::Capture;
        CHECK(driver.captureDs2430a({}, request, {}, {}).status().is(Err::UnsupportedProfile));
        request.operation = MemoryOp::CopyAndLock;
        ApplicationPermit permit{};
        CHECK(driver.copyAndLock({}, request, permit).write.status().is(Err::UnsupportedProfile));
    }
    config.identity.profile = ProfileId::Unknown;
    CHECK(driver.bind(bus, config).is(Err::UnsupportedProfile));
    CHECK(!bridge.trace.total && bus.end().ok());
}

#if ONEWIRE_EEPROM_PROFILE_DS2430A
constexpr RomId peer{0x14, 2, 2, 3, 4, 5, 6, 0xd6};
using Page = std::array<std::uint8_t, 32>;
using Register = std::array<std::uint8_t, 8>;
constexpr Region application{RegionKind::Otp, {0, 8}};
constexpr Region lock{RegionKind::Lock, {0, 1}};
constexpr Register original{1, 2, 3, 4, 5, 6, 7, 8};
constexpr Register desired{3, 1, 4, 1, 5, 9, 2, 6};

// ADI 19-5236 Rev 3/26 pp. 5-8, Fig. 6. Decode real slots, LSB first,
// independently of the driver's framing. A valid key models the possible
// effect even if the caller subsequently loses hold or release evidence.
struct Chip {
    Page eeprom{}, scratch{};
    Register persistent{}, temporary{original};
    std::uint8_t status{0xff};
    bool wrongKey{}, damage{}, readOnly{};
    unsigned opcode{}, argument{}, incoming{}, copies{}, locks{};
    std::array<unsigned, 16> commands{};
    std::size_t count{};

    bool slot(unsigned index, bool released) {
        const auto mask = 1u << (index % 8);
        if (index % 8 == 0) incoming = 0;
        if (released) incoming |= mask;
        if (index == 7) {
            opcode = incoming;
            if (readOnly) CHECK(opcode == 0x66 || opcode == 0xc3 || opcode == 0xf0);
            if (count < commands.size()) commands[count] = opcode;
            ++count;
            if (opcode == 0xf0) scratch = eeprom;
        }
        if (index == 15) {
            argument = incoming;
            if (opcode == 0x55 || opcode == 0x5a) {
                if (wrongKey) argument ^= 1u;
                if (argument == 0xa5 && opcode == 0x55) {
                    ++copies;
                    eeprom = scratch;
                    if (damage) eeprom[17] ^= 1;
                } else if (argument == 0xa5 && status == 0xff) {
                    ++locks;
                    status = 0xfc;
                    persistent = temporary;
                    if (damage) persistent[7] ^= 1;
                }
            }
        }
        if (index < 16) return true;
        const auto address = argument + index / 8 - 2;
        switch (opcode) {
        case 0x66: return argument != 0 || (status & mask) != 0;
        case 0xf0:
        case 0xaa: return (scratch[address % 32] & mask) != 0;
        case 0xc3: return ((status == 0xfc ? persistent : temporary)[address % 8] & mask) != 0;
        case 0x0f:
            if (index % 8 == 7) scratch[address % 32] = static_cast<std::uint8_t>(incoming);
            break;
        case 0x99:
            if (status == 0xff && index % 8 == 7)
                temporary[address % 8] = static_cast<std::uint8_t>(incoming);
            break;
        default: CHECK(false); // No completion slots, TA or E/S after the key.
        }
        return true;
    }

    bool saw(std::initializer_list<unsigned> sequence) const {
        return count == sequence.size() && std::equal(sequence.begin(), sequence.end(), commands.begin());
    }
};

// One targeted Search is reset, F0 and 64 triplets. One acquisition
// brackets Match, a two-byte request and a block with two such searches.
constexpr std::size_t search = 66, match = 2, frame = 2 * search + match + 2;
constexpr std::size_t sample = 2 + search + match + 1;
constexpr std::size_t editStart = 2 + 2 * frame, lockStart = 2 + 4 * frame;
// Relative to the fresh search for staging. Only reset and Match between commands.
constexpr std::size_t stage = search + match, echo = stage + 2 + match;
constexpr std::size_t copy = echo + 2 + match, arm = copy + 1 + 7;
constexpr std::size_t trigger = arm + 1, release = trigger + 1, readback = release + 1;
constexpr std::size_t first = readback + search + match + 1;
enum class PortMode { Blocks, Slots, CommandTimer, WeakSupply };

struct Fixture {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream, Power::ExternalCutoff};
    Wire& wire{bridge.wires[0]};
    Trace& trace{bridge.trace};
    Transport port{bridge.port(0)};
    CopyCircuit circuit{syntheticCircuit(port.line)};
    LineEnvelope line{};
    ClaimSlot slot;
    Bus bus;
    Driver driver;
    Chip chip;
    MemoryRequest request{};
    MemoryGrant grant{}, ordinary{};
    ApplicationPermit permit{};
    std::uint8_t value{0xab};
    std::array<std::uint8_t, 96> scratch{};
    UnitResult unit{};
    MemoryStorage storage{&value, 1, scratch.data(), scratch.size(), &unit, 1};

    explicit Fixture(MemoryOp op = MemoryOp::Edit, PortMode mode = PortMode::Blocks) {
        chip.readOnly = op != MemoryOp::Edit && op != MemoryOp::CopyAndLock;
        circuit.edge = {500, 1000};
        circuit.timerErrorUs = 1;
        circuit.releaseUs = 10014;
        circuit.armUs = 100;
        circuit.sourceUa = 3000;
        circuit.peerUa = 800;
        circuit.switchMilliOhm = 150;
        line = copyLine(circuit, false, 1000, 5001);
        port.envelope = &line;
        port.circuit = &circuit;
        port.supply = CopySupply{3000, 2800, 5250, 5, 10007};
        port.callbackUs = 50000;
        if (mode == PortMode::Slots) {
            port.maxRxBytes = port.maxTxBytes = 0;
            port.readBlock = nullptr;
            port.writeBlock = nullptr;
            port.triplet = false;
            port.search = nullptr;
        }
        if (mode == PortMode::WeakSupply)
            port.supply->availableUa = 1299; // 1 uA below 500 target + 800 peer.
        if (mode == PortMode::CommandTimer) {
            // Report the guaranteed interval if a master starts its timer at
            // the command, losing the entire key duration. Keep the actual
            // synthetic cutoff safe so no test interrupts the interlock.
            static const auto complete = port.complete;
            port.complete = [](void* p, const Dispatch& d) {
                auto result = complete(p, d);
                const auto& events = static_cast<const FakeBus*>(d.line.master)->trace.events;
                const auto lost = events[trigger].end - events[copy].end;
                CHECK(lost > 0 && lost < result.heldUs);
                result.heldUs -= static_cast<std::uint32_t>(lost);
                return result;
            };
        }
        for (std::size_t i = 0; i < chip.eeprom.size(); ++i) chip.eeprom[i] = static_cast<std::uint8_t>(i);
        wire.devices[0] = {target, true};
        wire.devices[0].context = &chip;
        wire.devices[0].selectedSlot = [](void* context, unsigned i, bool bit) {
            return static_cast<Chip*>(context)->slot(i, bit);
        };
        wire.devices[1] = {peer, true}; // Keeps bus-wide presence after a silent target removal.
        wire.owner.exclusiveRom = target;
        wire.pageRevision = 27;
        CHECK(bus.bind({port, &slot, 1, false, clientSelection}).ok());
        const Config config{target, {id, 19}, {7, id, 2800, 5250, -40, 85}, true, 3, clientSelection};
        TransportBounds init{};
        CHECK(bus.estimateSearch(1, false, init).ok());
        CHECK(driver.begin(bus, config, {bus.binding(), 1, {time.caller, init.jobUs}, init}).status().ok());
        const MemorySource source{bus.binding(), port.line, 1, target, config.identity, config.window, 27};
        const bool memory = op == MemoryOp::Edit || op == MemoryOp::Read || op == MemoryOp::Corroborate;
        const auto region = memory ? data : op == MemoryOp::ReadLock ? lock : application;
        request = {source, op, region, memory ? Range{0, 1} : region.physical};
        grant = {source, op, region};
        if (region.kind == RegionKind::Otp) grant.additional = lock;
        if (op == MemoryOp::Edit || op == MemoryOp::CopyAndLock) grant.copies = 1;
        ordinary = {source, MemoryOp::Corroborate, data};
        permit.grant = grant;
        permit.expected = original;
        permit.intended = desired;
        permit.generation = driver.getSettings().generation;
        permit.revision = &wire.pageRevision;
        permit.authorized = true;
        trace.total = trace.size = 0;
        trace.skip = op == MemoryOp::Edit ? editStart : op == MemoryOp::CopyAndLock ? lockStart : 0;
    }

    BusRequest job() const {
        MemoryPlan plan{};
        CHECK(planMemory(request, plan).ok());
        return {bus.binding(), request.source.connection, {time.caller, plan.bounds.jobUs}, plan.bounds};
    }

    WriteResult edit() { return driver.write(job(), request, grant, storage); }
    ApplicationResult program() { return driver.copyAndLock(job(), request, permit); }
    Ds2430aRead capture() { return driver.captureDs2430a(job(), request, grant, ordinary); }

    ~Fixture() {
        const auto state = port.master(port.context);
        CHECK(!upstream.lease && !bridge.powered() && !bridge.armed());
        if (state.assist == Assist::Uncertain) {
            CHECK(state.lease && !bus.end().ok());
            return;
        }
        CHECK(!state.lease && driver.end().ok() && bus.end().ok());
    }
};

void facts() {
    Fixture f;
    const auto* p = resolveProfile({id, 19}, target);
    CHECK(p && p->family == 0x14 && p->manufacturer == Manufacturer::AnalogDevices);
    if (!p) return;
    CHECK(p->capacity == 32 && p->unitBytes == 32 && p->pageBytes == 32 && p->scratchpadBytes == 32);
    CHECK(p->minimumCopyBytes == 32 && !p->controls && !p->erasedByte && p->documentRevision == 26);
    CHECK(p->commands.addressOrder == AddressOrder::Single && p->commands.readEffect == ReadEffect::ReloadScratchpad);
    CHECK(p->commands.origin == CopyOrigin::LastKeyRisePlusReh && !p->commands.completion);
    CHECK(!p->commands.endingMask && !p->commands.fixedZeroMask && p->commands.scratchpadCrc == FrameCrc::None);
    CHECK(p->commands.copyCrc == FrameCrc::None && p->commands.memoryCrc == FrameCrc::None);
    CHECK(p->copy && p->copy->loadUa == 500 && p->copy->floorMv == 2800 && p->copy->ceilingMv == 5250);
    CHECK(p->copy && p->copy->offsetUs == 5 && p->copy->holdUs == 10000);
    CHECK(fitsProfile(*p, f.line));
    auto invalid = f.line;
    invalid.writeZero.minNs = 59999;
    CHECK(!fitsProfile(*p, invalid));
    const auto image = scratchpadFrame(*p, {0, 32});
    CHECK(image && image->fullUnit && image->writeCrc == FrameCrc::None);
    CHECK(!scratchpadFrame(*p, {1, 31}) && !scratchpadFrame(*p, {0, 31}));
    for (auto op : {MemoryOp::Read, MemoryOp::Corroborate, MemoryOp::Edit, MemoryOp::ReadLock,
                    MemoryOp::ReadApplication, MemoryOp::Capture, MemoryOp::CopyAndLock})
        CHECK(supportsOperation(*p, op));
    for (auto op : {MemoryOp::Recover, MemoryOp::ReadControls, MemoryOp::LockCopies, MemoryOp::EditUser})
        CHECK(!supportsOperation(*p, op));
    for (auto op : {MemoryOp::ReadLock, MemoryOp::ReadApplication, MemoryOp::Capture, MemoryOp::CopyAndLock}) {
        const auto region = op == MemoryOp::ReadLock ? lock : application;
        const MemoryRequest request{f.request.source, op, region, region.physical};
        CHECK(checkStorage(request, {}).ok() && !checkStorage(request, f.storage).ok());
    }
    for (std::size_t offset = 0; offset < 32; ++offset) {
        Unit u{};
        CHECK(nextUnit(*p, data, offset, 1, Boundary::Programming, u).ok());
        CHECK(!u.physical.offset && u.physical.length == 32 && u.slice.offset == offset && u.slice.length == 1);
    }
    for (const auto span : {Range{31, 2}, Range{1, SIZE_MAX}, Range{SIZE_MAX, 1}}) {
        f.request.span = span;
        CHECK(f.driver.write({}, f.request, f.grant, f.storage).status().is(Err::OutOfRange));
    }
    f.request.span = {31, 1};
    f.grant.allowed.physical = {31, 1};
    const auto refused = f.edit();
    CHECK(refused.status().is(Err::Protected) && !refused.wear());
    CHECK(refused.risk && !refused.risk->offset && refused.risk->length == 32);
    f.grant.allowed = data;
    CHECK(checkGrant(f.request, f.grant, Trigger{{31, 1}}).is(Err::Protected));
    CHECK(checkGrant(f.request, f.grant, Trigger{{0, 32}}).ok());
    f.request.source.identity.provenance = 0;
    CHECK(f.driver.write({}, f.request, f.grant, f.storage).status().is(Err::UnsupportedProfile));
    CHECK(!f.trace.total);
}

void reads() {
    Fixture f(MemoryOp::Read);
    f.request.span = {31, 1};
    const ReadBuffer buffer{&f.value, 1, f.scratch.data(), 64};
    auto read = f.driver.read(f.job(), f.request, f.grant, buffer);
    CHECK(read.status().ok() && read.acquisitions == 1 && read.result.validPrefix == 1 && f.value == 31);
    CHECK(read.result.transfer.rxBytes == 1 && f.chip.scratch == f.chip.eeprom);
    const auto& header = f.trace.events[sample - 1];
    CHECK(header.op == Op::Write && header.transferred == 2 && header.data[0] == 0xf0 && header.data[1] == 31);
    f.request.operation = f.grant.operation = MemoryOp::Corroborate;
    read = f.driver.read(f.job(), f.request, f.grant, buffer);
    CHECK(read.status().ok() && read.acquisitions == 2 && read.result.transfer.rxBytes == 64);
    CHECK(!read.extent.offset && read.extent.length == 32 && read.integrity == ReadIntegrity::Corroborated);
    CHECK(f.chip.saw({0xf0, 0xf0, 0xf0}));
    f.request.span = {31, 2};
    CHECK(f.driver.read({}, f.request, f.grant, buffer).status().is(Err::OutOfRange));
}

void unpublished(const Ds2430aRead& record) {
    CHECK(!record.status().ok() && !record.statusByte && record.origin == ApplicationOrigin::Unknown);
    CHECK(!record.lock.validPrefix && !record.application.validPrefix && !record.eeprom.validPrefix);
    CHECK(record.bytes == Register{} && record.memory == Page{});
}

void registerReads() {
    for (bool locked : {false, true}) {
        Fixture f(MemoryOp::ReadLock);
        f.chip.status = locked ? 0xfc : 0xff;
        const auto state = f.driver.readLock(f.job(), f.request, f.grant);
        CHECK(state.status().ok() && state.statusByte == f.chip.status && f.chip.saw({0x66, 0x66}));
        CHECK(state.origin == ApplicationOrigin::Unknown && !state.application.requested && !state.eeprom.requested);
        CHECK(state.transfer.rxBytes == 2 && state.lock.validPrefix == 1);
        Fixture a(MemoryOp::ReadApplication);
        a.chip.status = f.chip.status;
        a.chip.persistent = desired;
        const auto read = [&] { return a.driver.readApplication(a.job(), a.request, a.grant); };
        auto value = read();
        CHECK(value.status().ok() && value.bytes == (locked ? desired : original));
        CHECK(value.origin == (locked ? ApplicationOrigin::Persistent : ApplicationOrigin::Volatile));
        CHECK(value.transfer.rxBytes == 18 && a.chip.saw({0x66, 0xc3, 0xc3, 0x66}));
        a.chip.temporary.fill(0x71); // Synthetic contents after power loss, no assumed reset value.
        ++a.wire.owner.connection;
        unpublished(read());
        TransportBounds init{};
        CHECK(a.bus.estimateSearch(1, false, init).ok());
        CHECK(a.driver.initialize({a.bus.binding(), 2, {a.time.caller, init.jobUs}, init}).status().ok());
        a.grant.source.connection = a.request.source.connection = 2;
        value = read();
        CHECK(value.status().ok() && value.bytes == (locked ? desired : a.chip.temporary));
    }
    for (auto invalid : {0xfd, 0xfe, 0x00}) {
        Fixture f(MemoryOp::ReadLock);
        f.chip.status = static_cast<std::uint8_t>(invalid);
        const auto result = f.driver.readLock(f.job(), f.request, f.grant);
        CHECK(result.status().is(Err::Protocol));
        unpublished(result);
    }
}

// Stage 64 read-only client. Use just the public entry, retaining counts
// separately from the whole-call transfer and one session generation.
void captures() {
    {
        Fixture f(MemoryOp::Capture, PortMode::Slots);
        const auto result = f.capture();
        CHECK(result.status().ok() && result.bytes == original && result.memory == f.chip.eeprom);
        CHECK(result.transfer.rxBytes == 82 && result.transfer.txBytes == 6 * 13);
        CHECK(f.chip.saw({0x66, 0xc3, 0xc3, 0xf0, 0xf0, 0x66}));
    }
    for (bool locked : {false, true}) {
        Fixture f(MemoryOp::Capture);
        f.chip.persistent = original;
        f.chip.status = locked ? 0xfc : 0xff;
        const auto result = f.capture();
        CHECK(result.status().ok() && result.statusByte == f.chip.status && result.bytes == original);
        CHECK(result.memory == f.chip.eeprom && result.source.rom == target && result.generation == 1);
        CHECK(result.origin == (locked ? ApplicationOrigin::Persistent : ApplicationOrigin::Volatile));
        CHECK(result.lock.transfer.rxBytes == 2 && result.lock.validPrefix == 1);
        CHECK(result.application.transfer.rxBytes == 16 && result.application.validPrefix == 8);
        CHECK(result.eeprom.transfer.rxBytes == 64 && result.eeprom.validPrefix == 32);
        CHECK(result.transfer.rxBytes == 82 && result.transfer.txBytes == 6 * 13);
        for (unsigned missing = 0; missing < 5; ++missing) {
            auto incomplete = result;
            switch (missing) {
            case 0: incomplete.lock.transfer.rxBytes = 1; break;
            case 1: incomplete.application.transfer.rxBytes = 8; break;
            case 2: incomplete.eeprom.transfer.rxBytes = 32; break;
            case 3: incomplete.statusByte = 0xfd; break;
            case 4: incomplete.origin = ApplicationOrigin::Unknown; break;
            }
            CHECK(incomplete.status().is(Err::Protocol));
        }
        CHECK(f.trace.total == 3 + 6 * frame && !f.chip.copies && !f.chip.locks);
        CHECK(f.chip.saw({0x66, 0xc3, 0xc3, 0xf0, 0xf0, 0x66}));
        const auto& header = f.trace.events[sample - 1];
        CHECK(header.transferred == 2 && header.data[0] == 0x66 && !header.data[1]);
    }
    for (unsigned which = 0; which < 6; ++which) {
        Fixture f(MemoryOp::Capture);
        const auto shortByOne = which == 0 || which == 5 ? 0u : which <= 2 ? 7u : 31u;
        f.bridge.faults[0] = {sample + which * frame, Fault::Partial, shortByOne};
        const auto result = f.capture();
        unpublished(result);
        const auto& part = which == 0 || which == 5 ? result.lock : which <= 2 ? result.application : result.eeprom;
        CHECK(part.transfer.primary.is(Err::Transport));
        CHECK(part.transfer.rxBytes == shortByOne + (which == 2 || which == 4 || which == 5 ? shortByOne + 1 : 0));
        CHECK(f.chip.count == which + 1 && !f.chip.copies && !f.chip.locks);
    }
    for (const auto fault : {Fault::Replace, Fault::Configure, Fault::Disconnect, Fault::BridgeReset}) {
        Fixture f(MemoryOp::Capture);
        f.bridge.faults[0] = {sample + 4 * frame, fault};
        unpublished(f.capture());
        CHECK(!f.chip.copies && !f.chip.locks);
    }
    {
        Fixture f(MemoryOp::Capture);
        f.trace.observer = &f.chip;
        f.trace.observe = [](void* p, const Event& event) {
            if (event.sequence == sample + 4 * frame) static_cast<Chip*>(p)->status = 0xfc;
        };
        const auto result = f.capture();
        unpublished(result);
        CHECK(result.status().is(Err::ConflictingReads) && result.lock.transfer.primary.is(Err::ConflictingReads));
    }
    {
        Fixture f(MemoryOp::Capture);
        f.ordinary.source.rom = peer;
        unpublished(f.capture());
        CHECK(!f.trace.total);
    }
    {
        Fixture f(MemoryOp::Capture);
        f.bridge.faults[0] = {2 + 6 * frame, Fault::Replace}; // At unlock.
        unpublished(f.capture());
    }
    for (auto which : {2u, 4u}) {
        Fixture f(MemoryOp::Capture);
        f.bridge.faults[0] = {sample + which * frame, Fault::Flip, 5};
        const auto result = f.capture();
        CHECK(result.status().is(Err::ConflictingReads));
        unpublished(result);
    }
}

void traceCopy(const Fixture& f, bool irreversible, const std::uint8_t* intended) {
    const auto& t = f.trace.events;
    const auto width = irreversible ? 8u : 32u;
    CHECK(f.trace.total == f.trace.skip + readback + (irreversible ? 4 : 2) * frame + 1);
    for (auto pos : {stage, echo, copy}) {
        CHECK(t[pos - 2].op == Op::Reset && t[pos - 1].op == Op::Write && t[pos - 1].transferred == 9);
        CHECK(t[pos - 1].data[0] == 0x55 && std::equal(target.begin(), target.end(), t[pos - 1].data.begin() + 1));
        CHECK(t[pos].op == Op::Write && t[pos].transferred == (pos == copy ? 1u : 2u));
        CHECK(!t[pos].data[1]);
    }
    CHECK(t[stage].data[0] == (irreversible ? 0x99 : 0x0f) && t[stage + 1].op == Op::Write);
    CHECK(t[echo].data[0] == (irreversible ? 0xc3 : 0xaa) && t[echo + 1].op == Op::Read);
    for (auto pos : {stage + 1, echo + 1}) {
        CHECK(t[pos].transferred == width);
        CHECK(std::equal(intended, intended + width, t[pos].data.begin()));
    }
    CHECK(t[copy].data[0] == (irreversible ? 0x5a : 0x55));
    for (unsigned bit = 0; bit < 7; ++bit) {
        const auto& slot = t[copy + 1 + bit];
        CHECK(slot.op == Op::WriteBit && slot.argument == ((0xa5u & (1u << bit)) != 0));
    }
    // Fig. 6 and pp. 16-17 note 19. Include 1 us worst rise and 1 us timer error.
    CHECK(t[arm].op == Op::Arm && t[arm].argument && t[arm].duration == 10007);
    CHECK(t[trigger].op == Op::Final && t[trigger].transferred == 1 && t[trigger].data[0] == 1);
    CHECK(t[release].op == Op::Complete && t[release].reply.heldUs == 10007);
    CHECK(f.bridge.cutoff() == t[trigger].end + 10007);
    CHECK(t[readback].op == Op::Reset && t[readback].start >= f.bridge.safeAt());
}

void missingEvidence(const WriteResult& write, const UnitResult& unit) {
    auto transfer = write.transfer;
    transfer.rxBytes = 2 * unit.physical.length;
    const auto result = summarizeWrite(write.request, write.risk, &unit, 1, transfer);
    CHECK(result.status().is(Err::Protocol) && result.uncertain && !result.verified);
    CHECK(result.possibleCopies == 1 && !result.confirmedCopies && !result.completed);
}

void edits() {
    for (auto offset : {0u, 31u}) {
        Fixture f;
        f.request.span = {offset, 1};
        auto expected = f.chip.eeprom;
        expected[offset] = f.value;
        const auto written = f.edit();
        CHECK(written.status().ok() && written.verified == 1 && written.wear() == 1 && !written.skipped);
        CHECK(written.risk && !written.risk->offset && written.risk->length == 32);
        CHECK(written.confirmedCopies == 1 && written.transfer.rxBytes == 160 && written.transfer.txBytes == 118);
        CHECK(f.unit.stagedBytes == 32 && f.unit.copy == CopyState::Confirmed && f.unit.attempt == AttemptKind::KeyedEdit);
        CHECK(f.chip.eeprom == expected && f.chip.copies == 1 && !f.chip.locks && f.chip.temporary == original);
        CHECK(f.chip.saw({0xf0, 0xf0, 0x0f, 0xaa, 0x55, 0xf0, 0xf0}));
        missingEvidence(written, f.unit);
        traceCopy(f, false, expected.data());
    }
    for (bool drift : {false, true}) {
        Fixture f;
        auto expected = f.chip.eeprom;
        if (drift) expected[31] ^= 0x80;
        f.storage.expected = expected.data();
        f.storage.expectedBytes = expected.size();
        f.value = expected[0];
        const auto result = f.edit();
        CHECK(!result.wear() && !result.accepted && f.chip.saw({0xf0, 0xf0}));
        if (drift) CHECK(result.status().is(Err::StalePreimage) && !result.skipped);
        else CHECK(result.status().ok() && result.skipped == 1 && result.verified == 1);
    }
    {
        Fixture f;
        f.bridge.faults[0] = {sample + frame, Fault::Flip, 255};
        f.value = f.chip.eeprom[0];
        const auto result = f.edit();
        CHECK(result.status().is(Err::ConflictingReads) && !result.skipped && !result.wear());
        CHECK(f.chip.saw({0xf0, 0xf0}));
    }
}

void irreversible() {
    for (bool equal : {false, true}) {
        Fixture f(MemoryOp::CopyAndLock);
        if (equal) f.permit.intended = original; // Equality before lock is only a volatile observation.
        const auto result = f.program();
        const auto& w = result.write;
        CHECK(w.status().ok() && w.verified == 8 && w.confirmedCopies == 1 && !w.skipped);
        CHECK(result.statusByte == 0xfc && w.risk && w.risk->length == 8);
        CHECK(result.lock.kind == RegionKind::Lock && !result.lock.physical.offset && result.lock.physical.length == 1);
        CHECK(result.unit.stagedBytes == 8 && result.unit.attempt == AttemptKind::ApplicationLock);
        CHECK(w.transfer.rxBytes == 44 && w.transfer.txBytes == 146);
        CHECK(f.chip.locks == 1 && !f.chip.copies && f.chip.persistent == f.permit.intended);
        CHECK(f.chip.saw({0x66, 0xc3, 0xc3, 0x66, 0x99, 0xc3, 0x5a, 0x66, 0xc3, 0xc3, 0x66}));
        missingEvidence(w, result.unit);
        traceCopy(f, true, f.permit.intended.data());
    }
    for (unsigned which = 0; which < 8; ++which) {
        Fixture f(MemoryOp::CopyAndLock);
        switch (which) {
        case 0: f.permit.authorized = false; break;
        case 1: f.permit.grant.additional.reset(); break;
        case 2: f.permit.grant.allowed.physical.length = 7; break;
        case 3: f.permit.grant.source.rom = peer; break;
        case 4: ++f.permit.generation; break;
        case 5: f.permit.grant.operation = MemoryOp::Edit; break;
        case 6: ++f.wire.pageRevision; break;
        case 7: f.permit.grant.copies = 0; break;
        }
        const auto result = f.program();
        CHECK(!result.write.status().ok() && !result.write.wear() && !f.trace.total);
        CHECK(result.write.risk && result.write.risk->length == 8 && result.lock.kind == RegionKind::Lock);
    }
    for (bool locked : {false, true}) {
        Fixture f(MemoryOp::CopyAndLock);
        if (locked) f.chip.status = 0xfc;
        else f.chip.temporary[7] ^= 0x80;
        const auto result = f.program();
        CHECK(result.write.status().is(locked ? Err::Protected : Err::StalePreimage));
        CHECK(!result.write.wear() && !result.unit.stagedBytes && !f.chip.locks);
    }
    {
        Fixture f(MemoryOp::CopyAndLock);
        CHECK(!f.driver.write(f.job(), f.request, f.grant, f.storage).status().ok());
        CHECK(!f.trace.total);
    }
    {
        Fixture f(MemoryOp::CopyAndLock);
        f.bridge.faults[0] = {lockStart + arm, Fault::RevisePage};
        const auto result = f.program();
        CHECK(result.write.status().is(Err::StaleBinding) && !result.write.wear() && !f.chip.locks);
    }
}

void faults(MemoryOp operation) {
    const bool otp = operation == MemoryOp::CopyAndLock;
    const auto width = otp ? 8u : 32u;
    const auto start = otp ? lockStart : editStart;
    const auto run = [otp](Fixture& f) {
        if (!otp) return f.edit();
        const auto result = f.program();
        CHECK(result.lock.kind == RegionKind::Lock);
        return result.write;
    };
    for (const auto fault : {Fault::Partial, Fault::ShortSuccess, Fault::Excess}) {
        Fixture f(operation);
        f.bridge.faults[0] = {start + stage + 1, fault, width - 1};
        const auto w = run(f);
        CHECK(!w.status().ok() && !w.wear() && !f.chip.copies && !f.chip.locks);
        if (fault == Fault::Partial) CHECK(w.accepted == (otp ? 7u : 1u));
    }
    for (const auto fault : {Fault::Flip, Fault::OmitRx}) {
        Fixture f(operation);
        f.bridge.faults[0] = {start + echo + 1, fault, width - 1};
        const auto w = run(f);
        CHECK(!w.status().ok() && !w.wear() && !f.chip.copies && !f.chip.locks);
    }
    {
        Fixture f(operation);
        f.bridge.faults[0] = {start + trigger, Fault::Fail};
        const auto w = run(f);
        CHECK(!w.status().ok() && !w.wear() && !w.uncertain && !f.chip.copies && !f.chip.locks);
        CHECK(f.trace.events[trigger + 1].op == Op::Disarm);
    }
    for (bool wrongKey : {false, true}) {
        Fixture f(operation);
        f.chip.wrongKey = wrongKey;
        f.chip.damage = !wrongKey;
        const auto w = run(f);
        CHECK(w.status().is(Err::VerifyMismatch) && !w.verified && !w.uncertain);
        CHECK(w.possibleCopies == 1 && !w.confirmedCopies);
        CHECK(f.chip.locks + f.chip.copies == (wrongKey ? 0u : 1u));
    }
    // Remove after Match. The bus reads FFh and still has presence, but the
    // final directed search must detect loss even if every byte matches.
    {
        Fixture f(operation);
        if (otp) f.chip.temporary.fill(0xff);
        else f.chip.eeprom.fill(0xff);
        f.bridge.faults[0] = {sample, Fault::Remove, 0};
        const auto w = run(f);
        CHECK(w.status().is(Err::NoDevice) && !w.wear() && f.wire.devices[1].present);
    }
    {
        Fixture f(operation);
        if (otp) f.permit.intended.fill(0xff);
        else {
            f.chip.eeprom.fill(0xff);
            f.chip.eeprom[0] = 0;
            f.value = 0xff;
        }
        f.bridge.faults[0] = {start + first + (otp ? frame : 0), Fault::Remove, 0};
        const auto w = run(f);
        CHECK(w.status().is(Err::NoDevice) && w.uncertain && w.wear() == 1 && !w.verified);
    }
    for (const auto fault : {Fault::Interrupted, Fault::LostRelease, Fault::EarlyRelease, Fault::LostTrigger,
                             Fault::Replace, Fault::Partial, Fault::Flip, Fault::OmitRx}) {
        Fixture f(operation);
        const auto event = fault == Fault::LostTrigger ? trigger :
                           fault == Fault::Partial || fault == Fault::Flip || fault == Fault::OmitRx ?
                           first + (otp ? 2 : 1) * frame : release;
        f.bridge.faults[0] = {start + event, fault, width - 1};
        const auto w = run(f);
        CHECK(!w.status().ok() && !w.verified && w.uncertain && w.uncertain->length == width);
        CHECK(w.possibleCopies == 1 && !w.confirmedCopies && f.chip.copies + f.chip.locks == 1);
        if (otp) {
            const auto before = f.trace.total;
            const auto replay = run(f);
            CHECK(!replay.status().ok() && !replay.wear() && f.trace.total == before && f.chip.locks == 1);
        }
    }
    {
        Fixture f(operation, PortMode::CommandTimer);
        const auto w = run(f);
        CHECK(!w.status().ok() && w.uncertain && w.possibleCopies == 1 && !w.verified);
    }
    {
        Fixture f(operation, PortMode::WeakSupply);
        MemoryPlan plan{};
        CHECK(planMemory(f.request, plan).is(Err::PowerUnavailable));
        const auto w = otp ? f.driver.copyAndLock({}, f.request, f.permit).write :
                             f.driver.write({}, f.request, f.grant, f.storage);
        CHECK(w.status().is(Err::PowerUnavailable) && !w.wear() && !f.trace.total);
        CHECK(w.risk && w.risk->length == width);
    }
    {
        Fixture f(operation);
        const auto unlock = start + readback + (otp ? 4 : 2) * frame;
        f.bridge.faults[0] = {unlock, Fault::Replace};
        const auto w = run(f);
        CHECK(w.status().is(Err::StaleBinding) && w.uncertain && w.uncertain->length == width);
        CHECK(w.possibleCopies == 1 && !w.confirmedCopies && !w.verified);
    }
    {
        Fixture f(operation);
        f.bridge.faults[0] = {start + release, Fault::CancelAtCutoff};
        const auto w = run(f);
        CHECK(w.status().is(Err::Cancelled) && w.verified == (otp ? 8u : 1u) && w.confirmedCopies == 1);
    }
}

void lockEvidence() {
    for (bool after : {false, true}) {
        Fixture f(MemoryOp::CopyAndLock);
        f.trace.observer = &f.chip;
        f.trace.observe = [](void* p, const Event& event) {
            auto& chip = *static_cast<Chip*>(p);
            if (event.op == Op::Read && chip.count == 10) chip.status = 0xff;
        };
        if (!after) f.bridge.faults[0] = {sample + 3 * frame, Fault::Flip, 0};
        const auto result = f.program();
        CHECK(!result.write.status().ok() && !result.write.verified && !result.statusByte);
        if (after) CHECK(result.write.status().is(Err::ConflictingReads) && result.write.uncertain);
        else CHECK(!result.write.wear() && !f.chip.locks);
    }
}
#endif
} // namespace

int main(int argc, char** argv) {
    const bool readOnly = argc == 2 && std::string_view(argv[1]) == "--read-only";
    if (argc != 1 && !readOnly) return 2;
    selection();
#if ONEWIRE_EEPROM_PROFILE_DS2430A
    reads();
    registerReads();
    captures();
    if (readOnly) return failures != 0;
    facts();
    edits();
    irreversible();
    faults(MemoryOp::Edit);
    faults(MemoryOp::CopyAndLock);
    lockEvidence();
#endif
    return failures != 0;
}
