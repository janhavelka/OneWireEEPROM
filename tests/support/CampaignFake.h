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
    struct Counts {
        unsigned calls{}, searches{}, triplets{}, resets{}, stages{}, triggers{}, holds{}, recoveries{};
        std::array<unsigned, 128> offsets{};
        std::size_t count{}, matches{};
        RomId rom{};
        bool mixed{};
    } trace;

    void startCampaign() {
        campaign = heapAvailable = true;
        for (auto* bus : {&first, &second}) {
            bus->trace.observer = this;
            bus->trace.observe = [](void* context, const Event& event) {
                auto& f = *static_cast<CampaignFake*>(context);
                f.observeEvent(event);
                auto& t = f.trace;
                ++t.calls;
                if (event.op == Op::Triplet) ++t.triplets;
                if (event.op == Op::Reset) ++t.resets;
                if (event.op == Op::Final) ++t.triggers;
                if (event.op == Op::Complete) ++t.holds;
                if (event.op == Op::Recover) ++t.recoveries;
                if (event.op != Op::Write) return;
                const auto& d = event.data;
                if (event.transferred == 1 && d[0] == 0xf0) ++t.searches;
                if (event.transferred == 3 && d[0] == 0x0f) ++t.stages;
                if (event.transferred == 3 && d[0] == 0xf0) {
                    if (t.count < t.offsets.size()) t.offsets[t.count++] = d[1] + 256u * d[2];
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
        std::printf("\",%u,[", unsigned(t.mixed));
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
        if (line.empty() || line.back() != '\n') return false;
        line.remove_suffix(1);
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
                    bus.faults[0] = {bus.trace.total + c.event, c.fault};
                    armed = true;
                }
            });
            return armed;
        }
        std::uint64_t sequence{}, address{};
        if (kind != "grant" || args.count != 8 || !demo::number(a[4], sequence) ||
            !demo::number(a[5], address, 511)) return false;
        const auto offset = static_cast<std::size_t>(address);
        const auto before = a[6], after = a[7];
        const auto* command = demo::findCommand(a[3]);
        if (!command || command->risk != demo::Risk::Maintenance || !sequence ||
            before.size() != width * 2 || !decode(before, expected) || !decode(after, payload)) return false;
        const auto length = after.size() / 2;
        const auto action = command->id == demo::CommandId::Restore ?
            demo::UnitAction::Restore : demo::UnitAction::Edit;
        privateSteps[0] = {{offset, length}, action, {payload.data(), length}, {expected.data(), width}};
        privateCount = copiesReserved = 1;
        authorizedRom = page ? ConsolePage : ConsoleRow;
        authorizedPort = port;
        editRegion = Region{RegionKind::Ordinary, {offset - offset % width, width}};
        authorize(command->id, sequence);
        return true;
    }
};
} // namespace onewireeeprom::test
