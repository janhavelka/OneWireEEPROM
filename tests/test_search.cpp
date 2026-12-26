// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/Bus.h>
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

// Synthetic ROMs in AN187 v1.1 Tables 1-3 traversal order. CRC literals
// from polynomial division by 0x131. The EA peers share the first 54 bits.
constexpr RomId ordered[]{
    {0x6a, 0x23, 0xa5, 0x69, 0xf0, 0xd3, 0x1d, 0x4e},
    {0xea, 0x23, 0xa5, 0x69, 0xf0, 0xd3, 0x1d, 0xd9},
    {0xea, 0x23, 0xa5, 0x69, 0xf0, 0xd3, 0x9d, 0x55},
    {0xea, 0x23, 0xa5, 0x69, 0xf0, 0xd3, 0x5d, 0x9f},
    {0xea, 0x23, 0xa5, 0x69, 0xf0, 0xd3, 0xdd, 0x13},
    {0xeb, 0x23, 0xa5, 0x69, 0xf0, 0xd3, 0x1d, 0xe4}
};

struct Fixture {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream};
    Wire& wire{bridge.wires[0]};
    Transport port{bridge.port(0)};
    LineEnvelope envelope{};
    Bus bus;
    SearchCursor cursor{};
    RomObservation out[7]{};

    explicit Fixture(bool fast) {
        port.callbackUs = 50000;
        if (!fast) {
            port.triplet = false;
            port.search = nullptr;
            port.maxTxBytes = 0;
            port.writeBlock = nullptr;
        }
        envelope = searchLine(port);
        port.envelope = &envelope;
        CHECK(bus.bind({port}).ok());
    }

    SearchResult scan(std::uint32_t capacity) {
        // Keep a valid deadline even in the zero-capacity refusal test.
        const auto passes = std::max(capacity, 1u);
        TransportBounds bounds{};
        CHECK(bus.estimateSearch(passes, false, bounds).ok());
        // Reset, one block or eight slots for F0, then 64 choices.
        const auto commands = passes * (port.triplet ? 66u : 201u);
        TransportBounds expected{};
        CHECK(estimate(port, {1, 0, commands}, expected).ok());
        CHECK(bounds.jobUs == expected.jobUs);
        const BusRequest request{bus.binding(), 1, {time.caller, bounds.jobUs}, bounds};
        const auto result = bus.search(request, cursor, capacity ? out : nullptr, capacity);
        CHECK(!upstream.lease && !port.master(port.context).lease);
        CHECK(result.transfer.rxBytes == 0);
        return result;
    }

    ~Fixture() { CHECK(bus.end().ok()); }
};

void enumeration(bool fast) {
    for (auto capacity : {1u, 5u, 6u}) {
        Fixture f{fast};
        for (unsigned i = 0; i < 6; ++i) f.wire.devices[5 - i] = {ordered[i], true};
        // All 00 pairs on the selected path, including prior one choices.
        constexpr std::uint64_t ea = 0x00c0000000000081ULL;
        constexpr std::uint64_t pairs[]{0x81, ea, ea, ea, ea, 1};
        constexpr unsigned pending[]{8, 56, 55, 56, 1, 0};
        constexpr unsigned family[]{8, 1, 1, 1, 1, 0};
        unsigned offset{};
        while (offset < 6) {
            const auto count = std::min(capacity, 6u - offset);
            f.out[count].rom = ordered[0];
            const auto result = f.scan(capacity);
            CHECK(result.stored == count && result.valid == count);
            CHECK(result.transfer.txBytes == count);
            for (unsigned i = 0; i < count; ++i) {
                CHECK(f.out[i].rom == ordered[offset + i]);
                CHECK(f.out[i].status.ok());
            }
            CHECK(f.out[count].rom == ordered[0]);
            offset += count;
            CHECK(f.cursor.rom == ordered[offset - 1]);
            CHECK(f.cursor.discrepancies == pairs[offset - 1]);
            CHECK(f.cursor.lastDiscrepancy == pending[offset - 1]);
            CHECK(f.cursor.lastFamilyDiscrepancy == family[offset - 1]);
            CHECK(f.cursor.lastDevice == (offset == 6));
            CHECK(result.complete == (offset == 6));
            CHECK(result.transfer.status().is(offset == 6 ? Err::Ok : Err::BufferTooSmall));
        }
    }
}

void corruptFirst(bool fast) {
    // Flip only bit 64 of the AN27 Table 1 ROM. Its zero branch comes first.
    constexpr RomId good{0x02, 0x1c, 0xb8, 1, 0, 0, 0, 0xa2};
    constexpr RomId bad{0x02, 0x1c, 0xb8, 1, 0, 0, 0, 0x22};
    for (auto capacity : {1u, 2u}) {
        Fixture f{fast};
        f.wire.devices[0] = {good, true};
        f.wire.devices[1] = {bad, true};
        const auto first = f.scan(capacity);
        CHECK(!first.complete && first.stored == capacity && first.valid == capacity - 1);
        CHECK(first.transfer.status().is(capacity == 1 ? Err::BufferTooSmall : Err::Ok));
        CHECK(f.cursor.rejected);
        CHECK(f.cursor.discrepancies == (1ULL << 63));
        CHECK(f.out[0].rom == bad && f.out[0].status.is(Err::Crc));
        if (capacity == 1) {
            CHECK(f.cursor.rom == bad && !f.cursor.lastDevice);
            CHECK(f.cursor.lastDiscrepancy == 64 && !f.cursor.lastFamilyDiscrepancy);
            const auto last = f.scan(1);
            CHECK(last.transfer.status().ok() && last.stored == 1 && last.valid == 1 && !last.complete);
        }
        CHECK(f.out[capacity - 1].rom == good && f.out[capacity - 1].status.ok());
        CHECK(f.cursor.rom == good && f.cursor.lastDevice && !f.cursor.lastDiscrepancy);
        CHECK(f.cursor.rejected);
    }
}

void zeroFamily(bool fast) {
    for (const auto& rom : {RomId{}, RomId{0, 0x23, 0xa5, 0x69, 0xf0, 0xd3, 0x1d, 0xed}}) {
        Fixture f{fast};
        CHECK(romCrcValid(rom));
        f.wire.devices[0] = {rom, true};
        const auto result = f.scan(1);
        CHECK(!result.complete && result.stored == 1 && !result.valid);
        CHECK(result.transfer.status().is(Err::LineFault));
        CHECK(f.out[0].rom == rom && f.out[0].status.is(Err::LineFault));
    }
}

void noResponders(bool fast) {
    Fixture f{fast};
    const auto zero = f.scan(0);
    CHECK(zero.transfer.status().is(Err::BufferTooSmall) && !zero.complete);
    CHECK(!zero.stored && !zero.valid && !f.bridge.trace.total);
    f.out[0].rom = ordered[1];
    const auto empty = f.scan(1);
    CHECK(empty.transfer.status().ok() && empty.complete && !empty.stored && !empty.valid);
    CHECK(f.cursor.lastDevice && !f.cursor.lastDiscrepancy);
    CHECK(f.out[0].rom == ordered[1] && !empty.transfer.txBytes);
    CHECK(f.bridge.trace.compare({Op::Acquire, Op::Select, Op::Reset, Op::Unlock}) == Difference::Match);
}

// A single unknown ROM and two copies produce the same observations.
// Check every event through unlock. F0 is issued in the ROM command
// phase only. There are no memory commands or erased-value observations.
void indistinguishable(bool fast, bool twin) {
    Fixture f{fast};
    auto& devices = f.wire.devices;
    devices[0] = {ordered[1], true};
    devices[1] = {ordered[1], twin};
    devices[0].storage = 0x37;
    devices[1].storage = 0xff;
    const auto result = f.scan(2);
    CHECK(result.transfer.status().ok() && result.transfer.txBytes == 1);
    CHECK(result.stored == 1 && result.valid == 1 && result.complete);
    CHECK(f.out[0].rom == ordered[1] && f.out[0].status.ok());
    CHECK(f.cursor.lastDevice && !f.cursor.lastDiscrepancy && !f.cursor.lastFamilyDiscrepancy);
    CHECK(!f.cursor.discrepancies);
    CHECK(devices[0].position == 64 && devices[1].position == (twin ? 64u : 0u));
    CHECK(devices[0].storage == 0x37 && devices[1].storage == 0xff);

    const auto& t = f.bridge.trace;
    CHECK(t.size == t.total && t.size == (fast ? 69u : 204u));
    CHECK(t.events[0].op == Op::Acquire && t.events[1].op == Op::Select);
    CHECK(t.events[2].op == Op::Reset && t.events[2].mode == Wire::Mode::Command);
    unsigned next = 3;
    if (fast) {
        const auto& command = t.events[next++];
        CHECK(command.op == Op::Write && command.transferred == 1 && command.data[0] == 0xf0);
    } else {
        for (unsigned i = 0; i < 8; ++i) CHECK(t.bit(next++, i >= 4) == Difference::Match);
    }
    CHECK(t.events[next - 1].mode == Wire::Mode::Search);
    constexpr char bits[] = "01010111" "11000100" "10100101" "10010110"
                            "00001111" "11001011" "10111000" "10011011";
    for (unsigned i = 0; i < 64; ++i) {
        const bool bit = bits[i] == '1';
        if (fast) {
            const auto& e = t.events[next++];
            CHECK(e.op == Op::Triplet && e.transferred == 3);
            CHECK(e.data[0] == bit && e.data[1] == !bit && e.data[2] == bit);
        } else {
            const auto& first = t.events[next++];
            const auto& second = t.events[next++];
            CHECK(first.op == Op::ReadBit && first.reply.sample == bit);
            CHECK(second.op == Op::ReadBit && second.reply.sample == !bit);
            CHECK(t.bit(next++, bit) == Difference::Match);
        }
    }
    CHECK(t.events[next - 1].mode == Wire::Mode::Selected);
    CHECK(t.events[next].op == Op::Unlock && next + 1 == t.total);
}
} // namespace

int main() {
    for (bool fast : {false, true}) {
        noResponders(fast);
        indistinguishable(fast, false);
        indistinguishable(fast, true);
        enumeration(fast);
        corruptFirst(fast);
        zeroFamily(fast);
    }
    return failures ? 1 : 0;
}
