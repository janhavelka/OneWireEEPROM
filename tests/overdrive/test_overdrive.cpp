// SPDX-License-Identifier: MIT
#include "Timing.h"
#include "FakeBus.h"
#include "OneWireEEPROM/Profile.h"

#include <cstdio>
#include <cstdlib>

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::test;
using namespace onewireeeprom::test::od;

#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); std::exit(1); \
} } while (false)

constexpr auto fast = WireSpeed::Overdrive;
constexpr auto normal = WireSpeed::Standard;
constexpr RomId target{0x2d, 1, 2, 3, 4, 5, 6, 0x57};
constexpr RomId peer{0x2d, 1, 2, 3, 4, 5, 0x86, 0xdb};
constexpr RomId dedicated{0x0d, 1, 2, 3, 4, 5, 6, 0xb8};
constexpr Occupancy full{INT32_MAX, INT32_MAX};
constexpr TransportBounds limits{INT32_MAX, INT32_MAX, full, full, full, full, full};

struct Fixture {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream};
    Wire& wire{bridge.wires[0]};
    Trace& trace{bridge.trace};
    Transport port{bridge.port(0)};
    Bus bus;
    OverdriveLine line{};
    bool secondFast{}, secondPresent{}, secondUnknown{};
    std::optional<TimingWindow> pulse{};
    bool disturbExit{};

    explicit Fixture(bool only = false, bool shared = true, bool blocks = false) {
        const auto reviewed = Review(port.line, only ? 7u : 1u, shared && !only ? 1u : 0u).evaluate(only ? dedicated : target);
        CHECK(reviewed);
        line = *reviewed;
        port.envelope = line.initial();
        port.callbackUs = 6000;
        port.maxTxBytes = blocks ? 9u : 0u;
        if (!blocks) port.writeBlock = nullptr;
        port.maxRxBytes = 0;
        port.readBlock = nullptr;
        wire.owner.exclusiveRom = only ? dedicated : target;
        wire.devices[0] = {*wire.owner.exclusiveRom, true};
        wire.devices[0].fastOnly = only;
        if (shared && !only) {
            wire.devices[1] = {peer, true};
            wire.devices[1].fast = true; // Prior Overdrive Match on a different ROM.
        }
        trace.observer = this;
        trace.observe = [](void* context, const Event& event) {
            auto& f = *static_cast<Fixture*>(context);
            if (event.op == Op::Speed && event.argument != f.disturbExit)
                f.wire.resetPulse = f.pulse;
            if (event.op == Op::Reset) {
                f.wire.resetPulse.reset();
                if (event.speed == fast || f.disturbExit) {
                    f.secondFast = f.wire.devices[1].fast;
                    f.secondPresent = f.wire.devices[1].participating;
                    f.secondUnknown = f.wire.devices[1].speedUnknown;
                }
            }
        };
        CHECK(bus.bind({port, nullptr, 0, false, clientSelection}).ok());
    }

    MasterState state() const { return port.master(port.context); }
    BusRequest job() const { return {bus.binding(), 1, {time.caller, INT32_MAX}, limits}; }
    Transfer run(Entry entry = Entry::Match, bool broadcast = false) {
        Session session;
        const OverdriveRequest request{line, entry, line.standard ? target : dedicated, broadcast};
        return session.transition(bus, job(), request);
    }
    const Event& last() const { CHECK(trace.size); return trace.events[trace.size - 1]; }
};

// Literal wire expectation. Count every opcode and ROM bit, including
// the third slot of each search triplet. No Resume or memory opcode.
void traceEntry(Entry entry) {
    const bool only = entry == Entry::Direct;
    Fixture f(only);
    const auto& rom = only ? dedicated : target;
    f.time.caller = UINT32_MAX - 100;
    const auto result = f.run(entry, true);
    CHECK(result.status().ok() && result.rxBytes == 0);
    CHECK(result.txBytes == (only ? 10u : entry == Entry::Skip ? 11u : 19u));
    CHECK(!f.state().lease && f.state().generation == 3 && f.time.caller < 100000);
    CHECK(f.secondFast == (entry == Entry::Skip) && f.secondPresent == f.secondFast);
    CHECK(!f.wire.devices[1].fast);
    CHECK(f.trace.size == f.trace.total);
    std::size_t i{};
    const auto* key = f.trace.events[0].leaseAfter;
    CHECK(key);
    const auto next = [&](Op op, WireSpeed speed) -> const Event& {
        CHECK(i < f.trace.size);
        const auto& e = f.trace.events[i++];
        CHECK(e.op == op && e.speed == speed && e.reply.status.ok());
        CHECK(e.leaseBefore == (op == Op::Acquire ? nullptr : key));
        CHECK(e.leaseAfter == (op == Op::Unlock ? nullptr : key));
        return e;
    };
    const auto byte = [&](std::uint8_t b, WireSpeed speed) {
        for (unsigned bit = 0; bit < 8; ++bit)
            CHECK(next(Op::WriteBit, speed).argument == bool(b & (1u << bit)));
    };
    next(Op::Acquire, normal);
    next(Op::Select, normal);
    if (!only) {
        next(Op::Reset, normal);
        byte(entry == Entry::Match ? 0x69 : 0x3c, normal);
    }
    CHECK(next(Op::Speed, fast).argument);
    if (entry == Entry::Match)
        for (auto b : rom) byte(b, fast);
    next(Op::Reset, fast);
    byte(0xf0, fast);
    for (unsigned n = 0; n < 64; ++n) {
        const auto& e = next(Op::Triplet, fast);
        const auto bit = bool(rom[n / 8] & (1u << (n % 8)));
        const bool split = entry == Entry::Skip && n == 55;
        CHECK(e.data[0] == (bit && !split) && e.data[1] == (!bit && !split));
        CHECK(e.data[2] == bit && e.transferred == 3);
    }
    next(Op::Reset, fast);
    byte(0x55, fast);
    for (auto b : rom) byte(b, fast);
    CHECK(!next(Op::Speed, normal).argument);
    if (!only) next(Op::Reset, normal);
    next(Op::Unlock, normal);
    CHECK(i == f.trace.size);
}

void admission() {
    Fixture f;
    Session wrong;
    CHECK(wrong.transition(f.bus, f.job(), {f.line, Entry::Match, peer}).status().is(Err::UnsupportedProfile));
    CHECK(f.run(Entry::Skip).status().is(Err::Protected));
    CHECK(f.run(Entry::Direct).status().is(Err::UnsupportedProfile));
    CHECK(f.run(static_cast<Entry>(0xa5)).status().is(Err::UnsupportedProfile));
    CHECK(!f.trace.total);
    TransportPlan work{};
    TransportBounds bounds{};
    const OverdriveRequest request{f.line, Entry::Match, target};
    CHECK(planTransition(f.port, request, false, work, bounds).ok());
    auto shortJob = f.job();
    shortJob.deadline.budgetUs = bounds.jobUs - 1;
    Session shortCall;
    CHECK(shortCall.transition(f.bus, shortJob, request).status().is(Err::Timeout));
    f.port.overdrive = false;
    f.port.speed = nullptr;
    CHECK(f.bus.bind({f.port, nullptr, 0, false, clientSelection}).ok());
    CHECK(f.run().status().is(Err::UnsupportedProfile) && !f.trace.total);
    Fixture bad;
    bad.line.capability = Capability::Unsupported;
    CHECK(bad.run().status().is(Err::UnsupportedProfile));
    bad.line.capability = Capability::Dual;
    ++bad.wire.owner.envelopeId;
    CHECK(bad.run().status().is(Err::StaleBinding) && !bad.trace.total);
    // Both speeds share the same physical devices.
    LinePart member{ProfileId::Ds2431A2Plus, 1};
    LinePopulation population{&member, 1, 5000, 5000, 0, 70, 2000, 500, 10000, 1700, true, true, true};
    Fixture counted;
    counted.line.standard->population = &population;
    CHECK(estimate(counted.port, {}, bounds).ok());
    const OverdriveRequest partial{counted.line, Entry::Match, target};
    CHECK(planTransition(counted.port, partial, false, work, bounds).is(Err::StaleBinding));
#if ONEWIRE_EEPROM_PROFILE_DS28E05
    // The library already switches and parks a line declared for DS28E05.
    LinePart direct{ProfileId::Ds28e05, 1};
    const LinePopulation owned{&direct, 1, 3300, 3300, -40, 85, 800, 1000, 0, 0, true, true, true};
    Fixture declared(true);
    declared.line.fast.population = &owned;
    CHECK(declared.bus.end().ok() && declared.bus.bind({declared.port, nullptr, 0, false, clientSelection}).ok());
    CHECK(declared.run(Entry::Direct).status().is(Err::UnsupportedProfile));
    CHECK(declared.run(Entry::Recover).status().is(Err::UnsupportedProfile) && !declared.trace.total);
#endif
    Fixture only(true);
    CHECK(only.run().status().is(Err::UnsupportedProfile));
    CHECK(only.run(Entry::Skip, true).status().is(Err::UnsupportedProfile) && !only.trace.total);
    CHECK(only.bus.recover(only.job()).status().is(Err::UnsupportedProfile) && !only.trace.total);
    CHECK(only.bus.checkTarget(only.job(), dedicated).status().is(Err::UnsupportedProfile));
    CHECK(!only.trace.total);
    Fixture absent;
    absent.wire.devices[0].present = absent.wire.devices[1].present = false;
    CHECK(absent.run().status().is(Err::NoDevice) && absent.last().op == Op::Unlock);
    Fixture missing;
    missing.wire.devices[0].present = false;
    CHECK(missing.run(Entry::Skip, true).status().is(Err::NoDevice));
    CHECK(missing.last().op == Op::Quarantine);
    Fixture lone(false, false);
    CHECK(lone.run(Entry::Skip).status().ok());
}

void parkedController() {
    for (auto op : {Op::Reset, Op::ReadBit, Op::Write, Op::Triplet}) {
        for (bool roundTrip : {false, true}) {
            Fixture f(true, false, true);
            char key{};
            TransportCall raw;
            bool present = true;
            CHECK(raw.open(f.port, {1, 0, roundTrip ? 4u : 1u}, limits, f.job().deadline, 1, &key).ok());
            if (roundTrip) {
                CHECK(raw.setSpeed(fast).ok());
                present = false;
                CHECK(raw.reset(present).ok() && present);
                CHECK(raw.setSpeed(normal).ok());
            }
            const auto before = f.trace.total;
            Triplet bits{};
            const auto status = op == Op::Reset ? raw.reset(present) :
                                op == Op::ReadBit ? raw.readBit(present) :
                                op == Op::Write ? raw.writeBlock(dedicated.data(), 1) :
                                raw.triplet(false, bits);
            CHECK(status.is(Err::UnsupportedProfile) && present && f.trace.total == before);
            CHECK(raw.finish().status().is(Err::UnsupportedProfile));
            CHECK(f.trace.total == before + 1 && f.last().op == Op::Unlock && !f.state().lease);
        }
    }
}

void recovery(Fixture& f, bool only = false) {
    const auto key = f.state().lease;
    CHECK(key && f.state().assist == Assist::Uncertain);
    CHECK(f.last().op == Op::Quarantine || f.last().fault == Fault::BridgeReset);
    const auto begin = f.trace.size;
    CHECK(!f.run(only ? Entry::Direct : Entry::Match).status().ok());
    CHECK(f.trace.size == begin);
    CHECK(f.run(Entry::Recover).status().ok() && !f.state().lease);
    unsigned resets{};
    for (auto i = begin; i < f.trace.size; ++i) {
        const auto& e = f.trace.events[i];
        CHECK(e.leaseBefore == key && e.op != Op::Acquire);
        if (e.op == Op::Reset) {
            CHECK(e.speed == (only ? fast : normal));
            ++resets;
        }
    }
    CHECK(resets == 1 && f.last().op == Op::Unlock);
}

void borrowedLease() {
    for (bool fail : {false, true}) {
        Fixture f(false, true, true);
        char key{};
        const Dispatch take{f.port.line, &key, ProtocolPhase::Select, 50, 10};
        CHECK(f.port.acquire(f.port.context, take).status.ok());
        CHECK(f.port.select(f.port.context, take).status.ok());
        auto job = f.job();
        job.lease = BorrowedLease{&key, job.binding, job.connection, f.state().generation, job.deadline};
        if (fail) f.bridge.faults[0] = {4, Fault::Fail};
        Session session;
        const auto result = session.transition(f.bus, job, {f.line, Entry::Match, target});
        CHECK(result.status().ok() == !fail && f.state().lease == &key);
        if (fail) {
            CHECK(f.state().assist == Assist::Uncertain);
            // Lost select reply after the backend confirmed Off and
            // physically selected standard. No recovery reset yet.
            f.bridge.faults[1] = {f.trace.total + 1, Fault::LongSelect, 0, Err::Transport};
            Session failed;
            CHECK(!failed.transition(f.bus, job, {f.line, Entry::Recover}).status().ok());
            CHECK(f.state().lease == &key && f.state().assist == Assist::Uncertain);
            Session restore;
            CHECK(restore.transition(f.bus, job, {f.line, Entry::Recover}).status().ok());
        }
        CHECK(f.state().lease == &key && f.state().assist == Assist::Off);
        for (std::size_t i = 2; i < f.trace.size; ++i)
            CHECK(f.trace.events[i].op != Op::Acquire && f.trace.events[i].op != Op::Unlock);
        Dispatch release = take;
        release.phase = ProtocolPhase::Cleanup;
        CHECK(f.port.unlock(f.port.context, release).status.ok());
    }
}

void interveningSearch() {
    Fixture f(false, true, true);
    Session live;
    CHECK(live.openSession(f.bus, f.job(), {1, 0, 200}).ok());
    Selection old{};
    CHECK(live.checkTarget(target).ok() && live.selectRom(target, old).ok() && live.selected(old));
    const auto before = f.trace.total;
    // A caller cannot insert a mode change inside an existing session.
    CHECK(live.transition(f.bus, f.job(), {f.line, Entry::Match, target}).status().is(Err::Busy));
    CHECK(f.trace.total == before && live.selected(old));
    CHECK(live.checkTarget(peer).ok() && !live.selected(old));
    const auto searched = f.trace.total;
    CHECK(live.selectRom(target, old, RomCommand::Resume).is(Err::UnsupportedProfile));
    CHECK(f.trace.total == searched && !live.finishSession().status().ok());
}

void interruptions() {
    // Block version: acquire/select/reset/69/switch/ROM/reset/F0/
    // 64 triplets/reset/55+ROM/switch/reset/unlock.
    for (std::size_t event : {3u, 4u, 5u, 6u, 7u, 71u, 72u, 73u, 74u, 75u}) {
        Fixture f(false, true, true);
        f.bridge.faults[0] = {event, Fault::Fail};
        const auto result = f.run();
        CHECK(result.primary.is(Err::Transport) && result.cleanup && !result.cleanup->ok());
        CHECK(f.trace.total == event + 2);
        recovery(f);
    }
    for (bool standalone : {true, false}) {
        Fixture f(false, true, true);
        f.bridge.faults[0] = {4, Fault::Fail};
        CHECK(f.run(Entry::Skip, true).primary.is(Err::Transport));
        const auto key = f.state().lease;
        CHECK(key && f.wire.devices[1].fast);
        f.bridge.faults[1] = {f.trace.total + 1, Fault::LongSelect, 0, Err::Transport};
        const auto failed = standalone ? f.bus.recover(f.job()) : f.run(Entry::Recover);
        CHECK(failed.primary.is(Err::Transport) && f.state().lease == key);
        CHECK(f.wire.devices[1].fast);
        recovery(f);
        CHECK(!f.wire.devices[1].fast);
    }
    Fixture directLine(true, false, true);
    directLine.bridge.faults[0] = {2, Fault::Fail};
    CHECK(!directLine.run(Entry::Direct).status().ok());
    recovery(directLine, true);
    Fixture lost(false, true, true);
    lost.bridge.faults[0] = {4, Fault::BridgeReset};
    CHECK(!lost.run().status().ok() && lost.trace.total == 5);
    recovery(lost);
    Fixture late(false, true, true);
    late.time.caller = UINT32_MAX - 100;
    TransportPlan plan{};
    TransportBounds bounds{};
    OverdriveRequest request{late.line, Entry::Match, target};
    CHECK(planTransition(late.port, request, false, plan, bounds).ok());
    auto job = late.job();
    job.deadline.budgetUs = bounds.jobUs;
    late.bridge.pause = FakeBus::Pause{5, job.deadline.startUs + bounds.jobUs - 100};
    Session session;
    CHECK(session.transition(late.bus, job, request).primary.is(Err::Timeout));
    CHECK(!session.speed() && late.trace.total == 6);
    CHECK(!session.finishPoweredSlot({}, 7).status.ok() && late.trace.total == 6);
    recovery(late);
}

void resetWindows() {
    // Both peers enter overdrive on Skip. Observe the device before recovery,
    // even when a pulse in the other speed's window faults the callback.
    for (bool exiting : {false, true}) {
        Fixture f(false, true, true);
        f.disturbExit = exiting;
        const auto ns = exiting ? 80000u : 480000u;
        f.pulse = TimingWindow{ns, ns};
        CHECK(f.run(Entry::Skip, true).primary.is(Err::LineFault));
        CHECK(f.secondFast == exiting && !f.secondUnknown && !f.secondPresent);
        f.pulse.reset();
        recovery(f);
        CHECK(!f.wire.devices[1].speedUnknown && !f.wire.devices[1].fast);
    }
    for (unsigned us = 81; us <= 479; ++us) {
        Fixture f(false, true, true);
        f.pulse = TimingWindow{us * 1000, us * 1000};
        CHECK(f.run().primary.is(Err::LineFault) && f.trace.total == 8);
        CHECK(f.secondUnknown && !f.secondPresent && !f.secondFast);
        recovery(f);
        CHECK(!f.wire.devices[1].speedUnknown && f.wire.devices[1].participating);
    }
    for (auto pulse : {TimingWindow{79999, 80001}, TimingWindow{479999, 480001},
                       TimingWindow{480000, 480000}}) {
        Fixture f(false, true, true);
        f.pulse = pulse;
        CHECK(f.run().primary.is(Err::LineFault) && f.trace.total == 8);
        CHECK(f.secondUnknown == (pulse.minNs < 480000) && !f.secondFast && !f.secondPresent);
        recovery(f);
    }
    Fixture exit(false, true, true);
    exit.disturbExit = true;
    exit.pulse = TimingWindow{479999, 480001};
    CHECK(exit.run().primary.is(Err::LineFault));
    CHECK(exit.secondUnknown && !exit.secondFast && !exit.secondPresent);
    exit.pulse.reset();
    recovery(exit);
    // On the same wire a low-voltage DS28E04-100 still needs 504 us.
    Wire wire;
    auto& e04 = wire.devices[1];
    wire.devices[0].present = e04.present = e04.ds28e04 = true;
    for (auto mv : {4499u, 4500u, 4501u}) {
        wire.supplyMv = mv;
        wire.devices[0].fast = e04.fast = true;
        // A shorter low can preserve speed without establishing presence.
        CHECK(!wire.reset({47999, 48000}, true) && e04.fast && !e04.participating);
        CHECK(wire.reset({48000, 48000}, true) && wire.devices[0].participating);
        CHECK(e04.fast && e04.participating == (mv > 4500));
        CHECK(wire.reset({53000, 80000}, true) && e04.fast && e04.participating);
        CHECK(wire.reset({480000, 480000}, false));
        CHECK(wire.devices[0].participating && !wire.devices[0].fast);
        CHECK(e04.speedUnknown == (mv <= 4500) && e04.participating == (mv > 4500));
        if (mv <= 4500) {
            CHECK(!wire.reset({80000, 80000}, true) && e04.speedUnknown && !e04.participating);
            CHECK(wire.reset({503999, 504000}, false) && e04.speedUnknown && !e04.participating);
        }
        CHECK(wire.reset({504000, 504000}, false) && e04.participating && !e04.speedUnknown);
    }
    Fixture edges;
    Review review(edges.port.line, 1, 1);
    review.sheet.errorNs = fixed(0);
    review.fast.resetLowNs = 80000;
    review.standard.resetLowNs = 480000;
    const auto exact = review.evaluate(target);
    CHECK(exact);
    edges.line = *exact;
    CHECK(edges.run().status().ok());
    review.sheet.errorNs = fixed(1);
    CHECK(!review.evaluate());
}

void worksheets() {
    Fixture f;
    const auto route = f.port.line;
    // At 2.5 MHz all fast edges fit. Standard one and slot need half ticks.
    Review shared(route, 1);
    shared.sheet.clockHz = fixed(2500000);
    shared.sheet.errorNs = fixed(0);
    shared.fast = {60000, 50000, 8800, 9200, 1200, 1200, 1600, 16000};
    CHECK(!shared.evaluate());
    shared.standard.writeOneNs = 7200;
    CHECK(!shared.evaluate());
    shared.standard.slotNs = 75200;
    CHECK(shared.evaluate());
    shared.standard.writeOneNs = 7000;
    CHECK(!shared.evaluate());
    for (unsigned id = 1; id <= 6; ++id) {
        Review r(route, id, 0, 4500);
        CHECK(r.evaluate());
        r.fast.resetLowNs = 80000;
        CHECK(!r.evaluate());
        r.sheet.errorNs = fixed(0);
        CHECK(r.evaluate());
        r.standard.resetLowNs = 480000;
        CHECK(bool(r.evaluate()) == (id != 3));
        r.standard.resetLowNs = 504000;
        r.fast.resetLowNs = 48000;
        CHECK(bool(r.evaluate()) == (id != 3));
        r.fast.resetLowNs = 53000;
        CHECK(r.evaluate());
    }
    Review readLow(route, 5, 0, 4500);
    readLow.sheet.errorNs = fixed(0);
    readLow.sheet.sampleMarginNs = fixed(10);
    readLow.fast.readSampleNs = 2200;
    readLow.fast.readLowNs = 1900;
    CHECK(readLow.evaluate());
    readLow.fast.readLowNs = 2000;
    CHECK(!readLow.evaluate());

    Review high(route, 3, 0, 4501);
    high.sheet.errorNs = fixed(0);
    high.standard.resetLowNs = 480000;
    high.fast.resetLowNs = 48000;
    CHECK(high.evaluate());
    Review recoveryTime(route, 2);
    recoveryTime.sheet.errorNs = fixed(0);
    recoveryTime.sheet.resetIdleNs = fixed(5100);
    recoveryTime.standard.resetLowNs = 641000;
    CHECK(!recoveryTime.evaluate());
    recoveryTime.sheet.resetIdleNs = fixed(10100);
    recoveryTime.standard.resetLowNs = 960000;
    CHECK(recoveryTime.evaluate());
    recoveryTime.standard.resetLowNs = 961000;
    CHECK(!recoveryTime.evaluate());
    CHECK(!Review(route, 1, 5).evaluate());
    CHECK(!Review(route, 1, 4, 2999).evaluate());
    CHECK(!Review(route, 1, 7).evaluate() && !Review(route, 7, 1).evaluate());
    CHECK(!Review(route, 1, 99).evaluate() && !Review(route, 7, 0, 5000).evaluate());
    for (unsigned i = 0; i < 10; ++i) {
        Review r(route, 1, 2, 5000);
        CHECK(r.evaluate());
        if (i == 0) r.approvedFast = normal;
        if (i == 1) r.fastQualification = r.sheet.qualification;
        if (i == 2) ++r.sheet.pullup.actual;
        if (i == 3) ++r.sheet.loadedPf.maximum;
        if (i == 4) r.sheet.clockHz = fixed(1000000);
        if (i == 5) r.fast.mode = Waveform::Mode::Legacy;
        if (i == 6) r.fast.slotNs = 7000;
        if (i == 7) r.fast.readSampleNs = 2000;
        if (i == 8) r.sheet.startupUs = fixed(1999);
        if (i == 9) r.standard.writeOneNs = 4000;
        CHECK(!r.evaluate());
    }
    CHECK(!f.trace.total);
}

void cursor(bool interrupted) {
    Fixture f(false, true, true);
    SearchCursor path{};
    RomObservation seen{};
    CHECK(f.bus.search(f.job(), path, &seen, 1).canResume);
    if (interrupted) {
        f.bridge.faults[0] = {f.trace.total + 4, Fault::Fail};
        CHECK(f.run(Entry::Skip, true).primary.is(Err::Transport));
        CHECK(f.wire.devices[1].fast);
        recovery(f);
        CHECK(!f.wire.devices[1].fast);
    } else {
        CHECK(f.run().status().ok());
    }
    const auto start = f.trace.total;
    CHECK(f.bus.search(f.job(), path, &seen, 1).transfer.status().is(Err::StaleBinding));
    CHECK(f.trace.total == start + 3 && f.last().op == Op::Unlock);
}

void copyAdmission() {
    Time time;
    Upstream upstream;
    FakeBus bridge(time, upstream, Power::ExternalCutoff);
    auto port = bridge.port(0);
    port.callbackUs = 50000;
    auto line = Review(port.line, 1).evaluate();
    CHECK(line);
    auto circuit = syntheticCircuit(port.line);
    circuit.releaseUs = 10010;
    circuit.pullupMilliOhm = 1000000;
    port.circuit = &circuit;
    const auto* part = resolveProfile({ProfileId::Ds2431A2Plus, 1}, target);
    CHECK(part && part->copy);
    TransportPlan plan{1, 0, 2, 0, part->copy};
    TransportBounds bounds{};
    port.envelope = line->initial();
    CHECK(estimate(port, plan, bounds).ok());
    port.envelope = &line->fast;
    CHECK(!estimate(port, plan, bounds).ok());
    circuit.speed = port.supply->speed = plan.copy->speed = fast;
    plan.copy->offsetUs = part->overdriveOffsetUs;
    CHECK(estimate(port, plan, bounds).is(Err::PowerUnavailable));
    CHECK(!bridge.trace.total);
}
} // namespace

int main(int argc, char** argv) {
    // CTest supplies the requested option independently of the compiled registry.
    constexpr ProfileId parts[]{ProfileId::Ds24b33A, ProfileId::Ds28e07, ProfileId::Ds2433, ProfileId::Ds2430a,
                                ProfileId::Ds28ec20, ProfileId::Ds28ec20A, ProfileId::Ds28e04, ProfileId::Ds28e05,
                                ProfileId::Tmf0008, ProfileId::Tmf0020, ProfileId::Tmf0064,
                                ProfileId::Ds2502, ProfileId::Ds2505, ProfileId::Ds2506,
                                ProfileId::Ds28e54, ProfileId::Ds2432, ProfileId::Gx2431, ProfileId::Gxe00, ProfileId::Gx2505};
    CHECK(argc == 1 + int(std::size(parts)));
    ProfileId ids[4 + std::size(parts)]{ProfileId::Ds2431A1, ProfileId::Ds2431A2Plus,
                                       ProfileId::Ds2431Unmarked, ProfileId::Ds24b33};
    std::size_t count = 4;
    int index = 1;
    for (auto part : parts) {
        const auto* arg = argv[index++];
        CHECK((arg[0] == '0' || arg[0] == '1') && !arg[1]);
        if (arg[0] == '1') ids[count++] = part;
    }
    CHECK(matchesSelection(ids, count, normal) && clientSelection.matches());
    traceEntry(Entry::Match);
    traceEntry(Entry::Skip);
    traceEntry(Entry::Direct);
    admission();
    parkedController();
    borrowedLease();
    interveningSearch();
    interruptions();
    resetWindows();
    worksheets();
    cursor(false);
    cursor(true);
    copyAdmission();
    return 0;
}
