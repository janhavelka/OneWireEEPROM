// SPDX-License-Identifier: MIT
#pragma once

#include <OneWireEEPROM/OneWireEEPROM.h>
#include "FakeBus.h"

namespace onewireeeprom::test::cross {

// Rev 16 pp. 7-14 and original Rev 6 pp. 8-16. The owner edits 0027h
// to A5h. These are wire expectations, independent of the planner, fake
// state machine and producer fixtures. One block per field, fast triplets.
constexpr RomId rowRom{0x2d, 1, 2, 3, 4, 5, 6, 0x57};
constexpr RomId pageRom{0x23, 1, 2, 3, 4, 5, 6, 0x28};
enum class Phase { Open, Diagnostic, Controls, Read, Preimage, Stage, Inspect, Copy, Hold, Completion, Verify, Cleanup };
enum class Diagnostic { Inventory, Target, Begin, Initialize, Probe, DriverRecover, BusRecover, ReadControls };
enum class SearchPass { Targeted, First, Second };
struct Step {
    Phase phase{};
    Op op{};
    std::size_t count{};
    std::array<std::uint8_t, 32> bytes{};
    bool preferred{}; // Input to the triplet callback, distinct from its actual direction.
};

struct Path {
    ProfileId profile;
    MemoryOp operation;
    bool page{profile == ProfileId::Ds24b33};
    std::size_t width{page ? 32u : 8u};
    RomId rom{page ? pageRom : rowRom};
    std::array<Step, 1024> calls{};
    std::size_t size{}, trigger{}, completion{}, payload{};

    Path(ProfileId id, Diagnostic diagnostic) : profile(id), operation(MemoryOp::Read) {
        add(Phase::Open, Op::Acquire);
        if (diagnostic == Diagnostic::DriverRecover || diagnostic == Diagnostic::BusRecover)
            add(Phase::Open, Op::Recover);
        add(Phase::Open, Op::Select);
        if (diagnostic == Diagnostic::BusRecover) add(Phase::Diagnostic, Op::Reset);
        else if (diagnostic == Diagnostic::ReadControls) pair(Phase::Controls);
        else search(Phase::Diagnostic, rom, diagnostic == Diagnostic::Inventory ? SearchPass::First : SearchPass::Targeted);
        if (diagnostic == Diagnostic::Inventory) search(Phase::Diagnostic, pageRom, SearchPass::Second);
        add(Phase::Cleanup, Op::Unlock);
    }

    explicit Path(ProfileId id, MemoryOp op) : profile(id), operation(op) {
        add(Phase::Open, Op::Acquire);
        add(Phase::Open, Op::Select);
        if (op == MemoryOp::Read) {
            read(Phase::Read, 39, 1);
        } else if (op == MemoryOp::Corroborate) {
            pair(Phase::Read);
        } else {
            if (!page) pair(Phase::Controls);
            pair(Phase::Preimage);
            search(Phase::Stage, rom);
            match(Phase::Stage);
            add(Phase::Stage, Op::Write, {0x0f, 32, 0});
            payload = size;
            image(Phase::Stage, Op::Write, width, true);
            if (page) add(Phase::Stage, Op::Read, {0x9c, 0x6f});
            else add(Phase::Stage, Op::Read, {0x49, 0x49});
            match(Phase::Inspect);
            add(Phase::Inspect, Op::Write, {0xaa});
            const auto es = static_cast<std::uint8_t>(width - 1);
            add(Phase::Inspect, Op::Read, {32, 0, es});
            image(Phase::Inspect, Op::Read, width, true);
            if (!page) add(Phase::Inspect, Op::Read, {0x6e, 0x1e});
            match(Phase::Copy);
            add(Phase::Copy, Op::Write, {0x55, 32, 0});
            for (unsigned i = 0; i < 7; ++i)
                add(Phase::Copy, Op::WriteBit, {static_cast<std::uint8_t>((unsigned(es) >> i) & 1u)});
            add(Phase::Hold, Op::Arm);
            trigger = size;
            add(Phase::Hold, Op::Final, {0});
            add(Phase::Hold, Op::Complete);
            completion = size;
            add(Phase::Completion, Op::Read, {0xaa});
            pair(Phase::Verify);
        }
        add(Phase::Cleanup, Op::Unlock);
    }

    std::uint8_t romBit(std::size_t i) const { return bitOf(rom, i); }

private:
    static std::uint8_t bitOf(const RomId& responder, std::size_t i) {
        return static_cast<std::uint8_t>((unsigned(responder[i / 8]) >> (i % 8)) & 1u);
    }
    Step& add(Phase p, Op op, std::initializer_list<std::uint8_t> bytes = {}) {
        auto& step = calls[size++];
        step.phase = p;
        step.op = op;
        for (auto byte : bytes) step.bytes[step.count++] = byte;
        return step;
    }
    void search(Phase p, const RomId& responder, SearchPass pass = SearchPass::Targeted) {
        add(p, Op::Reset);
        add(p, Op::Write, {0xf0});
        for (unsigned i = 0; i < 64; ++i) {
            const auto bit = bitOf(responder, i);
            // The only fork between 2Dh and 23h is first encountered at bit 1.
            const auto a = static_cast<std::uint8_t>(i == 1 ? 0 : bit);
            const auto b = static_cast<std::uint8_t>(i == 1 ? 0 : 1 - bit);
            auto& step = add(p, Op::Triplet, {a, b, bit});
            step.preferred = pass == SearchPass::Targeted ? bit != 0 : pass == SearchPass::Second && i < 2;
        }
    }
    void match(Phase p) {
        add(p, Op::Reset);
        auto& command = add(p, Op::Write, {0x55});
        for (auto byte : rom) command.bytes[command.count++] = byte;
    }
    void image(Phase p, Op op, std::size_t n, bool changed) {
        auto& data = add(p, op);
        data.count = n;
        for (std::size_t i = 0; i < n; ++i) data.bytes[i] = static_cast<std::uint8_t>(n == 1 ? 7 : i);
        if (changed) data.bytes[7] = 0xa5;
    }
    void read(Phase p, std::uint8_t address, std::size_t n) {
        search(p, rom);
        match(p);
        add(p, Op::Write, {0xf0, address, 0});
        if (p == Phase::Controls) add(p, Op::Read, {255,255,255,255,255,0x55,0x12,0x34});
        else image(p, Op::Read, n, p == Phase::Verify);
        search(p, rom);
    }
    void pair(Phase p) {
        for (unsigned i = 0; i < 2; ++i) read(p, p == Phase::Controls ? 128 : 32, width);
    }
};

// Reuse for each shortcut with the same physical path. Always inject a
// transport refusal at every boundary. Full mode expands the other rows
// from phase edges and power callbacks to every individual dispatch.
struct Case {
    ProfileId profile;
    MemoryOp operation;
    Phase phase;
    std::size_t event;
    Fault fault;
    Err expected;
    Fault disarm{}; // Only reachable after a refused Final in these cases.
};
template<class Run>
void cases(const Path& path, bool full, Run run) {
    constexpr struct { Fault fault; Err error; } faults[]{
        {Fault::Fail, Err::Transport}, {Fault::Excess, Err::Protocol},
        {Fault::Cancel, Err::Cancelled}, {Fault::Disconnect, Err::StaleBinding},
        {Fault::Replace, Err::StaleBinding}
    };
    for (std::size_t i = 0; i < path.size; ++i) {
        const auto phase = path.calls[i].phase;
        const bool edge = i == 0 || i + 1 == path.size || path.calls[i - 1].phase != phase ||
                          path.calls[i + 1].phase != phase || phase == Phase::Hold;
        for (const auto& fault : faults)
            if (full || edge || fault.fault == Fault::Fail)
                run(Case{path.profile, path.operation, phase, i, fault.fault, fault.error});
        if (path.calls[i].op == Op::Final) {
            for (const auto& fault : faults)
                run(Case{path.profile, path.operation, phase, i, Fault::Fail, Err::Transport, fault.fault});
        }
        if (path.calls[i].op == Op::Complete) {
            run(Case{path.profile, path.operation, phase, i, Fault::Interrupted, Err::Transport});
            run(Case{path.profile, path.operation, phase, i, Fault::CancelAtCutoff, Err::Cancelled});
        }
    }
}
} // namespace onewireeeprom::test::cross
