// SPDX-License-Identifier: MIT
#pragma once
#include "Ds24b33Fixture.h"

namespace {
constexpr auto legacy = ProfileId::Ds2433;
constexpr auto variant = ProfileId::Ds24b33A;

// Maxim 10/10 pp. 6-10, 19 and ADI Rev 6 pp. 9-13, 20-22.
// Literal vectors use a left-shifting 8005h register, wire bits LSB
// first, reflected and complemented result. No driver CRC or fake input.
void pageVector(ProfileId part, std::uint8_t last, unsigned crc, unsigned hold, unsigned load) {
    Writer f({511, 1}, false, false, hold + 1, part);
    for (std::uint8_t n = 0; n < 32; ++n) f.image.bytes[480 + n] = n;
    f.input[0] = last;
    auto expected = f.image.bytes;
    expected[511] = last;
    f.grant.allowed.physical = {480, 32};
    f.grant.copies = 1;
    MemoryPlan plan{};
    CHECK(planMemory(f.request, plan).ok() && plan.copy);
    CHECK(plan.copy && plan.copy->loadUa == load && plan.copy->holdUs == hold &&
          plan.copy->offsetUs == 0 && plan.copy->floorMv == 2800);
    CHECK(plan.workspaceBytes == 101 && plan.copies == 1 && plan.acquisitions == 4);
    // Four 136-command acquisitions, 71 for staging, 5 for inspection,
    // 11 for authorization and completion, 3 lease and 4 power callbacks.
    const auto releaseUs = hold + (part == legacy ? 7u : 6u);
    CHECK(plan.commandsPerCall == 631 && plan.bounds.jobUs == 638u * 50000u + 10u + releaseUs);
    const auto w = f.run();
    CHECK(w.status().ok() && w.risk && w.risk->offset == 480 && w.risk->length == 32);
    CHECK(w.verified == 1 && w.wear() == 1 && w.confirmedCopies == 1 && !w.uncertain);
    CHECK(w.transfer.txBytes == 124 && w.transfer.rxBytes == 166 && f.image.bytes == expected);
    CHECK(f.image.frames == 4 && f.image.copies == 1 && f.image.completions == 1);
    const auto& t = f.trace.events;
    CHECK(f.trace.size > first && t[header].data[0] == 0x0f && t[header + 1].transferred == 32);
    CHECK(t[header + 2].transferred == 2 && t[header + 2].data[0] == (crc & 255) &&
          t[header + 2].data[1] == (crc >> 8));
    CHECK(t[header + 5].data[0] == 0xaa && t[header + 6].data[2] == 0x1f);
    CHECK(t[header + 7].transferred == 32 && t[header + 8].op == Op::Reset);
    CHECK(t[header + 6].transferred == 3 && t[header + 6].data[0] == 0xe0 && t[header + 6].data[1] == 1);
    for (auto i : {header, copy, first - 1})
        CHECK(t[i].transferred == 3 && t[i].data[1] == 0xe0 && t[i].data[2] == 1);
    for (auto i : {header + 1, header + 7, first})
        CHECK(std::equal(t[i].data.begin(), t[i].data.begin() + 32, expected.begin() + 480));
    CHECK(t[copy].data[0] == 0x55 && t[first - 1].data[0] == 0xf0);
    for (unsigned i = 0; i < 7; ++i)
        CHECK(t[bits + i].op == Op::WriteBit && t[bits + i].argument == (i < 5));
    CHECK(t[arm].duration == hold + 1 && t[finalBit].op == Op::Final && !t[finalBit].data[0]);
    CHECK(t[release].reply.heldUs == hold + 1 && t[release].reply.safeUs == releaseUs);
    CHECK(t[completion].start >= f.bridge.safeAt() && t[completion].data[0] == 0xaa);
}

inline void pageFaults(ProfileId part) {
    for (unsigned change = 0; change < 4; ++change) {
        Writer f({255, 2}, false, false, 6001, part);
        f.watch(2, 1);
        auto expected = f.image.bytes;
        expected[255] = f.input[0];
        expected[256] = f.input[1];
        if (change == 0) f.grant.allowed.physical = {224, 63};
        if (change == 1) f.bridge.faults[0] = {secondPreimage + 2 * acquisition, Fault::Flip, 255};
        if (change == 2) f.fault(completion, Fault::Fail);
        const auto w = f.run();
        CHECK(w.risk && w.risk->offset == 224 && w.risk->length == 64);
        if (change < 2) {
            CHECK(w.status().is(change ? Err::ConflictingReads : Err::Protected));
            CHECK(f.image.frames == (change ? 4u : 0u) && !f.image.stages && !w.wear());
            CHECK(!f.image.copyCommands && (change || !f.trace.total));
        } else {
            CHECK(f.image.bytes == expected && f.image.copies == 2 && w.wear() == 2);
            if (change == 2) {
                CHECK(!w.status().ok() && w.verified == 1 && w.possibleCopies == 1);
                CHECK(w.uncertain && w.uncertain->offset == 256 && w.uncertain->length == 32);
                CHECK(f.image.frames == 6);
            } else CHECK(w.status().ok() && w.verified == 2 && f.image.frames == 8);
        }
    }
    // CRC, TA2 high bit, ending offset, PF, reserved bit, AA and data.
    for (auto bad : {Injection{header + 2, Fault::Flip}, Injection{header + 6, Fault::Flip, 15},
                     Injection{header + 6, Fault::Flip, 16}, Injection{header + 6, Fault::Flip, 21},
                     Injection{header + 6, Fault::Flip, 22}, Injection{header + 6, Fault::Flip, 23},
                     Injection{header + 7, Fault::Flip, 255}, Injection{header + 7, Fault::Replace}}) {
        Writer f({511, 1}, false, false, 6001, part);
        f.fault(bad.event, bad.fault, bad.index);
        const auto w = f.run();
        CHECK(w.status().is(bad.fault == Fault::Replace ? Err::StaleBinding :
                            bad.event == header + 2 ? Err::Crc : Err::Protocol));
        CHECK(!w.wear() && !f.image.copyCommands && !f.image.copies && f.image.stages == 1);
    }
    for (auto pos : {finalBit, completion, second}) {
        Writer f({511, 1}, false, false, 6001, part);
        if (pos == completion) f.image.completion = 0xff;
        else f.fault(pos, pos == finalBit ? Fault::LostTrigger : Fault::Flip);
        const auto w = f.run();
        CHECK(!w.status().ok() && w.wear() == 1 && !w.verified && f.image.copies == 1);
        CHECK(w.uncertain && w.uncertain->offset == 480 && w.uncertain->length == 32);
        CHECK(f.image.frames == (pos == second ? 4u : 2u));
    }
    Writer equal({511, 1}, false, false, 6001, part);
    equal.input[0] = equal.image.bytes[511];
    const auto w = equal.run();
    CHECK(w.status().ok() && w.skipped == 1 && !w.wear() && equal.image.frames == 2 && !equal.image.stages);
}
} // namespace
