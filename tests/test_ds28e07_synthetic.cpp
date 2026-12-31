// SPDX-License-Identifier: MIT
#include "Ds2431Fixture.h"

namespace {
constexpr auto part = ProfileId::Ds28e07;
struct Device : Fixture {
    explicit Device(ProfileId id = part, std::uint32_t releaseUs = 12514)
        : Fixture(id, false, false, 12507, 3000, releaseUs) {}
    void select(ProtectionPermit& p, MemoryOp op, Range span) {
        const bool ordinary = op == MemoryOp::Prepare || op == MemoryOp::EditEmulated;
        request.operation = op;
        request.span = span;
        request.region = ordinary ? data : controls;
        p.authorized = true;
        p.expected = image.controls;
        p.generation = history.generation;
        p.pageRevision = &wire.pageRevision;
        wire.pageRevision = request.source.content;
        MemoryPlan plan{};
        CHECK(planMemory(request, plan).ok());
        p.grant = {request.source, op, {request.region.kind, plan.extent}, plan.additional, plan.copies};
        const bool payload = op == MemoryOp::EditEmulated;
        storage = {payload ? input.data() : nullptr, payload ? span.length : 0,
                   scratch.data(), plan.workspaceBytes, records.data(), plan.records};
        trace.total = trace.size = 0;
    }

    ProtectionResult activate(const Preparation& prior, bool authorized = true) {
        ProtectionPermit permit;
        select(permit, MemoryOp::Activate, {1, 1});
        permit.authorized = authorized;
        return driver.permanentlyActivateEmulation(job(), {request, &prior, true}, permit, storage);
    }
};

void budgets() {
    // A fixed worst-case cutoff reserves the same time for all parts.
    // Also model a programmable timer with the SAME release rule per
    // request: hold + offset + rise(1) + early/late error(2) + recovery(6).
    // Only the part requirement varies. Never shorten a fixed release bound.
    std::uint32_t reference{};
    for (auto id : {a2, part, a1}) {
        {
            Device fixed(id);
            CHECK(fixed.job().deadline.budgetUs == 911u * 50000u + 100u + 12514u);
        }
        const auto hold = id == a2 ? 10000u : id == part ? 12000u : 12500u;
        const auto offset = id == part ? 6u : 5u;
        Device d(id, hold + offset + 9u);
        MemoryPlan plan{};
        CHECK(planMemory(d.request, plan).ok() && plan.copy);
        if (!plan.copy) continue;
        CHECK(plan.copy->holdUs == hold && plan.copy->loadUa == (id == part ? 1200u : 800u));
        CHECK(plan.copy->offsetUs == (id == part ? 6u : 5u));
        CHECK(plan.acquisitions == 6 && plan.copies == 1 && plan.workspaceBytes == 37);
        // 6 bracketed reads, 88 staging/copy callbacks, 3 lease and 4 power callbacks.
        CHECK(plan.commandsPerCall == 6 * 136 + 88);
        CHECK(plan.bounds.jobUs == 911u * 50000u + 100u + hold + offset + 9u);
        if (id == a2) reference = plan.bounds.jobUs;
        CHECK(plan.bounds.jobUs == reference + (id == a2 ? 0u : id == part ? 2001u : 2500u));
        auto shortJob = d.job();
        shortJob.deadline.budgetUs = reference;
        if (id != a2) {
            const auto refused = d.driver.write(shortJob, d.request, d.grant, d.history, d.storage);
            CHECK(refused.status().is(Err::Timeout) && !d.trace.total && !refused.wear());
        }
        const auto w = d.run();
        CHECK(w.status().ok() && w.verified == 1 && w.confirmedCopies == 1 && d.image.frames == 6);
        CHECK(w.risk && w.risk->offset == 32 && w.risk->length == 8);
        CHECK(d.image.bytes[39] == 0xa5 && d.image.bytes[38] == 6 && d.script.incoming == edit.stored);
        // Fig. 7a, low-first inverted CRC-16. Independent literals from
        // shifting 8005h left over 0F 20 00 + data and AA 20 00 07 + data.
        const auto& t = d.trace.events;
        CHECK(t[68].op == Op::Write && t[68].data[0] == 0x0f && t[68].data[1] == 32 && !t[68].data[2]);
        CHECK(t[70].op == Op::Read && t[70].data[0] == 0x49 && t[70].data[1] == 0x49);
        CHECK(t[73].op == Op::Write && t[73].data[0] == 0xaa);
        CHECK(t[74].data[0] == 32 && !t[74].data[1] && t[74].data[2] == 7);
        CHECK(t[76].op == Op::Read && t[76].data[0] == 0x6e && t[76].data[1] == 0x1e);
        CHECK(t[79].data[0] == 0x55 && t[79].data[1] == 32 && !t[79].data[2]);
        CHECK(t[completion].data[0] == 0xaa && w.transfer.txBytes == 128 && w.transfer.rxBytes == 64);
        CHECK(d.trace.events[arm].duration == hold + (id == part ? 8u : 7u));
    }
}

void failuresBeforeCopy() {
    Device bad;
    auto& frame = bad.script.replies[0].scratchpad.readFrame;
    frame[2] = 6;
    frame[11] = 0x63;
    frame[12] = 0x8e;
    const auto rejected = bad.run();
    CHECK(rejected.status().is(Err::Protocol) && bad.script.stages == 1 && !bad.script.copies);
    CHECK(!rejected.wear() && bad.image.frames == 4 && bad.trace.size < copyHeader);
    for (auto code : {0x55, 0xaa}) {
        Device d;
        d.crossing();
        d.history.expected[1] = d.image.controls[1] = static_cast<std::uint8_t>(code);
        const auto result = d.run();
        CHECK(result.status().is(Err::Protected) && !d.script.stages && !result.wear());
        CHECK(d.image.frames == 2 && result.risk && result.risk->offset == 24 && result.risk->length == 16);
    }
    Device conflict;
    conflict.bridge.faults[0] = {2 + acquisition + 69, Fault::Flip, 4};
    CHECK(conflict.run().status().is(Err::ConflictingReads) && !conflict.script.stages);
}

void emulation() {
    Device d;
    d.script.modelProtection = true;
    d.image.bytes.fill(0xff);
    CHECK(!d.activate({}).write.status().ok() && !d.trace.total && !d.script.stages);
    ProtectionPermit prepare;
    d.select(prepare, MemoryOp::Prepare, {32, 32});
    const auto page = d.driver.prepareEmulation(d.job(), d.request, prepare, d.storage);
    CHECK(page.result.write.status().ok() && page.result.write.confirmedCopies == 4);
    CHECK(d.image.frames == 18 && page.result.write.verified == 32 && d.image.controls == open);
    auto incomplete = page.evidence;
    incomplete.rows[3] = {};
    CHECK(!d.activate(incomplete).write.status().ok() && !d.trace.total);
    CHECK(!d.activate(page.evidence, false).write.status().ok() && !d.trace.total);
    d.image.bytes[63] = 0x7f;
    const auto stale = d.activate(page.evidence);
    CHECK(stale.write.status().is(Err::StalePreimage) && d.image.frames == 22 && d.script.stages == 4);
    CHECK(stale.write.risk && stale.write.risk->offset == 128 && stale.write.risk->length == 8);
    CHECK(stale.additional && stale.additional->physical.offset == 32 && stale.additional->physical.length == 32);
}

void transitions() {
    Device d;
    d.script.modelProtection = true;
    ProtectionPermit prepare;
    d.select(prepare, MemoryOp::Prepare, {32, 32});
    const auto page = d.driver.prepareEmulation(d.job(), d.request, prepare, d.storage);
    const auto result = d.activate(page.evidence);
    Row expected = open;
    expected[1] = 0xaa;
    CHECK(result.write.status().ok() && result.write.wear() == 1 && d.image.controls == expected);
    CHECK(d.image.frames == 24 && result.write.transfer.rxBytes == 112);
    ProtectionPermit clear;
    d.select(clear, MemoryOp::EditEmulated, {39, 1});
    CHECK(d.driver.editEmulated(d.job(), d.request, clear, d.storage).write.status().ok());
    CHECK(d.image.bytes[39] == 0xa5 && d.image.bytes[38] == 0xff);
    ProtectionPermit set;
    d.select(set, MemoryOp::EditEmulated, {39, 1});
    d.input[0] = 0xff;
    CHECK(d.driver.editEmulated(d.job(), d.request, set, d.storage).write.status().is(Err::Protected));
    ProtectionPermit protect;
    d.select(protect, MemoryOp::ProtectPage, {2, 1});
    CHECK(d.driver.permanentlyProtectPage(d.job(), {d.request, true}, protect, d.storage).write.status().ok());
    expected[2] = 0x55;
    CHECK(d.image.controls == expected);
    for (bool final : {false, true}) {
        ProtectionPermit lock;
        d.select(lock, MemoryOp::LockCopies, {4, 1});
        const auto outcome = d.driver.permanentlyLockCopies(d.job(), {d.request, 0x55, 4, final}, lock, d.storage);
        CHECK(outcome.write.status().ok() == final);
        if (!final) CHECK(!d.trace.total);
    }
    expected[4] = 0x55;
    ProtectionPermit blocked;
    d.select(blocked, MemoryOp::ProtectPage, {0, 1});
    const auto denied = d.driver.permanentlyProtectPage(d.job(), {d.request, true}, blocked, d.storage);
    CHECK(denied.write.status().is(Err::Protected) && d.image.controls == expected && d.script.stages == 8);
}
} // namespace

int main() {
    budgets();
    failuresBeforeCopy();
    emulation();
    transitions();
    return failures != 0;
}
