// SPDX-License-Identifier: MIT
#pragma once

#include "ConsoleFake.h"
#include "CrossProfileCases.h"

namespace onewireeeprom::test {

// Test-only owner channel. Never feed these lines to the console. Use the
// unmodified command processor and stream callbacks beyond Trace's window.
struct CampaignFake : ConsoleFake {
    using ConsoleFake::ConsoleFake;
    std::array<std::uint8_t, 32> expected{}, payload{};
    struct Observation {
        CampaignFake* fixture{};
        unsigned port{};
    } observers[2]{};
    struct Counts {
        unsigned calls{}, searches{}, triplets{}, resets{}, stages{}, triggers{}, holds{}, recoveries{};
        std::array<unsigned, 128> offsets{};
        std::size_t count{}, matches{};
        RomId rom{};
        bool mixed{};
        unsigned lines{};
        struct Effect {
            const char* name{};
            std::size_t priorReads{};
            unsigned address{};
        };
        std::array<Effect, 6> effects{};
        std::size_t used{}, stagedSize{};
        std::array<std::uint8_t, 32> staged{};
        void record(const char* name, unsigned address = 0) {
            if (used < effects.size()) effects[used++] = {name, count, address};
            else mixed = true;
        }
    } trace;

    void startCampaign() {
        campaign = heapAvailable = true;
        for (unsigned port = 0; port < 2; ++port) {
            observers[port] = {this, port};
            auto& stream = bridge(port).trace;
            stream.observer = &observers[port];
            stream.observe = [](void* context, const Event& event) {
                const auto& source = *static_cast<Observation*>(context);
                auto& f = *source.fixture;
                f.observeEvent(event);
                auto& t = f.trace;
                t.lines |= 1u << source.port;
                ++t.calls;
                if (event.op == Op::Triplet) ++t.triplets;
                if (event.op == Op::Reset) ++t.resets;
                if (event.op == Op::Arm) t.record("arm");
                if (event.op == Op::Final) { ++t.triggers; t.record("trigger"); }
                if (event.op == Op::Complete) { ++t.holds; t.record("complete"); }
                if (event.op == Op::Recover) ++t.recoveries;
                if (event.op != Op::Write) return;
                const auto& d = event.data;
                if (event.transferred == 1 && d[0] == 0xf0) ++t.searches;
                if (event.transferred == 3 && d[0] == 0x0f) {
                    ++t.stages;
                    t.record("stage", d[1] + 256u * d[2]);
                }
                if (event.transferred == 8 || event.transferred == 32) {
                    if (t.stagedSize) t.mixed = true;
                    t.stagedSize = event.transferred;
                    std::copy_n(d.begin(), t.stagedSize, t.staged.begin());
                }
                if (event.transferred == 1 && d[0] == 0xaa) t.record("inspect");
                if (event.transferred == 3 && d[0] == 0x55) t.record("copy", d[1] + 256u * d[2]);
                if (event.transferred == 2 && source.port == 1 && f.family14()) {
                    if (d[0] == 0x66 && f.secondProfile == ProfileId::Ds2430a) t.record("lock", d[1]);
                    else if (d[0] == 0xf0 && t.count < t.offsets.size()) t.offsets[t.count++] = d[1];
                    else t.mixed = true;
                }
                if (event.transferred == 3 && (d[0] == 0xf0 || d[0] == 0xa5)) {
                    const auto address = d[1] + 256u * d[2];
                    const bool extended = source.port == 1 && blockDevice(f.secondProfile) && address < 2560;
                    if ((d[0] == 0xa5) != extended) t.mixed = true;
                    if (t.count < t.offsets.size()) t.offsets[t.count++] = address;
                    else t.mixed = true;
                }
                if (event.transferred == 9 && d[0] == 0x55) {
                    if (t.matches && !std::equal(t.rom.begin(), t.rom.end(), d.begin() + 1)) t.mixed = true;
                    std::copy_n(d.begin() + 1, 8, t.rom.begin());
                    ++t.matches;
                }
            };
        }
    }

    void report() {
        const auto& t = trace;
        std::printf("#[%u,%u,%u,%u,%u,%u,%u,%u,%zu,\"", t.calls, t.searches, t.triplets, t.resets,
                    t.stages, t.triggers, t.holds, t.recoveries, t.matches);
        if (t.matches) for (auto b : t.rom) std::printf("%02x", unsigned(b));
        std::printf("\",%u,%u,[", unsigned(t.mixed), t.lines);
        for (std::size_t n = 0; n < t.used; ++n) {
            const auto& e = t.effects[n];
            std::printf("%s[\"%s\",%zu,%u]", n ? "," : "", e.name, e.priorReads, e.address);
        }
        std::printf("],\"");
        for (std::size_t n = 0; n < t.stagedSize; ++n) std::printf("%02x", unsigned(t.staged[n]));
        std::printf("\",[");
        for (std::size_t n = 0; n < t.count; ++n) std::printf("%s%u", n ? "," : "", t.offsets[n]);
        std::puts("]]");
        trace = {};
    }

    static bool decode(std::string_view hex, std::array<std::uint8_t, 32>& out) {
        if (hex.empty() || hex.size() % 2 || hex.size() > 2 * out.size()) return false;
        for (std::size_t i = 0; i < hex.size(); i += 2) {
            std::uint64_t value{};
            const char byte[]{'0', 'x', hex[i], hex[i + 1]};
            if (!demo::number({byte, sizeof byte}, value, 255)) return false;
            out[i / 2] = static_cast<std::uint8_t>(value);
        }
        return true;
    }

    bool configure(std::string_view line) {
        if (secondProfile != ProfileId::Ds24b33 || line.empty() || line.back() != '\n') return false;
        line.remove_suffix(1);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        demo::Arguments args{};
        const auto& a = args.values;
        std::uint64_t id{}, profile{};
        if (!demo::tokenize(line, args) || args.count < 3 || !demo::number(a[1], id, 1) ||
            !demo::number(a[2], profile)) return false;
        const auto port = static_cast<std::uint32_t>(id);
        const auto kind = a[0];
        if ((profile != 2 && profile != 4) ||
            (profile == 2 && port)) return false;
        const bool page = profile == 4;
        const auto width = page ? 32u : 8u;
        auto& bus = bridge(port);
        if (kind == "loss") {
            console.receiveLoss();
            console.feed('\n', time.caller);
            return true;
        }
        if (kind == "absent") {
            wire(port).devices[page && !port ? 1 : 0].present = false;
            return true;
        }
        if (kind == "change") {
            std::uint64_t offset{};
            if (args.count != 4 || !demo::number(a[3], offset, page ? 511u : 127u)) return false;
            (page ? pages[port].bytes[offset] : row.bytes[offset]) ^= 0x80;
            return true;
        }
        if (kind == "expire") {
            time.advance(120000001);
            return true;
        }
        if (kind == "flip" || kind == "interrupt" || kind == "disconnect") {
            // Path starts with owner acquire and select, also used by a job.
            const cross::Path path(page ? ProfileId::Ds24b33 : ConsoleProfile,
                                   kind == "flip" ? MemoryOp::Corroborate : MemoryOp::Edit);
            std::size_t reads{};
            bool armed{};
            cross::cases(path, true, [&](const cross::Case& c) {
                if (armed) return;
                if (kind == "flip" && c.fault == Fault::Fail && path.calls[c.event].op == Op::Read &&
                    ++reads == 2) {
                    bus.faults[0] = {bus.trace.total + c.event, Fault::Flip};
                    armed = true;
                } else if ((kind == "interrupt" && c.fault == Fault::Interrupted) ||
                           (kind == "disconnect" && c.event == path.trigger && c.fault == Fault::Disconnect)) {
                    // A mixed campaign precedes the edit with one borrowed
                    // reset, Search ROM opcode and 64 triplets.
                    const auto probe = permit && admittedCommand == demo::CommandId::Mixed ? 66u : 0u;
                    bus.faults[0] = {bus.trace.total + probe + c.event, c.fault};
                    armed = true;
                }
            });
            return armed;
        }
        std::uint64_t sequence{}, address{};
        // A pending ticket or a retained job still owns both decode buffers.
        if (kind != "grant" || permit || console.job().state() != demo::Job::State::Idle ||
            args.count != 8 || !demo::number(a[4], sequence) ||
            !demo::number(a[5], address, 511)) return false;
        const auto offset = static_cast<std::size_t>(address);
        const auto before = a[6], after = a[7];
        const auto* command = demo::findCommand(a[3]);
        if (!command || command->risk != demo::Risk::Maintenance || !sequence ||
            before.size() != width * 2 || !decode(before, expected) || !decode(after, payload)) return false;
        const auto length = after.size() / 2;
        const auto action = command->id == demo::CommandId::Restore ?
            demo::UnitAction::Restore : demo::UnitAction::Edit;
        privateCount = 0;
        if (command->id == demo::CommandId::Mixed)
            privateSteps[privateCount++] = {{}, demo::UnitAction::Probe};
        privateSteps[privateCount++] = {{offset, length}, action, {payload.data(), length}, {expected.data(), width}};
        copiesReserved = 1;
        authorizedRom = page ? ConsolePage : ConsoleRow;
        authorizedPort = port;
        editRegion = Region{RegionKind::Ordinary, {offset - offset % width, width}};
        authorize(command->id, sequence);
        return true;
    }
};
} // namespace onewireeeprom::test
