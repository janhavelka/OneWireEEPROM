// SPDX-License-Identifier: MIT
#include "Ds2431Fixture.h"
#include <type_traits>

namespace {
static_assert(!std::is_copy_constructible_v<ProtectionPermit>);
static_assert(!std::is_move_constructible_v<ProtectionPermit>);

using Outcome = ProtectionOutcome;
constexpr Row blank{255, 255, 255, 255, 255, 255, 255, 255};

struct Device : Fixture {
    std::uint64_t& revision{wire.pageRevision};

    explicit Device(ProfileId id = a2, bool loan = false, bool slots = false)
        : Fixture(id, loan, slots) {
        revision = request.source.content;
        script.modelProtection = true;
        script.replies[0] = {};
    }

    void select(ProtectionPermit& p, MemoryOp op, Range span) {
        const bool ordinary = op == MemoryOp::Prepare || op == MemoryOp::EditEmulated;
        request.operation = op;
        request.region = ordinary ? data : controls;
        request.span = span;
        p.grant = {request.source, op, request.region, {}, 1};
        if (ordinary) {
            p.grant.additional = controls;
            p.grant.copies = 4;
        } else if (op == MemoryOp::Activate || op == MemoryOp::ProtectPage) {
            p.grant.additional = Region{RegionKind::Ordinary, {32 * span.offset, 32}};
        }
        p.generation = history.generation;
        p.expected = image.controls;
        p.authorized = true;
        p.pageRevision = &revision;
        const bool payload = op == MemoryOp::EditEmulated || op == MemoryOp::EditUser;
        MemoryPlan plan{};
        CHECK(planMemory(request, plan).ok());
        p.grant.allowed.physical = plan.extent;
        storage = {payload ? input.data() : nullptr, payload ? span.length : 0,
                   scratch.data(), plan.workspaceBytes, records.data(), plan.records};
        trace.total = trace.size = 0;
        trace.skip = (request.borrowed ? 0u : 2u) + acquisition * (plan.acquisitions - plan.copies * 2);
    }

    PreparedPage prepare(std::size_t page = 1) {
        ProtectionPermit p;
        select(p, MemoryOp::Prepare, {page * 32, 32});
        return driver.prepareEmulation(job(), request, p, storage);
    }

    ProtectionResult activate(const Preparation& prior, std::size_t page = 1) {
        ProtectionPermit p;
        select(p, MemoryOp::Activate, {page, 1});
        return driver.permanentlyActivateEmulation(job(), {request, &prior, true}, p, storage);
    }

    ProtectionResult protect(std::size_t page = 1) {
        ProtectionPermit p;
        select(p, MemoryOp::ProtectPage, {page, 1});
        return driver.permanentlyProtectPage(job(), {request, true}, p, storage);
    }

    ProtectionResult lock(std::uint8_t code, std::uint8_t mask, bool final = true) {
        ProtectionPermit p;
        select(p, MemoryOp::LockCopies, {4, 1});
        return driver.permanentlyLockCopies(job(), {request, code, mask, final}, p, storage);
    }

    ProtectionResult users(Range span) {
        ProtectionPermit p;
        select(p, MemoryOp::EditUser, span);
        return driver.editUserBytes(job(), request, p, storage);
    }

    ProtectionResult emulated(Range span) {
        ProtectionPermit p;
        select(p, MemoryOp::EditEmulated, span);
        return driver.editEmulated(job(), request, p, storage);
    }
};

void staleRegister() {
    Device f;
    ProtectionPermit permit;
    f.select(permit, MemoryOp::EditUser, {6, 1});
    f.image.controls[7] ^= 1; // A preserved neighbor changed after authorization.
    const auto w = f.driver.editUserBytes(f.job(), f.request, permit, f.storage).write;
    const auto& row = f.records[0];
    CHECK(w.status().is(Err::StalePreimage) && w.transfer.phase == ProtocolPhase::Compare);
    CHECK(f.image.frames == 2 && w.transfer.rxBytes == 16);
    CHECK(row.compare && row.compare->is(Err::StalePreimage));
    CHECK(w.failed && w.failed->offset == 128 && w.failed->length == 8);
    CHECK(!row.attempt && !row.write && !row.skipped && !f.script.stages && !w.wear());
}

void registerReadFailure() {
    for (auto fault : {Fault::Flip, Fault::Partial}) {
        for (bool control : {false, true}) {
            Device d;
            d.bridge.faults[0] = {2 + acquisition + 69, fault, 1};
            const auto w = control ? d.protect().write : d.run();
            const auto cause = fault == Fault::Flip ? Err::ConflictingReads : Err::Transport;
            CHECK(w.status().is(cause) && d.image.frames == 2);
            CHECK(w.transfer.rxBytes == (fault == Fault::Flip ? 16u : 9u));
            const auto& row = d.records[0];
            if (control) {
                CHECK(row.compare && row.compare->is(cause));
                CHECK(w.failed && w.failed->offset == 128 && w.failed->length == 8);
            } else {
                CHECK(!row.compare && !w.failed);
            }
            CHECK(!row.attempt && !row.write && !d.script.stages && !d.script.copies && !w.wear());
        }
    }
}

void preparation() {
    // Independent stage 3 vector D, including four mandatory equal copies.
    constexpr unsigned crc[][4]{{0x8f, 0x05, 0xa8, 0x52}, {0x0e, 0xef, 0x82, 0x32},
                                {0x8e, 0x90, 0xfc, 0x92}, {0x0f, 0x7a, 0xd6, 0xf2}};
    for (auto id : {a1, a2}) for (bool loan : {false, true}) {
        Device f(id, loan);
        f.image.bytes.fill(0xff);
        const auto page = f.prepare();
        const auto& w = page.result.write;
        CHECK(w.status().ok() && page.result.outcome == Outcome::Verified);
        CHECK(w.risk && w.risk->offset == 32 && w.risk->length == 32);
        CHECK(w.confirmedCopies == 4 && !w.skipped && w.verified == 32);
        CHECK(w.transfer.txBytes == 428 && w.transfer.rxBytes == 208);
        CHECK(f.image.frames == 18 && f.script.stages == 4 && f.script.copies == 4);
        CHECK(f.script.completions == 4 && f.image.controls == open);
        CHECK(f.trace.total == (loan ? 0u : 3u) + 10 * acquisition + 4 * next);
        for (std::size_t i = 0; i < 4; ++i) {
            const auto& row = page.evidence.rows[i];
            const auto& reply = f.script.replies[i].scratchpad;
            CHECK(row.attempt == AttemptKind::Preparation && row.copy == CopyState::Confirmed);
            CHECK(row.physical.offset == 32 + 8 * i && row.physical.length == 8);
            CHECK(row.verify && row.verify->ok() && row.stagedBytes == 8 && !row.skipped);
            CHECK(reply.readFrame[0] == row.physical.offset && f.script.replies[i].stored == blank);
            CHECK(reply.writeCrc[0] == crc[i][0] && reply.writeCrc[1] == crc[i][1]);
            CHECK(reply.readFrame[11] == crc[i][2] && reply.readFrame[12] == crc[i][3]);
        }
        ProtectionPermit p;
        f.select(p, MemoryOp::Activate, {1, 1});
        const EmulationActivation activate{f.request, &page.evidence, true};
        CHECK(checkPreparation(f.request, page.evidence).ok());
        p.grant.operation = MemoryOp::Prepare;
        const auto refusal = f.driver.permanentlyActivateEmulation(f.job(), activate, p, f.storage);
        CHECK(!refusal.write.status().ok() && !refusal.write.wear() && !f.trace.total);
        CHECK(f.script.copies == 4 && f.image.controls == open);
        CHECK(refusal.additional && refusal.additional->physical.offset == 32);
        const auto result = f.activate(page.evidence);
        CHECK(result.outcome == Outcome::Verified && result.write.status().ok());
        CHECK(result.write.confirmedCopies == 1 && result.write.verified == 1);
        CHECK(result.write.request.offset == 129 && result.write.risk &&
              result.write.risk->offset == 128 && result.write.risk->length == 8);
        CHECK(result.additional && result.additional->kind == RegionKind::Ordinary &&
              result.additional->physical.offset == 32 && result.additional->physical.length == 32);
        CHECK(f.script.copies == 5 && f.script.completions == 5 && f.image.frames == 24);
        CHECK(result.write.transfer.rxBytes == 112 && result.write.transfer.txBytes == 128);
        const auto& answer = f.script.replies[4].scratchpad;
        CHECK(answer.writeCrc[0] == 0xa0 && answer.writeCrc[1] == 0x65);
        CHECK(answer.readFrame[11] == 0x83 && answer.readFrame[12] == 0xb2);
        auto expected = open;
        expected[1] = 0xaa;
        CHECK(f.image.controls == expected && f.script.incoming == expected);
        const auto& t = f.trace.events;
        CHECK(t[copyHeader].op == Op::Write && t[copyHeader].data[0] == 0x55 &&
              t[copyHeader].data[1] == 128 && t[copyHeader].data[2] == 0);
        CHECK(t[arm].duration == (id == a1 ? 12507u : 10007u) && t[finalBit].op == Op::Final);
        CHECK(t[release].op == Op::Complete && t[completion].data[0] == 0xaa);
        CHECK(f.records[0].attempt == AttemptKind::Protection);
        CHECK(f.activate(page.evidence).outcome == Outcome::AlreadyApplied && f.script.copies == 5);
    }
}

void continuity() {
    Device f;
    f.image.bytes.fill(0xff);
    CHECK(!f.activate({}).write.status().ok() && !f.script.stages);
    const auto page = f.prepare().evidence;
    const auto reject = [&](auto damage) {
        auto stale = page;
        damage(stale);
        const auto result = f.activate(stale);
        CHECK(!result.write.status().ok() && !f.trace.total && !result.write.wear());
        CHECK(f.script.stages == 4 && f.image.controls == open);
    };
    reject([](auto& h) { std::swap(h.rows[0], h.rows[1]); });
    reject([](auto& h) { h.rows[2] = h.rows[1]; });
    for (std::size_t i = 0; i < 4; ++i) reject([i](auto& h) { h.rows[i] = {}; });
    reject([](auto& h) { h.rows[1].attempt = AttemptKind::Ordinary; });
    reject([](auto& h) { h.rows[3].skipped = true; });
    reject([](auto& h) { h.rows[2].copy = CopyState::Possible; });
    reject([](auto& h) { h.rows[0].verify.reset(); });
    reject([](auto& h) { ++h.generation; });
    reject([](auto& h) { ++h.source.binding.epoch; });
    reject([](auto& h) { ++h.source.connection; });
    reject([](auto& h) { ++h.source.content; });
    reject([](auto& h) { ++h.controls[7]; });
    reject([](auto& h) { h.verified.back() = 0xfe; });
    CHECK(!f.activate(page, 0).write.status().ok() && !f.trace.total);
    for (unsigned test = 0; test < 9; ++test) {
        ProtectionPermit permit;
        f.select(permit, MemoryOp::Activate, {1, 1});
        EmulationActivation op{f.request, &page, true};
        switch (test) {
        case 0: permit.pageRevision = nullptr; break;
        case 1: op.permanent = false; break;
        case 2: op.preparation = nullptr; break;
        case 3: --f.storage.workspaceBytes; break;
        case 4: permit.grant.additional->physical.offset = 0; break;
        case 5: --permit.grant.allowed.physical.length; break;
        case 6: --permit.grant.additional->physical.length; break;
        case 7: permit.grant.operation = MemoryOp::Prepare; break;
        case 8: permit.authorized = false; break;
        }
        const auto result = f.driver.permanentlyActivateEmulation(f.job(), op, permit, f.storage);
        CHECK(!result.write.status().ok() && !f.trace.total && !result.write.wear());
        CHECK(result.write.risk && result.write.risk->offset == 128 && result.write.risk->length == 8);
        CHECK(f.image.controls == open && f.script.copies == 4);
    }
    // Another writer may even restore all bytes. Shared revision must advance.
    ++f.revision;
    f.image.bytes[63] = 0x7f;
    ++f.revision;
    f.image.bytes[63] = 0xff;
    CHECK(f.activate(page).write.status().is(Err::StaleBinding) && !f.trace.total);
    f.request.source.content = f.revision;
    CHECK(f.activate(page).write.status().is(Err::StaleBinding) && !f.trace.total);
    CHECK(f.script.copies == 4 && f.image.controls == open);

    for (bool conflict : {false, true}) {
        Device d;
        const auto prepared = d.prepare().evidence;
        CHECK(d.image.bytes[31] == 7 && d.image.bytes[64] == 0);
        if (conflict) d.bridge.faults[0] = {2 + 3 * acquisition + 69, Fault::Flip, 255};
        else d.image.bytes[63] = 0xfe;
        const auto result = d.activate(prepared);
        CHECK(result.write.status().is(conflict ? Err::ConflictingReads : Err::StalePreimage));
        CHECK(d.image.frames == 22 && d.image.controls == open && d.script.stages == 4);
        CHECK(!result.write.wear() && result.write.transfer.phase == ProtocolPhase::Compare);
    }
}

void otherWriter() {
    Device d;
    const auto prepared = d.prepare().evidence;
    const auto config = d.driver.getSettings().config;
    const auto bind = [&](Driver& driver) {
        TransportBounds init{};
        CHECK(d.bus.estimateSearch(1, false, init).ok());
        CHECK(driver.begin(d.bus, config, {d.bus.binding(), 1, {d.time.caller, init.jobUs}, init}).status().ok());
    };
    CHECK(d.driver.end().ok());
    Driver other;
    bind(other);
    // Same attachment and master generation. Only the shared owner
    // counter records that the page changed between the two APIs.
    d.request.operation = MemoryOp::Edit;
    d.request.span = {63, 1};
    d.storage.payload = d.input.data();
    d.storage.payloadBytes = 1;
    for (auto byte : {0x7f, 0xff}) {
        d.input[0] = static_cast<std::uint8_t>(byte);
        ++d.revision;
        d.request.source.content = d.history.source.content = d.grant.source.content = d.revision;
        const auto w = other.write(d.job(), d.request, d.grant, d.history, d.storage);
        CHECK(w.status().ok() && w.confirmedCopies == 1 && d.image.bytes[63] == byte);
    }
    CHECK(other.end().ok());
    bind(d.driver);
    CHECK(d.driver.getSettings().generation == prepared.generation);
    CHECK(d.activate(prepared).write.status().is(Err::StaleBinding));
    CHECK(d.image.controls == open && !d.trace.total && d.script.copies == 6);
}

void liveRevision() {
    // Lose continuity during each E/S bit, while armed, after dispatch,
    // during readback and at unlock. Only the last slot can cause a copy.
    for (bool loan : {false, true}) for (std::size_t event = 0; event <= next; ++event) {
        if (loan && event == next) continue; // Only the acquirer unlocks.
        Device d(a2, loan);
        const auto page = d.prepare().evidence;
        ProtectionPermit permit;
        d.select(permit, MemoryOp::Activate, {1, 1});
        d.fault(event, Fault::RevisePage);
        const auto result = d.driver.permanentlyActivateEmulation(
            d.job(), {d.request, &page, true}, permit, d.storage);
        const auto& w = result.write;
        CHECK(d.revision == page.source.content + 1);
        CHECK(w.status().is(Err::StaleBinding) && d.driver.lastStatus().is(Err::StaleBinding));
        CHECK(!w.verified);
        if (loan && event < arm) CHECK(!w.transfer.cleanup); // No unlock or power to release.
        else CHECK(w.transfer.cleanup && w.transfer.cleanup->ok());
        if (event < finalBit) {
            CHECK(result.outcome == Outcome::Stopped && !w.wear() && !w.uncertain);
            CHECK(d.script.copies == 4 && d.image.controls == open);
            if (event == arm) CHECK(d.trace.events[finalBit].op == Op::Disarm);
        } else {
            CHECK(result.outcome == Outcome::Indeterminate && w.wear() == 1);
            CHECK(w.uncertain && w.uncertain->offset == 128 && w.uncertain->length == 8);
            CHECK(d.script.copies == 5 && d.image.controls[1] == 0xaa);
            CHECK(d.trace.events[release].op == Op::Complete && !d.bridge.powered());
            CHECK(d.trace.events[release].end >= d.bridge.safeAt());
        }
    }

    Device d;
    ProtectionPermit permit;
    d.select(permit, MemoryOp::Prepare, {32, 32});
    d.fault(next + arm, Fault::RevisePage);
    const auto stopped = d.driver.prepareEmulation(d.job(), d.request, permit, d.storage);
    CHECK(stopped.result.write.status().is(Err::StaleBinding) && !stopped.evidence.generation);
    CHECK(stopped.result.write.verified == 8 && d.script.copies == 1 && d.image.controls == open);
}

void interrupted() {
    for (bool timeout : {false, true}) for (std::size_t i = 0; i < 4; ++i) {
        Device f;
        if (timeout) {
            // Even a full AAh byte returned with a timeout on an already
            // FFh row cannot establish the required programming history.
            f.image.bytes.fill(0xff);
            f.bridge.faults[0] = {2 + 10 * acquisition + i * next + completion, Fault::Partial, 1, Err::Timeout};
        } else f.script.replies[i].completion = 0;
        const auto page = f.prepare();
        const auto& w = page.result.write;
        CHECK(w.status().is(timeout ? Err::Timeout : Err::Protocol));
        CHECK(w.accepted == (i + 1) * 8 && w.completed == i * 8 && !w.skipped);
        CHECK(page.result.outcome == Outcome::Indeterminate && w.verified == i * 8);
        CHECK(w.uncertain && w.uncertain->offset == 32 + i * 8 && w.uncertain->length == 8);
        CHECK(w.confirmedCopies == i && w.possibleCopies == 1 && f.script.copies == i + 1);
        CHECK(f.image.frames == 10 + 2 * i && !page.evidence.generation);
        CHECK(!f.activate(page.evidence).write.status().ok() && !f.trace.total);
        CHECK(f.script.stages == i + 1 && f.image.controls == open);
    }
}

void settings() {
    for (std::size_t page = 0; page < 4; ++page) {
        Device d;
        d.image.controls[page] = 0x54; // Every non-lock code is open.
        auto expected = open;
        expected[page] = 0x55;
        const auto result = d.protect(page);
        CHECK(result.outcome == Outcome::Verified && result.write.status().ok());
        CHECK(result.additional && result.additional->physical.offset == 32 * page);
        CHECK(d.image.controls == expected && d.image.frames == 4 && d.script.copies == 1);
        CHECK(d.protect(page).outcome == Outcome::AlreadyApplied && d.script.copies == 1);
        CHECK(!d.prepare(page).result.write.status().ok() && d.script.stages == 1);
        CHECK(!d.emulated({32 * page, 1}).write.status().ok() && d.script.stages == 1);
        CHECK(!d.lock(0x55, 0).write.status().ok());
        CHECK(!d.lock(0x55, static_cast<std::uint8_t>(1u << page), false).write.status().ok());
        CHECK(!d.lock(0x54, static_cast<std::uint8_t>(1u << page)).write.status().ok());
        CHECK(d.script.copies == 1);
    }
    for (std::uint8_t code : {std::uint8_t{0x55}, std::uint8_t{0xaa}}) {
        Device d;
        d.image.controls[0] = 0x55;
        d.image.controls[2] = 0xaa;
        d.image.controls[3] = 0x55;
        auto expected = d.image.controls;
        CHECK(!d.protect(2).write.status().ok() && !d.script.stages);
        d.input[0] = 0xaa;
        d.input[1] = 0x55;
        expected[6] = 0xaa;
        expected[7] = 0x55;
        const auto editResult = d.users({6, 2});
        CHECK(editResult.write.status().ok() && editResult.write.verified == 2);
        CHECK(d.image.controls == expected && d.records[0].attempt == AttemptKind::UserBytes);
        CHECK(d.users({6, 2}).outcome == Outcome::AlreadyApplied && d.script.copies == 1);
        expected[4] = code;
        const auto result = d.lock(code, 9);
        CHECK(result.outcome == Outcome::Verified && result.refreshPages == 9);
        CHECK(result.copyLock && result.copyLock->offset == 128 && result.copyLock->length == 16);
        CHECK(d.image.controls == expected && d.script.copies == 2);
        CHECK(d.lock(code, 9).outcome == Outcome::AlreadyApplied && d.script.copies == 2);
        CHECK(!d.lock(code == 0x55 ? 0xaa : 0x55, 9).write.status().ok());
        CHECK(!d.protect().write.status().ok() && !d.users({7, 1}).write.status().ok());
        CHECK(!d.prepare().result.write.status().ok());
        CHECK(d.image.controls == expected && d.script.stages == 2);
        // Final lock leaves an open data page writable.
        d.request = {d.history.source, MemoryOp::Edit, data, {39, 1}};
        d.history.expected = expected;
        d.storage = {d.input.data(), 1, d.scratch.data(), d.scratch.size(), d.records.data(), 1};
        CHECK(d.run().status().ok() && d.image.bytes[39] == 0xaa && d.image.controls == expected);
        // Copy lock preserves the ability to clear emulated page bits.
        d.input[0] = 0x03;
        CHECK(d.emulated({71, 1}).outcome == Outcome::Verified && d.image.bytes[71] == 3);
        CHECK(d.image.controls == expected);
    }
    for (std::size_t index : {6u, 7u}) {
        Device d;
        auto expected = open;
        expected[index] = d.input[0];
        CHECK(d.users({index, 1}).write.status().ok() && d.image.controls == expected);
        d.image.controls[5] = 0xaa;
        CHECK(!d.users({index, 1}).write.status().ok() && d.script.stages == 1);
        CHECK(d.protect().outcome == Outcome::Verified && d.image.controls[5] == 0xaa);
        CHECK(d.image.controls[6] == expected[6] && d.image.controls[7] == expected[7]);
    }
}

void oneWay() {
    for (std::size_t page = 0; page < 4; ++page) {
        Device f(a2, false, page == 3);
        const auto start = page * 32;
        CHECK(!f.emulated({start, 1}).write.status().ok() && !f.script.stages);
        const auto prepared = f.prepare(page);
        CHECK(f.activate(prepared.evidence, page).outcome == Outcome::Verified);
        f.input.fill(0xff);
        f.input[8] = 0x7f;
        f.input[31] = 0x05;
        const auto editResult = f.emulated({start, 32});
        CHECK(editResult.outcome == Outcome::Verified && editResult.write.skipped == 16);
        CHECK(editResult.write.verified == 32 && editResult.write.wear() == 2);
        CHECK(f.records[1].attempt == AttemptKind::Emulated && f.script.copies == 7);
        CHECK(f.image.bytes[start + 8] == 0x7f && f.image.bytes[start + 31] == 5);
        f.input[0] = 0;
        f.input[31] = 7; // A forbidden bit in the last row stops the whole request.
        const auto denied = f.emulated({start, 32});
        CHECK(denied.write.status().is(Err::Protected) && !denied.write.wear());
        CHECK(f.script.stages == 7 && f.image.bytes[start] == 0xff);
        f.input[0] = 1;
        CHECK(f.emulated({start + 31, 1}).write.verified == 1);
        CHECK(f.image.bytes[start + 31] == 1 && f.image.bytes[start + 30] == 0xff);
    }

    // Exercise silicon AND independently of the driver's 0-to-1 refusal.
    Device d;
    d.image.controls[1] = 0xaa;
    auto& w = d.wire;
    w.devices[0].participating = true;
    w.mode = Wire::Mode::Selected;
    w.slots = 0;
    for (unsigned byte : {0x0fu, 32u, 0u, 0u, 1u, 2u, 3u, 4u, 5u, 6u, 0xa5u})
        for (unsigned bit = 0; bit < 8; ++bit) w.slot((byte & (1u << bit)) != 0);
    const auto& pad = d.script.replies[0].scratchpad;
    CHECK(pad.writeCrc[0] == 0x49 && pad.writeCrc[1] == 0x49);
    CHECK(pad.readFrame[10] == 5 && d.image.bytes[39] == 7);
}

void admission() {
    // A one-shot data permit must identify the page that bears the effect.
    for (auto op : {MemoryOp::Prepare, MemoryOp::EditEmulated}) {
        Device f;
        if (op == MemoryOp::EditEmulated) {
            f.image.controls[1] = 0xaa;
            f.input.fill(0);
        }
        ProtectionPermit p;
        f.select(p, op, {32, 32});
        p.grant.allowed = data;
        const auto result = op == MemoryOp::Prepare
            ? f.driver.prepareEmulation(f.job(), f.request, p, f.storage).result
            : f.driver.editEmulated(f.job(), f.request, p, f.storage);
        CHECK(result.write.status().is(Err::Protected) && !f.trace.total && !f.script.stages);
    }

    for (unsigned test = 0; test < 17; ++test) {
        Device d;
        ProtectionPermit p;
        d.select(p, MemoryOp::ProtectPage, {1, 1});
        auto job = d.job();
        PageProtection change{d.request, true};
        switch (test) {
        case 0: p.authorized = false; break;
        case 1: change.permanent = false; break;
        case 2: p.grant.additional.reset(); break;
        case 3: p.grant.additional = data; break;
        case 4: p.grant.operation = MemoryOp::EditUser; break;
        case 5: --p.grant.allowed.physical.length; break;
        case 6: ++p.generation; break;
        case 7: ++p.grant.source.rom[1]; break;
        case 8: change.request.source.identity.profile = ProfileId::Ds28e07; break;
        case 9: change.request.span.offset = 4; break;
        case 10: --d.storage.workspaceBytes; break;
        case 11: d.storage.count = 0; break;
        case 12: --job.limits.power.totalUs; break;
        case 13: d.storage.payload = d.input.data(); d.storage.payloadBytes = 1; break;
        case 14: d.storage.workspace = p.expected.data(); break;
        case 15: p.grant.copies = 0; break;
        case 16: change.request.source.rom[0] = 0; break;
        }
        const auto result = d.driver.permanentlyProtectPage(job, change, p, d.storage);
        CHECK(!result.write.status().ok() && !result.write.wear() && !d.script.stages && !d.trace.total);
        CHECK(d.image.controls == open);
    }
    Device unknown(ProfileId::Ds2431Unmarked);
    auto request = unknown.request;
    request.operation = MemoryOp::ProtectPage;
    request.region = controls;
    request.span = {1, 1};
    ProtectionPermit permit;
    CHECK(unknown.driver.permanentlyProtectPage({}, {request, true}, permit, {}).write.status()
          .is(Err::UnsupportedProfile) && !unknown.trace.total);
    for (unsigned test = 0; test < 5; ++test) {
        Device d;
        ProtectionPermit p;
        d.select(p, MemoryOp::ProtectPage, {1, 1});
        switch (test) {
        case 0: p.expected[7] ^= 1; break;
        case 1: d.wire.owner.exclusiveRom.reset(); break;
        case 2: d.image.controls[5] = p.expected[5] = 0x00; break;
        case 3: d.wire.owner.authorized = false; break;
        case 4: d.bridge.faults[0] = {2 + acquisition + 69, Fault::Flip, 0}; break;
        }
        const auto r = d.driver.permanentlyProtectPage(d.job(), {d.request, true}, p, d.storage);
        CHECK(!r.write.status().ok() && !r.write.wear() && !d.script.stages);
        CHECK(d.image.frames == (test == 1 || test == 3 ? 0u : 2u));
    }
    Device d;
    MemoryPlan plan{};
    for (auto span : {Range{0, 1}, Range{4, 3}, Range{5, 1}, Range{7, 2}, Range{8, 1}})
        CHECK(!planMemory({d.request.source, MemoryOp::EditUser, controls, span}, plan).ok());
    CHECK(!planMemory({d.request.source, MemoryOp::EditEmulated, data, {31, 2}}, plan).ok());
    CHECK(!planMemory({d.request.source, MemoryOp::LockCopies, controls, {3, 1}}, plan).ok());
    CHECK(!planMemory({d.request.source, MemoryOp::ProtectPage, controls, {0, 2}}, plan).ok());
    CHECK(!planMemory({d.request.source, MemoryOp::Edit, controls, {6, 1}}, plan).ok());
}

void faults() {
    for (auto fault : {Fault::LostTrigger, Fault::LostRelease, Fault::Flip, Fault::Partial,
                       Fault::ShortSuccess, Fault::Excess, Fault::BridgeReset, Fault::None}) {
        Device d;
        ProtectionPermit p;
        d.select(p, MemoryOp::ProtectPage, {1, 1});
        if (fault == Fault::None) d.script.replies[0].completion = 0xff;
        else if (fault == Fault::LostTrigger) d.fault(finalBit, fault);
        else if (fault == Fault::LostRelease) d.fault(release, fault);
        else d.fault(second, fault, 7);
        const PageProtection setting{d.request, true};
        const auto result = d.driver.permanentlyProtectPage(d.job(), setting, p, d.storage);
        const auto& w = result.write;
        CHECK(!w.status().ok() && result.outcome == Outcome::Indeterminate && w.wear() == 1);
        CHECK(!w.verified && w.uncertain && w.uncertain->offset == 128 && w.uncertain->length == 8);
        CHECK(result.additional && result.additional->physical.offset == 32);
        CHECK(d.script.copies == 1 && d.image.controls[1] == 0x55);
        const bool uncertain = fault == Fault::LostRelease || fault == Fault::LostTrigger || fault == Fault::None;
        CHECK(w.possibleCopies == (uncertain ? 1u : 0u));
        CHECK(d.image.frames == (uncertain ? 2u : 4u));
        CHECK(d.trace.events[release].op == Op::Complete && !d.bridge.powered());
        if (fault == Fault::LostRelease) {
            CHECK(w.transfer.cleanup && !w.transfer.cleanup->ok());
            TransportBounds limits{};
            CHECK(d.driver.estimateCheck(true, false, limits).ok());
            CHECK(d.driver.recover({d.bus.binding(), 1, {d.time.caller, limits.jobUs}, limits}).status().ok());
        }
        const auto total = d.trace.total;
        CHECK(!d.driver.permanentlyProtectPage(d.job(), setting, p, d.storage).write.status().ok());
        CHECK(d.trace.total == total && d.script.stages == 1 && d.script.copies == 1);
    }
    Device d;
    ProtectionPermit p;
    d.select(p, MemoryOp::ProtectPage, {1, 1});
    d.fault(first, Fault::Flip, 0);
    d.bridge.faults[1] = {d.trace.skip + second, Fault::Flip, 0};
    const auto mismatch = d.driver.permanentlyProtectPage(d.job(), {d.request, true}, p, d.storage);
    CHECK(mismatch.outcome == Outcome::Mismatch && mismatch.write.status().is(Err::VerifyMismatch));
    CHECK(!mismatch.write.uncertain && !mismatch.write.mismatch && !mismatch.write.verified);
    CHECK(mismatch.write.confirmedCopies == 1 && d.script.stages == 1);

    // The register can already be permanent when programming power
    // disappears. Neither this permit nor recovery may send a second copy.
    Device cut;
    const auto page = cut.prepare();
    ProtectionPermit activation;
    cut.select(activation, MemoryOp::Activate, {1, 1});
    const EmulationActivation op{cut.request, &page.evidence, true};
    cut.fault(release, Fault::EarlyRelease);
    const auto lost = cut.driver.permanentlyActivateEmulation(cut.job(), op, activation, cut.storage);
    CHECK(lost.outcome == Outcome::Indeterminate && lost.write.possibleCopies == 1);
    CHECK(lost.write.transfer.cleanup && !lost.write.transfer.cleanup->ok() && !lost.write.verified);
    CHECK(cut.image.controls[1] == 0xaa && cut.script.copies == 5 && cut.script.completions == 4);
    CHECK(lost.additional && lost.additional->physical.offset == 32 && !cut.bridge.powered());
    const auto before = cut.trace.total;
    CHECK(!cut.driver.permanentlyActivateEmulation(cut.job(), op, activation, cut.storage).write.status().ok());
    CHECK(cut.trace.total == before && cut.script.stages == 5);
}

void isolation() {
    Device f;
    CHECK(!f.script.stages && f.image.controls == open); // Includes begin.
    TransportBounds bounds{};
    CHECK(f.bus.estimateSearch(2, false, bounds).ok());
    SearchCursor cursor{};
    RomObservation found[2]{};
    const auto search = f.bus.search({f.bus.binding(), 1, {f.time.caller, bounds.jobUs}, bounds},
                                     cursor, found, 2);
    CHECK(search.complete && search.valid == 2 && !f.script.stages);
    CHECK(f.driver.estimateCheck(true, false, bounds).ok());
    CHECK(f.driver.recover({f.bus.binding(), 1, {f.time.caller, bounds.jobUs}, bounds}).status().ok());
    CHECK(!f.script.stages && f.image.controls == open);
    for (auto code : {0x55, 0xaa}) {
        f.history.expected[1] = f.image.controls[1] = static_cast<std::uint8_t>(code);
        CHECK(f.run().status().is(Err::Protected) && !f.script.stages);
    }
    f.history.expected = f.image.controls = open;
    f.image.bytes.fill(0xff);
    f.input.fill(0xff);
    f.request.span = {32, 32};
    const auto skipped = f.run();
    CHECK(skipped.status().ok() && skipped.skipped == 32 && !f.script.stages);
    Preparation fake{};
    fake.source = f.request.source;
    fake.generation = f.history.generation;
    fake.controls = open;
    fake.page = {32, 32};
    fake.transfer = skipped.transfer;
    fake.verified.fill(0xff);
    std::copy_n(f.records.begin(), 4, fake.rows.begin());
    CHECK(!f.activate(fake).write.status().ok() && !f.script.stages);
    for (auto op : {MemoryOp::ProtectPage, MemoryOp::LockCopies, MemoryOp::EditUser,
                    MemoryOp::Prepare, MemoryOp::Activate, MemoryOp::EditEmulated}) {
        ProtectionPermit permit;
        const auto span = op == MemoryOp::Prepare ? Range{32, 32} :
                          op == MemoryOp::LockCopies ? Range{4, 1} :
                          op == MemoryOp::EditUser ? Range{6, 1} : Range{1, 1};
        f.select(permit, op, span);
        const auto refused = f.driver.write(f.job(), f.request, permit.grant, f.history, f.storage);
        CHECK(!refused.status().ok() && !f.trace.total && !f.script.stages);
    }
}

} // namespace

int main() {
    staleRegister();
    registerReadFailure();
    preparation();
    continuity();
    otherWriter();
    liveRevision();
    interrupted();
    settings();
    oneWay();
    admission();
    faults();
    isolation();
    return failures != 0;
}
