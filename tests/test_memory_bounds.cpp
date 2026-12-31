// SPDX-License-Identifier: MIT
#include "FakeBus.h"
#include "TestLine.h"
#include <OneWireEEPROM/Memory.h>

#include <cstdio>

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::test;

int failures{};
#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); ++failures; \
} } while (false)

constexpr RomId d{0x2d, 1, 2, 3, 4, 5, 6, 0x57};
constexpr RomId b{0x23, 1, 2, 3, 4, 5, 6, 0x28};
constexpr auto row = ProfileId::Ds2431A2Plus;
constexpr auto page = ProfileId::Ds24b33;

// Standard synthetic line, 1 us latest rise, 5 us recovery. At 3.3 V
// through 625 ohms D reaches its floor. B needs 3.4 V through 300 ohms.
struct Fixture {
    Time time{};
    Upstream upstream{};
    FakeBus fake;
    Transport port;
    CopyCircuit circuit{};
    LineEnvelope line{};
    MemorySource source{};
    Region data{};

    Fixture(ProfileId id, bool accelerated, Power power = Power::Continuous)
        : fake(time, upstream, power), port(fake.port(0)) {
        port.callbackUs = 25000;
        if (accelerated) {
            port.maxTxBytes = port.maxRxBytes = 32;
        } else {
            port.maxTxBytes = port.maxRxBytes = 0;
            port.writeBlock = nullptr;
            port.readBlock = nullptr;
            port.triplet = false;
            port.search = nullptr;
        }
        const bool wide = id == page;
        const auto timer = wide ? 5001u : id == row ? 10006u : 12506u;
        circuit.line = port.line;
        circuit.envelopeId = 7;
        circuit.guaranteed = true;
        circuit.switched = port.switched;
        circuit.sourceMinMv = wide ? 3400u : 3300u;
        circuit.sourceMaxMv = circuit.ceilingMv = 5250;
        circuit.floorMv = 2800;
        circuit.sourceUa = wide ? 2000u : 800u;
        circuit.pullupMilliOhm = wide ? 300000u : 625000u;
        circuit.edge = {0, 1000};
        circuit.armUs = 100;
        circuit.releaseUs = timer + 5;
        line = copyLine(circuit, wide);
        CHECK(line.valid());
        port.envelope = &line;
        if (power != Power::HostOnly) {
            port.supply = CopySupply{circuit.sourceUa, 2800, 5250, port.switched ? 5u : 0u, timer};
            port.circuit = &circuit;
        }
        source = {{}, port.line, 1, wide ? b : d, {id, 1}, {7, id, 2800, 5250, -40, 85}};
        data = {RegionKind::Ordinary, {0, wide ? 512u : 128u}};
    }

    MemoryPlan query(MemoryOp op, Range span, Err expected = Err::Ok,
                     bool borrowed = false, std::uint32_t gap = 0) {
        Bus bus;
        CHECK(bus.bind({port, nullptr, 0, false, clientSelection}).ok());
        source.binding = bus.binding();
        const auto controls = op == MemoryOp::ReadControls || op == MemoryOp::Activate ||
                              op == MemoryOp::ProtectPage || op == MemoryOp::LockCopies ||
                              op == MemoryOp::EditUser;
        const auto region = controls ? Region{RegionKind::Control, {128, 8}} : data;
        const auto owners = fake.trace.owners;
        const auto snapshots = fake.trace.snapshots;
        MemoryPlan plan{};
        const auto status = planMemory({source, op, region, span, borrowed, gap}, plan);
        CHECK(status.is(expected));
        CHECK(plan.regionKind == region.kind);
        CHECK(fake.trace.owners == owners && fake.trace.snapshots == snapshots &&
              !fake.trace.total && !fake.trace.clocks);
        CHECK(bus.end().ok());
        return plan;
    }
};

struct Cost {
    MemoryOp op;
    Range span;
    std::uint32_t acquisitions, copies, slots, accelerated;
};

// Stage 3 edit and D027 traces. Two searches (201 callbacks each),
// reset, 9 Match bytes and 3 F0 bytes cost 499 callbacks before data.
// Each 0F, AA and 55 adds a Match. D costs 177 + 185 + 112,
// B costs 369 + 361 + 112. E/S bit 8 is in the separate power budget.
// With blocks and triplets, each F0 is 2*66 + 2 + 1 + 1. Staging,
// inspection and copy take 5 + 6 + 11 for D or 5 + 5 + 11 for B.
// Closing confirmation clears participation. Reserve another 201 or 66
// callbacks before each staging sequence, never between 0F and Copy.
constexpr Cost rows[] = {
    {MemoryOp::Read,         {7, 2},    1,  0,   515,  136},
    {MemoryOp::Corroborate,  {7, 2},    4,  0,  2252,  544},
    {MemoryOp::ReadControls, {0, 8},    2,  0,  1126,  272},
    {MemoryOp::Edit,         {32, 1},   6,  1,  4053,  904},
    {MemoryOp::Edit,         {7, 2},   10,  2,  6980, 1536},
    {MemoryOp::Prepare,      {32, 32}, 18,  4, 12834, 2800},
    {MemoryOp::Activate,     {1, 1},    6,  1,  4437,  904},
    {MemoryOp::ProtectPage,  {3, 1},    4,  1,  2927,  632},
    {MemoryOp::LockCopies,   {4, 1},    4,  1,  2927,  632},
    {MemoryOp::EditUser,     {6, 2},    4,  1,  2927,  632},
    {MemoryOp::EditEmulated, {7, 2},   10,  2,  6980, 1536},
    {MemoryOp::Edit,         {0, 128}, 66, 16, 47958,10384},
};
constexpr Cost pages[] = {
    {MemoryOp::Read,         {31, 2},   1,  0,   515,  136},
    {MemoryOp::Corroborate,  {31, 2},   4,  0,  3020,  544},
    {MemoryOp::Edit,         {7, 2},    4,  1,  4063,  631},
    {MemoryOp::Edit,         {31, 2},   8,  2,  8126, 1262},
    {MemoryOp::Edit,         {0, 512}, 64, 16, 65008,10096},
};

void checkCost(const MemoryPlan& plan, Cost cost, bool accelerated, std::uint32_t releaseUs) {
    const auto commands = accelerated ? cost.accelerated : cost.slots;
    CHECK(plan.commandsPerCall == commands && plan.acquisitions == cost.acquisitions);
    CHECK(plan.copies == cost.copies && plan.records == cost.copies);
    // One acquisition, channel selection and release for the entire call.
    // Each copy reserves four callbacks plus unused arm and safe release.
    const auto callbacks = commands + 3 + 4 * cost.copies;
    const auto duration = callbacks * 25000 + cost.copies * (100 + releaseUs);
    const auto longest = cost.copies ? 100000 + 100 + releaseUs : 0;
    const auto& limits = plan.bounds;
    CHECK(limits.jobUs == duration && limits.blockingUs == duration);
    for (auto resource : {limits.wire, limits.master, limits.cpu})
        CHECK(resource.totalUs == duration && resource.longestUs == duration);
    CHECK(limits.upstream.totalUs == 4 * callbacks && limits.upstream.longestUs == 4);
    CHECK(limits.power.totalUs == cost.copies * longest && limits.power.longestUs == longest);
}

void traces(bool accelerated) {
    Fixture small(row, accelerated);
    Fixture large(page, accelerated);
    for (const auto& test : rows)
        checkCost(small.query(test.op, test.span), test, accelerated, 10011);
    for (const auto& test : pages)
        checkCost(large.query(test.op, test.span), test, accelerated, 5006);
}

void recovery() {
    Fixture f(page, false);
    // Two D036 attempts on the same page. Each borrowed call has two
    // local checks with no upstream transaction. The gap retains the lease.
    constexpr auto attempt = (4063u + 4 + 2) * 25000 + 100 + 5006;
    constexpr Range span{32, 32};
    f.query(MemoryOp::Recover, span, Err::InvalidArgument);
    constexpr auto lastGap = 0x7fffffffu - 2 * attempt;
    for (const auto gap : {23u, lastGap}) {
        const auto plan = f.query(MemoryOp::Recover, span, Err::Ok, true, gap);
        CHECK(plan.commandsPerCall == 4063 && plan.acquisitions == 8);
        CHECK(plan.copies == 2 && plan.records == 2);
        CHECK(plan.recoveryBytes == sizeof(InterruptedPage) + sizeof(PageRecovery) +
                                    sizeof(RecoveryPermit) + sizeof(std::uint64_t));
        CHECK(plan.risk && plan.risk->offset == 32 && plan.risk->length == 32);
        const auto& limits = plan.bounds;
        const auto job = 2 * attempt + gap;
        CHECK(limits.jobUs == job && limits.blockingUs == attempt);
        for (auto resource : {limits.wire, limits.master})
            CHECK(resource.totalUs == job && resource.longestUs == job);
        CHECK(limits.cpu.totalUs == 2 * attempt && limits.cpu.longestUs == attempt);
        CHECK(limits.upstream.totalUs == 2 * 4067 * 4 && limits.upstream.longestUs == 4);
        CHECK(limits.power.totalUs == 2 * 105106 && limits.power.longestUs == 105106);
    }
    f.query(MemoryOp::Recover, span, Err::Timeout, true, lastGap + 1);
    f.query(MemoryOp::Recover, span, Err::Timeout, true, UINT32_MAX);
    // At this boundary all ordinary commands still fit. Only the full
    // set of sixteen charged power intervals puts the job over the limit.
    f.port.callbackUs = (0x7fffffffu - 16 * 5106) / (65008 + 3 + 16 * 4);
    f.query(MemoryOp::Edit, {0, 512});
    ++f.port.callbackUs;
    f.query(MemoryOp::Edit, {0, 512}, Err::Timeout);
}

void conflictingSupply() {
    // 800 uA through 625 ohms gives a lower bound of 3300 mV.
    // A transient peak at 4210 mV cannot guarantee a sustained 4201 mV.
    Fixture f(row, false);
    constexpr Range one{0, 1};
    f.circuit.sourceMinMv = 3800;
    f.circuit.sourceMaxMv = 4200;
    f.circuit.overshootMv = 10;
    f.line = copyLine(f.circuit, false);
    auto& supply = *f.port.supply;
    supply.maximumMv = 3300;
    f.query(MemoryOp::Edit, one);
    --f.circuit.pullupMilliOhm; // Even a fractional mV gap is a conflict.
    f.query(MemoryOp::Edit, one, Err::PowerUnavailable);
    supply.minimumMv = supply.maximumMv = 4200;
    f.query(MemoryOp::Edit, one);
    ++supply.minimumMv;
    ++supply.maximumMv;
    f.query(MemoryOp::Edit, one, Err::PowerUnavailable);
    f.query(MemoryOp::Read, one);

    Fixture switched(row, true, Power::ExternalCutoff);
    switched.circuit.pullupMilliOhm = 2200000;
    switched.query(MemoryOp::Edit, one);
    ++switched.circuit.pullupMilliOhm;
    switched.query(MemoryOp::Edit, one, Err::PowerUnavailable);
}

void powerLimits() {
    constexpr Range one{0, 1};
    for (auto id : {ProfileId::Ds2431A1, row, page}) {
        Fixture f(id, false);
        f.query(MemoryOp::Edit, one);
        --f.port.supply->capacityUs;
        f.query(MemoryOp::Edit, one, Err::PowerUnavailable);
        f.query(MemoryOp::Read, one);
        ++f.port.supply->capacityUs;
        --f.circuit.releaseUs;
        f.query(MemoryOp::Edit, one, Err::PowerUnavailable);
        ++f.circuit.releaseUs;
        ++f.source.window.minimumMv;
        f.query(MemoryOp::Edit, one, Err::PowerUnavailable);
    }
    Fixture switched(page, true, Power::ExternalCutoff);
    switched.query(MemoryOp::Edit, one, Err::PowerUnavailable);
    Fixture basic(row, false, Power::HostOnly);
    basic.query(MemoryOp::Read, one);
    basic.query(MemoryOp::Edit, one, Err::PowerUnavailable);
}
} // namespace

int main() {
    traces(false);
    traces(true);
    recovery();
    conflictingSupply();
    powerLimits();
    return failures ? 1 : 0;
}
