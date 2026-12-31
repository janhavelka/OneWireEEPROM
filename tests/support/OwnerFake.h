// SPDX-License-Identifier: MIT
#pragma once

#include "Port.h"
#include "FakeBus.h"
#include "TestLine.h"

#include <cstdlib>

namespace onewireeeprom::test {

// Same two-master population as the console fixture, without terminal,
// command or SDK dependencies. Each line has its own reservation key.
struct OwnerFake {
    using Port = example::Port;
    Time time{};
    Upstream upstream{};
    FakeBus first{time, upstream, Power::Continuous}, second{time, upstream, Power::Continuous};
    Transport routes[2]{first.port(0), second.port(0)};
    CopyCircuit circuits[2]{syntheticCircuit(routes[0].line), syntheticCircuit(routes[1].line)};
    LineEnvelope lines[2]{};
    ClaimSlot claims[2][2]{};
    Bus buses[2]{};
    Driver drivers[3]{};
    ReadImage row{};
    CopyScript script{};
    Ds24b33Image pages[2]{};
    Port ports[3]{};
    bool pending{}, unsafe[2]{};
    bool changeOnAcquire{}, mismatchLease{};
    std::uint64_t revisions[3]{1, 1, 1};
    char keys[2]{};
    struct Context {
        OwnerFake& f;
        unsigned index;
        unsigned line() const { return index == 2 ? 1u : 0u; }
    } targets[3]{{*this, 0}, {*this, 1}, {*this, 2}};

    Wire& wire(std::size_t n) { return n ? second.wires[0] : first.wires[0]; }

    OwnerFake() {
        constexpr RomId small{0x2d, 1, 2, 3, 4, 5, 6, 0x57};
        constexpr RomId large{0x23, 1, 2, 3, 4, 5, 6, 0x28};
        row.controls = {255,255,255,255,255,0x55,0x12,0x34};
        script.modelProtection = true;
        wire(0).devices[0] = {small, true};
        wire(0).devices[0].image = &row;
        wire(0).devices[0].script = &script;
        for (unsigned n = 0; n < 2; ++n) {
            auto& device = wire(n).devices[1 - n];
            device = {large, true};
            device.ds24b33 = &pages[n];
            auto& circuit = circuits[n];
            circuit.switched = false;
            circuit.sourceUa = 2500;
            circuit.peerUa = 400;
            circuit.sourceMinMv = 3600;
            circuit.sourceMaxMv = 5250;
            circuit.edge = {500, 1000};
            circuit.releaseUs = 10011;
            lines[n] = copyLine(circuit, true);
            auto& route = routes[n];
            route.envelope = &lines[n];
            route.circuit = &circuit;
            route.supply = CopySupply{2500, 2800, 5250, 0, 10006};
            route.maxTxBytes = route.maxRxBytes = 32;
            route.callbackUs = 20000;
            if (!buses[n].bind({route, claims[n], 2}).ok()) std::abort();
        }
        for (auto& target : targets) {
            const auto i = target.index, n = target.line();
            const auto part = i ? ProfileId::Ds24b33 : ProfileId::Ds2431A2Plus;
            const Config config{i ? large : small, {part, 19}, {lines[n].id, part, 2800, 5250, -40, 85}, true};
            wire(n).owner.exclusiveRom = config.rom;
            TransportBounds b{};
            if (!drivers[i].bind(buses[n], config).ok() ||
                !drivers[i].estimateCheck(false, false, b).ok() ||
                !drivers[i].initialize({buses[n].binding(), 1, {time.caller, b.jobUs}, b}).status().ok())
                std::abort();
            ports[i] = {&drivers[i], {buses[n].binding(), routes[n].line, 1, config.rom,
                        config.identity, config.window, revisions[i]}, 1,
                        {RegionKind::Ordinary, {0, i ? 512u : 128u}}, n, &target, routes[n].callbackUs, &hooks};
        }
        first.trace.size = first.trace.total = second.trace.size = second.trace.total = 0;
    }

private:
    static Context& get(void* context) { return *static_cast<Context*>(context); }
    static void isolate(void* c) noexcept { get(c).f.unsafe[get(c).line()] = true; }
    static bool busy(void* c) noexcept { return get(c).f.pending; }
    static std::uint32_t clock(void* c) noexcept { return get(c).f.time.caller; }

    static Status current(void* c, const Port& p) noexcept {
        auto& t = get(c);
        auto& owner = t.f.wire(t.line()).owner;
        auto& route = t.f.routes[t.line()];
        if (p.number != t.line() || p.driver != &t.f.drivers[t.index] ||
            p.source.content != t.f.revisions[t.index] ||
            p.source.connection != owner.connection || p.source.route.configuration != owner.configuration ||
            route.master(route.context).generation != p.generation)
            return Status::Error(Err::StaleBinding, "Fixture changed");
        if (t.f.unsafe[t.line()] || !owner.authorized)
            return Status::Error(Err::Protected, "No fixture access");
        if (owner.cancelled) return Status::Error(Err::Cancelled, "Fixture cancelled");
        owner.exclusiveRom = p.source.rom;
        return Status::Ok();
    }
    static Status release(void* c, const Port& p, const BorrowedLease& lease) noexcept {
        auto& t = get(c);
        auto& route = t.f.routes[t.line()];
        const auto before = route.master(route.context);
        if (before.assist != Assist::Off || before.lease != lease.key || lease.key != &t.f.keys[t.line()]) {
            isolate(c);
            return Status::Error(Err::Uncertain, "Retain disputed fixture lease");
        }
        const Dispatch call{route.line, lease.key, ProtocolPhase::Cleanup, 0, route.callbackUs};
        const auto status = route.unlock(route.context, call).status;
        const auto after = route.master(route.context);
        if (!status.ok() || after.lease || after.assist != Assist::Off) {
            isolate(c);
            return status.ok() ? Status::Error(Err::Uncertain, "Unsafe fixture release") : status;
        }
        return p.check();
    }
    static Status reserve(void* c, const Port& p, Deadline d, BorrowedLease& lease) noexcept {
        auto& t = get(c);
        auto& route = t.f.routes[t.line()];
        Dispatch call{route.line, &t.f.keys[t.line()], ProtocolPhase::Select, remaining(d, p.now()), route.callbackUs};
        if (call.remainingUs < 3 * route.callbackUs) return Status::Error(Err::Timeout, "Fixture lease");
        auto status = route.acquire(route.context, call).status;
        if (!status.ok()) return status;
        call.remainingUs = remaining(d, p.now());
        status = route.select(route.context, call).status;
        lease = {call.lease, p.source.binding, p.source.connection, p.generation, d};
        if (!status.ok()) return status;
        if (t.f.changeOnAcquire) ++t.f.revisions[t.index];
        else if (t.f.mismatchLease) ++lease.generation;
        return status;
    }
    inline static constexpr Port::Hooks hooks{current, busy, clock, reserve, release, isolate};
};

} // namespace onewireeeprom::test
