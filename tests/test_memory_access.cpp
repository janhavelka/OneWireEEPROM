// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/OneWireEEPROM.h>
#include "FakeBus.h"
#include "TestLine.h"

#include <algorithm>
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
constexpr Region control{RegionKind::Control, {128, 8}};
constexpr Region ordinary(std::size_t start, std::size_t bytes) {
    return {RegionKind::Ordinary, {start, bytes}};
}

struct Fixture {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream, Power::Continuous};
    OwnerState& live{bridge.wires[0].owner};
    Transport port{bridge.port(0)};
    CopyCircuit circuit{};
    LineEnvelope line{};
    Bus bus;
    MemorySource source{};

    explicit Fixture(bool page = false) {
        circuit.line = port.line;
        circuit.envelopeId = live.envelopeId;
        circuit.guaranteed = true;
        circuit.floorMv = 2800;
        circuit.ceilingMv = 5250;
        circuit.sourceMinMv = 3400;
        circuit.sourceMaxMv = 5250;
        circuit.sourceUa = 2500;
        circuit.pullupMilliOhm = 300000;
        circuit.armUs = 100;
        circuit.releaseUs = 12520;
        line = copyLine(circuit, page);
        port.envelope = &line;
        port.callbackUs = 50000;
        port.circuit = &circuit;
        port.supply = CopySupply{2500, 2800, 5250, 0, 12510};
        CHECK(bus.bind({port, nullptr, 0, false, clientSelection}).ok());
        const auto id = page ? ProfileId::Ds24b33 : ProfileId::Ds2431A2Plus;
        source = {bus.binding(), port.line, 1, page ? b : d, {id, 19},
                  {live.envelopeId, id, 2800, 5250, -40, 85}, 42};
        live.exclusiveRom = source.rom;
    }

    ~Fixture() {
        CHECK(!bridge.trace.total && !bridge.trace.clocks);
        CHECK(bus.end().ok());
    }
};

void inventory() {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream};
    auto port = bridge.port(0);
    port.callbackUs = 50000;
    const auto line = searchLine(port);
    port.envelope = &line;
    Bus bus;
    CHECK(bus.bind({port, nullptr, 0, false, clientSelection}).ok());
    bridge.wires[0].devices[0] = {d, true};
    bridge.wires[0].devices[1] = {b, true};
    SearchCursor cursor{};
    RomObservation found[2]{};
    TransportBounds limits{};
    CHECK(bus.estimateSearch(2, false, limits).ok());
    const auto result = bus.search({bus.binding(), 1, {0, limits.jobUs}, limits}, cursor, found, 2);
    CHECK(result.complete && result.valid == 2 && found[0].rom == d && found[1].rom == b);
    const auto events = bridge.trace.total;
    const auto queries = bridge.trace.owners;
    for (const auto& device : found) {
        for (auto id : {ProfileId::Unknown, ProfileId::Ds2431Automotive, ProfileId::Ds28e07,
                        ProfileId::Ds24b33A, ProfileId::Ds24b33Unresolved, ProfileId::Ds2433}) {
            const bool page = device.rom == b && ((id == ProfileId::Ds2433 && ONEWIRE_EEPROM_PROFILE_DS2433) ||
                (id == ProfileId::Ds24b33A && ONEWIRE_EEPROM_PROFILE_DS24B33A));
            // An enabled page profile still needs the matching participant declaration.
            const MemorySource ambiguous{bus.binding(), port.line, 1, device.rom, {id, 1},
                                         {line.id, page ? ProfileId::Ds24b33 : id, 2800, 5250, -40, 85}};
            for (auto op : {MemoryOp::Read, MemoryOp::Edit, MemoryOp::ReadControls}) {
                const auto area = op == MemoryOp::ReadControls ? control : ordinary(0, 128);
                MemoryRequest request{ambiguous, op, area, {0, op == MemoryOp::ReadControls ? 8u : 1u}};
                MemoryPlan plan{};
                CHECK(planMemory(request, plan).is(Err::UnsupportedProfile));
                // Even with a refused 2.8 V window, known geometry reports exposure.
                const bool known = ONEWIRE_EEPROM_PROFILE_DS28E07 && id == ProfileId::Ds28e07 && device.rom == d;
                CHECK(plan.risk.has_value() == (known || (page && op != MemoryOp::ReadControls)));
                if (page && plan.risk) CHECK(plan.risk->length == (op == MemoryOp::Edit ? 32u : 0u));
                if (known && plan.risk) CHECK(plan.risk->length == (op == MemoryOp::Edit ? 8u : 0u));
                CHECK(checkGrant(request, {ambiguous, op, area, {}, 1}).is(Err::UnsupportedProfile));
                request.region = {RegionKind::Reserved, {0x88, 8}};
                request.span = {6, 1}; // No speculative identification read at 008Eh.
                CHECK(planMemory(request, plan).is(Err::UnsupportedProfile));
            }
        }
    }
    CHECK(bridge.trace.total == events && bridge.trace.owners == queries && bus.end().ok());
}

void alternatives() {
    Fixture f;
    MemoryRequest request{f.source, MemoryOp::Edit, ordinary(0, 128), {7, 2}};
    MemoryGrant grant{f.source, MemoryOp::Edit, ordinary(0, 16), control, 2};
    const auto before = f.bridge.trace.owners;
    const auto reject = [&](auto change) {
        auto wrong = grant;
        change(wrong);
        CHECK(!checkGrant(request, wrong).ok());
        CHECK(!checkGrant(request, wrong, Trigger{{8, 8}, 1}).ok());
    };
    reject([](auto& g) { g.source.rom = b; });
    reject([](auto& g) { g.source.route.master = nullptr; });
    reject([](auto& g) { ++g.source.route.channel; });
    reject([](auto& g) { ++g.source.binding.epoch; });
    reject([](auto& g) { ++g.source.connection; });
    reject([](auto& g) { ++g.source.route.configuration; });
    reject([](auto& g) { g.source.identity.profile = ProfileId::Ds2431A1; });
    reject([](auto& g) { g.source.identity.provenance = 20; });
    reject([](auto& g) { ++g.source.window.envelopeId; });
    reject([](auto& g) { ++g.source.content; });
    reject([](auto& g) { g.operation = MemoryOp::Read; });
    reject([](auto& g) { g.allowed = ordinary(0, 15); });
    reject([](auto& g) { g.allowed = ordinary(1, 15); });
    reject([](auto& g) { g.allowed = ordinary(0, SIZE_MAX); });
    reject([](auto& g) { g.additional.reset(); });
    reject([](auto& g) { g.additional->physical.length = 7; });
    reject([](auto& g) { g.copies = 1; });
    CHECK(before == f.bridge.trace.owners);
    CHECK(checkGrant(request, grant).ok());
    CHECK(checkGrant(request, grant, Trigger{{0, 8}, 0}).ok());
    CHECK(checkGrant(request, grant, Trigger{{8, 8}, 1}).ok());
    CHECK(!checkGrant(request, grant, Trigger{{8, 8}, 0}).ok());
    CHECK(checkGrant(request, grant, Trigger{{8, 8}, 0, 1}).ok());
    CHECK(!checkGrant(request, grant, Trigger{{8, 8}, 1, 1}).ok());
    CHECK(!checkGrant(request, grant, Trigger{{0, 8}, 1, SIZE_MAX}).ok());
    CHECK(!checkGrant(request, grant, Trigger{{0, 8}, 1}).ok());
    CHECK(!checkGrant(request, grant, Trigger{{8, 8}, 2}).ok());
    CHECK(!checkGrant(request, grant, Trigger{{1, 8}, 0}).ok());
    CHECK(!checkGrant(request, grant, Trigger{{16, 8}, 1}).ok());
    CHECK(!checkGrant(request, grant, Trigger{{0, 7}, 0}).ok());
    const auto live = f.live;
    const auto revoke = [&](auto change, Err error) {
        change(f.live);
        CHECK(checkGrant(request, grant).is(error));
        CHECK(checkGrant(request, grant, Trigger{{8, 8}, 1}).is(error));
        f.live = live;
    };
    revoke([](auto& s) { ++s.connection; }, Err::StaleBinding);
    revoke([](auto& s) { ++s.configuration; }, Err::StaleBinding);
    revoke([](auto& s) { ++s.envelopeId; }, Err::StaleBinding);
    revoke([](auto& s) { s.authorized = false; }, Err::Protected);
    revoke([](auto& s) { s.cancelled = true; }, Err::Cancelled);
    revoke([](auto& s) { s.poweredUs = 1999; }, Err::Busy);
    revoke([](auto& s) { s.exclusiveRom = b; }, Err::Protected);
    revoke([](auto& s) { s.exclusiveRom.reset(); }, Err::Protected);
    CHECK(f.bus.bind({f.port, nullptr, 0, false, clientSelection}).ok());
    CHECK(checkGrant(request, grant).is(Err::StaleBinding));
}

void limits(bool page) {
    Fixture f(page);
    const auto& s = f.source;
    const auto calls = f.bridge.trace.owners;
    MemoryRequest edit{s, MemoryOp::Edit, ordinary(0, page ? 512u : 128u), {7, 1}};
    MemoryPlan plan{};
    CHECK(planMemory(edit, plan).ok() && plan.risk && plan.risk->offset == 0 &&
          plan.risk->length == (page ? 32u : 8u) && plan.copies == 1 &&
          plan.profile->writeImplemented);
    const auto reject = [&](auto change) {
        auto wrong = edit;
        change(wrong.source);
        CHECK(!planMemory(wrong, plan).ok());
    };
    reject([](auto& v) { v.identity.provenance = 0; });
    reject([](auto& v) { v.rom.back() ^= 1; });
    reject([](auto& v) { v.window.minimumMv = 2799; });
    reject([](auto& v) { v.window.maximumMv = 5251; });
    reject([](auto& v) { v.window.maximumC = 86; });
    reject([](auto& v) { v.window.minimumC = -41; });
    reject([](auto& v) { v.window.minimumC = 25; v.window.maximumC = 23; });
    reject([](auto& v) { v.window.participant = ProfileId::Unknown; });
    reject([](auto& v) { ++v.window.envelopeId; });
    reject([](auto& v) { ++v.route.channel; });
    reject([](auto& v) { ++v.route.configuration; });
    if (!page) {
        auto unmarked = edit;
        unmarked.source.identity.profile = unmarked.source.window.participant = ProfileId::Ds2431Unmarked;
        CHECK(planMemory(unmarked, plan).is(Err::UnsupportedProfile) && plan.risk && !plan.copy);
        unmarked.operation = MemoryOp::Read;
        CHECK(planMemory(unmarked, plan).ok() && !plan.copy);
    }
    CHECK(calls == f.bridge.trace.owners);
    MemoryGrant grant{s, MemoryOp::Edit, ordinary(0, 8), {}, 1};
    if (!page) grant.additional = control;
    CHECK(checkGrant(edit, grant).ok() == !page);
    grant.allowed = ordinary(0, 32);
    CHECK(checkGrant(edit, grant).ok());
    if (page) {
        CHECK(checkGrant(edit, grant, Trigger{{0, 32}, 0}).ok());
        CHECK(!checkGrant(edit, grant, Trigger{{0, 31}, 0}).ok());
        CHECK(!checkGrant(edit, grant, Trigger{{31, 1}, 0}).ok());
    }
    grant.allowed = ordinary(7, 1);
    CHECK(checkGrant(edit, grant).is(Err::Protected));

    MemoryRequest pair{s, MemoryOp::Corroborate, edit.region, {7, 2}};
    MemoryGrant readPair{s, MemoryOp::Corroborate, ordinary(7, 2)};
    CHECK(checkGrant(pair, readPair).is(Err::Protected));
    readPair.allowed = ordinary(0, page ? 32u : 16u);
    CHECK(checkGrant(pair, readPair).ok());
    CHECK(planMemory(pair, plan).ok() && plan.extent.offset == 0 &&
          plan.extent.length == (page ? 32u : 16u) && plan.risk && !plan.risk->length);
    --readPair.allowed.physical.length;
    CHECK(checkGrant(pair, readPair).is(Err::Protected));

    // Bytes 1 and 33 are authorized for reads. Neither end unit fits.
    const auto part = ordinary(1, 33);
    for (auto offset : {0u, 32u}) {
        MemoryRequest request{s, MemoryOp::Read, part, {offset, 1}};
        MemoryGrant read{s, MemoryOp::Read, part};
        CHECK(checkGrant(request, read).ok());
        request.operation = MemoryOp::Corroborate;
        CHECK(planMemory(request, plan).is(Err::Protected));
        request.operation = MemoryOp::Edit;
        CHECK(planMemory(request, plan).is(Err::Protected) && plan.risk &&
              plan.risk->offset == (offset ? 32u : 0u));
    }
    edit.span = {edit.region.physical.length, 0};
    CHECK(planMemory(edit, plan).ok() && plan.risk && !plan.risk->length && !plan.copies &&
          !plan.workspaceBytes && !plan.bounds.jobUs && checkStorage(edit, {}).ok());
    edit.span = {SIZE_MAX, 2};
    CHECK(planMemory(edit, plan).is(Err::OutOfRange) && !plan.risk);
    edit.span = {1, SIZE_MAX};
    CHECK(planMemory(edit, plan).is(Err::OutOfRange) && !plan.risk);
}

void storage(bool page) {
    Fixture f(page);
    const auto& s = f.source;
    std::uint8_t payload[512]{}, workspace[600]{}, expected[512]{};
    UnitResult records[16]{};
    const auto check = [&](MemoryRequest job, std::size_t bytes, std::size_t slots,
                           std::size_t scratch, std::size_t original = 0) {
        MemoryPlan plan{};
        CHECK(planMemory(job, plan).ok() && plan.workspaceBytes == scratch &&
              plan.records == slots && plan.recordAlignment == alignof(UnitResult));
        MemoryStorage buffers{payload, bytes, workspace, scratch, records, slots,
                              original ? expected : nullptr, original};
        CHECK(checkStorage(job, buffers).ok());
        const auto refuse = [&](auto change) {
            auto bad = buffers;
            change(bad);
            CHECK(!checkStorage(job, bad).ok());
        };
        if (bytes) {
            refuse([](auto& v) { --v.payloadBytes; });
            refuse([](auto& v) { v.payload = nullptr; });
            if (scratch) refuse([](auto& v) { v.payload = v.workspace + v.workspaceBytes - 1; });
        }
        if (scratch) {
            refuse([](auto& v) { --v.workspaceBytes; });
            refuse([](auto& v) { v.workspace = nullptr; });
            refuse([](auto& v) { v.workspaceBytes = SIZE_MAX; });
        }
        if (slots) {
            refuse([](auto& v) { --v.count; });
            refuse([](auto& v) { v.count = SIZE_MAX; });
            refuse([](auto& v) { v.records = nullptr; });
            refuse([](auto& v) { v.workspace = reinterpret_cast<std::uint8_t*>(v.records); });
            refuse([](auto& v) {
                auto* raw = reinterpret_cast<std::uint8_t*>(v.records);
                v.records = reinterpret_cast<UnitResult*>(raw + 1);
            });
        }
        if (original) {
            refuse([](auto& v) { --v.expectedBytes; });
            refuse([](auto& v) { v.expected = nullptr; });
            refuse([](auto& v) { v.expected = v.payload; });
            refuse([](auto& v) { v.expected = v.workspace; });
        }
    };
    const auto area = ordinary(0, page ? 512u : 128u);
    check({s, MemoryOp::Read, area, {7, 2}}, 2, 0, 0);
    check({s, MemoryOp::Corroborate, area, {7, 2}}, 2, 0, page ? 64u : 16u);
    check({s, MemoryOp::Edit, area, {7, 1}}, 1, 1, page ? 101u : 37u);
    check({s, MemoryOp::Edit, area, {7, 2}}, 2, page ? 1u : 2u, page ? 101u : 45u, page ? 32u : 16u);
    check({s, MemoryOp::Edit, area, area.physical}, area.physical.length, 16, page ? 581u : 157u);
    if (page) {
        check({s, MemoryOp::Recover, area, {32, 32}, true, 50}, 32, 2, 101, 32);
    } else {
        check({s, MemoryOp::ReadControls, control, {0, 8}}, 8, 0, 8);
        check({s, MemoryOp::Prepare, area, {32, 32}}, 0, 4, 61);
        check({s, MemoryOp::Activate, control, {1, 1}}, 0, 1, 85);
        check({s, MemoryOp::ProtectPage, control, {3, 1}}, 0, 1, 29);
        check({s, MemoryOp::LockCopies, control, {4, 1}}, 0, 1, 29);
        check({s, MemoryOp::EditUser, control, {6, 2}}, 2, 1, 29);
        check({s, MemoryOp::EditEmulated, area, {7, 2}}, 2, 2, 45, 16);
    }
}

void controls() {
    Fixture f;
    const auto& s = f.source;
    MemoryPlan plan{};
    const MemoryRequest edit{s, MemoryOp::Edit, ordinary(0, 128), {32, 1}};
    ControlObservation observed{s, ordinary(32, 32), Protection::Protected};
    CHECK(planMemory(edit, plan, &observed).ok() && plan.protection == Protection::Protected &&
          plan.copies == 1 && plan.additional && plan.additional->kind == RegionKind::Control);
    auto stale = observed;
    ++stale.source.connection;
    CHECK(planMemory(edit, plan, &stale).ok() && plan.protection == Protection::Unknown);
    stale = observed;
    stale.source.rom = b;
    CHECK(planMemory(edit, plan, &stale).ok() && plan.protection == Protection::Unknown);
    stale = observed;
    --stale.source.content;
    CHECK(planMemory(edit, plan, &stale).ok() && plan.protection == Protection::Unknown);
    observed.region = ordinary(32, 1);
    CHECK(planMemory(edit, plan, &observed).ok() && plan.protection == Protection::Unknown);
    ControlObservation lock{s, control, Protection::Locked};
    const MemoryRequest read{s, MemoryOp::ReadControls, control, {0, 8}};
    CHECK(planMemory(read, plan, &lock).ok() && plan.protection == Protection::Locked);
    ++lock.source.route.configuration;
    CHECK(planMemory(read, plan, &lock).ok() && plan.protection == Protection::Unknown);
    Fixture original(true);
    CHECK(planMemory({original.source, MemoryOp::Edit, ordinary(0, 512), {0, 1}}, plan, &lock).ok() &&
          plan.protection == Protection::NoControls);
    CHECK(planMemory({original.source, MemoryOp::ReadControls, control, {0, 8}}, plan)
          .is(Err::UnsupportedProfile));
}

void permanent() {
    Fixture f;
    const auto& s = f.source;
    const auto page = ordinary(32, 32);
    MemoryPlan plan{};
    MemoryRequest prep{s, MemoryOp::Prepare, page, {0, 32}};
    MemoryGrant grant{s, MemoryOp::Prepare, page, control, 4};
    CHECK(checkGrant(prep, grant).ok());
    CHECK(!checkGrant(prep, grant, Trigger{{40, 8}, 0, 1}).ok());
    for (std::size_t row = 0; row < 4; ++row) {
        for (std::size_t charged = 0; charged <= 4; ++charged)
            CHECK(checkGrant(prep, grant, Trigger{{32 + row * 8, 8}, charged}).ok() == (row == charged));
    }
    CHECK(planMemory(prep, plan).ok() && plan.copies == 4 && plan.risk &&
          plan.risk->offset == 32 && plan.risk->length == 32 && plan.acquisitions == 18);
    --grant.copies;
    CHECK(!checkGrant(prep, grant).ok());
    prep.span.length = 8;
    CHECK(!planMemory(prep, plan).ok());
    const MemoryRequest activate{s, MemoryOp::Activate, control, {1, 1}};
    CHECK(planMemory(activate, plan).ok() && plan.copies == 1 && plan.risk &&
          plan.risk->offset == 128 && plan.risk->length == 8 && plan.additional &&
          plan.additional->physical.offset == 32 && plan.additional->physical.length == 32);
    CHECK(!checkGrant(activate, grant).ok());
    grant = {s, MemoryOp::Activate, control, ordinary(32, 31), 1};
    CHECK(!checkGrant(activate, grant).ok());
    grant.additional = page;
    CHECK(checkGrant(activate, grant, Trigger{{128, 8}, 0}).ok());
    CHECK(!checkGrant(activate, grant, Trigger{{32, 8}, 0}).ok());

    Preparation history{};
    history.source = s;
    history.generation = 1;
    history.page = page.physical;
    history.verified.fill(0xff);
    CHECK(!checkPreparation(activate, history).ok()); // A blank-looking page is insufficient.
    history.transfer.addBytes(428, 208);
    history.transfer.cleanup = Status::Ok();
    for (std::size_t i = 0; i < 4; ++i) {
        auto& row = history.rows[i];
        row.physical = {32 + 8 * i, 8};
        row.compare = Status::Ok();
        row.stagedBytes = 8;
        row.write = Status::Ok();
        CHECK(row.recordAttempt(AttemptKind::Preparation, CopyState::Confirmed).ok());
        row.verify = Status::Ok();
    }
    CHECK(checkPreparation(activate, history).ok());
    const auto reject = [&](auto change) {
        auto bad = history;
        change(bad);
        CHECK(!checkPreparation(activate, bad).ok());
    };
    reject([](auto& h) { h.transfer.rxBytes = 64; });
    reject([](auto& h) { h.generation = 0; });
    reject([](auto& h) { h.transfer.cleanup.reset(); });
    reject([](auto& h) { h.transfer.primary.msg = nullptr; });
    reject([](auto& h) { h.transfer.cleanup->msg = nullptr; });
    reject([](auto& h) { h.rows[1].compare->msg = nullptr; });
    reject([](auto& h) { h.rows[2].write->msg = nullptr; });
    reject([](auto& h) { h.rows[3].verify->msg = nullptr; });
    for (std::size_t index : {std::size_t{0}, SIZE_MAX}) {
        reject([&](auto& h) {
            h.transfer.phase = ProtocolPhase::Copy;
            h.transfer.index = index;
        });
    }
    reject([](auto& h) { ++h.transfer.txBytes; });
    reject([](auto& h) { --h.transfer.txBytes; });
    reject([](auto& h) { ++h.transfer.rxBytes; });
    reject([](auto& h) { --h.transfer.rxBytes; });
    reject([](auto& h) { h.rows[1] = h.rows[0]; });
    reject([](auto& h) { std::swap(h.rows[0], h.rows[1]); });
    reject([](auto& h) { h.rows[2].copy = CopyState::Possible; });
    reject([](auto& h) { h.rows[2].attempt = AttemptKind::Ordinary; });
    reject([](auto& h) { h.rows[2].verify.reset(); });
    reject([](auto& h) { h.rows[2].skipped = true; });
    reject([](auto& h) { h.verified.back() = 0xfe; });
    reject([](auto& h) { ++h.source.connection; });
    reject([](auto& h) { ++h.source.content; });
    reject([](auto& h) { h.page.offset = 0; });
    reject([](auto& h) { h.transfer.cleanup = Status::Error(Err::Timeout, "release"); });
}

void recovery() {
    Fixture f(true);
    const auto& s = f.source;
    const auto page = ordinary(32, 32);
    MemoryRequest request{s, MemoryOp::Recover, page, {0, 32}, true, 100};
    MemoryGrant grant{s, MemoryOp::Recover, page, {}, 2};
    CHECK(checkGrant(request, grant).ok());
    CHECK(checkGrant(request, grant, Trigger{{32, 32}, 1}).ok());
    CHECK(!checkGrant(request, grant, Trigger{{32, 32}, 0, 1}).ok());
    CHECK(!checkGrant(request, grant, Trigger{{32, 32}, 2}).ok());
    --grant.copies;
    CHECK(!checkGrant(request, grant).ok());
    MemoryPlan plan{};
    request.borrowed = false;
    CHECK(!planMemory(request, plan).ok());
    CHECK(plan.risk && plan.risk->offset == 32 && plan.risk->length == 32);
    request.borrowed = true;
    request.span = {1, 31};
    CHECK(!planMemory(request, plan).ok());
}
} // namespace

int main() {
    inventory();
    alternatives();
    for (bool page : {false, true}) {
        limits(page);
        storage(page);
    }
    controls();
    permanent();
    recovery();
    return failures ? 1 : 0;
}
