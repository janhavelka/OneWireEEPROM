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
    bool retained{};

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
        CHECK(bus.bind({port, nullptr, 0, false, clientSelection}).ok());
    }

    BusRequest request(std::uint32_t capacity = 1, bool borrowed = false) {
        // Keep a valid deadline even in the zero-capacity refusal test.
        const auto passes = std::max(capacity, 1u);
        TransportBounds bounds{};
        CHECK(bus.estimateSearch(passes, borrowed, bounds).ok());
        // Reset, one block or eight slots for F0, then 64 choices.
        const auto commands = passes * (port.triplet ? 66u : 201u);
        TransportBounds expected{};
        TransportPlan plan{1, 0, commands};
        plan.borrowed = borrowed;
        CHECK(estimate(port, plan, expected).ok());
        CHECK(bounds.jobUs == expected.jobUs);
        return {bus.binding(), wire.owner.connection, {time.caller, bounds.jobUs}, bounds};
    }

    SearchResult scan(std::uint32_t capacity) {
        const auto result = bus.search(request(capacity), cursor, capacity ? out : nullptr, capacity);
        CHECK(!upstream.lease && bool(port.master(port.context).lease) == retained);
        CHECK(result.transfer.rxBytes == 0);
        return result;
    }

    ~Fixture() { CHECK(bus.end().is(retained ? Err::Busy : Err::Ok)); }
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
            CHECK(result.canResume == (offset < 6));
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
        CHECK(first.canResume == (capacity == 1));
        CHECK(first.transfer.status().is(capacity == 1 ? Err::BufferTooSmall : Err::Ok));
        CHECK(f.cursor.rejected);
        CHECK(f.cursor.discrepancies == (1ULL << 63));
        CHECK(f.out[0].rom == bad && f.out[0].status.is(Err::Crc));
        if (capacity == 1) {
            CHECK(f.cursor.rom == bad && !f.cursor.lastDevice);
            CHECK(f.cursor.lastDiscrepancy == 64 && !f.cursor.lastFamilyDiscrepancy);
            auto damaged = f.cursor;
            damaged.rejected = false;
            const auto before = f.bridge.trace.total;
            const auto retry = f.bus.search(f.request(), damaged, f.out, 1);
            CHECK(retry.transfer.status().is(Err::InvalidArgument) && !retry.complete);
            CHECK(f.bridge.trace.total == before);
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
    // A corrupted family byte may itself become zero. Preserve the CRC
    // failure and continue to the remaining branch on a complete pass.
    Fixture f{fast};
    auto corrupt = ordered[0];
    corrupt[0] = 0;
    f.wire.devices[0] = {corrupt, true};
    f.wire.devices[1] = {ordered[0], true};
    const auto result = f.scan(2);
    CHECK(!result.complete && result.stored == 2 && result.valid == 1);
    CHECK(f.out[0].rom == corrupt && f.out[0].status.is(Err::Crc));
    CHECK(f.out[1].rom == ordered[0] && f.cursor.lastDevice && f.cursor.rejected);
}

void noResponders(bool fast) {
    Fixture f{fast};
    const auto zero = f.scan(0);
    CHECK(zero.transfer.status().is(Err::BufferTooSmall) && !zero.complete);
    CHECK(!zero.stored && !zero.valid && !zero.canResume && !f.bridge.trace.total);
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

bool unchanged(const SearchCursor& a, const SearchCursor& b) {
    return a.binding.bus == b.binding.bus && a.binding.epoch == b.binding.epoch &&
           a.connection == b.connection && a.generation == b.generation &&
           a.speed == b.speed && a.command == b.command && a.filter == b.filter &&
           a.rom == b.rom && a.discrepancies == b.discrepancies &&
           a.lastDiscrepancy == b.lastDiscrepancy && a.lastFamilyDiscrepancy == b.lastFamilyDiscrepancy &&
           a.lastDevice == b.lastDevice && a.rejected == b.rejected;
}

void firstPage(Fixture& f) {
    f.wire.devices[0] = {ordered[0], true};
    f.wire.devices[1] = {ordered[1], true};
    const auto result = f.scan(1);
    CHECK(result.transfer.status().is(Err::BufferTooSmall) && !result.complete && result.valid == 1);
    CHECK(f.cursor.rom == ordered[0] && f.cursor.lastDiscrepancy == 8);
    f.bridge.trace.size = f.bridge.trace.total = 0;
}

void cursorScope() {
    Fixture f{true};
    firstPage(f);
    const auto saved = f.cursor;
    for (unsigned i = 0; i < 9; ++i) {
        f.cursor = saved;
        if (i == 0) f.cursor.command = 0xec;
        if (i == 1) f.cursor.filter = 0x6a;
        if (i == 2) f.cursor.speed = WireSpeed::Overdrive;
        if (i == 3) f.cursor.lastDiscrepancy = 65;
        if (i == 4) f.cursor.lastDiscrepancy = 0;
        if (i == 5) f.cursor.lastDevice = true;
        if (i == 6) f.cursor.discrepancies = 0;
        if (i == 7) f.cursor.binding = {};
        if (i == 8) f.cursor.lastFamilyDiscrepancy = 1;
        const auto before = f.cursor;
        const auto result = f.scan(1);
        CHECK(result.transfer.status().is(Err::InvalidArgument) && !result.complete && !result.stored);
        CHECK(unchanged(f.cursor, before) && !f.bridge.trace.total);
    }

    Fixture other{true};
    other.cursor = saved;
    CHECK(other.scan(1).transfer.status().is(Err::StaleBinding));
    CHECK(!other.bridge.trace.total && unchanged(other.cursor, saved));
    f.cursor = saved;
    ++f.cursor.generation;
    CHECK(f.scan(1).transfer.status().is(Err::StaleBinding));
    CHECK(f.bridge.trace.compare({Op::Acquire, Op::Select, Op::Unlock}) == Difference::Match);
    f.cursor = saved;
    ++f.wire.owner.connection;
    CHECK(f.scan(1).transfer.status().is(Err::StaleBinding));
    --f.wire.owner.connection;
    CHECK(f.bus.bind({f.port, nullptr, 0, false, clientSelection}).ok());
    CHECK(f.scan(1).transfer.status().is(Err::StaleBinding));
    CHECK(f.bridge.trace.total == 3 && unchanged(f.cursor, saved));

    // Both 1 and 8 are real forks. Taking 1 too soon skips the EA family.
    Fixture forks{true};
    forks.wire.devices[2] = {ordered[5], true};
    firstPage(forks);
    CHECK(forks.cursor.discrepancies == 0x81);
    forks.cursor.lastDiscrepancy = forks.cursor.lastFamilyDiscrepancy = 1;
    const auto damaged = forks.cursor;
    const auto result = forks.scan(2);
    CHECK(result.transfer.status().is(Err::InvalidArgument) && !result.complete && !result.stored);
    CHECK(unchanged(forks.cursor, damaged) && !forks.bridge.trace.total);
}

void topology(bool fast) {
    for (unsigned i = 0; i < 5; ++i) {
        Fixture f{fast};
        firstPage(f);
        const auto before = f.cursor;
        auto& devices = f.wire.devices;
        if (!i) devices[0].present = devices[1].present = false;
        if (i == 1) devices[1].present = false; // Would return the first ROM twice.
        if (i == 2) devices[0].present = false; // Correct direction, missing split.
        if (i == 3) devices[1].rom = ordered[5]; // Different family split at bit 1.
        if (i == 4) devices[2] = {ordered[5], true}; // Newly visible earlier split.
        const auto result = f.scan(1);
        CHECK(result.transfer.status().is(i ? Err::StaleBinding : Err::NoDevice));
        CHECK(!result.complete && !result.stored && !result.valid && unchanged(f.cursor, before));
        const auto& t = f.bridge.trace;
        const auto choices = i >= 3 ? 1u : 8u;
        CHECK(t.total == (i ? (fast ? 5 + choices : 12 + 3 * choices) : 4u));
        CHECK(t.events[t.size - 1].op == Op::Unlock);
    }

    Fixture f{fast};
    f.wire.devices[0] = {ordered[0], true};
    auto& t = f.bridge.trace;
    const auto first = fast ? 4u : 11u;
    f.bridge.faults[0] = {first, Fault::Remove, 0};
    const auto vanished = f.scan(2);
    CHECK(vanished.transfer.status().is(Err::NoDevice) && !vanished.complete);
    CHECK(!vanished.valid && !vanished.stored && unchanged(f.cursor, {}));
    CHECK(vanished.transfer.txBytes == 1 && t.events[t.size - 1].op == Op::Unlock);
    if (fast) {
        const auto& triplet = t.events[first];
        CHECK(triplet.transferred == 3 && triplet.data[0] && triplet.data[1] && triplet.data[2]);
        CHECK(t.total == first + 2);
    } else {
        CHECK(t.events[first].reply.sample == true && t.events[first + 1].reply.sample == true);
        CHECK(t.total == first + 3); // No direction write after 11.
    }
}

void lowSamples(bool fast) {
    for (bool resume : {false, true}) {
        Fixture f{fast};
        f.wire.devices[0] = {ordered[0], true};
        f.wire.devices[1] = {ordered[5], true};
        const auto request = f.request(3);
        if (resume) {
            const auto first = f.bus.search(request, f.cursor, f.out, 1);
            CHECK(first.valid == 1 && first.canResume && f.cursor.lastDiscrepancy == 1);
        }
        // Every pair is 00, so the pending one at bit 1 is echoed on resume.
        const auto before = f.cursor;
        const RomId echoed{static_cast<std::uint8_t>(resume)};
        f.wire.samplesLow = true;
        const auto result = f.bus.search(request, f.cursor, f.out, 2);
        CHECK(result.transfer.status().is(Err::LineFault) && !result.complete && !result.canResume);
        CHECK(result.transfer.txBytes == 1 && result.stored == 1 && !result.valid);
        CHECK(f.out[0].rom == echoed && f.out[0].status.is(Err::LineFault));
        CHECK(unchanged(f.cursor, before));
    }
}

void interrupted(bool fast) {
    const auto first = fast ? 4u : 11u;
    // Cancel at every callback boundary including the last direction.
    const auto last = first + (fast ? 64u : 192u) - 1;
    for (unsigned stop = 2; stop <= last; ++stop) {
        Fixture f{fast};
        f.wire.devices[0] = {ordered[0], true};
        f.bridge.faults[0] = {stop, Fault::Cancel};
        const auto result = f.scan(2);
        CHECK(result.transfer.status().is(Err::Cancelled) && !result.complete);
        CHECK(!result.stored && !result.valid && unchanged(f.cursor, {}));
        CHECK(f.bridge.trace.total == stop + 2 && f.bridge.trace.events[stop + 1].op == Op::Unlock);
    }
}

void bridgeFailures() {
    for (const auto fault : {Fault::StaleTriplet, Fault::WrongDirection, Fault::WrongChannel,
                             Fault::Replace, Fault::StuckBusy, Fault::Interrupted}) {
        Fixture f{true};
        firstPage(f);
        const auto saved = f.cursor;
        f.retained = fault == Fault::StuckBusy;
        f.bridge.faults[0] = {5, fault};
        const auto result = f.scan(2);
        const auto expected = f.retained ? Err::Timeout : fault == Fault::Interrupted ? Err::Transport :
            fault == Fault::WrongChannel || fault == Fault::Replace ? Err::StaleBinding : Err::Protocol;
        CHECK(result.transfer.status().is(expected) && !result.complete && !result.stored);
        CHECK(unchanged(f.cursor, saved) && result.transfer.txBytes == 1);
        const auto& t = f.bridge.trace;
        const auto& e = t.events[5];
        CHECK(e.op == Op::Triplet && e.transferred == 3 && e.data[2] == 1);
        if (f.retained) {
            CHECK(t.total == 6 && e.pollCount == 4 && e.polls[3].busy && e.polls[3].dir);
            CHECK(e.polls[3].secondUpdated && !e.reply.bits && result.transfer.cleanup &&
                  !result.transfer.cleanup->ok());
        } else {
            CHECK(t.total == 7 && t.events[6].op == Op::Unlock);
        }
    }
}

void boundsAndOwnership(bool fast) {
    Fixture f{fast};
    f.wire.devices[0] = {ordered[0], true};
    f.wire.devices[1] = {ordered[1], true};
    TransportBounds bounds{};
    CHECK(f.bus.estimateSearch(0, false, bounds).is(Err::BufferTooSmall));
    CHECK(f.bus.estimateSearch(SIZE_MAX, false, bounds).is(Err::OutOfRange));
    CHECK(f.bus.estimateSearch(1000, false, bounds).is(Err::Timeout) && !bounds.jobUs);
    auto req = f.request(2);
    CHECK(f.bus.search(req, f.cursor, nullptr, 2).transfer.status().is(Err::InvalidArgument));
    CHECK(f.bus.search(req, f.cursor, f.out, SIZE_MAX).transfer.status().is(Err::OutOfRange));
    --req.deadline.budgetUs;
    CHECK(f.bus.search(req, f.cursor, f.out, 2).transfer.status().is(Err::Timeout));
    req = f.request(2);
    --req.limits.wire.totalUs;
    CHECK(f.bus.search(req, f.cursor, f.out, 2).transfer.status().is(Err::Timeout));
    CHECK(!f.bridge.trace.total && unchanged(f.cursor, {}));

    // Two passes over clock wrap with no nested acquire or release.
    const char key{};
    auto& port = f.port;
    const Dispatch d{port.line, &key, ProtocolPhase::Select, 50, 10};
    CHECK(port.acquire(port.context, d).status.ok());
    CHECK(port.select(port.context, d).status.ok());
    f.time.caller = UINT32_MAX - 100;
    req = f.request(2, true);
    req.lease = BorrowedLease{&key, req.binding, 1, 1, req.deadline};
    const auto first = f.bus.search(req, f.cursor, f.out, 1);
    CHECK(first.canResume && !first.complete && first.valid == 1 && !first.transfer.cleanup);
    CHECK(first.transfer.status().is(Err::BufferTooSmall) && f.time.caller < req.deadline.startUs);
    const auto second = f.bus.search(req, f.cursor, f.out + 1, 1);
    CHECK(second.complete && !second.canResume && second.valid == 1 && second.transfer.status().ok());
    CHECK(!second.transfer.cleanup && f.out[0].rom == ordered[0] && f.out[1].rom == ordered[1]);
    CHECK(f.bridge.trace.total == 2 + (fast ? 132u : 402u));
    CHECK(port.master(port.context).lease == &key && !f.upstream.lease);
    const Dispatch release{port.line, &key, ProtocolPhase::Cleanup, 5, 5};
    CHECK(port.unlock(port.context, release).status.ok());
    const auto total = f.bridge.trace.total;
    CHECK(f.scan(1).transfer.status().is(Err::InvalidArgument));
    CHECK(f.bridge.trace.total == total);
}

void failedPage() {
    for (auto fault : {Fault::Replace, Fault::StaleTriplet, Fault::Fail}) {
        Fixture f{true};
        f.wire.devices[0] = {ordered[0], true};
        f.wire.devices[1] = {ordered[1], true};
        // Reset of pass two, its last choice, or the final unlock.
        const auto stop = fault == Fault::Replace ? 68u : fault == Fault::StaleTriplet ? 133u : 134u;
        f.bridge.faults[0] = {stop, fault};
        f.retained = fault == Fault::Fail;
        const auto page = f.scan(2);
        CHECK(!page.transfer.status().ok() && !page.complete && !page.canResume);
        CHECK(page.stored == (f.retained ? 2u : 1u) && page.valid == page.stored);
        CHECK(page.transfer.txBytes == (fault == Fault::Replace ? 1u : 2u));
        CHECK(f.out[0].rom == ordered[0] && f.cursor.rom == ordered[0] && f.cursor.lastDiscrepancy == 8);
        CHECK(f.bridge.trace.total == stop + 2 && page.transfer.cleanup);
        CHECK(page.transfer.primary.ok() == f.retained && page.transfer.cleanup &&
              page.transfer.cleanup->ok() != f.retained);
    }
}

void backendFull() {
    // Same Err as a full observation page. The second branch was emitted.
    for (auto event : {70u, 77u}) {
        Fixture f{true};
        f.wire.devices[0] = {ordered[0], true};
        f.wire.devices[1] = {ordered[1], true};
        f.bridge.faults[0] = {event, Fault::BackendFull};
        const auto page = f.scan(2);
        CHECK(page.transfer.status().is(Err::BufferTooSmall) && page.transfer.primary.detail == -17);
        CHECK(page.transfer.phase == ProtocolPhase::Select && page.transfer.cleanup && page.transfer.cleanup->ok());
        CHECK(page.stored == 1 && page.valid == 1 && !page.complete && !page.canResume);
        CHECK(f.cursor.rom == ordered[0] && f.cursor.lastDiscrepancy == 8);
        CHECK(f.bridge.trace.events[event].transferred == 3 && f.bridge.trace.total == event + 2);
    }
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
        topology(fast);
        lowSamples(fast);
        interrupted(fast);
        boundsAndOwnership(fast);
    }
    cursorScope();
    bridgeFailures();
    failedPage();
    backendFull();
    return failures ? 1 : 0;
}
