// SPDX-License-Identifier: MIT
#pragma once
#include <OneWireEEPROM/OneWireEEPROM.h>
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

// TI Tables 6-1 and 6-2, independent of the registry. The last A5
// vectors use data 00..1F, low TA byte first, CRC complemented.
struct Part {
    ProfileId id;
    bool enabled;
    RomId rom;
    unsigned size, blocks, width, controls, lock, lastCrc;
};
constexpr Part parts[]{
    {ProfileId::Tmf0008, ONEWIRE_EEPROM_PROFILE_TMF0008, {0x23,1,2,3,4,5,6,0x28},
     960, 8, 128, 0x3c0, 0x3ce, 0x8fa2},
    {ProfileId::Tmf0020, ONEWIRE_EEPROM_PROFILE_TMF0020, {0x43,1,2,3,4,5,6,0x00},
     2560, 10, 256, 0x1fa0, 0x1fc0, 0x4c00},
    {ProfileId::Tmf0064, ONEWIRE_EEPROM_PROFILE_TMF0064, {0xc3,1,2,3,4,5,6,0x97},
     8096, 32, 256, 0x1fa0, 0x1fc0, 0x2bbe}
};

struct Chip {
    const Part& part;
    std::array<std::uint8_t, 8192> bytes{};
    std::array<std::uint8_t, 40> frame{};
    std::array<std::uint8_t, 32> scratch{};
    unsigned ta{}, es{}, stages{}, inspections{}, copies{}, pages{}, statuses{};
    bool staged{}, inspected{}, wrongStorage{};
    unsigned commands[32]{}, addresses[32]{}, count{};

    explicit Chip(const Part& p) : part(p) {
        for (unsigned i = 0; i < p.size; ++i) bytes[i] = static_cast<std::uint8_t>(i % 32);
    }

    bool defined(unsigned a) const {
        return (a >= part.controls && a < part.controls + part.blocks) ||
               (a >= part.lock && a < part.lock + 5) ||
               (part.id == ProfileId::Tmf0008 && a >= 0x3c8 && a <= 0x3cd);
    }

    void crc(unsigned length) {
        unsigned value{};
        for (unsigned i = 0; i < length; ++i) {
            value ^= frame[i];
            for (unsigned n = 0; n < 8; ++n)
                value = (value >> 1) ^ ((value & 1u) ? 0xa001u : 0u);
        }
        frame[length] = static_cast<std::uint8_t>(~value);
        frame[length + 1] = static_cast<std::uint8_t>(~value >> 8);
    }

    // Only selected memory slots reach here. FakeBus still supplies ROM,
    // power interlock, time, fault injection and cleanup.
    bool slot(unsigned bit, bool high) {
        if (!bit) frame.fill(0);
        const auto i = bit / 8;
        const auto mask = 1u << (bit % 8);
        if (i >= frame.size()) { CHECK(false); return true; }
        const auto op = frame[0];
        const auto a = frame[1] + 256u * frame[2];
        const auto tx = op == 0xaa ? 1u : op == 0x0f ? 35u : op == 0x55 ? 4u : 3u;
        if (i < tx) {
            if (high) frame[i] |= static_cast<std::uint8_t>(mask);
            if (bit == 7) {
                if (count < std::size(commands)) commands[count] = frame[0];
                ++count;
                if (frame[0] == 0xaa) {
                    ++inspections;
                    frame[1] = static_cast<std::uint8_t>(ta);
                    frame[2] = static_cast<std::uint8_t>(ta >> 8);
                    frame[3] = static_cast<std::uint8_t>(es);
                    std::copy(scratch.begin(), scratch.end(), frame.begin() + 4);
                    crc(36);
                } else CHECK(frame[0] == 0x55 || frame[0] == 0x0f || frame[0] == 0xf0 || frame[0] == 0xa5);
            }
            if (bit == 23) {
                const auto address = frame[1] + 256u * frame[2];
                if (count <= std::size(addresses)) addresses[count - 1] = address;
                if (op == 0xf0 || op == 0xa5) staged = inspected = false;
                if (op == 0xf0) {
                    CHECK(defined(address));
                    ++statuses;
                } else {
                    CHECK(address < part.size && address % 32 == 0);
                    if (op == 0xa5 && address < part.size) {
                        ++pages;
                        std::copy_n(bytes.data() + address, 32, frame.data() + 3);
                        crc(35);
                    }
                }
            }
            if (op == 0x0f && bit == 279) {
                ++stages;
                ta = a;
                es = 31;
                staged = true;
                inspected = false;
                std::copy_n(frame.data() + 3, 32, scratch.data());
                crc(35);
            }
            if (op == 0x55 && bit == 31) {
                frame[4] = 0xff;
                if (staged && inspected && a == ta && frame[3] == es && es == 31 && ta < part.size) {
                    ++copies;
                    std::copy(scratch.begin(), scratch.end(), bytes.data() + ta);
                    if (wrongStorage) bytes[ta] ^= 1;
                    es |= 0x80;
                    frame[4] = 0xaa;
                    staged = inspected = false;
                }
            }
            return high;
        }
        if (op == 0xaa && bit == 287) inspected = true;
        if (op == 0xf0) {
            const auto address = a + i - 3;
            CHECK(defined(address));
            return address >= bytes.size() || (bytes[address] & mask);
        }
        CHECK(i < (op == 0xaa ? 38u : op == 0x55 ? 5u : 37u));
        return (frame[i] & mask) != 0;
    }
};

struct Fixture {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream, Power::Continuous};
    Wire& wire{bridge.wires[0]};
    Trace& trace{bridge.trace};
    Transport port{bridge.port(0)};
    CopyCircuit circuit{syntheticCircuit(port.line)};
    LineEnvelope line{testLine(port)};
    LinePart member{};
    LinePopulation population{&member, 1, 3130, 3460, -10, 85, 800, 500, 10000, 1700, true, true, true};
    ClaimSlot slot{};
    Bus bus;
    Driver driver;
    Chip chip;
    MemoryRequest q{};
    MemoryGrant grant{};
    Config config{};
    std::array<std::uint8_t, 64> data{};
    std::array<std::uint8_t, 128> scratch{};
    UnitResult records[2]{};
    MemoryStorage storage{data.data(), data.size(), scratch.data(), scratch.size(), records, 2};

    explicit Fixture(const Part& p, bool initialize = true) : chip(p) {
        line.startupUs = 15000;
        member = {p.id, 1};
        if (p.enabled) line.population = &population;
        circuit.switched = false;
        circuit.pullupMilliOhm = 505000;
        circuit.edge = {500, 1000};
        circuit.releaseUs = 1006;
        port.envelope = &line;
        port.circuit = &circuit;
        port.supply = CopySupply{800, 3130, 3460, 0, 1001};
        port.callbackUs = 50000;
        wire.devices[0] = {p.rom, true};
        wire.owner.exclusiveRom = p.rom;
        wire.devices[0].context = &chip;
        wire.devices[0].selectedSlot = [](void* context, unsigned bit, bool high) {
            return static_cast<Chip*>(context)->slot(bit, high);
        };
        CHECK(bus.bind({port, &slot, 1, false, clientSelection}).ok());
        config = {p.rom, {p.id, 19}, {7, p.id, 3130, 3460, -10, 85}, true, 3, clientSelection};
        const MemorySource source{bus.binding(), port.line, 1, p.rom, config.identity, config.window, 27};
        q = {source, MemoryOp::Read, {RegionKind::Ordinary, {0, p.size}}, {p.size - 1, 1}};
        grant = {source, q.operation, q.region};
        if (initialize) {
            CHECK(driver.begin(bus, config, probeJob()).status().ok());
            trace.total = trace.size = 0;
        }
    }

    BusRequest probeJob(bool recovery = false) {
        TransportBounds bounds{};
        CHECK((recovery ? driver.estimateCheck(true, false, bounds) : bus.estimateSearch(1, false, bounds)).ok());
        return {bus.binding(), 1, {time.caller, bounds.jobUs}, bounds};
    }

    BusRequest job() {
        MemoryPlan plan{};
        const auto status = planMemory(q, plan);
        CHECK(status.ok());
        return {bus.binding(), 1, {time.caller, plan.bounds.jobUs}, plan.bounds};
    }

    MemoryRead read() {
        return driver.read(job(), q, grant, {data.data(), data.size(), scratch.data(), scratch.size()});
    }

    ~Fixture() {
        CHECK(!bridge.powered() && !bridge.armed() && !upstream.lease);
        CHECK(driver.end().ok());
        if (port.master(port.context).assist != Assist::Uncertain) CHECK(bus.end().ok());
    }
};
} // namespace
