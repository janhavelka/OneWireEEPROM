// SPDX-License-Identifier: MIT
#pragma once
#include <OneWireEEPROM/OneWireEEPROM.h>
#include "FakeBus.h"
#include "TestLine.h"

#include <algorithm>
#include <array>
#include <cstdio>

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::test;

int failures{};
#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); ++failures; \
} } while (false)

using Page = std::array<std::uint8_t, 32>;
using Fields = std::array<std::uint8_t, 3>;
constexpr RomId target{0x23, 1, 2, 3, 4, 5, 6, 0x28};
constexpr Region memory{RegionKind::Ordinary, {0, 512}};
constexpr auto id = ProfileId::Ds24b33;
constexpr std::size_t search = 66;
constexpr std::size_t match = 2;
constexpr std::size_t acquisition = 2 * search + match + 2;
constexpr std::size_t secondPreimage = 2 + acquisition + search + match + 1;
constexpr std::size_t writeHeader = 2 + 2 * acquisition + search + match;
constexpr std::size_t readFields = writeHeader + 3 + match + 1;

// Source-derived literal fixture, independent of the driver's CRC and range helpers.
inline void send(Wire& wire, std::uint8_t byte) {
    for (unsigned bit = 0; bit < 8; ++bit) wire.slot((byte & (1u << bit)) != 0);
}

inline std::uint8_t receive(Wire& wire) {
    unsigned byte = 0;
    for (unsigned bit = 0; bit < 8; ++bit)
        if (wire.slot(true)) byte |= 1u << bit;
    return static_cast<std::uint8_t>(byte);
}

inline void matchTarget(Wire& wire) {
    CHECK(wire.reset());
    send(wire, 0x55);
    for (const auto byte : target) send(wire, byte);
}

// Distinct pages expose a preimage taken at the wrong address. Page 1
// retains the literal 00..1F vector from stage 3.
std::uint8_t original(std::size_t address) {
    return static_cast<std::uint8_t>((address % 32) ^ (address / 32) ^ 1u);
}

struct PageLine {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream, Power::Continuous};
    Wire& wire{bridge.wires[0]};
    Trace& trace{bridge.trace};
    Transport port{bridge.port(0)};
    CopyCircuit circuit{syntheticCircuit(port.line)};
    LineEnvelope line{};
    // Independent synthetic bound per DS2433 position, plus the 2Dh peer.
    LinePart parts[2]{{ProfileId::Ds2433, 1, 8}, {ProfileId::Ds2431A2Plus, 1}};
    LinePopulation population{parts, 2, 2800, 5250, -40, 85, 2500, 300, 0, 0, true, true, true};
    ClaimSlot slot;
    Bus bus;
    Ds24b33Image image{};
    MemoryRequest request{};
    MemoryGrant grant{};
    std::array<std::uint8_t, 512> input{};

    explicit PageLine(Range span = {0x27, 1}, bool receiveSlots = false,
                      std::uint32_t capacity = 5001, ProfileId part = id) {
        circuit.switched = false;
        circuit.sourceUa = 2500;
        circuit.peerUa = 400;
        circuit.sourceMinMv = 3600;
        circuit.sourceMaxMv = 5250;
        circuit.edge = {500, 1000};
        circuit.releaseUs = part == ProfileId::Ds24b33A ? 6006u : 5006u;
        image.ds2433 = part == ProfileId::Ds2433;
        line = copyLine(circuit, true, 1000, image.ds2433 ? 6000 : 5000);
        if (image.ds2433) {
            line.population = &population;
            const auto* profile = resolveProfile({part, 19}, target);
            if (profile && profile->sinkMa == 4) { // At most 4 mA from 5.25 V at 400 mV low.
                population.pullupOhm = 1213;
                circuit.pullupMilliOhm = 1213000;
            }
            ++circuit.releaseUs; // DS2431 peer requires extended recovery.
        }
        port.envelope = &line;
        port.circuit = &circuit;
        port.supply = CopySupply{2500, 2800, 5250, 0, capacity};
        port.callbackUs = 50000;
        if (receiveSlots) {
            port.maxRxBytes = 0;
            port.readBlock = nullptr;
        }
        for (std::size_t i = 0; i < image.bytes.size(); ++i) {
            image.bytes[i] = original(i);
            input[i] = static_cast<std::uint8_t>(0xa5u ^ i ^ (i >> 8));
        }
        wire.devices[0] = {target, true};
        wire.devices[0].ds24b33 = &image;
        wire.devices[1] = {{0x2d, 1, 2, 3, 4, 5, 6, 0x57}, true};
        wire.owner.exclusiveRom = target;
        CHECK(bus.bind({port, &slot, 1, false, clientSelection}).ok());
        const MemorySource source{bus.binding(), port.line, 1, target, {part, 19},
                                  {7, part, 2800, 5250, -40, 85}, 27};
        request = {source, MemoryOp::Edit, memory, span};
        grant = {source, MemoryOp::Edit, memory, {}, 16};
    }
};

// Indices relative to the fresh search for Write Scratchpad. Each
// acquisition includes two independent 64-triplet search passes.
constexpr auto header = search + match;
constexpr auto copy = header + 8 + match;
constexpr auto bits = copy + 1;
constexpr auto arm = bits + 7, finalBit = arm + 1, release = finalBit + 1;
constexpr auto completion = release + 1;
constexpr auto first = completion + 1 + search + match + 1;
constexpr auto second = first + acquisition;
constexpr auto next = completion + 1 + 2 * acquisition;

struct Writer : PageLine {
    Driver driver;
    std::array<std::uint8_t, 581> scratch{};
    std::array<UnitResult, 16> records{};
    MemoryStorage storage{input.data(), input.size(), scratch.data(), scratch.size(),
                          records.data(), records.size()};
    char key{};

    explicit Writer(Range span = {39, 1}, bool loan = false, bool slots = false,
                    std::uint32_t capacity = 5001, ProfileId part = id) : PageLine(span, slots, capacity, part) {
        const auto& s = request.source;
        const Config config{target, s.identity, s.window, true, 3, clientSelection};
        TransportBounds init{};
        CHECK(bus.estimateSearch(1, false, init).ok());
        CHECK(driver.begin(bus, config, {s.binding, 1, {time.caller, init.jobUs}, init}).status().ok());
        if (loan) borrow();
        watch();
    }

    void borrow() {
        const Dispatch take{port.line, &key, ProtocolPhase::Select, 50, 10};
        CHECK(checkControlReply(port.acquire(port.context, take), take.phase).ok());
        CHECK(checkControlReply(port.select(port.context, take), take.phase).ok());
        request.borrowed = true;
    }

    void watch(std::size_t pages = 1, std::size_t changed = 0) {
        trace.size = trace.total = 0;
        trace.skip = (request.borrowed ? 0u : 2u) + 2 * acquisition * pages + next * changed;
        for (auto& fault : bridge.faults) fault = {};
    }

    BusRequest job() const {
        MemoryPlan plan{};
        CHECK(planMemory(request, plan).ok());
        BusRequest result{bus.binding(), 1, {time.caller, plan.bounds.jobUs}, plan.bounds};
        if (request.borrowed) result.lease = BorrowedLease{&key, result.binding, 1, 1, result.deadline};
        return result;
    }

    WriteResult run() { return driver.write(job(), request, grant, storage); }

    void fault(std::size_t offset, Fault what, std::size_t index = 0) {
        bridge.faults[0] = {trace.skip + offset, what, index};
    }

    ~Writer() {
        CHECK(!upstream.lease && !bridge.powered() && !bridge.armed());
        const auto state = port.master(port.context);
        if (state.assist == Assist::Uncertain) {
            CHECK(state.lease && !bus.end().ok());
            return;
        }
        if (request.borrowed) {
            CHECK(state.lease == &key);
            const Dispatch drop{port.line, &key, ProtocolPhase::Cleanup, 5, 5};
            CHECK(checkControlReply(port.unlock(port.context, drop), drop.phase).ok());
        } else CHECK(!state.lease);
        CHECK(driver.end().ok() && bus.end().ok());
    }
};
} // namespace
