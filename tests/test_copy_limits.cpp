// SPDX-License-Identifier: MIT
#include "FakeBus.h"
#include "TestLine.h"
#include "TestSession.h"

#include <cstdio>

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::test;

int failures{};
#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); ++failures; \
} } while (false)

// DS2431 Rev 16 pp. 2-4 notes 19-21 (A1 then A2+), original DS24B33
// Rev 6 pp. 2-4 notes 18-19. No real overdrive transition or board rating.
constexpr auto standard = WireSpeed::Standard;
constexpr auto fast = WireSpeed::Overdrive;
struct Vector {
    CopyRequirement need;
    std::uint32_t idealUs;    // Edge at release, exact clock, continuous supply.
    std::uint32_t switchedUs; // Latest edge 1.001 us or synthetic handoff 3 us, timer +/-2 us.
};
constexpr Vector vectors[] = {
    {{800, 2800, 5250, 5, 12500, standard}, 12505, 12509},
    {{800, 2800, 5250, 5, 10000, standard}, 10005, 10009},
    {{2000, 2800, 5250, 0, 5000, standard}, 5000, 5005},
    {{800, 2800, 5250, 0, 12500, fast}, 12500, 12505},
    {{800, 2800, 5250, 0, 10000, fast}, 10000, 10005},
    {{2000, 2800, 5250, 0, 5000, fast}, 5000, 5005},
};

struct Fixture {
    Time time;
    Upstream upstream;
    FakeBus bus;
    Transport port;
    TransportPlan plan{};
    CopyCircuit circuit{};
    LineEnvelope line{};

    Fixture(Vector v, bool switched)
        : bus(time, upstream, switched ? Power::ExternalCutoff : Power::Continuous),
          port(bus.port(0)) {
        plan.copy = v.need;
        const bool page = v.need.loadUa == 2000;
        const bool od = v.need.speed == fast;
        if (od) plan.commands = 2; // Raw callbacks only, including return to standard.
        auto& c = circuit;
        c.line = port.line;
        c.envelopeId = bus.wires[0].owner.envelopeId;
        c.speed = v.need.speed;
        c.guaranteed = true;
        c.switched = switched;
        c.floorMv = 2800;
        c.ceilingMv = 5250;
        c.armUs = 100;
        c.pullupMilliOhm = 300000;
        if (switched) {
            // 2.5 mA through 180 ohms, plus 50 mV of other losses.
            c.sourceUa = 2500;
            c.peerUa = page ? 200 : 1400;
            c.chargingUa = 200;
            c.boardUa = 100;
            c.sourceMilliOhm = 70000;
            c.switchMilliOhm = 80000;
            c.loopMilliOhm = 30000;
            c.fixedMv = 20;
            c.droopMv = 30;
            c.sourceMinMv = 3300;
            c.sourceMaxMv = 5200;
            c.overshootMv = 50;
            c.edge = {999, 1001};
            c.timerErrorUs = 2;
            if (!v.need.offsetUs) BusTest::syntheticHandoff(c, 3);
        } else {
            // DS2431 at 3.3 V through 625 ohms or DS24B33 at 3.4 V through 300.
            c.sourceUa = v.need.loadUa;
            c.sourceMinMv = page ? 3400 : 3300;
            c.sourceMaxMv = 5250;
            if (!page) c.pullupMilliOhm = 625000;
        }
        const auto timer = switched ? v.switchedUs : v.idealUs;
        const auto activation = switched ? (v.need.offsetUs ? 5u : 3u) : 0u;
        c.settleUs = od ? 2u : 0u; // Synthetic overdrive recovery. Standard uses the line.
        c.releaseUs = timer + c.timerErrorUs + (od ? 2u : 6u);
        port.supply = CopySupply{c.sourceUa, 2800, 5250, activation, timer, c.speed};
        port.circuit = &circuit;
        port.callbackUs = 50000;
        if (!od) {
            line = copyLine(c, page, 1001, 5001);
            CHECK(line.valid() && line.riseNs == 1001 && line.recoveryNs == 5001);
            port.envelope = &line;
        }
    }

    // Apply each bad input to a fresh copy. Both the passive estimate
    // and the live call must refuse before acquisition, even with ample time.
    struct Inputs {
        CopyCircuit circuit;
        Transport port;
        TransportPlan plan;
    };
    template<class Edit>
    bool refuses(Edit edit) const {
        Inputs test{circuit, port, plan};
        test.port.circuit = &test.circuit;
        edit(test);
        TransportBounds untouched{17};
        const auto reason = estimate(test.port, test.plan, untouched);
        constexpr Occupancy full{INT32_MAX, INT32_MAX};
        constexpr TransportBounds limits{INT32_MAX, INT32_MAX, full, full, full, full, full};
        TransportCall call;
        const auto status = call.open(test.port, test.plan, limits, {0, INT32_MAX}, 1, &call);
        const auto result = call.finish();
        return !reason.ok() && untouched.jobUs == 17 && status.is(reason.code) &&
               result.status().is(reason.code) && call.effect() == CopyState::Unsent &&
               !bus.trace.total && !bus.trace.owners && !bus.trace.clocks && !bus.trace.snapshots;
    }

    void run(std::uint32_t expectedUs) {
        const bool od = circuit.speed == fast;
        TransportBounds cost{};
        CHECK(estimate(port, plan, cost).ok());
        CHECK(cost.power.longestUs == circuit.armUs + circuit.releaseUs + 4 * port.callbackUs);
        CHECK(cost.power.totalUs == cost.power.longestUs);
        CHECK(cost.jobUs == cost.power.totalUs + (od ? 5u : 3u) * port.callbackUs);
        auto shortLimit = cost;
        --shortLimit.power.longestUs;
        TransportCall shortCall;
        CHECK(shortCall.open(port, plan, shortLimit, {0, cost.jobUs}, 1, &shortCall).is(Err::Timeout));
        CHECK(shortCall.finish().status().is(Err::Timeout) && !bus.trace.total);
        TransportCall call;
        CHECK(call.open(port, plan, cost, {0, cost.jobUs}, 1, &call).ok());
        if (od) CHECK(call.setSpeed(fast).ok());
        CHECK(call.poweredBit(false).ok() && call.effect() == CopyState::Possible);
        if (od) CHECK(call.setSpeed(standard).ok());
        CHECK(call.finish().status().ok());
        const auto& trace = bus.trace;
        const auto pos = od ? 3u : 2u;
        const auto& arm = trace.events[pos];
        const auto& final = trace.events[pos + 1];
        const auto& complete = trace.events[pos + 2];
        CHECK(trace.size == trace.total && trace.size == (od ? 8u : 6u));
        CHECK(arm.op == Op::Arm && arm.speed == circuit.speed && arm.duration == expectedUs);
        CHECK(final.op == Op::Final && final.transferred == 1 && !final.data[0]);
        if (od) {
            CHECK(final.duration == 6 && final.lowNs == 6000);
        } else {
            CHECK(final.lowNs + circuit.edge.maxNs == line.writeZero.minNs);
            CHECK(final.duration == (final.lowNs + 999) / 1000);
        }
        CHECK(bus.cutoff() == final.end + expectedUs);
        CHECK(complete.op == Op::Complete && complete.reply.floorUs == port.supply->activationUs);
        CHECK(complete.reply.heldUs == expectedUs);
        CHECK(complete.reply.safeUs == expectedUs + (od ? 2u : 6u));
        CHECK(complete.reply.safeUs <= circuit.releaseUs && complete.after == Assist::Off);
        CHECK(!bus.powered() && !port.master(port.context).lease && !upstream.lease);
    }
};

void limits(Vector v, bool switched) {
    Fixture f{v, switched};
    CHECK(f.refuses([](auto& r) { --r.port.supply->availableUa; }));
    CHECK(f.refuses([](auto& r) { --r.port.supply->minimumMv; }));
    CHECK(f.refuses([](auto& r) { ++r.port.supply->maximumMv; }));
    CHECK(f.refuses([](auto& r) { --r.port.supply->capacityUs; }));
    CHECK(f.refuses([](auto& r) { r.port.supply->activationUs.reset(); }));
    CHECK(f.refuses([](auto& r) { --r.circuit.sourceUa; }));
    CHECK(f.refuses([](auto& r) { --r.circuit.sourceMinMv; }));
    CHECK(f.refuses([](auto& r) { ++r.circuit.sourceMaxMv; }));
    CHECK(f.refuses([](auto& r) { ++r.circuit.sourceMilliOhm; }));
    CHECK(f.refuses([](auto& r) { ++r.circuit.loopMilliOhm; }));
    CHECK(f.refuses([](auto& r) { ++r.circuit.fixedMv; }));
    CHECK(f.refuses([](auto& r) { ++r.circuit.droopMv; }));
    CHECK(f.refuses([](auto& r) { ++r.circuit.overshootMv; }));
    CHECK(f.refuses([](auto& r) { ++r.circuit.timerErrorUs; }));
    CHECK(f.refuses([](auto& r) { --r.circuit.releaseUs; }));
    CHECK(f.refuses([](auto& r) { ++r.plan.copy->holdUs; }));
    CHECK(f.refuses([](auto& r) { r.plan.copy->speed = r.circuit.speed == fast ? standard : fast; }));
    CHECK(f.refuses([](auto& r) { r.port.supply->speed = r.circuit.speed == fast ? standard : fast; }));
    CHECK(f.refuses([](auto& r) { r.circuit.guaranteed = false; }));
    CHECK(f.refuses([](auto& r) { r.circuit.switched = !r.port.switched; }));
    if (switched) {
        CHECK(f.refuses([](auto& r) { ++r.circuit.switchMilliOhm; }));
        CHECK(f.refuses([](auto& r) { --r.circuit.pullupMilliOhm; }));
        CHECK(f.refuses([](auto& r) { r.circuit.pullupMilliOhm = 2200001; }));
        CHECK(f.refuses([](auto& r) { ++r.circuit.peerUa; }));
        CHECK(f.refuses([](auto& r) { ++r.circuit.boardUa; }));
        CHECK(f.refuses([](auto& r) { ++r.circuit.chargingUa; }));
        CHECK(f.refuses([](auto& r) { ++r.circuit.floorMv; }));
        CHECK(f.refuses([](auto& r) { --r.circuit.ceilingMv; }));
        CHECK(f.refuses([](auto& r) { r.port.supply->activationUs = 0; }));
        CHECK(f.refuses([](auto& r) { r.port.supply->activationUs = 1; })); // Before latest edge.
        if (v.need.offsetUs) {
            // Earliest start is 5.999 us. Six is too late even if the
            // owner supplies a synthetic handoff limit for another case.
            CHECK(f.refuses([](auto& r) {
                r.port.supply->activationUs = 6;
                BusTest::syntheticHandoff(r.circuit, 6);
            }));
        } else {
            CHECK(f.refuses([](auto& r) { BusTest::syntheticHandoff(r.circuit, 0); }));
            CHECK(f.refuses([](auto& r) { BusTest::syntheticHandoff(r.circuit, 2); }));
        }
    } else {
        CHECK(f.refuses([](auto& r) { ++r.circuit.pullupMilliOhm; }));
        CHECK(f.refuses([](auto& r) { r.port.supply->activationUs = 1; }));
    }
    f.run(switched ? v.switchedUs : v.idealUs);
}

void handoff(Vector page) {
    // At 2 mA the 300 ohm resistor alone loses 600 mV. Even when
    // every other loss is zero, 3.3 V cannot meet the floor.
    Fixture normal{page, false};
    CHECK(normal.refuses([](auto& r) { r.circuit.sourceMinMv = r.circuit.sourceMaxMv = 3300; }));

    Fixture bypass{page, true};
    auto& c = bypass.circuit;
    c.sourceMaxMv = 3300;
    c.sourceUa = bypass.port.supply->availableUa = 2000;
    c.peerUa = c.chargingUa = c.boardUa = 0;
    c.sourceMilliOhm = c.switchMilliOhm = c.loopMilliOhm = 0;
    c.fixedMv = c.droopMv = c.overshootMv = 0;
    if (bypass.port.envelope) bypass.line = copyLine(c, true, 1001, 5001);
    CHECK(bypass.refuses([](auto& r) {
        r.circuit.sourceMinMv = 2800;
        r.circuit.droopMv = 1;
    }));
    CHECK(bypass.refuses([](auto& r) { BusTest::syntheticHandoff(r.circuit, 0); }));
    CHECK(bypass.refuses([](auto& r) {
        r.port.supply->activationUs = 4;
        ++r.port.supply->capacityUs;
        ++r.circuit.releaseUs; // Sufficient hold even with the late switch.
    }));
    bypass.run(5005);
}

void rawPulse() {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream, Power::ExternalCutoff};
    auto port = bridge.port(0);
    auto c = syntheticCircuit(port.line);
    c.sourceUa = 13000;
    port.circuit = &c;
    port.supply = CopySupply{13000, 2800, 5250, 5, 5000};
    TransportPlan pulse{1, 0, 0, 0, CopyRequirement{10000, 2800, 5250, 6, 480}};
    TransportBounds bounds{};
    CHECK(estimate(port, pulse, bounds).ok());
    c.sourceMinMv = c.sourceMaxMv = 12000;
    c.floorMv = pulse.copy->floorMv = port.supply->minimumMv = 11500;
    c.ceilingMv = pulse.copy->ceilingMv = port.supply->maximumMv = 12000;
    CHECK(estimate(port, pulse, bounds).is(Err::PowerUnavailable));
    TransportCall call;
    CHECK(call.open(port, pulse, bounds, {0, 10000}, 1, &call).is(Err::PowerUnavailable));
    CHECK(!call.poweredBit(false).ok() && !bridge.trace.total);
    CHECK(call.finish().status().is(Err::PowerUnavailable) && call.effect() == CopyState::Unsent);
}

void invalidRecords() {
    Fixture f{vectors[1], true};
    CHECK(f.refuses([](auto& r) { r.port.circuit = nullptr; }));
    // Raw callbacks must not bypass the arm lifetime or release checks.
    CHECK(f.refuses([](auto& r) {
        r.port.envelope = nullptr;
        r.port.circuit = nullptr;
    }));
    auto overflow = f.circuit;
    overflow.peerUa = UINT32_MAX;
    CHECK(!copyLine(overflow, false).valid());
    CHECK(f.refuses([](auto& r) { ++r.circuit.envelopeId; }));
    CHECK(f.refuses([](auto& r) { ++r.circuit.line.channel; }));
    CHECK(f.refuses([](auto& r) { ++r.circuit.line.configuration; }));
    CHECK(f.refuses([](auto& r) { r.circuit.line.master = nullptr; }));
    CHECK(f.refuses([](auto& r) { r.circuit.edge.minNs = 1002; }));
    CHECK(f.refuses([](auto& r) { ++r.circuit.edge.maxNs; }));
    CHECK(f.refuses([](auto& r) { r.circuit.armUs = 0; }));
    CHECK(f.refuses([](auto& r) { r.circuit.armUs = UINT32_MAX; }));
    CHECK(f.refuses([](auto& r) { r.circuit.releaseUs = UINT32_MAX; }));
    CHECK(f.refuses([](auto& r) { r.circuit.settleUs = UINT32_MAX; }));
    CHECK(f.refuses([](auto& r) { r.circuit.timerErrorUs = UINT32_MAX; }));
    CHECK(f.refuses([](auto& r) { r.plan.copy->offsetUs = UINT32_MAX; }));
    CHECK(f.refuses([](auto& r) { r.plan.copy->holdUs = UINT32_MAX; }));
    CHECK(f.refuses([](auto& r) { r.circuit.overshootMv = UINT32_MAX; }));
    CHECK(f.refuses([](auto& r) { r.circuit.fixedMv = UINT32_MAX; }));
    CHECK(f.refuses([](auto& r) { r.circuit.sourceMilliOhm = UINT32_MAX; }));
    CHECK(f.refuses([](auto& r) { r.circuit.peerUa = UINT32_MAX; }));
    CHECK(f.refuses([](auto& r) {
        // 2^31 uA times 2^33 milliohms would wrap a 64-bit product to zero.
        auto& c = r.circuit;
        c.sourceUa = r.port.supply->availableUa = 0x80000000u;
        c.peerUa += c.sourceUa - 2500;
        c.sourceMilliOhm = c.switchMilliOhm = UINT32_MAX;
        c.loopMilliOhm = 2;
    }));
    CHECK(f.refuses([](auto& r) {
        r.plan.copy->ceilingMv = r.circuit.ceilingMv = r.port.supply->maximumMv = 12000;
    }));
}

void recheck() {
    Fixture f{vectors[1], true};
    // Withdraw the reviewed route during the arm, while its lease remains valid.
    f.port.ownerContext = &f.bus;
    f.port.owner = [](void* context) {
        auto& bus = *static_cast<FakeBus*>(context);
        auto live = bus.wires[0].owner;
        if (bus.armed()) live.envelopeId = 0;
        return live;
    };
    TransportCall call;
    TransportBounds cost{};
    CHECK(estimate(f.port, f.plan, cost).ok());
    CHECK(call.open(f.port, f.plan, cost, {0, cost.jobUs}, 1, &call).ok());
    CHECK(call.poweredBit(false).is(Err::StaleBinding) && call.effect() == CopyState::Unsent);
    CHECK(call.finish().status().is(Err::StaleBinding));
    CHECK(f.bus.trace.compare({Op::Acquire, Op::Select, Op::Arm, Op::Disarm, Op::Unlock}) ==
          Difference::Match);

    Fixture od{vectors[4], true};
    ++od.bus.wires[0].owner.envelopeId;
    CHECK(estimate(od.port, od.plan, cost).ok());
    TransportCall stale;
    CHECK(stale.open(od.port, od.plan, cost, {0, cost.jobUs}, 1, &stale).is(Err::StaleBinding));
    CHECK(stale.finish().status().is(Err::StaleBinding) && !od.bus.trace.total);
}

void rounding() {
    Fixture f{vectors[1], true};
    f.circuit.edge.minNs = 1000;
    f.port.supply->activationUs = 6; // Exactly at the earliest start.
    CHECK(f.refuses([](auto& r) { --r.circuit.edge.minNs; }));
    f.run(10009);

    Fixture od{vectors[5], true};
    od.port.tickUs = 4;
    od.port.supply->capacityUs = 5008;
    od.circuit.releaseUs = 5012;
    CHECK(od.refuses([](auto& r) { --r.port.supply->capacityUs; }));
    CHECK(od.refuses([](auto& r) { --r.circuit.releaseUs; }));
    od.run(5008);
}

} // namespace

int main() {
    for (const auto& v : vectors) {
        limits(v, false);
        limits(v, true);
        if (v.need.loadUa == 2000) handoff(v);
    }
    rawPulse();
    invalidRecords();
    recheck();
    rounding();
    return failures ? 1 : 0;
}
