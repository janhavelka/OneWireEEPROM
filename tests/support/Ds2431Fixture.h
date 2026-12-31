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

using Row = std::array<std::uint8_t, 8>;
constexpr RomId target{0x2d, 1, 2, 3, 4, 5, 6, 0x57};
constexpr Region data{RegionKind::Ordinary, {0, 128}};
constexpr Region controls{RegionKind::Control, {128, 8}};
constexpr Row open{0xff, 0xff, 0xff, 0xff, 0xff, 0x55, 0x12, 0x34};
constexpr Row original{0, 1, 2, 3, 4, 5, 6, 7};
constexpr auto a1 = ProfileId::Ds2431A1;
constexpr auto a2 = ProfileId::Ds2431A2Plus;

// Rev 16 pp. 11, 21-22 and stage 3 vector D. The two crossing
// literals and the FFh vector are from the stage 18 trace suite.
constexpr CopyReply edit{{{0x49, 0x49}, {32, 0, 7, 0, 1, 2, 3, 4, 5, 6, 0xa5, 0x6e, 0x1e}},
                         {0, 1, 2, 3, 4, 5, 6, 0xa5}};
constexpr CopyReply left{{{0x88, 0x4c}, {24, 0, 7, 0, 1, 2, 3, 4, 5, 6, 0x9a, 0xfb, 0x6e}},
                         {0, 1, 2, 3, 4, 5, 6, 0x9a}};
constexpr CopyReply right{{{0x8f, 0x6b}, {32, 0, 7, 0x6b, 1, 2, 3, 4, 5, 6, 7, 0xa8, 0x3c}},
                          {0x6b, 1, 2, 3, 4, 5, 6, 7}};
constexpr CopyReply ff{{{0x8e, 0x6f}, {0, 0, 7, 255, 255, 255, 255, 255, 255, 255, 255, 3, 0x92}},
                       {255, 255, 255, 255, 255, 255, 255, 255}};

// Fast transport. One bracketed acquisition, then one changed row's
// events relative to its first targeted search. No production estimates.
constexpr std::size_t acquisition = 66 + 2 + 2 + 66;
constexpr std::size_t copyHeader = 77 + 2;
constexpr std::size_t bits = copyHeader + 1;
constexpr std::size_t arm = bits + 7, finalBit = arm + 1, release = finalBit + 1;
constexpr std::size_t completion = release + 1;
constexpr std::size_t first = completion + 1 + 66 + 2 + 1, second = first + acquisition;
constexpr std::size_t next = completion + 1 + 2 * acquisition;

struct Fixture {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream, Power::ExternalCutoff};
    Wire& wire{bridge.wires[0]};
    Trace& trace{bridge.trace};
    Transport port{bridge.port(0)};
    CopyCircuit circuit{syntheticCircuit(port.line)};
    LineEnvelope line{};
    ClaimSlot slot;
    Bus bus;
    Driver driver;
    ReadImage image{};
    CopyScript script{};
    MemoryRequest request{};
    MemoryGrant grant{};
    ControlCheck history{};
    std::array<std::uint8_t, 128> input{}, expected{};
    std::array<std::uint8_t, 157> scratch{};
    std::array<UnitResult, 16> records{};
    MemoryStorage storage{input.data(), input.size(), scratch.data(), scratch.size(),
                          records.data(), records.size()};
    char key{};

    explicit Fixture(ProfileId id = a2, bool loan = false, bool slots = false,
                     std::uint32_t capacity = 12507, std::uint32_t floorMv = 2800,
                     std::uint32_t releaseUs = 12514) {
        circuit.edge = {500, 1000};
        circuit.timerErrorUs = 1;
        circuit.releaseUs = releaseUs;
        circuit.armUs = 100;
        circuit.sourceUa = 3000;
        circuit.peerUa = 800;
        circuit.switchMilliOhm = 150;
        line = copyLine(circuit, false, 1000, 5001);
        port.envelope = &line;
        port.circuit = &circuit;
        port.supply = CopySupply{3000, floorMv, 5250, 5, capacity};
        port.callbackUs = 50000;
        if (slots) {
            port.maxTxBytes = port.maxRxBytes = 0;
            port.writeBlock = nullptr;
            port.readBlock = nullptr;
            port.triplet = false;
            port.search = nullptr;
        }
        image.controls = open;
        for (std::size_t i = 0; i < image.bytes.size(); ++i) image.bytes[i] = original[i % 8];
        wire.devices[0] = {target, true};
        wire.devices[0].image = &image;
        wire.devices[0].script = &script;
        wire.devices[1] = {{0x23, 1, 2, 3, 4, 5, 6, 0x28}, true};
        wire.owner.exclusiveRom = target;
        CHECK(bus.bind({port, &slot, 1, false, clientSelection}).ok());
        const Config config{target, {id, 19}, {7, id, floorMv, 5250, -40, 85}, true, 3, clientSelection};
        TransportBounds init{};
        CHECK(bus.estimateSearch(1, false, init).ok());
        CHECK(driver.begin(bus, config, {bus.binding(), 1, {time.caller, init.jobUs}, init}).status().ok());
        const MemorySource source{bus.binding(), port.line, 1, target, config.identity, config.window, 27};
        request = {source, MemoryOp::Edit, data, {39, 1}, loan};
        grant = {source, MemoryOp::Edit, data, controls, 16};
        history = {source, driver.getSettings().generation, open, {0, 128}};
        if (loan) {
            const Dispatch take{port.line, &key, ProtocolPhase::Select, 50, 10};
            CHECK(checkControlReply(port.acquire(port.context, take), take.phase).ok());
            CHECK(checkControlReply(port.select(port.context, take), take.phase).ok());
        }
        trace.size = trace.total = 0;
        time.caller = UINT32_MAX - 100;
        input[0] = 0xa5;
        script.replies[0] = edit;
        watch(1);
    }

    void watch(std::size_t rows) {
        trace.skip = (request.borrowed ? 0u : 2u) + 2 * (1 + rows) * acquisition;
    }

    void crossing() {
        request.span = {31, 2};
        input[0] = 0x9a;
        input[1] = 0x6b;
        script.replies[0] = left;
        script.replies[1] = right;
        watch(2);
    }

    void separatedCopies() {
        request.span = {0, 33};
        input = image.bytes;
        std::fill_n(input.begin(), 8, 0xff);
        input[31] = 0x9a;
        input[32] = 0x6b;
        script.replies[0] = ff;
        script.replies[1] = left;
        script.replies[2] = right;
        watch(5);
    }

    BusRequest job() const {
        MemoryPlan plan{};
        CHECK(planMemory(request, plan).ok());
        BusRequest result{bus.binding(), 1, {time.caller, plan.bounds.jobUs}, plan.bounds};
        if (request.borrowed) result.lease = BorrowedLease{&key, result.binding, 1, 1, result.deadline};
        return result;
    }

    WriteResult run() { return driver.write(job(), request, grant, history, storage); }

    void fault(std::size_t offset, Fault what, std::size_t index = 0) {
        bridge.faults[0] = {trace.skip + offset, what, index};
    }

    ~Fixture() {
        CHECK(!upstream.lease && !bridge.powered() && !bridge.armed());
        const auto state = port.master(port.context);
        if (state.assist == Assist::Uncertain) {
            CHECK(state.lease && !bus.end().ok());
        } else {
            if (request.borrowed) {
                CHECK(state.lease == &key);
                const Dispatch drop{port.line, &key, ProtocolPhase::Cleanup, 5, 5};
                CHECK(checkControlReply(port.unlock(port.context, drop), drop.phase).ok());
            } else CHECK(!state.lease);
            CHECK(driver.end().ok() && bus.end().ok());
        }
    }
};

} // namespace
