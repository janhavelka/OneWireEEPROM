// SPDX-License-Identifier: MIT
#include "Ds2431Fixture.h"

namespace {
// Rev 16 Fig. 5. Exercise the public paths with independent byte and
// row expectations, including zero lengths and every overrun through 129.
void boundarySweep() {
    for (std::size_t offset = 0; offset <= 129; ++offset) {
        for (std::size_t length = 0; length <= 129; ++length) {
            Fixture f;
            f.script.modelProtection = true;
            f.trace.capacity = 0; // Keep callback counts only.
            f.request.span = {offset, length};
            const bool valid = offset + length <= 128;
            const auto start = offset / 8 * 8;
            const auto rows = length ? (offset + length + 7) / 8 - start / 8 : 0;
            for (std::size_t i = 0; i < 128; ++i)
                f.image.bytes[i] = static_cast<std::uint8_t>(i);
            f.expected = f.image.bytes;

            for (auto op : {MemoryOp::Read, MemoryOp::Corroborate}) {
                f.request.operation = f.grant.operation = op;
                f.input.fill(0xcc);
                const auto read = f.driver.read(valid ? f.job() : BusRequest{}, f.request, f.grant,
                    {f.input.data(), f.input.size(), f.scratch.data(), 16});
                if (valid) {
                    CHECK(read.status().ok() && read.result.validPrefix == length && !read.erasedByte);
                    CHECK(read.acquisitions == (op == MemoryOp::Read ? (length ? 1u : 0u) : 2 * rows));
                    for (std::size_t i = 0; i < f.input.size(); ++i)
                        CHECK(f.input[i] == (i < length ? offset + i : 0xccu));
                } else CHECK(read.status().is(Err::OutOfRange) && !read.result.validPrefix);
                CHECK(f.image.bytes == f.expected && f.image.controls == open && !f.script.stages);
            }

            f.request.operation = f.grant.operation = MemoryOp::Edit;
            if (valid) {
                // Every requested byte changes. Preserve all other bytes.
                for (std::size_t i = 0; i < length; ++i)
                    f.input[i] = f.expected[offset + i] = static_cast<std::uint8_t>(255 - offset - i);
                if (length) f.grant.allowed.physical = {start, 8 * rows};
                f.grant.copies = f.storage.count = rows;
                f.storage.payloadBytes = length;
                f.storage.workspaceBytes = length ? 8 * rows + 29 : 0;
            }
            const auto frames = f.image.frames;
            const auto w = f.driver.write(valid ? f.job() : BusRequest{}, f.request, f.grant, f.history, f.storage);
            CHECK(w.request.offset == offset && w.request.length == length);
            if (valid) {
                CHECK(w.status().ok() && w.risk && w.risk->length == 8 * rows && (!length || w.risk->offset == start));
                CHECK(w.completed == length && w.accepted == length && w.verified == length && !w.skipped);
                CHECK(w.wear() == rows && w.confirmedCopies == rows && !w.uncertain);
                CHECK(f.script.stages == rows && f.script.copies == rows && f.script.completions == rows);
                CHECK(f.image.frames == frames + (length ? 2 + 4 * rows : 0));
                for (std::size_t j = 0; j < rows; ++j) {
                    const auto& r = f.records[j];
                    CHECK(r.physical.offset == start + j * 8 && r.physical.length == 8 && r.stagedBytes == 8);
                    CHECK(r.attempt == AttemptKind::Ordinary && r.copy == CopyState::Confirmed && r.verify && r.verify->ok());
                }
            } else CHECK(w.status().is(Err::OutOfRange) && !w.wear() && !w.verified && !w.risk);
            CHECK(f.image.bytes == f.expected && f.image.controls == open);
            if (!length || !valid) CHECK(!f.trace.total);
            if (failures) {
                std::fprintf(stderr, "Boundary failure at offset %zu, length %zu\n", offset, length);
                return;
            }
        }
    }
}

// Independently clock the normal polynomial left, with bits in wire
// order (Rev 16 Fig. 13). Keep a changed TA, E/S or echo CRC-consistent.
void updateReplyCrc(ScratchpadReply& reply) {
    unsigned reg = 0;
    auto& frame = reply.readFrame;
    for (std::size_t byte = 0; byte < 12; ++byte) {
        const unsigned value = byte ? frame[byte - 1] : 0xaa;
        for (unsigned bit = 0; bit < 8; ++bit) {
            const auto feedback = ((reg >> 15) ^ (value >> bit)) & 1u;
            reg = ((reg << 1) & 0xffffu) ^ (feedback ? 0x8005u : 0u);
        }
    }
    unsigned wire = 0;
    for (unsigned bit = 0; bit < 16; ++bit) wire = (wire << 1) | ((~reg >> bit) & 1u);
    frame[11] = static_cast<std::uint8_t>(wire);
    frame[12] = static_cast<std::uint8_t>(wire >> 8);
}

void scratchpadBits() {
    auto reference = edit.scratchpad;
    updateReplyCrc(reference);
    CHECK(reference.readFrame == edit.scratchpad.readFrame);
    for (std::size_t i = 0; i < 15; ++i) for (unsigned bit = 0; bit < 8; ++bit) {
        Fixture f;
        auto& reply = f.script.replies[0].scratchpad;
        auto& byte = i < 2 ? reply.writeCrc[i] : reply.readFrame[i - 2];
        byte ^= static_cast<std::uint8_t>(1u << bit);
        const bool field = i >= 2 && i < 13;
        if (field) updateReplyCrc(reply);
        const auto w = f.run();
        CHECK(w.status().is(field ? Err::Protocol : Err::Crc) && w.transfer.phase == ProtocolPhase::Stage);
        CHECK(w.accepted == 1 && !w.completed && !w.wear() && !w.verified && !w.uncertain);
        CHECK(f.script.stages == 1 && !f.script.copies && !f.records[0].attempt && f.image.frames == 4);
        CHECK(f.trace.size && f.trace.size < copyHeader && f.trace.events[f.trace.size - 1].op == Op::Unlock);
        CHECK(f.image.bytes[39] == 7 && f.image.controls == open);
    }
}

void literal() {
    {
        // The same edit fits one DS24B33 page but needs both DS2431 rows.
        Fixture f;
        f.request.span = {7, 2};
        f.input[0] = 0x34;
        f.input[1] = 0x12;
        f.script.modelProtection = true;
        CHECK(f.driver.write(f.job(), f.request, f.grant, f.storage).status().is(Err::UnsupportedProfile));
        CHECK(!f.trace.total);
        const auto w = f.run();
        CHECK(w.status().ok() && w.verified == 2 && w.confirmedCopies == 2);
        CHECK(f.image.bytes[7] == 0x34 && f.image.bytes[8] == 0x12);
        CHECK(f.records[0].physical.offset == 0 && f.records[1].physical.offset == 8);
    }
    for (auto id : {a1, a2}) for (bool loan : {false, true}) {
        Fixture f(id, loan);
        f.expected = f.image.bytes;
        f.storage.expected = f.expected.data() + 32;
        f.storage.expectedBytes = 8;
        f.storage.workspaceBytes = 37;
        f.storage.count = 1;
        const auto w = f.run();
        CHECK(w.status().ok() && w.request.offset == 39 && w.request.length == 1);
        CHECK(w.risk && w.risk->offset == 32 && w.risk->length == 8);
        CHECK(w.accepted == 1 && w.completed == 1 && w.verified == 1 && !w.skipped);
        CHECK(w.confirmedCopies == 1 && w.wear() == 1 && !w.uncertain);
        CHECK(w.transfer.txBytes == 6 * 14 + 44 && w.transfer.rxBytes == 6 * 8 + 16);
        CHECK(f.image.frames == 6 && f.script.stages == 1 && f.script.copies == 1 && f.script.completions == 1);
        CHECK(f.driver.getSettings().totalSuccess == 2);
        CHECK(f.records[0].attempt == AttemptKind::Ordinary && f.records[0].stagedBytes == 8);
        CHECK(f.records[0].verify && f.records[0].verify->ok());
        const auto& t = f.trace.events;
        CHECK(f.trace.total == f.trace.skip + next + (loan ? 0 : 1));
        CHECK(t[copyHeader - 2].op == Op::Reset);
        const auto& match = t[copyHeader - 1];
        CHECK(match.op == Op::Write && match.transferred == 9 && match.data[0] == 0x55);
        CHECK(std::equal(target.begin(), target.end(), match.data.begin() + 1));
        const auto& header = t[copyHeader];
        CHECK(header.op == Op::Write && header.transferred == 3);
        CHECK(header.data[0] == 0x55 && header.data[1] == 32 && header.data[2] == 0);
        for (std::size_t i = 0; i < 7; ++i)
            CHECK(t[bits + i].op == Op::WriteBit && t[bits + i].argument == (i < 3));
        // 1 us latest rise + 5 us tREHmax + tPROG + 1 us timer error.
        // 5001 ns recovery rounds separately to six microseconds.
        CHECK(t[arm].op == Op::Arm && t[arm].duration == (id == a1 ? 12507u : 10007u));
        CHECK(t[finalBit].op == Op::Final && t[finalBit].transferred == 1 && !t[finalBit].data[0]);
        CHECK(t[finalBit].armId && t[finalBit].armId == t[arm].reply.armId);
        CHECK(t[release].op == Op::Complete && t[release].reply.safeUs == t[arm].duration + 6);
        CHECK(t[completion].op == Op::Read && t[completion].transferred == 1 && t[completion].data[0] == 0xaa);
        CHECK(t[completion].start >= f.bridge.safeAt() && t[completion + 1].op == Op::Reset);
        for (std::size_t i = 0; i <= first; ++i)
            CHECK(t[i].leaseBefore && t[i].leaseBefore == t[0].leaseBefore && t[i].leaseAfter == t[0].leaseBefore);
        CHECK(std::equal(edit.stored.begin(), edit.stored.end(), t[first].data.begin()));
    }
    for (bool loan : {false, true}) {
        Fixture f(a2, loan, true);
        f.crossing();
        const auto w = f.run();
        CHECK(w.status().ok() && w.verified == 2 && w.confirmedCopies == 2);
        CHECK(f.script.stages == 2 && f.script.completions == 2 && f.image.frames == 10);
    }
}

void refusals() {
    for (auto id : {ProfileId::Ds2431Unmarked, a1}) {
        Fixture f(id, false, false, id == a1 ? 12506u : 12507u);
        const auto w = f.driver.write({}, f.request, f.grant, f.history, f.storage);
        CHECK(w.status().is(id == a1 ? Err::PowerUnavailable : Err::UnsupportedProfile));
        CHECK(w.risk && w.risk->length == 8 && !f.trace.total);
    }
    for (unsigned test = 0; test < 10; ++test) {
        Fixture f;
        f.crossing();
        auto job = f.job();
        switch (test) {
        case 0: f.grant.allowed.physical.length = 39; break;
        case 1: f.circuit.sourceUa = 1599; break;
        case 2: f.storage.count = 1; break;
        case 3: f.storage.workspaceBytes = 44; break;
        case 4: --job.limits.power.totalUs; break;
        case 5: --job.deadline.budgetUs; break;
        case 6: f.grant.copies = 1; break;
        case 7: f.storage.workspace = f.history.expected.data(); break;
        case 8: f.storage.expected = f.expected.data(); f.storage.expectedBytes = 15; break;
        case 9: f.grant.additional.reset(); break;
        }
        const auto w = f.driver.write(job, f.request, f.grant, f.history, f.storage);
        CHECK(!w.status().ok() && !w.wear() && !f.trace.total && !f.script.stages);
        CHECK(w.risk && w.risk->offset == 24 && w.risk->length == 16);
    }
    for (auto span : {Range{128, 1}, Range{1, SIZE_MAX}, Range{SIZE_MAX, 1}}) {
        Fixture f;
        f.request.span = span;
        const auto w = f.driver.write({}, f.request, f.grant, f.history, f.storage);
        CHECK(w.status().is(Err::OutOfRange) && !w.risk && !f.trace.total);
    }
    // The owner record can be rejected without acquiring the master.
    // A caller error must not turn a healthy binding into a bus failure.
    for (unsigned test = 0; test < 4; ++test) {
        Fixture f;
        switch (test) {
        case 0: f.history.ordinary = {1, SIZE_MAX}; break;
        case 1: f.history.ordinary = {0, 39}; break;
        case 2: ++f.history.generation; break;
        case 3: ++f.history.source.content; break;
        }
        const auto w = f.run();
        CHECK(w.status().is(test == 0 ? Err::OutOfRange : test == 1 ? Err::Protected : Err::StaleBinding));
        CHECK(!f.trace.total && !w.wear() && !w.transfer.cleanup);
        CHECK(f.driver.isInitialized() && !f.driver.getSettings().totalFailures);
    }
    {
        Fixture f;
        f.request.span = {128, 0};
        f.storage = {};
        const auto w = f.run();
        CHECK(w.status().ok() && !w.wear() && w.risk && !w.risk->length && !f.trace.total);
    }
    {
        Fixture f;
        // A known risk uses chip coordinates even on refusal. Without
        // a resolved profile retain the caller's original partition offset.
        f.request.region.physical = {16, 32};
        f.request.span = {7, 2};
        f.grant.allowed.physical = {16, 15};
        const auto denied = f.run();
        CHECK(denied.status().is(Err::Protected) && denied.request.offset == 23);
        CHECK(denied.risk && denied.risk->offset == 16 && denied.risk->length == 16);
        f.request.source.identity.profile = ProfileId::Unknown;
        const auto w = f.driver.write({}, f.request, f.grant, f.history, f.storage);
        CHECK(w.status().is(Err::UnsupportedProfile) && !w.risk && w.request.offset == 7);
        CHECK(w.request.length == 2 && !w.wear() && !denied.wear() && !f.trace.total);
    }
    {
        Fixture f;
        f.crossing();
        f.history.expected[1] = f.image.controls[1] = 0x55;
        const auto w = f.run();
        CHECK(w.status().is(Err::Protected) && f.image.frames == 2 && !f.script.stages);
        CHECK(w.transfer.phase == ProtocolPhase::Compare);
    }
    {
        Fixture f;
        f.history.expected[6] ^= 1;
        const auto w = f.run();
        CHECK(w.status().is(Err::StalePreimage) && w.transfer.phase == ProtocolPhase::Compare);
        CHECK(!f.records[0].compare && !w.failed); // The data row was never read.
        CHECK(f.image.frames == 2 && !w.wear() && !f.script.stages);
    }
    {
        Fixture f;
        f.crossing();
        f.expected = f.image.bytes;
        f.storage.expected = f.expected.data() + 24;
        f.storage.expectedBytes = 16;
        // The second row now matches the requested byte, but an
        // untouched neighbor also changed, in both final acquisitions.
        f.image.bytes[32] = 0x6b;
        f.expected[32] = 0x6b;
        f.image.bytes[36] ^= 1;
        const auto w = f.run();
        CHECK(w.status().is(Err::StalePreimage) && w.failed && w.failed->offset == 32);
        CHECK(!w.wear() && !w.verified && !w.skipped && !f.script.stages && f.image.frames == 6);
        CHECK(!f.records[0].write && !f.records[1].attempt && !f.records[1].skipped);
    }
}

void liveBudget(bool loan) {
    // After preflight each changed row needs 360 ordinary callbacks and
    // a powered window. From bit zero, seven slots and 273 callbacks
    // for completion and verification remain. Reserve cleanup once.
    for (bool beforeStage : {false, true}) for (auto shortfall : {0u, 1u}) {
        Fixture f(a2, loan);
        f.crossing();
        const auto d = f.job().deadline;
        constexpr auto power = 4 * 50000u + 100u + 12514u;
        const auto required = ((beforeStage ? 360u : 280u) + 360u + 1u) * 50000u + 2 * power;
        f.bridge.pause = FakeBus::Pause{f.trace.skip + (beforeStage ? 0u : bits),
                                        d.startUs + d.budgetUs - required + shortfall};
        const auto w = f.run();
        CHECK(!f.bridge.pause);
        if (shortfall) {
            CHECK(w.status().is(Err::Timeout) && !w.wear() && !f.script.copies);
            CHECK(f.script.stages == (beforeStage ? 0u : 1u));
            CHECK(f.trace.total == f.trace.skip + (beforeStage ? 0 : bits) + (loan ? 0 : 1));
        } else CHECK(w.status().ok() && w.confirmedCopies == 2 && w.verified == 2);
    }
}

void progress() {
    {
        Fixture f;
        f.request.span = {34, 4};
        f.fault(69, Fault::Partial, 5);
        const auto w = f.run();
        CHECK(!w.status().ok() && !w.wear() && !w.verified && w.accepted == 3);
        CHECK(f.records[0].stagedBytes == 5 && !f.records[0].attempt && !f.script.copies);
    }
    for (unsigned test = 0; test < 4; ++test) {
        Fixture f;
        auto& reply = f.script.replies[0].scratchpad;
        switch (test) {
        case 0: reply.writeCrc[0] ^= 1; break;
        case 1: reply.readFrame[2] ^= 1; break;
        case 2: f.fault(75, Fault::Partial, 4); break;
        case 3: reply.readFrame[11] ^= 1; break;
        }
        const auto w = f.run();
        CHECK(w.status().is(test == 1 ? Err::Protocol : test == 2 ? Err::Transport : Err::Crc));
        CHECK(w.transfer.phase == ProtocolPhase::Stage && !w.wear() && w.accepted == 1);
        constexpr std::size_t stop[]{71, 75, 76, 77};
        CHECK(f.trace.total == f.trace.skip + stop[test] + 1 && !f.script.copies && !f.records[0].attempt);
    }
    {
        Fixture f;
        f.request.span = {0, 128};
        f.input = f.image.bytes;
        f.watch(16);
        const auto w = f.run();
        CHECK(w.status().ok() && w.skipped == 128 && w.verified == 128 && w.completed == 128);
        CHECK(!w.wear() && !w.accepted && !f.script.stages && !f.script.copies && f.image.frames == 34);
        CHECK(f.trace.total == f.trace.skip + 1 && f.trace.events[0].op == Op::Unlock);
        for (const auto& record : f.records) CHECK(record.skipped && !record.attempt && !record.write);
    }
    for (bool mismatch : {false, true}) {
        Fixture f;
        f.crossing();
        if (mismatch) f.script.replies[1].stored[5] ^= 1;
        const auto w = f.run();
        CHECK(w.status().ok() == !mismatch && w.accepted == 2 && w.completed == 2);
        CHECK(w.verified == (mismatch ? 1u : 2u) && w.confirmedCopies == 2 && !w.uncertain);
        CHECK(f.script.copies == 2 && f.script.stages == 2 && f.image.frames == 10);
        if (mismatch) {
            CHECK(w.status().is(Err::VerifyMismatch) && w.failed && w.failed->offset == 32);
            CHECK(!w.mismatch && f.records[1].verify && f.records[1].verify->is(Err::VerifyMismatch));
        }
    }
    for (bool lost : {false, true}) {
        Fixture f;
        f.request.region.physical = {16, 32};
        f.request.span = {7, 18};
        std::copy_n(f.image.bytes.data() + 23, 18, f.input.data());
        f.input[8] = 0x9a;
        f.input[9] = 0x6b;
        f.script.replies[0] = left;
        f.script.replies[1] = right;
        f.watch(4);
        if (lost) f.fault(next + finalBit, Fault::LostTrigger);
        const auto w = f.run();
        CHECK(w.request.offset == 23 && w.risk && w.risk->length == 32);
        CHECK(w.accepted == 16 && w.wear() == 2 && f.script.stages == 2 && f.script.copies == 2);
        CHECK(w.verified == (lost ? 9u : 18u) && w.skipped == (lost ? 1u : 2u));
        CHECK(f.records[0].skipped && f.records[3].skipped == !lost);
        if (lost) CHECK(w.uncertain && w.uncertain->offset == 32 && w.possibleCopies == 1);
        else CHECK(w.status().ok() && w.confirmedCopies == 2);
    }
    for (auto fault : {Fault::Replace, Fault::Cancel, Fault::Revoke}) {
        Fixture f;
        f.crossing();
        f.fault(next, fault);
        const auto w = f.run();
        CHECK(!w.status().ok() && w.verified == 1 && w.wear() == 1 && !w.uncertain);
        CHECK(f.script.stages == 1 && !f.records[1].attempt);
    }
    // Two completed copies separated by equal rows, then a late third
    // trigger. Earlier progress survives, including the verified skips.
    {
        Fixture f;
        f.separatedCopies();
        f.fault(2 * next + finalBit, Fault::LateReturn);
        const auto w = f.run();
        CHECK(w.status().is(Err::Timeout) && w.verified == 32 && w.skipped == 16);
        CHECK(w.accepted == 17 && w.completed == 32 && w.confirmedCopies == 2 && w.possibleCopies == 1);
        CHECK(w.uncertain && w.uncertain->offset == 32 && w.uncertain->length == 8);
        CHECK(f.script.stages == 3 && f.script.copies == 3 && f.script.completions == 2);
    }
}

void verification() {
    for (auto pos : {first, second}) {
        Fixture f;
        f.fault(pos, Fault::OmitRx, 7);
        const auto w = f.run();
        CHECK(w.status().is(Err::ConflictingReads) && w.uncertain && !w.verified);
        CHECK(w.confirmedCopies == 1 && f.image.frames == 6);
    }
    for (auto fault : {Fault::Flip, Fault::Partial, Fault::Excess, Fault::ShortSuccess, Fault::Replace,
                       Fault::Remove, Fault::Fail}) {
        Fixture f;
        f.fault(second, fault, fault == Fault::Flip ? 8u : 0u);
        const auto w = f.run();
        CHECK(!w.status().ok() && w.confirmedCopies == 1 && w.completed == 1 && !w.verified);
        CHECK(w.uncertain && w.uncertain->offset == 32 && w.uncertain->length == 8 && !w.mismatch);
        CHECK(f.image.frames == 6);
        if (fault == Fault::Flip) {
            CHECK(w.status().is(Err::ConflictingReads) && w.transfer.phase == ProtocolPhase::Verify);
            CHECK(w.transfer.index == 1);
        }
    }
    for (const auto& injection : {Injection{first, Fault::Partial, 7},
                                  Injection{first, Fault::ShortSuccess, 7},
                                  Injection{first, Fault::Partial, 8, Err::Timeout},
                                  Injection{first, Fault::Partial, 8, Err::VerifyMismatch},
                                  Injection{first, Fault::Partial, 8, Err::ConflictingReads}}) {
        Fixture f;
        f.bridge.faults[0] = injection;
        f.bridge.faults[0].event += f.trace.skip;
        const auto w = f.run();
        CHECK(!w.status().ok() && w.uncertain && !w.verified && w.confirmedCopies == 1);
        CHECK(f.image.frames == 5 && !w.status().is(Err::VerifyMismatch));
    }
    for (bool remove : {true, false}) {
        Fixture f;
        f.image.bytes.fill(0xff);
        f.image.bytes[0] = 0;
        f.input[0] = 0xff;
        f.request.span = {0, 1};
        f.script.replies[0] = ff;
        if (remove) f.fault(second, Fault::Remove);
        const auto w = f.run();
        CHECK(w.status().ok() == !remove && w.uncertain.has_value() == remove);
        CHECK(w.confirmedCopies == 1 && f.records[0].attempt == AttemptKind::Ordinary);
    }
}

void completionEvidence() {
    // Literal fixtures cannot invent a seventeenth reply, even when
    // the incoming bytes happen to have a valid dynamic scratchpad CRC.
    {
        Fixture f;
        f.script.copies = f.script.replies.size();
        const auto before = f.image.bytes;
        const auto result = f.run();
        CHECK(!result.status().ok() && !result.confirmedCopies && !f.script.staged);
        CHECK(f.image.bytes == before && f.script.copies == 16 && !f.script.completions);
    }
    for (auto fault : {Fault::ShortSuccess, Fault::Excess, Fault::BackendFull}) {
        Fixture f;
        f.fault(completion, fault);
        const auto w = f.run();
        CHECK(w.status().is(fault == Fault::BackendFull ? Err::BufferTooSmall : Err::Protocol));
        CHECK(w.transfer.phase == ProtocolPhase::Copy);
        CHECK(w.uncertain && w.possibleCopies == 1 && !w.verified && !w.completed);
        CHECK(f.script.completions == 1 && f.image.frames == 4);
    }
    for (auto value : {0x55, 0xff, 0, 0xab, 0xaa}) {
        Fixture f;
        f.script.replies[0].completion = static_cast<std::uint8_t>(value);
        if (value == 0xaa) f.fault(completion, Fault::Fail);
        const auto lost = f.run();
        CHECK(!lost.status().ok() && !lost.verified && !lost.completed && lost.possibleCopies == 1);
        CHECK(lost.uncertain && lost.uncertain->length == 8 && f.image.frames == 4);
        CHECK(f.trace.total == f.trace.skip + completion + 2 && f.trace.events[completion + 1].op == Op::Unlock);
        CHECK(std::equal(edit.stored.begin(), edit.stored.end(), f.image.bytes.begin() + 32));
        // New owner admission after an explicit target check. Fresh
        // matching evidence cannot change the prior operation.
        TransportBounds limits{};
        CHECK(f.driver.estimateCheck(false, false, limits).ok());
        CHECK(f.driver.initialize({f.bus.binding(), 1, {f.time.caller, limits.jobUs}, limits}).status().ok());
        f.request.operation = f.grant.operation = MemoryOp::Corroborate;
        f.request.span = {32, 8};
        Row observed{};
        const auto read = f.driver.read(f.job(), f.request, f.grant,
                                        {observed.data(), 8, f.scratch.data(), f.scratch.size()});
        CHECK(read.status().ok() && observed == edit.stored);
        CHECK(!lost.status().ok() && !lost.verified && lost.uncertain && lost.possibleCopies == 1);
    }
}

void lostAtClose() {
    for (bool crossing : {false, true}) for (bool cancel : {false, true}) {
        Fixture f;
        if (crossing) f.crossing();
        if (cancel) f.fault(finalBit, Fault::Cancel);
        const auto copies = crossing && !cancel ? 2u : 1u;
        f.bridge.faults[1] = {f.trace.skip + next * copies, Fault::Replace};
        const auto w = f.run();
        CHECK(w.status().is(cancel ? Err::Cancelled : Err::StaleBinding));
        CHECK(w.verified + 1 == copies && w.confirmedCopies == copies);
        CHECK(w.failed && w.uncertain && w.uncertain->offset == (crossing && cancel ? 24u : 32u));
        const auto& last = f.records[copies - 1];
        CHECK(last.verify && last.verify->is(Err::StaleBinding));
    }
    Fixture f;
    f.script.replies[0].stored[2] ^= 1;
    f.fault(next, Fault::Revoke);
    const auto w = f.run();
    CHECK(w.transfer.primary.is(Err::VerifyMismatch) && w.uncertain && !w.verified && w.wear() == 1);
    CHECK(!f.driver.isInitialized() && f.driver.getSettings().totalFailures == 1);
}

// Repeat the combined trigger and release failures with a verified 07h.
// The retained lease permits explicit recovery, never a second copy.
void failedRelease(ProfileId id, bool loan) {
    for (auto fault : {Fault::LostTrigger, Fault::ShortFinalClock, Fault::Stall, Fault::LateReturn}) {
        Fixture f(id, loan);
        f.fault(finalBit, fault);
        f.bridge.faults[1] = {f.trace.skip + release, Fault::LostRelease};
        const auto w = f.run();
        const bool lost = fault == Fault::LostTrigger;
        CHECK(w.transfer.primary.is(lost ? Err::Transport : Err::Timeout));
        CHECK(!lost || w.transfer.primary.detail == -7);
        CHECK(w.transfer.phase == ProtocolPhase::Copy && w.transfer.txBytes == 4 * 14 + (lost ? 43u : 44u));
        CHECK(w.transfer.cleanup && w.transfer.cleanup->is(Err::Transport) && w.transfer.cleanup->detail == -7);
        CHECK(w.possibleCopies == 1 && w.uncertain && w.uncertain->offset == 32 && w.uncertain->length == 8);
        CHECK(!w.verified && !f.script.completions && f.driver.state() == DriverState::Offline);
        const auto& end = f.trace.events[release];
        CHECK(end.op == Op::Complete && end.end >= f.bridge.safeAt() && end.leaseAfter);
        CHECK(f.trace.size == release + 1 && !f.bridge.powered());

        TransportBounds limits{};
        CHECK(f.driver.estimateCheck(true, loan, limits).ok());
        BusRequest check{f.bus.binding(), 1, {f.time.caller, limits.jobUs}, limits};
        if (loan) check.lease = BorrowedLease{&f.key, check.binding, 1, 1, check.deadline};
        CHECK(!f.driver.probe(check).status().ok() && f.trace.size == release + 1);
        CHECK(f.driver.recover(check).status().ok() && f.driver.isOnline());
        const auto& resume = f.trace.events[release + 1];
        CHECK(resume.op == Op::Recover && resume.leaseBefore == end.leaseAfter);
        CHECK(f.script.stages == 1 && f.script.copies == 1 && f.image.frames == 4);
        CHECK(f.records[0].copy == CopyState::Possible && !f.records[0].verify);
    }
    for (auto fault : {Fault::StaleCompletion, Fault::LateActivation, Fault::LateRelease, Fault::UnexpectedFloor}) {
        Fixture f(id, loan);
        f.fault(finalBit, Fault::ShortFinalClock);
        f.bridge.faults[1] = {f.trace.skip + release, fault};
        const auto w = f.run();
        const auto reason = fault == Fault::StaleCompletion ? Err::Protocol : Err::PowerUnavailable;
        CHECK(w.transfer.primary.is(Err::Timeout) && w.transfer.phase == ProtocolPhase::Copy);
        CHECK(w.transfer.cleanup && w.transfer.cleanup->is(reason));
        CHECK(w.possibleCopies == 1 && w.uncertain && !w.verified && !f.script.completions);
    }
}

void dispatch(bool loan) {
    // A matching final and release echo cannot make a reused arm fresh.
    // Try adjacent copies and a repeat across equal rows and another copy.
    for (bool separated : {false, true}) {
        Fixture f(a2, loan);
        if (separated) f.separatedCopies();
        else f.crossing();
        const auto copies = separated ? 2u : 1u;
        f.trace.skip += copies * next;
        f.fault(arm, Fault::ReusedArm, 1);
        const auto w = f.run();
        CHECK(w.status().is(Err::Protocol) && w.transfer.phase == ProtocolPhase::Copy);
        CHECK(w.transfer.cleanup && w.transfer.cleanup->ok() && !w.uncertain);
        CHECK(w.wear() == copies && w.confirmedCopies == copies && f.script.copies == copies);
        CHECK(w.verified == (separated ? 32u : 1u) && w.failed && w.failed->offset == 32);
        CHECK(f.trace.events[arm].reply.armId == 1 && f.trace.events[arm + 1].op == Op::Disarm);
        CHECK(f.trace.total == f.trace.skip + arm + 2 + (loan ? 0u : 1u));
        const auto& last = f.records[separated ? 4 : 1];
        CHECK(last.attempt && last.copy == CopyState::Unsent && !last.verify);
    }
    {
        Fixture f(a2, loan);
        f.crossing();
        f.fault(next + release, Fault::LostRelease);
        const auto w = f.run();
        CHECK(w.transfer.cleanup && w.transfer.cleanup->is(Err::Transport));
        CHECK(w.transfer.phase == ProtocolPhase::Cleanup && w.status().detail == -7);
        CHECK(w.possibleCopies == 1 && w.confirmedCopies == 1 && w.verified == 1);
        CHECK(w.uncertain && w.uncertain->offset == 32 && f.script.completions == 1);
    }
    {
        Fixture f(a2, loan);
        f.fault(copyHeader, Fault::Partial, 2);
        const auto w = f.run();
        CHECK(w.status().is(Err::Transport) && w.transfer.phase == ProtocolPhase::Copy);
        CHECK(!w.wear() && !f.script.copies && !f.records[0].attempt);
    }
    for (std::size_t i = 0; i < 7; ++i) {
        Fixture f(a2, loan);
        f.fault(bits + i, Fault::Cancel);
        const auto w = f.run();
        CHECK(w.status().is(Err::Cancelled) && !w.wear() && !f.script.copies);
        CHECK(f.records[0].attempt && f.records[0].copy == CopyState::Unsent);
    }
    for (auto fault : {Fault::Cancel, Fault::Replace, Fault::WithdrawAssurance}) {
        Fixture f(a2, loan);
        f.fault(arm, fault);
        const auto w = f.run();
        CHECK(!w.status().ok() && !w.wear() && !w.uncertain && !f.script.copies);
        CHECK(f.trace.events[arm + 1].op == Op::Disarm);
    }
    for (auto fault : {Fault::Fail, Fault::UnexpectedFloor}) {
        Fixture f(a2, loan);
        f.fault(finalBit, Fault::ExpiredArm);
        f.bridge.faults[1] = {f.trace.skip + release, fault};
        const auto w = f.run();
        CHECK(w.transfer.primary.is(Err::Timeout) && w.transfer.cleanup && !w.transfer.cleanup->ok());
        CHECK(f.trace.events[release].op == Op::Disarm && !f.script.completions);
        const bool disputed = fault == Fault::UnexpectedFloor;
        CHECK(w.wear() == unsigned(disputed) && w.uncertain.has_value() == disputed);
        if (disputed) CHECK(f.trace.events[release + 1].op == Op::Complete);
    }
    for (auto fault : {Fault::Fail, Fault::ExpiredArm, Fault::ExpiryRace, Fault::LostTrigger,
                       Fault::Replace, Fault::WithdrawAssurance, Fault::Stall, Fault::BridgeReset,
                       Fault::LateReturn, Fault::BackendFull, Fault::ShortFinalClock, Fault::MissingFinal,
                       Fault::WrongChannel, Fault::ShortSuccess, Fault::Excess}) {
        Fixture f(a2, loan);
        f.fault(finalBit, fault);
        const auto w = f.run();
        const bool triggered = fault != Fault::Fail && fault != Fault::ExpiredArm;
        CHECK(!w.status().ok() && w.wear() == unsigned(triggered) && !w.confirmedCopies);
        CHECK(w.uncertain.has_value() == triggered && !w.verified && f.image.frames == 4);
        CHECK(f.trace.events[release].op == (triggered ? Op::Complete : Op::Disarm));
        CHECK(!triggered || f.trace.events[release].end >= f.bridge.safeAt());
        if (fault == Fault::LostTrigger || fault == Fault::ShortSuccess)
            CHECK(w.transfer.txBytes == 4 * 14 + 43);
    }
    for (auto fault : {Fault::LateActivation, Fault::Interrupted, Fault::EarlyRelease, Fault::LateRelease,
                       Fault::StaleCompletion, Fault::LostRelease, Fault::Stall, Fault::UnexpectedFloor,
                       Fault::ReleaseTimeout, Fault::WrongChannel}) {
        Fixture f(a2, loan);
        f.fault(release, fault);
        const auto w = f.run();
        CHECK(!w.status().ok() && w.transfer.cleanup && !w.transfer.cleanup->ok());
        CHECK(w.possibleCopies == 1 && w.uncertain && !w.verified && !f.script.completions);
    }
    for (auto event : {finalBit, release, completion, second, next - 1}) {
        Fixture f(a2, loan);
        f.crossing();
        f.fault(event, event == release ? Fault::CancelAtCutoff : Fault::Cancel);
        const auto w = f.run();
        CHECK(w.status().is(Err::Cancelled) && w.confirmedCopies == 1 && w.verified == 1 && !w.uncertain);
        CHECK(f.script.stages == 1 && f.image.frames == 8 && !f.records[1].write);
    }
    {
        Fixture f(a2, loan);
        f.crossing();
        f.fault(next + arm, Fault::Replace);
        const auto w = f.run();
        CHECK(w.status().is(Err::StaleBinding) && w.verified == 1 && w.wear() == 1);
        CHECK(f.script.stages == 2 && f.script.copies == 1 && !w.uncertain);
        CHECK(f.records[1].attempt && f.records[1].copy == CopyState::Unsent);
    }
    {
        Fixture f(a2, loan);
        f.crossing();
        f.fault(finalBit, Fault::Replace);
        const auto w = f.run();
        CHECK(w.status().is(Err::StaleBinding) && w.uncertain && w.uncertain->offset == 24);
        CHECK(w.wear() == 1 && !w.verified && f.script.stages == 1 && !f.records[1].write);
    }
}
} // namespace

int main() {
    boundarySweep();
    scratchpadBits();
    literal();
    refusals();
    liveBudget(false);
    liveBudget(true);
    progress();
    verification();
    completionEvidence();
    lostAtClose();
    for (auto id : {a1, a2}) for (bool loan : {false, true}) failedRelease(id, loan);
    dispatch(false);
    dispatch(true);
    return failures ? 1 : 0;
}
