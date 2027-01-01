// SPDX-License-Identifier: MIT
#pragma once
#include <OneWireEEPROM/OneWireEEPROM.h>
#include "FakeBus.h"
#include "TestLine.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::test;

#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #test); std::exit(1); \
} } while (false)

// Independent expectations, ADI pp. 5-7. The last header vector uses
// the last aligned TA, and FF as the redirect for A5.
struct Part {
    ProfileId id;
    bool enabled;
    RomId rom;
    unsigned pages, floor, lastHeader;
    bool small() const { return pages == 4; }
    unsigned link() const { return small() ? 1u : 256u; }
    unsigned frames() const { return small() ? 2u : 3u; }
    bool implemented(unsigned a) const {
        if (small()) return a < 8;
        return a < pages / 8 || (a >= 32 && a < 32 + pages / 8) ||
               (a >= 64 && a < 64 + pages / 8) || (a >= 256 && a < 256 + pages);
    }
};
constexpr Part parts[]{
    {ProfileId::Ds2502, ONEWIRE_EEPROM_PROFILE_DS2502, {9,1,2,3,4,5,6,0x4c}, 4, 2800, 0xed},
    {ProfileId::Ds2505, ONEWIRE_EEPROM_PROFILE_DS2505, {11,1,2,3,4,5,6,0x36}, 64, 3000, 0xb59e},
    {ProfileId::Ds2506, ONEWIRE_EEPROM_PROFILE_DS2506, {15,1,2,3,4,5,6,0xc2}, 256, 2800, 0xb594},
    // GXCAS V2.0 July 2022 pp. 4-12, 21-24. Last A5 E0 07 FF -> 9E B5.
    {ProfileId::Gx2505, ONEWIRE_EEPROM_PROFILE_GX2505, {11,1,2,3,4,5,6,0x36}, 64, 3000, 0xb59e}
};

enum class Damage { None, Header, StatusHeader, Payload, Status, Continuation, Conflict, Drift, Remove };
enum class Change { None, PriorLink, PriorLock, Link, Lock, Data, NextLink, NextLock, SameCrc, Swap, EarlySwap };
struct Chip {
    const Part& part;
    Responder& device;
    const std::array<std::uint8_t, 128>* smallImage{};
    std::array<std::uint8_t, 512> status{};
    std::array<std::uint8_t, 8192 + 8> frame{};
    unsigned count{}, streams{}, pages{}, statuses{}, lastAddress{}, headerCrc{}, dataCrc{};
    unsigned failPage{};
    Damage damage{};
    Change change{};

    Chip(const Part& p, Responder& d) : part(p), device(d) {
        status.fill(0xff);
        if (p.small()) status[7] = 0;
    }

    void link(unsigned from, unsigned to) {
        status[part.link() + from] = static_cast<std::uint8_t>(255u - to);
    }

    // Independent bit-level LFSR. DS2502 is true CRC-8. Both larger
    // parts invert the 16-bit accumulator and send its low byte first.
    unsigned checksum(unsigned start, unsigned end, bool corrupt = false) {
        unsigned c{};
        for (auto i = start; i < end; ++i) {
            for (unsigned bit = 0; bit < 8; ++bit) {
                const auto tap = (c ^ (unsigned(frame[i]) >> bit)) & 1u;
                c >>= 1;
                if (tap) c ^= part.small() ? 0x8cu : 0xa001u;
            }
        }
        if (!part.small()) c ^= 0xffff;
        if (corrupt) c ^= 1;
        frame[end] = static_cast<std::uint8_t>(c);
        if (!part.small()) frame[end+1] = static_cast<std::uint8_t>(c >> 8);
        return c;
    }

    unsigned length{};
    void respond() {
        ++count;
        const auto op = frame[0];
        const auto a = lastAddress = frame[1] + 256u * frame[2];
        const auto page = a / 32;
        const bool fail = page == failPage;
        const bool aa = op == 0xaa;
        if (aa) {
            ++statuses;
            CHECK(a % 8 == 0 && part.implemented(a) && part.implemented(a + 7));
            // Recompute valid CRCs after programming a bit between visits.
            if (pages == 1 && change == Change::PriorLink) link(0, 3);
            if (pages == 1 && change == Change::PriorLock) status[32] = 0xfe;
            if (pages == 1 && change == Change::NextLink) link(1, 2);
            if (pages == 1 && change == Change::NextLock) status[32] = 0xfd;
            if (pages == 2 && change == Change::Link) link(1, 2);
            if (pages == 2 && change == Change::Lock) status[32] = 0xfd;
        } else {
            CHECK(a < part.pages * 32);
            if (op == 0xf0) ++streams;
            else {
                CHECK(op == (part.small() ? 0xc3 : 0xa5) && a % 32 == 0);
                ++pages;
            }
        }
        unsigned begin = 3;
        if (part.small()) {
            headerCrc = checksum(0, 3, aa ? damage == Damage::StatusHeader : damage == Damage::Header && fail);
            ++begin;
        } else if (op == 0xa5) {
            frame[3] = status[256 + page];
            if (damage == Damage::Conflict) frame[3] ^= 1;
            headerCrc = checksum(damage == Damage::Continuation ? 3u : 0u, 4,
                                 damage == Damage::Header && fail);
            begin = 6;
        }
        const unsigned n = aa ? 8u : op == 0xf0 ? part.pages * 32 - a : 32u;
        for (unsigned i = 0; i < n; ++i)
            frame[begin+i] = aa ? status[a+i] : static_cast<std::uint8_t>((a+i) % 32);
        if (!aa && page && page + 1 < part.pages) frame[begin] = static_cast<std::uint8_t>(page);
        if (!aa && part.small() && smallImage)
            std::copy_n(smallImage->data() + a, n, frame.data() + begin);
        if (!aa && pages == 3 && change == Change::Data) frame[begin] = 0;
        if (!aa && pages == 3 && change == Change::Swap) std::swap(frame[begin+30], frame[begin+31]);
        if (!aa && pages == 3 && change == Change::EarlySwap) std::swap(frame[begin], frame[begin+2]);
        if (!aa && pages == 3 && change == Change::SameCrc) {
            // Only clear bits. Both 32-byte page images have CRC-16 0x6f6b.
            frame[begin] = frame[begin + 2] = 0;
            frame[begin + 30] = 26;
            frame[begin + 31] = 15;
        }
        if (op == 0xf0 && damage == Damage::Drift && streams == 2) frame[begin + 1] ^= 1;
        const bool dataOnly = part.small() || op == 0xa5 || (aa && damage == Damage::Continuation);
        dataCrc = checksum(dataOnly ? begin : 0, begin + n,
                           aa ? damage == Damage::Status : fail && damage == Damage::Payload);
        length = begin + n + (part.small() ? 1u : 2u);
    }

    bool slot(unsigned bit, bool high) {
        const auto i = bit / 8;
        const auto mask = static_cast<std::uint8_t>(1u << (bit % 8));
        if (bit < 24) {
            if (!bit) std::fill_n(frame.begin(), 3, std::uint8_t{});
            if (high) frame[i] |= mask;
            if (bit == 23) respond();
            return high;
        }
        CHECK(i < length);
        if (damage == Damage::Remove && lastAddress / 32 == failPage &&
            frame[0] != 0xaa && bit + 1 == length * 8) device.present = false;
        return (frame[i] & mask) != 0;
    }
};

struct Fixture {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream, Power::Continuous};
    Wire& wire{bridge.wires[0]};
    Transport port{bridge.port(0)};
    LineEnvelope line{searchLine(port)};
    LinePart member{};
    LinePopulation population{&member, 1, 2800, 6000, -40, 85, 800, 5000, 0, 0, true, true, true};
    ClaimSlot slot{};
    Bus bus;
    Driver driver;
    Chip chip;
    Config config{};
    MemoryRequest q{};
    MemoryGrant grant{};
    std::array<std::uint8_t, 64> data{}, scratch{};
    ReadBuffer buffer{data.data(), data.size(), scratch.data(), scratch.size()};
    TmexTrace trace{};
    unsigned observed{};

    explicit Fixture(const Part& p, bool initialize = true) : chip(p, wire.devices[0]) {
        port.maxTxBytes = port.maxRxBytes = 9;
        port.callbackUs = 6000;
        member = {p.id, 1, 8}; // Synthetic owner upper bound.
        population.minimumMv = p.floor;
        if (p.enabled) line.population = &population;
        port.envelope = &line;
        wire.owner.exclusiveRom = p.rom;
        wire.devices[0] = {p.rom, true};
        wire.devices[0].context = &chip;
        wire.devices[0].selectedSlot = [](void* context, unsigned bit, bool high) {
            return static_cast<Chip*>(context)->slot(bit, high);
        };
        bridge.trace.observer = this;
        bridge.trace.observe = [](void* context, const Event& e) {
            CHECK(e.op != Op::Arm && e.op != Op::Final && e.op != Op::Complete && e.op != Op::Disarm);
            ++static_cast<Fixture*>(context)->observed;
        };
        CHECK(bus.bind({port, &slot, 1, false, clientSelection}).ok());
        config = {p.rom, {p.id, 123}, {7, p.id, p.floor, 6000, -40, 85}, true, 3, clientSelection};
        const MemorySource s{bus.binding(), port.line, 1, p.rom, config.identity, config.window, 27};
        q = {s, MemoryOp::Corroborate, {RegionKind::Ordinary, {0, p.pages * 32}}, {0, 32}};
        grant = {s, q.operation, q.region};
        if (initialize) CHECK(driver.begin(bus, config, probe()).status().ok());
    }

    BusRequest probe() {
        TransportBounds bounds{};
        CHECK(bus.estimateSearch(1, false, bounds).ok());
        return {bus.binding(), 1, {time.caller, bounds.jobUs}, bounds};
    }

    BusRequest job() {
        MemoryPlan plan{};
        const auto status = planMemory(q, plan);
        if (!status.ok()) std::fprintf(stderr, "plan: %s\n", status.msg);
        CHECK(status.ok() && !plan.copies && !plan.copy && !plan.bounds.power.totalUs);
        return {bus.binding(), 1, {time.caller, plan.bounds.jobUs}, plan.bounds};
    }
    void tmex(unsigned limit) {
        const auto& p = chip.part;
        q.operation = grant.operation = MemoryOp::ReadTmex;
        q.hopLimit = static_cast<std::uint16_t>(limit);
        grant.additional = Region{RegionKind::Control, p.small() ? Range{0,8} : Range{256,p.pages}};
        if (!p.small()) grant.protectionScope.lock = {32,p.pages/8};
    }
    MemoryRead read() {
        return q.operation == MemoryOp::ReadTmex ? driver.readTmex(job(), q, grant, buffer, trace)
                                                  : driver.read(job(), q, grant, buffer);
    }
    ~Fixture() {
        CHECK(observed == bridge.trace.total && !bridge.powered() && !bridge.armed() && !upstream.lease);
        CHECK(driver.end().ok() && bus.end().ok());
    }
};
} // namespace
