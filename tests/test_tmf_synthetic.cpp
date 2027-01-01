// SPDX-License-Identifier: MIT
#include "TmfFixture.h"
#include "Session.h"

namespace onewireeeprom {
// Test-only access to the same staging primitive as stageAndCopy.
struct BusTest {
    static Status stage(Session& session, const Profile& profile, RomId rom, Range page,
                        const std::uint8_t* data, StagedPage& token) {
        std::size_t accepted{};
        return session.stageUnit(profile, rom, page, data, token, accepted);
    }
};
} // namespace onewireeeprom

namespace {
// One Page edit. Four 136-command F0 observations, a 137-command
// A5 preimage, a new search and Match. All indices include acquire/select.
constexpr std::size_t stage = 2 + 4 * 136 + 137 + 68;
constexpr auto copy = stage + 11, finalSlot = copy + 9, release = finalSlot + 1;

struct Writer : Fixture {
    bool resetRefused{};
    explicit Writer(const Part& p, bool crossing = false) : Fixture(p) {
        const auto first = p.blocks - (crossing ? 2 : 1);
        const auto start = first * p.width;
        const auto pages = crossing ? 2u : 1u;
        q.operation = grant.operation = MemoryOp::Edit;
        if (crossing) q.span = {start + p.width - 1, 2};
        grant.allowed.physical = {q.span.offset - 31, pages * 32};
        grant.additional = Region{RegionKind::Control, {p.controls + first, pages}};
        grant.protectionScope = {{start, p.size - start}, {p.lock, 1}};
        grant.copies = pages;
        data.fill(0x75);
        storage.count = pages;
        storage.workspaceBytes = pages * 32 + 64;
    }

    WriteResult run() { return driver.write(job(), q, grant, storage); }
};

void edit(const Part& p) {
    Writer f(p);
    auto& c = f.chip;
    MemoryPlan plan{};
    CHECK(planMemory(f.q, plan).ok());
    CHECK(plan.acquisitions == 6 && plan.copy && plan.copy->holdUs == 1000 && !plan.copy->offsetUs);
    CHECK(plan.additional && plan.additional->physical.offset == p.controls + p.blocks - 1);
    CHECK(plan.protectionScope.blocks.offset == (p.blocks - 1) * p.width);
    CHECK(plan.protectionScope.blocks.length == p.size - (p.blocks - 1) * p.width);
    CHECK(plan.protectionScope.lock.offset == p.lock && plan.protectionScope.lock.length == 1);
    f.bridge.executor = &f;
    f.bridge.duringHold = [](void* context) {
        auto& w = *static_cast<Writer*>(context);
        CHECK(w.bridge.powered());
        const auto before = w.trace.total;
        CHECK(!w.bus.recover(w.probeJob()).status().ok() && w.trace.total == before);
        w.resetRefused = true;
    };
    f.trace.skip = stage;
    const auto w = f.run();
    CHECK(w.status().ok() && w.wear() == 1 && w.confirmedCopies == 1 && w.verified == 1);
    CHECK(w.risk && w.risk->offset == p.size - 32 && w.risk->length == 32);
    CHECK(f.records[0].stagedBytes == 32 && f.records[0].verify && f.records[0].verify->ok());
    CHECK(c.stages == 1 && c.inspections == 2 && c.copies == 1 && c.pages == 2);
    CHECK(c.bytes[p.size - 1] == 0x75 && c.bytes[p.size - 2] == 30);
    CHECK(f.resetRefused);
    constexpr unsigned ops[]{0xf0,0xf0,0xf0,0xf0,0xa5,0x0f,0xaa,0x55,0xaa,0xa5};
    CHECK(c.count == std::size(ops) && std::equal(std::begin(ops), std::end(ops), c.commands));
    CHECK(c.addresses[0] == p.controls + p.blocks - 1 && c.addresses[1] == c.addresses[0]);
    CHECK(c.addresses[2] == p.lock && c.addresses[3] == p.lock);
    for (auto i : {4,5,7,9}) CHECK(c.addresses[i] == p.size - 32);
    const auto& t = f.trace.events;
    CHECK(t[20].op == Op::Final && t[21].op == Op::Complete && t[21].reply.heldUs >= 1000);
    CHECK(t[22].op == Op::Read && t[22].data[0] == 0xaa && t[22].start >= t[20].end + 1000);
    CHECK(t[23].op == Op::Reset && t[26].data[2] == 0x9f);
    CHECK(w.transfer.rxBytes == 4 + 68 + 2 + 2 * 37 + 1);
    f.bridge.duringHold = nullptr;
    const auto skip = f.run();
    CHECK(skip.status().ok() && skip.skipped == 1 && !skip.wear() && c.copies == 1);
}

void preflight(const Part& p, bool wider) {
    Writer f(p, true);
    const auto grant = f.grant;
    for (unsigned i = 0; i < 4; ++i) {
        if (i == 0) f.grant.additional.reset();
        if (i == 1) --f.grant.protectionScope.blocks.length;
        if (i == 2) ++f.grant.protectionScope.lock.offset;
        if (i == 3) --f.grant.copies;
        CHECK(f.run().status().is(Err::Protected) && !f.trace.total);
        f.grant = grant;
    }
    f.grant.source.content++;
    CHECK(f.run().status().is(Err::StaleBinding) && !f.trace.total);
    f.grant = grant;
    f.chip.bytes[p.lock] = 0xaa;
    for (auto code : {0x55u, 0xaau}) {
        f.chip.bytes[p.controls + p.blocks - 1] = static_cast<std::uint8_t>(code);
        const auto w = f.run();
        CHECK(w.status().is(Err::Protected) && !w.wear() && w.risk && w.risk->length == 64);
        CHECK(!f.chip.stages && !f.chip.pages);
    }
    f.chip.bytes[p.controls + p.blocks - 1] = 0;
    if (wider) f.grant.protectionScope.blocks = {0, p.size}; // Same exact lock.
    const auto w = f.run();
    CHECK(w.status().ok() && w.wear() == 2 && w.verified == 2 && f.chip.copies == 2);
    CHECK(f.records[0].physical.offset + 32 == f.records[1].physical.offset);
}

void stale(const Part& p) {
    Writer f(p);
    Session session;
    const auto& source = f.q.source;
    const auto& profile = *resolveProfile(source.identity, p.rom);
    TransportPlan wire{};
    wire.commands = 512;
    TransportBounds bounds{};
    CHECK(estimate(f.port, wire, bounds).ok());
    CHECK(session.openSession(f.bus, {f.bus.binding(), 1, {f.time.caller, bounds.jobUs}, bounds},
                              wire, p.rom, 1).ok());
    const Range page{p.size - 32, 32};
    StagedPage token;
    Selection selection{};
    std::array<std::uint8_t, 3> fields{};
    CHECK(BusTest::stage(session, profile, p.rom, page, f.data.data(), token).ok());
    CHECK(f.chip.inspected && f.chip.staged);
    MemoryRead read{};
    read.source = source;
    CHECK(session.acquireRead(profile, read, page, f.scratch.data()).ok());
    CHECK(!f.chip.staged);
    const auto before = f.trace.total;
    CHECK(session.takeStagedPage(token, page, selection, fields).is(Err::StaleBinding));
    CHECK(!f.chip.copies && f.trace.total == before);
    CHECK(!session.finishSession().status().ok());
}

void faults(const Part& p) {
    // Withdraw authority after the verified echo and before the trigger.
    {
        Writer f(p);
        f.bridge.faults[0] = {copy, Fault::Revoke};
        const auto w = f.run();
        CHECK(!w.status().ok() && !w.wear() && !f.chip.copies && f.chip.inspections == 1);
    }
    {
        Writer f(p);
        MemoryPlan plan{};
        f.circuit.pullupMilliOhm = 500000;
        CHECK(planMemory(f.q, plan).is(Err::PowerUnavailable) && !f.trace.total);
        f.circuit.pullupMilliOhm = 505000;
        f.circuit.guaranteed = false;
        CHECK(planMemory(f.q, plan).is(Err::PowerUnavailable) && !f.trace.total);
    }
    for (auto event : {71u + 136, 71u + 3 * 136}) {
        for (auto fault : {Fault::Flip, Fault::Partial, Fault::Excess}) {
            Writer f(p);
            f.bridge.faults[0] = {event, fault};
            const auto w = f.run();
            CHECK(!w.status().ok() && !w.wear() && !f.chip.pages && !f.chip.stages);
            if (fault == Fault::Flip) CHECK(w.status().is(Err::ConflictingReads));
        }
    }
    for (auto offset : {2u, 6u, 7u, 8u, 22u, 26u, 27u, 28u, 99u}) {
        Writer f(p);
        f.bridge.faults[0] = {stage + offset, Fault::Flip, offset == 26 ? 23u : 0u};
        const auto w = f.run();
        CHECK(!w.status().ok() && !w.verified && f.records[0].stagedBytes == 32);
        if (offset < 11) CHECK(!w.wear() && !f.chip.copies);
        else {
            CHECK(w.wear() == 1 && w.uncertain && w.uncertain->length == 32);
            CHECK(w.confirmedCopies == (offset == 99 ? 1u : 0u));
        }
    }
    for (auto fault : {Fault::Interrupted, Fault::EarlyRelease, Fault::LostRelease}) {
        Writer f(p);
        f.bridge.faults[0] = {release, fault};
        const auto w = f.run();
        CHECK(!w.status().ok() && w.uncertain && w.possibleCopies == 1 && !w.verified);
        CHECK(f.chip.inspections == 1 && f.chip.pages == 1);
    }
    Writer f(p);
    f.chip.wrongStorage = true;
    const auto w = f.run();
    CHECK(w.status().is(Err::VerifyMismatch) && w.confirmedCopies == 1 && !w.verified);
}

// Exercise the responder without the driver. Copy requires a full
// Read Scratchpad. Even a matching old tuple cannot survive a memory read.
void disturbance(const Part& p) {
    Fixture f(p);
    const auto send = [&](unsigned value) {
        for (unsigned b = 0; b < 8; ++b) f.wire.slot((value & (1u << b)) != 0);
    };
    const auto select = [&](unsigned opcode) {
        CHECK(f.wire.reset());
        send(0x55);
        for (auto b : p.rom) send(b);
        send(opcode);
    };
    for (auto op : {0u, 0xf0u, 0xa5u}) {
        select(0x0f);
        send(0); send(0);
        for (int i = 0; i < 32; ++i) send(0xab);
        if (op) {
            select(0xaa);
            for (int i = 0; i < 37; ++i) send(0xff);
            CHECK(f.chip.inspected);
            select(op);
            send(op == 0xf0 ? p.lock : 0);
            send(op == 0xf0 ? p.lock >> 8 : 0);
            send(0xff);
        }
        select(0x55);
        send(0); send(0); send(31);
        CHECK(!f.chip.copies && !f.chip.bytes[0]);
    }
}
} // namespace

int main() {
    for (const auto& p : parts) {
        if (!p.enabled) continue;
        edit(p);
        preflight(p, false);
        preflight(p, true);
        stale(p);
        faults(p);
        disturbance(p);
    }
    return failures != 0;
}
