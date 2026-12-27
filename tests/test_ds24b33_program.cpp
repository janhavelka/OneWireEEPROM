// SPDX-License-Identifier: MIT
#include "Ds24b33Fixture.h"

namespace {
void edits() {
    for (const auto span : {Range{39, 1}, Range{480, 32}, Range{31, 2}, Range{0, 512}}) {
        Writer f(span);
        auto expected = f.image.bytes;
        std::copy_n(f.input.begin(), span.length, expected.data() + span.offset);
        const auto start = span.offset / 32 * 32;
        const auto pages = (span.offset - start + span.length + 31) / 32;
        f.watch(pages);
        const auto w = f.run();
        CHECK(w.status().ok() && w.risk && w.risk->offset == start && w.risk->length == pages * 32);
        CHECK(w.accepted == span.length && w.completed == span.length && w.verified == span.length);
        CHECK(!w.skipped && !w.uncertain && w.confirmedCopies == pages && w.wear() == pages);
        CHECK(f.image.bytes == expected && f.image.frames == 4 * pages);
        CHECK(f.image.stages == pages && f.image.copies == pages && f.image.completions == pages);
        for (std::size_t i = 0; i < pages; ++i) {
            const auto& r = f.records[i];
            CHECK(r.physical.offset == start + 32 * i && r.physical.length == 32);
            CHECK(r.stagedBytes == 32 && r.copy == CopyState::Confirmed && r.verify && r.verify->ok());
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
    CHECK(t[arm].op == Op::Arm && t[finalBit].op == Op::Final && t[finalBit].data[0] == 0);
    CHECK(t[release].op == Op::Complete && t[completion].op == Op::Read);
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
}

void preconditions() {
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
}

void verification() {
    {
        Writer f;
        f.image.completion = 0x55;
        const auto w = f.run();
        CHECK(w.status().is(Err::Protocol) && w.possibleCopies == 1 && !w.verified && w.uncertain);
        CHECK(f.image.frames == 2 && f.image.copies == 1 && f.image.bytes[39] == f.input[0]);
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
    edits();
    authorization();
    equalAndChanged();
    preconditions();
    verification();
    return failures ? 1 : 0;
}
