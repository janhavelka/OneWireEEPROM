// SPDX-License-Identifier: MIT
#include "Ds24b33Fixture.h"

namespace {
// Exercise the responder independently of the driver's one-use authorization.
void responder() {
    PageLine f;
    auto& wire = f.wire;
    const auto stage = [&] {
        matchTarget(wire);
        for (auto byte : {0x0f, 0x20, 0x00}) send(wire, static_cast<std::uint8_t>(byte));
        for (std::uint8_t byte = 0; byte < 32; ++byte) send(wire, byte == 7 ? 0xa5 : byte);
        CHECK(receive(wire) == 0x9c && receive(wire) == 0x6f);
    };
    const auto authorize = [&](Fields fields) {
        matchTarget(wire);
        send(wire, 0x55);
        for (auto byte : fields) send(wire, byte);
        return receive(wire);
    };
    const auto inspect = [&](Fields expected) {
        matchTarget(wire);
        send(wire, 0xaa);
        const Fields current{receive(wire), receive(wire), receive(wire)};
        CHECK(current == expected);
        for (auto byte : f.image.scratchpad) CHECK(receive(wire) == byte);
        return current;
    };
    constexpr Fields valid{0x20, 0, 0x1f};
    for (auto fields : {Fields{0, 0, 0x1f}, Fields{0x20, 1, 0x1f}, Fields{0x20, 0, 0x1e}}) {
        stage();
        CHECK(authorize(fields) == 0xff && !f.image.copies);
    }
    stage();
    CHECK(authorize(valid) == 0xaa && receive(wire) == 0xaa && f.image.bytes[39] == 0xa5);
    CHECK(authorize(valid) == 0xff && f.image.copies == 1);
    CHECK(authorize(inspect({0x20, 0, 0x9f})) == 0xaa && f.image.copies == 2);

    // F0 replaces the staged data. At the boundary the next page is
    // loaded while TA still points to 0020h (Rev 6 p. 13).
    for (unsigned count : {1u, 32u}) {
        f.image.bytes[39] = 7;
        f.image.bytes[64] = 0x76;
        const auto before = f.image.bytes;
        stage();
        matchTarget(wire);
        for (auto byte : {0xf0, 0x20, 0}) send(wire, static_cast<std::uint8_t>(byte));
        for (unsigned i = 0; i < count; ++i) CHECK(receive(wire) == before[32 + i]);
        const auto copies = f.image.copies;
        CHECK(authorize(inspect(valid)) == 0xaa && f.image.copies == copies + 1);
        CHECK(f.image.scratchStatus == 0x9f);
        auto expected = before;
        if (count == 32) std::copy_n(before.begin() + 64, 32, expected.begin() + 32);
        CHECK(f.image.bytes == expected);
    }
    // Model a possible copy even with PF. Only E[4:0] selects the last byte.
    matchTarget(wire);
    for (auto byte : {0x0f, 0xfe, 1, 0xa5}) send(wire, static_cast<std::uint8_t>(byte));
    wire.slot(false);
    const auto last = f.image.bytes[511];
    CHECK(authorize({0xfe, 1, 0x1e}) == 0xff);
    CHECK(authorize({0xfe, 1, 0x3e}) == 0xaa);
    CHECK(f.image.bytes[510] == 0xa5 && f.image.bytes[511] == last);
    CHECK(f.bus.end().ok());
}

void edits() {
    for (const auto span : {Range{39, 1}, Range{7, 2}, Range{480, 32}, Range{31, 2}, Range{255, 2}, Range{0, 512}}) {
        const auto start = span.offset / 32 * 32;
        const auto pages = (span.offset - start + span.length + 31) / 32;
        // Move the bounded event window across identical runs. Inspect
        // every copy in a full image without retaining thousands of events.
        for (std::size_t index = 0; index < pages; ++index) {
            Writer f(span);
            if (span.offset == 7) {
                f.input[0] = 0x34;
                f.input[1] = 0x12;
            }
            auto expected = f.image.bytes;
            const auto prior = expected;
            f.storage.expected = prior.data() + start;
            f.storage.expectedBytes = 32 * pages;
            f.storage.workspaceBytes = 32 * pages + 69;
            f.storage.count = f.grant.copies = pages;
            std::copy_n(f.input.begin(), span.length, expected.data() + span.offset);
            f.watch(pages, index);
            const auto w = f.run();
            CHECK(w.status().ok() && w.risk && w.risk->offset == start && w.risk->length == pages * 32);
            CHECK(w.accepted == span.length && w.completed == span.length && w.verified == span.length);
            CHECK(!w.skipped && !w.uncertain && w.confirmedCopies == pages && w.wear() == pages);
            CHECK(f.image.bytes == expected && f.image.frames == 4 * pages);
            CHECK(f.image.stages == pages && f.image.copies == pages && f.image.completions == pages);
            CHECK(f.image.copyCommands == pages);
            CHECK(w.transfer.txBytes == (4 * 14 + 68) * pages && w.transfer.rxBytes == (4 * 32 + 38) * pages);
            CHECK(f.trace.total == 3 + pages * (2 * acquisition + next));
            const auto address = start + 32 * index;
            const auto& r = f.records[index];
            CHECK(r.physical.offset == address && r.physical.length == 32);
            CHECK(r.stagedBytes == 32 && r.copy == CopyState::Confirmed && r.verify && r.verify->ok());
            const auto& t = f.trace.events;
            CHECK(f.trace.size > first && t[0].op == Op::Reset && t[1].data[0] == 0xf0);
            for (auto reset : {header - 2, header + 3, copy - 2, first - 3}) {
                const auto& select = t[reset + 1];
                CHECK(t[reset].op == Op::Reset && select.op == Op::Write && select.transferred == 9);
                CHECK(select.data[0] == 0x55 && std::equal(target.begin(), target.end(), select.data.begin() + 1));
            }
            for (auto pos : {header, copy, first - 1}) {
                const auto& frame = t[pos];
                CHECK(frame.op == Op::Write && frame.transferred == 3);
                CHECK(frame.data[0] == (pos == header ? 0x0f : pos == copy ? 0x55 : 0xf0));
                CHECK(frame.data[1] == (address & 255) && frame.data[2] == address >> 8);
            }
            CHECK(t[header + 2].op == Op::Read && t[header + 2].transferred == 2);
            if (span.offset == 39) CHECK(t[header + 2].data[0] == 0x9c && t[header + 2].data[1] == 0x6f);
            CHECK(t[header + 5].op == Op::Write && t[header + 5].transferred == 1 && t[header + 5].data[0] == 0xaa);
            const auto& auth = t[header + 6];
            CHECK(auth.op == Op::Read && auth.transferred == 3 && auth.data[2] == 0x1f);
            CHECK(auth.data[0] == t[copy].data[1] && auth.data[1] == t[copy].data[2]);
            for (auto pos : {header + 1, header + 7, first}) {
                CHECK(t[pos].op == (pos == header + 1 ? Op::Write : Op::Read) && t[pos].transferred == 32);
                CHECK(std::equal(t[pos].data.begin(), t[pos].data.begin() + 32, expected.data() + address));
            }
            CHECK(t[completion].data[0] == 0xaa && t[completion + 1].op == Op::Reset);
        }
    }
}

void authorization() {
    Writer f({39, 1}, true);
    const auto w = f.run();
    CHECK(w.status().ok());
    const auto& t = f.trace.events;
    CHECK(t[copy].op == Op::Write && t[copy].transferred == 3);
    CHECK(t[copy].data[0] == 0x55 && t[copy].data[1] == 0x20 && t[copy].data[2] == 0);
    // The returned E/S is 1Fh. The final zero slot starts programming.
    for (std::size_t i = 0; i < 7; ++i)
        CHECK(t[bits + i].op == Op::WriteBit && t[bits + i].argument == (i < 5));
    CHECK(t[arm].op == Op::Arm && t[arm].duration == 5001 && t[arm].reply.armId);
    CHECK(t[finalBit].op == Op::Final && t[finalBit].data[0] == 0 && t[finalBit].transferred == 1);
    CHECK(t[finalBit].armId == t[arm].reply.armId && t[finalBit].lowNs == 61000);
    CHECK(t[release].op == Op::Complete && t[completion].op == Op::Read);
    CHECK(f.bridge.cutoff() == t[finalBit].end + 5001 && f.bridge.safeAt() == f.bridge.cutoff() + 5);
    CHECK(t[release].reply.heldUs == 5001 && t[release].reply.safeUs == 5006);
    for (std::size_t i = 0; i <= first; ++i)
        CHECK(t[i].leaseBefore == &f.key && t[i].leaseAfter == &f.key);
    CHECK(t[completion].data[0] == 0xaa && t[completion + 1].op == Op::Reset);
    CHECK(t[completion].start >= f.bridge.safeAt() && f.trace.total == f.trace.skip + next);
}

void equalAndChanged() {
    for (bool change : {false, true}) {
        Writer f({31, 34});
        auto expected = f.image.bytes;
        if (change) expected[45] ^= 0x80;
        std::copy_n(expected.data() + 31, 34, f.input.begin());
        const auto w = f.run();
        CHECK(w.status().ok() && w.verified == 34 && w.completed == 34);
        CHECK(w.skipped == (change ? 2u : 34u) && w.accepted == (change ? 32u : 0u));
        CHECK(f.records[0].skipped && f.records[1].skipped == !change && f.records[2].skipped);
        CHECK(w.wear() == (change ? 1u : 0u) && f.image.copies == w.wear() && f.image.stages == w.wear());
        CHECK(f.image.bytes == expected);
    }
    // Two changes separated by an equal page. The skipped page advances
    // caller progress without consuming an arm or charging wear.
    for (bool lost : {false, true}) {
        Writer f({31, 34});
        std::copy_n(f.image.bytes.begin() + 31, 34, f.input.begin());
        f.input[0] ^= 1;
        f.input[33] ^= 1;
        f.watch(3, 1);
        if (lost) f.fault(finalBit, Fault::LostTrigger);
        const auto w = f.run();
        CHECK(w.status().ok() == !lost && w.skipped == 32 && w.accepted == 2 && w.wear() == 2);
        CHECK(f.image.stages == 2 && f.image.copies == 2 && f.records[1].skipped);
        CHECK(w.verified == (lost ? 33u : 34u) && w.confirmedCopies == (lost ? 1u : 2u));
        if (lost) CHECK(w.uncertain && w.uncertain->offset == 64 && w.uncertain->length == 32);
    }
}

void preconditions() {
    {
        Writer f({512, 0});
        f.storage = {};
        f.grant.copies = 0;
        const auto w = f.run();
        CHECK(w.status().ok() && w.risk && !w.risk->length && !w.wear() && !f.trace.total);
    }
    {
        // The last partition byte still needs authority for the full page.
        Writer f({31, 1});
        f.request.region = f.grant.allowed = {RegionKind::Ordinary, {480, 32}};
        f.grant.copies = 1;
        f.trace.skip += completion;
        const auto w = f.run();
        CHECK(w.status().ok() && w.request.offset == 511 && w.verified == 1 && w.wear() == 1);
        CHECK(w.risk && w.risk->offset == 480 && w.risk->length == 32);
        const auto& t = f.trace.events;
        CHECK(f.trace.size > second - completion && t[0].op == Op::Read && t[0].data[0] == 0xaa);
        for (auto pos : {first - completion, second - completion}) {
            CHECK(t[pos - 3].op == Op::Reset && t[pos - 2].data[0] == 0x55);
            CHECK(std::equal(target.begin(), target.end(), t[pos - 2].data.begin() + 1));
            const auto& address = t[pos - 1];
            CHECK(address.op == Op::Write && address.transferred == 3 && address.data[0] == 0xf0);
            CHECK(address.data[1] == 0xe0 && address.data[2] == 1);
            CHECK(t[pos].op == Op::Read && t[pos].transferred == 32 && t[pos].data[31] == f.input[0]);
        }
    }
    for (auto part : {ProfileId::Unknown, ProfileId::Ds24b33Unresolved, ProfileId::Ds24b33A, ProfileId::Ds2433}) {
        Writer f;
        const auto job = f.job();
        f.request.source.identity.profile = f.grant.source.identity.profile = part;
        const auto w = f.driver.write(job, f.request, f.grant, f.storage);
        CHECK(w.status().is(Err::UnsupportedProfile) && !w.wear() && !f.trace.total);
    }
    {
        Writer f;
        const auto job = f.job();
        f.request.operation = f.grant.operation = MemoryOp::EditEmulated;
        CHECK(f.driver.write(job, f.request, f.grant, f.storage).status().is(Err::UnsupportedProfile));
        f.request.region = {RegionKind::Control, {128, 8}};
        f.request.span = {0, 8};
        f.request.operation = f.grant.operation = MemoryOp::ReadControls;
        std::array<std::uint8_t, 8> buffer{};
        CHECK(f.driver.readControls(job, f.request, f.grant, buffer).status().is(Err::UnsupportedProfile));
        CHECK(!f.trace.total);
    }
    {
        Writer f({31, 2});
        f.grant.allowed.physical = {0, 63};
        const auto w = f.run();
        CHECK(w.status().is(Err::Protected) && w.risk && w.risk->length == 64 && !f.trace.total);
    }
    {
        Writer f;
        f.grant.allowed.physical = {39, 1};
        CHECK(!f.run().status().ok() && !f.trace.total);
    }
    {
        Writer f;
        Page expected{};
        std::copy_n(f.image.bytes.data() + 32, 32, expected.begin());
        f.storage.expected = expected.data();
        f.storage.expectedBytes = expected.size();
        f.input[0] = f.image.bytes[39];
        f.image.bytes[63] ^= 1;
        const auto w = f.run();
        CHECK(w.status().is(Err::StalePreimage) && !w.skipped && !w.wear());
        CHECK(f.image.frames == 2 && !f.image.stages);
    }
    {
        Writer f({31, 2});
        const auto expected = f.image.bytes;
        f.storage.expected = expected.data();
        f.storage.expectedBytes = 64;
        f.image.bytes[63] ^= 1;
        const auto w = f.run();
        CHECK(w.status().is(Err::StalePreimage) && !w.wear() && !w.skipped && !w.verified);
        CHECK(f.image.frames == 4 && !f.image.stages && !f.image.copyCommands);
    }
}

void completionEvidence() {
    // Slot fallback must consume exactly eight bits in wire order.
    for (bool valid : {false, true}) {
        Writer f({39, 1}, true, true);
        f.image.completion = valid ? 0xaa : 0x55;
        // Two preimages and the CRC, fields and echo use slots instead of blocks.
        f.trace.skip += 2 * (256 - 1) + (16 - 1) + (24 - 1) + (256 - 1);
        const auto w = f.run();
        CHECK(w.status().ok() == valid && w.uncertain.has_value() != valid);
        for (std::size_t i = 0; i < 8; ++i) {
            const auto& bit = f.trace.events[completion + i];
            CHECK(bit.op == Op::ReadBit && bit.data[0] == ((i % 2 == 1) == valid));
        }
        if (valid) CHECK(f.trace.events[completion + 8].op == Op::Reset);
        else CHECK(f.trace.total == f.trace.skip + completion + 8 && f.image.frames == 2);
    }
    for (auto fault : {Fault::ShortSuccess, Fault::Excess, Fault::BackendFull, Fault::OmitRx}) {
        Writer f;
        f.fault(completion, fault);
        const auto w = f.run();
        CHECK(w.status().is(fault == Fault::BackendFull ? Err::BufferTooSmall : Err::Protocol));
        CHECK(w.transfer.phase == ProtocolPhase::Copy && w.uncertain && w.possibleCopies == 1);
        CHECK(!w.completed && !w.verified && f.image.frames == 2 && f.image.completions == 1);
    }
    for (auto value : {0x55, 0xff, 0, 0xab, 0xaa}) {
        Writer f;
        f.image.completion = static_cast<std::uint8_t>(value);
        if (value == 0xaa) f.fault(completion, Fault::Fail);
        const auto w = f.run();
        CHECK(w.status().is(value == 0xaa ? Err::Transport : Err::Protocol));
        CHECK(w.possibleCopies == 1 && !w.completed && !w.verified && w.uncertain);
        CHECK(f.image.frames == 2 && f.image.copies == 1 && f.image.bytes[39] == f.input[0]);
        CHECK(f.trace.total == f.trace.skip + completion + 2 && f.trace.events[completion + 1].op == Op::Unlock);

        // A later independent observation can match the stored bytes.
        // It cannot supply the lost completion or alter the original result.
        TransportBounds limits{};
        CHECK(f.driver.estimateCheck(false, false, limits).ok());
        CHECK(f.driver.initialize({f.bus.binding(), 1, {f.time.caller, limits.jobUs}, limits}).status().ok());
        f.request.operation = f.grant.operation = MemoryOp::Corroborate;
        f.request.span = {32, 32};
        Page observed{};
        const auto read = f.driver.read(f.job(), f.request, f.grant,
                                        {observed.data(), 32, f.scratch.data(), f.scratch.size()});
        CHECK(read.status().ok() && read.acquisitions == 2 && observed[7] == f.input[0]);
        CHECK(f.image.copyCommands == 1); // No replay after lost completion or F0 reload.
        CHECK(f.image.copies == 1 && f.image.stages == 1 && w.uncertain && !w.verified && !w.status().ok());
    }
}

void dispatch(bool loan) {
    {
        Writer f({39, 1}, loan, false, 5000); // Missing the final rise allowance.
        const auto w = f.driver.write({}, f.request, f.grant, f.storage);
        CHECK(w.status().is(Err::PowerUnavailable) && !f.trace.total && !w.wear());
    }
    {
        Writer f({39, 1}, loan);
        auto job = f.job();
        --job.deadline.budgetUs;
        if (loan) job.lease->deadline = job.deadline;
        CHECK(f.driver.write(job, f.request, f.grant, f.storage).status().is(Err::Timeout));
        CHECK(!f.trace.total && !f.image.stages);
    }
    for (auto pos : {header + 2, header + 6, header + 7}) {
        Writer f({39, 1}, loan);
        f.fault(pos, Fault::Flip);
        const auto w = f.run();
        CHECK(!w.status().ok() && !w.wear() && !f.image.copyCommands && f.image.stages == 1);
    }
    for (auto pos = bits; pos <= arm; ++pos) {
        Writer f({39, 1}, loan);
        f.fault(pos, Fault::Cancel);
        const auto w = f.run();
        CHECK(w.status().is(Err::Cancelled) && !w.wear() && !w.uncertain && !f.image.copies);
        CHECK(f.records[0].copy == CopyState::Unsent);
        if (pos == arm) CHECK(f.trace.events[arm + 1].op == Op::Disarm);
    }
    for (auto fault : {Fault::Fail, Fault::ExpiredArm, Fault::ExpiryRace, Fault::LostTrigger,
                       Fault::Replace, Fault::WithdrawAssurance, Fault::Stall, Fault::BridgeReset,
                       Fault::LateReturn, Fault::BackendFull, Fault::ShortFinalClock, Fault::MissingFinal,
                       Fault::WrongChannel, Fault::ShortSuccess, Fault::Excess}) {
        Writer f({39, 1}, loan);
        f.fault(finalBit, fault);
        const auto w = f.run();
        const bool triggered = fault != Fault::Fail && fault != Fault::ExpiredArm;
        CHECK(!w.status().ok() && w.possibleCopies == unsigned(triggered) && !w.confirmedCopies);
        CHECK(w.uncertain.has_value() == triggered && !w.verified && f.image.frames == 2);
        CHECK(f.image.copies == unsigned(triggered) && f.image.stages == 1 && !f.image.completions);
        CHECK(f.trace.events[release].op == (triggered ? Op::Complete : Op::Disarm));
        CHECK(!triggered || f.trace.events[release].end >= f.bridge.safeAt());
        if (fault == Fault::LostTrigger || fault == Fault::ShortSuccess)
            CHECK(w.transfer.txBytes == 2 * 14 + 67);
    }
    for (auto fault : {Fault::LateActivation, Fault::Interrupted, Fault::EarlyRelease, Fault::LateRelease,
                       Fault::StaleCompletion, Fault::LostRelease, Fault::Stall, Fault::UnexpectedFloor,
                       Fault::ReleaseTimeout, Fault::WrongChannel}) {
        Writer f({39, 1}, loan);
        f.fault(release, fault);
        const auto w = f.run();
        CHECK(!w.status().ok() && w.transfer.cleanup && !w.transfer.cleanup->ok());
        CHECK(w.possibleCopies == 1 && w.uncertain && !w.verified && !f.image.completions);
        CHECK(f.image.frames == 2 && f.image.stages == 1 && f.image.copies == 1);
    }
    for (auto fault : {Fault::LostTrigger, Fault::LateReturn, Fault::ExpiredArm}) {
        Writer f({39, 1}, loan);
        f.fault(finalBit, fault);
        f.bridge.faults[1] = {f.trace.skip + release, Fault::LostRelease};
        const auto w = f.run();
        CHECK(!w.transfer.primary.ok() && w.transfer.cleanup && !w.transfer.cleanup->ok());
        // Loss of disarm confirmation contradicts a proven refusal.
        CHECK(w.possibleCopies == 1 && w.uncertain && !w.verified);
        if (fault == Fault::ExpiredArm)
            CHECK(f.trace.events[release].op == Op::Disarm && f.trace.events[release + 1].op == Op::Complete);
        CHECK(f.image.frames == 2 && !f.image.completions);
    }
    for (auto pos : {finalBit, release, completion, second}) {
        Writer f({31, 2}, loan);
        f.watch(2);
        f.fault(pos, pos == release ? Fault::CancelAtCutoff : Fault::Cancel);
        const auto w = f.run();
        CHECK(w.status().is(Err::Cancelled) && w.confirmedCopies == 1 && w.verified == 1 && !w.uncertain);
        CHECK(f.image.stages == 1 && f.image.frames == 6 && !f.records[1].write);
        CHECK(f.trace.events[completion].start >= f.bridge.safeAt());
    }
}

void unlockHealth() {
    for (bool replace : {false, true}) {
        const auto checkHealth = [replace](const Writer& f, SettingsSnapshot before, Err cause) {
            const auto after = f.driver.getSettings();
            CHECK(after.lastStatus.is(cause) && after.lastError.is(cause));
            CHECK(f.driver.isInitialized() == !replace && f.driver.isOnline() == !replace);
            if (replace) {
                CHECK(!after.present && after.state == DriverState::Degraded);
                CHECK(after.totalSuccess == before.totalSuccess && after.lastOkUs == before.lastOkUs);
                CHECK(after.totalFailures == before.totalFailures + 1 && after.consecutiveFailures == 1);
            } else {
                CHECK(after.totalSuccess == before.totalSuccess + 1 && !after.consecutiveFailures);
                CHECK(after.totalFailures == before.totalFailures);
            }
        };
        {
            Writer f;
            const auto before = f.driver.getSettings();
            f.request.operation = f.grant.operation = MemoryOp::Corroborate;
            if (replace) f.fault(0, Fault::Replace);
            const auto v = f.driver.verify(f.job(), f.request, f.grant, f.input.data(), 1,
                                           {f.scratch.data(), 64});
            const auto& t = v.read.result.transfer;
            CHECK(f.trace.events[0].op == Op::Unlock && f.image.frames == 2);
            CHECK(t.primary.is(Err::VerifyMismatch) && t.cleanup && t.cleanup->ok());
            CHECK(t.phase == ProtocolPhase::Compare && v.mismatch.has_value() == !replace);
            checkHealth(f, before, Err::VerifyMismatch);
        }
        for (bool stale : {false, true}) {
            Writer f;
            const auto before = f.driver.getSettings();
            Page page{};
            std::copy_n(f.image.bytes.begin() + 32, 32, page.begin());
            if (stale) {
                page[31] ^= 1;
                f.storage.expected = page.data();
                f.storage.expectedBytes = page.size();
            } else {
                f.image.nextStored = page; // AAh completion, old page retained.
            }
            if (!stale) f.trace.skip += next; // Retain the unlock in the bounded trace.
            if (replace) f.fault(0, Fault::Replace);
            const auto w = f.run();
            CHECK(f.trace.events[0].op == Op::Unlock && w.transfer.cleanup && w.transfer.cleanup->ok());
            const auto cause = stale ? Err::StalePreimage : Err::VerifyMismatch;
            CHECK(w.transfer.primary.is(cause) && !w.verified && w.confirmedCopies == (stale ? 0u : 1u));
            CHECK(w.uncertain.has_value() == (replace && !stale));
            if (!stale) CHECK(f.records[0].verify && f.records[0].verify->is(replace ? Err::StaleBinding : cause));
            checkHealth(f, before, cause);
        }
    }
}

void verification() {
    for (auto pos : {first, second}) {
        {
            Writer f;
            // The edit byte is A5h. A full count with this destination
            // byte left untouched must not verify the page.
            f.fault(pos, Fault::OmitRx, 7);
            const auto w = f.run();
            CHECK(w.status().is(Err::ConflictingReads) && w.uncertain && !w.verified);
            CHECK(w.confirmedCopies == 1 && f.image.frames == 4 && f.image.copies == 1);
        }
        for (auto fault : {Fault::Partial, Fault::ShortSuccess, Fault::Excess, Fault::BackendFull,
                           Fault::Flip, Fault::Replace, Fault::Fail}) {
            Writer f;
            f.fault(pos, fault, fault == Fault::Flip ? 255u : 0u);
            const auto w = f.run();
            CHECK(!w.status().ok() && w.uncertain && w.uncertain->length == 32 && !w.verified);
            CHECK(w.confirmedCopies == 1 && w.completed == 1 && f.image.stages == 1 && f.image.copies == 1);
            if (fault == Fault::Flip) CHECK(w.status().is(Err::ConflictingReads));
        }
        for (auto injection : {Injection{pos, Fault::Partial, 31}, Injection{pos, Fault::ShortSuccess, 31},
                               Injection{pos, Fault::Partial, 32, Err::Timeout},
                               Injection{pos, Fault::Partial, 32, Err::VerifyMismatch},
                               Injection{pos, Fault::Partial, 32, Err::ConflictingReads}}) {
            Writer f;
            injection.event += f.trace.skip;
            f.bridge.faults[0] = injection;
            const auto w = f.run();
            CHECK(!w.status().ok() && w.uncertain && !w.verified && w.confirmedCopies == 1);
            CHECK(f.image.frames == (pos == first ? 3u : 4u) && !w.status().is(Err::VerifyMismatch));
        }
    }
    for (bool remove : {true, false}) {
        Writer f;
        f.image.bytes.fill(0xff);
        f.image.bytes[39] = 0;
        f.input[0] = 0xff;
        if (remove) f.fault(second, Fault::Remove);
        const auto w = f.run();
        CHECK(w.status().ok() == !remove && w.uncertain.has_value() == remove);
        CHECK(w.confirmedCopies == 1 && w.verified == unsigned(!remove) && f.image.frames == 4);
    }
    for (auto pos : {std::size_t{0}, arm}) {
        Writer f({31, 2});
        f.watch(2, 1);
        f.fault(pos, Fault::Replace);
        const auto w = f.run();
        CHECK(w.status().is(Err::StaleBinding) && w.verified == 1 && w.wear() == 1 && !w.uncertain);
        CHECK(f.image.copies == 1 && f.records[1].copy == CopyState::Unsent);
        if (pos == arm) CHECK(f.trace.events[arm + 1].op == Op::Disarm);
        else CHECK(f.image.stages == 1 && !f.records[1].attempt);
    }
    {
        Writer f;
        Page damaged{};
        std::copy_n(f.image.bytes.data() + 32, 32, damaged.begin());
        damaged[7] = f.input[0];
        damaged[31] ^= 1;
        f.image.nextStored = damaged;
        const auto w = f.run();
        CHECK(w.status().is(Err::VerifyMismatch) && !w.verified && w.confirmedCopies == 1 && !w.uncertain);
        CHECK(f.image.frames == 4 && f.image.copies == 1 && f.image.bytes[39] == f.input[0]);
    }
    {
        Writer f({31, 2});
        f.watch(2, 1);
        f.fault(completion, Fault::Partial);
        const auto w = f.run();
        CHECK(!w.status().ok() && w.verified == 1 && w.confirmedCopies == 1 && w.possibleCopies == 1);
        CHECK(w.uncertain && w.uncertain->offset == 32 && w.uncertain->length == 32);
        CHECK(f.image.copies == 2 && f.image.frames == 6);
    }
}
} // namespace

int main() {
    responder();
    edits();
    authorization();
    equalAndChanged();
    preconditions();
    completionEvidence();
    dispatch(false);
    dispatch(true);
    unlockHealth();
    verification();
    return failures ? 1 : 0;
}
