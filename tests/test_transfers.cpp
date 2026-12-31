// SPDX-License-Identifier: MIT
#include "FakeBus.h"
#include "TestSession.h"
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

// Read ROM with the single AN27 Table 1 responder. The separate transmit
// fixture uses the DS2431 Match ROM example from first-profile-evidence.md.
constexpr std::uint8_t readRom = 0x33;
constexpr RomId published{0x02, 0x1c, 0xb8, 0x01, 0, 0, 0, 0xa2};
constexpr std::uint8_t match[]{0x55, 0x2d, 1, 2, 3, 4, 5, 6, 0x57};
constexpr char readBits[] = "01000000" "00111000" "00011101" "10000000"
                            "00000000" "00000000" "00000000" "01000101";
constexpr char matchBits[] = "10101010" "10110100" "10000000" "01000000" "11000000"
                             "00100000" "10100000" "01100000" "11101010";

struct Fixture {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream};
    Trace& trace{bridge.trace};
    Transport port{bridge.port(0)};
    LineEnvelope envelope{};
    Bus bus;
    BusTest session;
    Deadline deadline{};
    std::uint8_t buffer[10]{};

    Fixture(std::size_t tx, std::size_t rx, std::uint32_t commands) {
        bridge.wires[0].devices[0] = {published, true};
        port.callbackUs = 50000;
        port.maxTxBytes = tx;
        port.maxRxBytes = rx;
        if (!tx) port.writeBlock = nullptr;
        if (!rx) port.readBlock = nullptr;
        envelope = testLine(port);
        port.envelope = &envelope;
        CHECK(bus.bind({port, nullptr, 0, false, clientSelection}).ok());
        const TransportPlan plan{1, 0, commands};
        TransportBounds bounds{};
        CHECK(estimate(port, plan, bounds).ok());
        deadline = {time.caller, bounds.jobUs};
        CHECK(session.openSession(bus, {bus.binding(), 1, deadline, bounds}, plan).ok());
        bool present{};
        CHECK(session.resetLine(present).ok() && present);
        CHECK(trace.compare({Op::Acquire, Op::Select, Op::Reset}) == Difference::Match);
        buffer[0] = 0x96;
        buffer[9] = 0x4b;
    }

    void requestRom() { CHECK(session.transferBlock(&readRom, nullptr, 1).ok()); }
    Status transfer(bool read) {
        return read ? session.transferBlock(nullptr, buffer + 1, published.size())
                    : session.transferBlock(match, nullptr, sizeof match);
    }
    Transfer finish(std::size_t unlock) {
        const auto result = session.finishSession();
        CHECK(trace.total == unlock + 1 && trace.size == trace.total);
        CHECK(trace.events[unlock].op == Op::Unlock && result.cleanup && result.cleanup->ok());
        CHECK(!upstream.lease && !port.master(port.context).lease && bus.end().ok());
        CHECK(buffer[0] == 0x96 && buffer[9] == 0x4b);
        return result;
    }
};

void wireOrder(bool read) {
    const unsigned size = read ? 8u : 9u;
    for (auto limit : {0u, size - 1, size}) {
        const bool block = limit == size;
        const unsigned prefix = !read ? 0u : limit ? 1u : 8u;
        const unsigned calls = block ? 1u : 8 * size;
        Fixture f{limit, limit, 1 + prefix + calls};
        if (read) {
            f.requestRom();
            if (limit) {
                CHECK(f.trace.events[3].op == Op::Write && f.trace.events[3].data[0] == 0x33);
            } else {
                for (unsigned i = 0; i < 8; ++i)
                    CHECK(f.trace.bit(3 + i, "11001100"[i] == '1') == Difference::Match);
            }
        }
        CHECK(f.transfer(read).ok());
        const auto first = 3 + prefix;
        const auto result = f.finish(first + calls);
        CHECK(result.status().ok() && !result.index);
        CHECK(result.txBytes == (read ? 1u : 9u) && result.rxBytes == (read ? 8u : 0u));
        if (read) CHECK(std::equal(published.begin(), published.end(), f.buffer + 1));
        if (block) {
            const auto& e = f.trace.events[first];
            CHECK(e.op == (read ? Op::Read : Op::Write) && e.requested == size && e.transferred == size);
            CHECK(std::equal(e.data.begin(), e.data.begin() + size, read ? published.data() : match));
        } else {
            const auto bits = read ? readBits : matchBits;
            for (unsigned i = 0; i < calls; ++i) {
                const auto& e = f.trace.events[first + i];
                CHECK(e.op == (read ? Op::ReadBit : Op::WriteBit) && e.transferred == 1);
                CHECK(e.data[0] == (bits[i] == '1'));
            }
        }
    }
}

void prefixFaults(bool read) {
    const auto size = read ? published.size() : sizeof match;
    // Keep room for a retry so a depleted command budget cannot hide a replay.
    for (bool block : {false, true}) {
        for (std::size_t i = 0; i < (block ? size : 8 * size); ++i) {
            Fixture f{read || block ? 9u : 0u, block ? 8u : 0u, 150};
            if (read) f.requestRom();
            const auto event = f.trace.total + (block ? 0 : i);
            f.bridge.faults[0] = {event, block ? Fault::Partial : Fault::Fail, block ? i : 0};
            // Discard the whole destination on error, even with a nonzero count.
            CHECK(f.transfer(read).is(Err::Transport));
            const auto& failed = f.trace.events[event];
            CHECK(failed.transferred == (block ? i : 0));
            CHECK(!f.transfer(read).ok());
            const auto result = f.finish(event + 1);
            const auto bytes = block ? i : i / 8;
            CHECK(result.primary.is(Err::Transport) && result.primary.detail == -7);
            CHECK(result.phase == (read ? ProtocolPhase::Read : ProtocolPhase::Stage));
            CHECK(result.index == bytes && result.txBytes == (read ? 1 : bytes));
            CHECK(result.rxBytes == (read ? bytes : 0));
        }
    }
}

void terminalEvidence(bool read) {
    for (auto fault : {Fault::Interrupted, Fault::LostRelease}) {
        Fixture f{9, 8, 100};
        if (read) f.requestRom();
        const auto event = f.trace.total;
        f.bridge.faults[0] = {event, fault, 2};
        CHECK(f.transfer(read).is(Err::Transport));
        const auto result = f.session.finishSession();
        CHECK(f.trace.events[event].transferred == 2 && result.index == 2);
        CHECK(result.txBytes == (read ? 1u : 2u) && result.rxBytes == (read ? 2u : 0u));
        CHECK(result.cleanup && result.cleanup->ok() == (fault == Fault::Interrupted));
        CHECK(f.trace.total == event + 2);
    }
    for (auto fault : {Fault::Excess, Fault::Cancel}) {
        Fixture f{9, 8, 100};
        if (read) f.requestRom();
        const auto event = f.trace.total;
        f.bridge.faults[0] = {event, fault};
        const auto error = fault == Fault::Excess ? Err::Protocol : Err::Cancelled;
        CHECK(f.transfer(read).is(error));
        CHECK(!f.transfer(read).ok());
        const auto result = f.finish(event + 1);
        const auto count = (read ? 8u : 9u) + (fault == Fault::Excess ? 1u : 0u);
        CHECK(result.primary.is(error) && result.txBytes == (read ? 1u : count));
        CHECK(result.rxBytes == (read ? count : 0u));
        CHECK(f.trace.events[event].transferred == (read ? 8u : 9u));
    }
    // Owner cancellation observed immediately after bit 8 cannot erase
    // a completed byte, nor allow the next slot.
    Fixture f{read ? 1u : 0u, 0, 100};
    if (read) f.requestRom();
    const auto event = f.trace.total + 7;
    f.bridge.faults[0] = {event, Fault::Cancel};
    CHECK(f.transfer(read).is(Err::Cancelled));
    const auto result = f.finish(event + 1);
    CHECK(result.primary.is(Err::Cancelled) && result.txBytes == 1);
    CHECK(result.rxBytes == (read ? 1u : 0u));
}

void admission() {
    for (unsigned limit : {0u, 1u}) {
        const auto calls = limit ? 1u : 8u;
        for (bool late : {false, true}) {
            Fixture f{limit, limit, late ? 1 + calls : calls};
            if (late) {
                // One tick short of the entire byte plus cleanup.
                const auto left = remaining(f.deadline, f.time.caller);
                f.time.advance(left - (calls + 1) * f.port.callbackUs + 1);
            }
            const auto error = late ? Err::Timeout : Err::InvalidArgument;
            CHECK(f.session.transferBlock(&readRom, nullptr, 1).is(error));
            const auto result = f.finish(3);
            CHECK(result.primary.is(error) && !result.txBytes);
        }
    }
    struct Input {
        const std::uint8_t* tx;
        std::uint8_t* rx;
        std::size_t length;
    };
    std::uint8_t byte{};
    const Input invalid[]{{nullptr, nullptr, 1}, {match, &byte, 1},
                          {match, nullptr, 0}, {match, nullptr, SIZE_MAX}};
    for (auto input : invalid) {
        Fixture f{0, 0, 100};
        CHECK(!f.session.transferBlock(input.tx, input.rx, input.length).ok());
        const auto result = f.finish(3);
        CHECK(!result.status().ok() && !result.txBytes && !result.rxBytes);
    }
}
} // namespace

int main() {
    for (bool read : {false, true}) {
        wireOrder(read);
        prefixFaults(read);
        terminalEvidence(read);
    }
    admission();
    return failures ? 1 : 0;
}
