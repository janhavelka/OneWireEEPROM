// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/OneWireEEPROM.h>
#include "support/MasterConformance.h"
#include "support/TestLine.h"

#include <cstdio>
#include <initializer_list>
#include <limits>
#include <type_traits>
#include <utility>

namespace {
using namespace onewireeeprom;
int failures = 0;
#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); ++failures; \
} } while (false)

constexpr auto error = Status::Error(Err::Transport, "fault", -42);
constexpr auto late = Status::Error(Err::Timeout, "late", -13);
constexpr auto maximum = std::numeric_limits<std::uint32_t>::max();
constexpr CopyRequirement row{800, 2800, 5250, 5, 10000};
constexpr CopyRequirement page{2000, 2800, 5250, 0, 5000};
constexpr TransportPlan one{1, 0, 1};
constexpr TransportPlan copy{1, 0, 0, 0, row};
constexpr int key = 1, other = 2;
static_assert(!std::is_copy_constructible_v<TransportCall> && !std::is_move_constructible_v<TransportCall>);
static_assert(std::is_same_v<decltype(Transport::finalSlot), Control>);
static_assert(!std::is_invocable_v<decltype(Transport::finalSlot), void*, const Dispatch&, unsigned>);
static_assert(!std::is_invocable_v<decltype(Transport::arm), void*, const Dispatch&, bool, unsigned, unsigned>);

// Check overload resolution without ever running a dangling borrow.
struct Open {
    template<class T>
    auto operator()(T&& port) const -> decltype(std::declval<TransportCall&>().open(
        std::forward<T>(port), one, {}, {}, 1, &key));
};
static_assert(std::is_invocable_v<Open, Transport&> && std::is_invocable_v<Open, const Transport&>);
static_assert(!std::is_invocable_v<Open, Transport>);
static_assert(!std::is_invocable_v<Open, const Transport>);

// Scripted callback observations only. No devices, bridge protocol or wire model.
struct Probe {
    Line line{this, 0, 9};
    CopyCircuit circuit{test::syntheticCircuit(line)};
    OwnerState live{4, 9, false, true};
    MasterState state{this, 1, nullptr, line, WireSpeed::Standard, false, Assist::Off};
    std::uint32_t now{}, step{1}, edge{}, duration{}, independent{}, armDelay{1};
    std::uint32_t ownerUs{}, afterUnlockUs{}, beforeTriggerUs{};
    std::uint32_t budget[20]{};
    unsigned calls{}, locks{}, unlocks{}, selects{}, slots{}, searches{}, arms{}, sent{}, drains{}, disarms{};
    unsigned holds{}, owners{}, recoveries{}, delayAfterSlot{}, clockSamples{};
    bool presence{true}, lastBit{}, cancelOnArm{}, cancelOnTrigger{}, losePower{}, shortHold{};
    bool incoming[2]{true, false};
    Triplet observation{};
    Status unlockStatus{}, disarmStatus{}, releaseStatus{};
    Reply final{Status::Ok(), ProtocolPhase::Copy, 1, CopyState::Possible};
    std::optional<Reply> inject{};
    TransportCall* nested{};

    Reply next(const Dispatch& d, std::size_t count = 0) {
        CHECK(calls < 20 && d.limitUs > 0);
        if (calls < 20) budget[calls++] = d.remainingUs;
        now += step;
        if (inject) {
            const auto response = *inject;
            inject.reset();
            return response;
        }
        return {Status::Ok(), d.phase, count};
    }

    static Probe& get(void* p) { return *static_cast<Probe*>(p); }

    Reply release(const Dispatch& d) {
        auto r = next(d);
        r.armId = d.armId;
        r.floorUs = d.supply->activationUs;
        r.heldUs = duration - (shortHold ? 1u : 0u);
        r.safeUs = duration;
        return r;
    }

    void qualify(Transport& t, const LineEnvelope& e) {
        live.envelopeId = e.id;
        live.poweredUs = e.startupUs;
        t.envelope = &e;
        t.callbackUs = 2000;
    }

    Transport basic() {
        Transport t{};
        t.context = t.ownerContext = this;
        t.line = line;
        t.tickUs = 1;
        t.callbackUs = 4;
        t.owner = [](void* p) {
            auto& x = get(p);
            ++x.owners;
            x.now += x.ownerUs + (x.unlocks ? x.afterUnlockUs : 0u);
            if (x.state.assist == Assist::Active) ++x.holds;
            return x.live;
        };
        t.master = [](void* p) { return get(p).state; };
        t.nowUs = [](void* p) { return get(p).now; };
        t.acquire = [](void* p, const Dispatch& d) {
            auto& x = get(p);
            ++x.locks;
            auto r = x.next(d);
            if (r.status.ok()) {
                x.state.lease = d.lease;
                x.state.reserved = d.line;
            }
            return r;
        };
        t.unlock = [](void* p, const Dispatch& d) {
            auto& x = get(p);
            ++x.unlocks;
            CHECK(x.state.assist == Assist::Off && x.state.lease == d.lease);
            auto r = x.next(d);
            r.status = x.unlockStatus;
            if (r.status.ok()) {
                x.state.lease = nullptr;
                x.state.reserved.reset();
            }
            return r;
        };
        t.quarantine = [](void* p) { get(p).state.assist = Assist::Uncertain; };
        t.recover = [](void* p, const Dispatch& d) {
            auto& x = get(p);
            ++x.recoveries;
            x.state.assist = Assist::Off;
            return x.next(d);
        };
        t.reset = [](void* p, const Dispatch& d) {
            auto& x = get(p);
            auto r = x.next(d);
            if (r.status.ok()) r.sample = x.presence;
            return r;
        };
        t.readBit = [](void* p, const Dispatch& d) {
            auto& x = get(p);
            auto r = x.next(d, 1);
            if (r.status.ok()) r.sample = x.incoming[x.slots % 2];
            ++x.slots;
            return r;
        };
        t.writeBit = [](void* p, const Dispatch& d, bool bit) {
            auto& x = get(p);
            ++x.slots;
            x.lastBit = bit;
            if (x.nested) CHECK(x.nested->writeBit(false).is(Err::Busy));
            return x.next(d, 1);
        };
        t.wait = [](void* p, const Dispatch& d, std::uint32_t us) {
            auto& x = get(p);
            x.duration = us;
            if (x.step) x.now += us;
            return x.next(d);
        };
        return t;
    }

    Transport blocks() {
        auto t = basic();
        t.maxTxBytes = 2;
        t.maxRxBytes = 3;
        t.writeBlock = [](void* p, const Dispatch& d, const std::uint8_t* src, std::size_t n) {
            CHECK(src[0] == 0x96);
            return get(p).next(d, n);
        };
        t.readBlock = [](void* p, const Dispatch& d, std::uint8_t* dst, std::size_t n) {
            dst[0] = 0x69;
            return get(p).next(d, n);
        };
        return t;
    }

    Transport bridge(bool shared = true) {
        auto t = blocks();
        t.shared = shared;
        t.upstreamUs = 2;
        if (shared) t.select = [](void* p, const Dispatch& d) {
            auto& x = get(p);
            CHECK(x.state.lease == d.lease && x.state.assist == Assist::Off);
            ++x.selects;
            x.state.route = d.line;
            x.state.speed = WireSpeed::Standard;
            x.state.apu = false;
            return x.next(d);
        };
        t.overdrive = t.activePullup = t.triplet = true;
        t.speed = [](void* p, const Dispatch& d, WireSpeed speed) {
            get(p).state.speed = speed;
            return get(p).next(d);
        };
        t.apu = [](void* p, const Dispatch& d, bool enabled) {
            get(p).state.apu = enabled;
            return get(p).next(d);
        };
        t.search = [](void* p, const Dispatch& d, bool preferred) {
            auto& x = get(p);
            ++x.searches;
            x.lastBit = preferred;
            const bool overrideReply = x.inject.has_value();
            auto r = x.next(d, 3);
            if (!overrideReply) r.bits = x.observation;
            return r;
        };
        return t;
    }

    Transport powered() {
        auto t = basic();
        live.envelopeId = circuit.envelopeId;
        t.circuit = &circuit;
        t.switched = t.autonomous = true;
        t.supply = CopySupply{800, 2800, 5250, 5, 10005};
        t.arm = [](void* p, const Dispatch& d, bool bit, std::uint32_t us) {
            auto& x = get(p);
            ++x.arms;
            x.lastBit = bit;
            x.duration = us;
            x.state.assist = Assist::Armed;
            x.live.cancelled = x.cancelOnArm;
            x.now += x.armDelay - 1;
            auto r = x.next(d);
            r.armId = x.arms;
            return r;
        };
        t.disarm = [](void* p, const Dispatch& d) {
            auto& x = get(p);
            ++x.disarms;
            auto r = x.next(d);
            r.armId = d.armId;
            r.status = x.disarmStatus;
            x.state.assist = Assist::Off; // Even a conflicting Off snapshot must not mask failure.
            return r;
        };
        t.finalSlot = [](void* p, const Dispatch& d) {
            auto& x = get(p);
            CHECK(x.state.assist == Assist::Armed && x.state.lease == d.lease);
            ++x.sent;
            x.next(d);
            x.edge = x.now;
            x.live.cancelled = x.cancelOnTrigger;
            if (x.final.copy != CopyState::Unsent || x.final.count) x.state.assist = Assist::Active;
            auto r = x.final;
            r.armId = d.armId;
            return r;
        };
        t.complete = [](void* p, const Dispatch& d) {
            auto& x = get(p);
            ++x.drains;
            x.independent += x.duration;
            x.now += x.duration;
            auto r = x.release(d);
            r.status = x.releaseStatus;
            x.state.assist = x.losePower ? Assist::Uncertain : Assist::Off;
            return r;
        };
        return t;
    }
};

Status start(TransportCall& call, const Transport& t, TransportPlan plan = one,
             const void* lease = &key) {
    TransportBounds bounds{};
    auto status = estimate(t, plan, bounds);
    if (!status.ok()) return status;
    return call.open(t, plan, bounds, {Probe::get(t.context).now, bounds.jobUs}, 4, lease);
}

void qualifiedCallbacks() {
    for (unsigned i = 0; i < 3; ++i) {
        Probe p;
        auto t = p.bridge(false);
        auto line = test::testLine(t);
        p.qualify(t, line);
        if (i == 0) line.resetLow = {81000, 81000};
        if (i == 1) line.speed = WireSpeed::Overdrive;
        if (i == 2) line.apu = true;
        TransportCall call;
        CHECK(!start(call, t).ok());
        CHECK(!call.finish().status().ok() && !p.slots);
    }
    // At 75 us per slot the longest possible idle is 68 us after a
    // write-one and 13 us after a write-zero. Even one extra tick fails.
    struct Evidence {
        std::optional<bool> write;
        std::uint32_t idleNs, highNs, widthNs;
    };
    const Evidence impossible[]{
        {{}, UINT32_MAX, 305000, 240000},
        {{}, 5000, UINT32_MAX, 240000},
        {{}, 5000, 305000, 300000},
        {true, UINT32_MAX, 0, 0},
        {true, 75000, 0, 0},
        {true, 69000, 0, 0},
        {false, 14000, 0, 0},
    };
    for (const auto& test : impossible) {
        Probe p;
        auto t = p.basic();
        const auto line = test::testLine(t);
        p.qualify(t, line);
        TransportCall call;
        CHECK(start(call, t).ok());
        p.step = test.write ? 75u : 825u;
        Reply r{Status::Ok(), test.write ? ProtocolPhase::Select : ProtocolPhase::Reset};
        r.idleNs = test.idleNs;
        if (test.write) r.count = 1;
        else {
            r.beforeResetNs = 5000;
            r.resetHighNs = test.highNs;
            r.resetLow = TimingWindow{520000, 520000};
            r.presenceDelay = TimingWindow{60000, 60000};
            r.presenceWidth = TimingWindow{test.widthNs, test.widthNs};
        }
        p.inject = r;
        bool present{};
        CHECK(!(test.write ? call.writeBit(*test.write) : call.reset(present)).ok());
        const auto result = call.finish();
        CHECK(result.cleanup && !result.cleanup->ok() && !p.unlocks);
    }
    for (bool reset : {true, false}) {
        for (auto shortfall : {0u, 1u}) {
            Probe p;
            auto t = p.blocks();
            const auto line = test::testLine(t);
            p.qualify(t, line);
            TransportCall call;
            CHECK(start(call, t).ok());
            Reply reply{error, reset ? ProtocolPhase::Reset : ProtocolPhase::Read};
            reply.idleNs = 5000;
            if (reset) {
                reply.beforeResetNs = 5000;
                reply.resetLow = TimingWindow{520000, 520000};
                reply.resetHighNs = 305000;
            } else reply.count = 1;
            p.inject = reply;
            p.step = (reset ? 825u : 600u) - shortfall;
            bool present{};
            std::uint8_t dst[2]{};
            CHECK((reset ? call.reset(present) : call.readBlock(dst, 2)).is(Err::Transport));
            const auto result = call.finish();
            CHECK(result.primary.detail == -42 && result.cleanup && result.cleanup->ok() == !shortfall);
            CHECK(p.unlocks == (shortfall ? 0u : 1u));
            if (shortfall) CHECK(p.state.assist == Assist::Uncertain);
        }
    }
    // At 12 us a sampled zero contradicts 64 us of uninterrupted
    // high in the same 75 us slot. Test the final LSB-first byte too.
    for (bool block : {false, true}) {
        for (bool high : {false, true}) {
            Probe p;
            auto t = p.blocks();
            const auto line = test::testLine(t);
            p.qualify(t, line);
            t.readBlock = [](void* context, const Dispatch& d, std::uint8_t* dst, std::size_t n) {
                auto& x = Probe::get(context);
                dst[0] = x.incoming[0] ? 0x00 : 0xff;
                dst[1] = x.incoming[0] ? 0x80 : 0x7f;
                return x.next(d, n);
            };
            p.incoming[0] = high;
            TransportCall call;
            CHECK(start(call, t).ok());
            p.step = block ? 1200u : 75u;
            p.inject = Reply{Status::Ok(), block ? ProtocolPhase::Read : ProtocolPhase::Select,
                             block ? 2u : 1u};
            p.inject->idleNs = 64000;
            bool bit{};
            std::uint8_t bytes[2]{};
            const auto status = block ? call.readBlock(bytes, 2) : call.readBit(bit);
            CHECK(status.is(high ? Err::Ok : Err::Timeout));
            const auto result = call.finish();
            CHECK(result.cleanup && result.cleanup->ok() == high);
            CHECK(p.unlocks == (high ? 1u : 0u));
        }
    }
    // On a failed triplet there are no samples, but count still tells
    // whether the last completed slot was a read or a direction write.
    for (auto count : {2u, 3u}) {
        Probe p;
        auto t = p.bridge(false);
        const auto line = test::testLine(t);
        p.qualify(t, line);
        TransportCall call;
        CHECK(start(call, t).ok());
        p.step = count * 75;
        p.inject = Reply{error, ProtocolPhase::Select, count};
        p.inject->idleNs = 69000;
        Triplet bits{};
        CHECK(call.triplet(false, bits).is(Err::Transport));
        const auto result = call.finish();
        CHECK(result.cleanup && result.cleanup->ok() == (count == 2));
    }
    Probe p;
    auto t = p.blocks();
    const auto line = test::testLine(t);
    p.qualify(t, line);
    TransportCall call;
    CHECK(start(call, t).ok());
    p.step = 600;
    p.inject = Reply{Status::Ok(), ProtocolPhase::Stage, 2};
    p.inject->idleNs = 69000;
    const std::uint8_t command = 0x96;
    CHECK(call.writeBlock(&command, 1).is(Err::Protocol));
    const auto result = call.finish();
    CHECK(result.cleanup && !result.cleanup->ok() && !p.unlocks);
}

void descriptors() {
    Probe p;
    TransportBounds cost{};
    auto missing = [&](Transport t) {
        TransportCall c;
        CHECK(c.open(t, one, {}, {}, 4, &key).is(Err::InvalidArgument));
        CHECK(!c.finish().status().ok() && p.calls == 0 && p.owners == 0);
    };
    auto t = p.basic();
    CHECK(estimate(t, one, cost).ok());
    for (auto member : {&Transport::acquire, &Transport::unlock, &Transport::recover,
                        &Transport::reset, &Transport::readBit}) {
        auto broken = t;
        broken.*member = nullptr;
        missing(broken);
    }
    t.owner = nullptr; missing(t);
    t = p.basic(); t.nowUs = nullptr; missing(t);
    t = p.basic(); t.master = nullptr; missing(t);
    t = p.basic(); t.writeBit = nullptr; missing(t);
    t = p.basic(); t.wait = nullptr; missing(t);
    t = p.basic(); t.quarantine = nullptr; missing(t);
    t = p.basic(); t.tickUs = 0; missing(t);
    t = p.basic(); t.callbackUs = maximum; missing(t);
    t = p.basic(); t.line.channel = 2; missing(t);
    t = p.basic(); t.maxRxBytes = 1; missing(t);
    t = p.blocks(); t.maxTxBytes = 0; missing(t);
    t = p.bridge(); t.search = nullptr; missing(t);
    t = p.bridge(); t.triplet = false; missing(t);
    t = p.bridge(); t.select = nullptr; missing(t);
    t = p.bridge(); t.overdrive = false; missing(t);
    t = p.bridge(); t.apu = nullptr; missing(t);
    t = p.powered(); t.autonomous = false; missing(t);
    t = p.powered(); t.complete = nullptr; missing(t);
    t = p.powered(); t.disarm = nullptr; missing(t);
    t = p.powered(); t.arm = nullptr; missing(t);
    t = p.powered(); t.finalSlot = nullptr; missing(t);
    t = p.basic(); t.switched = true; missing(t);

    // GPIO, RMT, UART, DS2482-100, DS2482-800, DS2484, DS2480B capability
    // shapes only. The serial case has no whole-command triplet evidence.
    auto serial = p.blocks();
    serial.upstreamUs = 3;
    for (const auto& descriptor : {p.basic(), p.blocks(), serial, p.bridge(false),
                                   p.bridge(), p.bridge(false), serial}) {
        CHECK(estimate(descriptor, one, cost).ok());
        CHECK(estimate(descriptor, copy, cost).is(Err::PowerUnavailable));
        TransportCall call;
        bool present = false;
        CHECK(start(call, descriptor).ok() && call.reset(present).ok() && present);
        CHECK(call.finish().status().ok());
        p.calls = 0;
    }
}

void bounds() {
    Probe p;
    auto t = p.bridge();
    TransportPlan plan{3, 10, 2, 5};
    TransportBounds cost{};
    t.tickUs = 4;
    CHECK(estimate(t, plan, cost).ok() && !p.calls && !p.owners);
    // Acquire, route, two commands, wait and unlock. 6 * 4 + ceil(5/4) * 4.
    CHECK(cost.blockingUs == 32 && cost.jobUs == 116);
    CHECK(cost.wire.totalUs == 96 && cost.master.longestUs == 32 && cost.cpu.totalUs == 96);
    CHECK(cost.upstream.totalUs == 36 && cost.upstream.longestUs == 2 && !cost.power.totalUs);
    for (auto resource : {&TransportBounds::wire, &TransportBounds::master,
                          &TransportBounds::cpu, &TransportBounds::upstream}) {
        for (auto field : {&Occupancy::totalUs, &Occupancy::longestUs}) {
            TransportCall c;
            auto limits = cost;
            --((limits.*resource).*field);
            CHECK(c.open(t, plan, limits, {0, 1000}, 4, &key).is(Err::Timeout));
            CHECK(!c.finish().status().ok() && !p.calls);
        }
    }
    TransportCall shortCall, full;
    --cost.blockingUs;
    CHECK(shortCall.open(t, plan, cost, {0, 1000}, 4, &key).is(Err::Timeout) && !p.calls);
    ++cost.blockingUs;
    CHECK(full.open(t, plan, cost, {0, 1000}, 4, &key).ok());
    CHECK(full.writeBit(true).ok() && full.wait().ok() && p.duration == 8);
    CHECK(full.writeBit(false).ok() && full.finish().status().ok());
    CHECK(p.calls == 6 && p.budget[0] == 32 && p.budget[1] == 31 && p.budget[5] == 19);
    plan.borrowed = true;
    CHECK(estimate(t, plan, cost).ok() && cost.master.totalUs == cost.jobUs &&
          cost.master.longestUs == cost.jobUs && cost.cpu.longestUs < cost.jobUs);
    CHECK(cost.blockingUs == 28 && cost.upstream.totalUs == 18 && cost.upstream.longestUs == 2);
    CHECK(estimate(t, {1, 0, 0, 0, {}, true}, cost).ok() && cost.blockingUs == 8 &&
          !cost.upstream.totalUs && !cost.upstream.longestUs);
    CHECK(!estimate(t, {maximum, 1, 1}, cost).ok());
    CHECK(!estimate(t, {3, maximum, 1}, cost).ok());
    CHECK(!estimate(t, {1, 0, maximum}, cost).ok());
    CHECK(!estimate(t, {1, 0, 0, maximum}, cost).ok());
    CHECK(!estimate(t, {0}, cost).ok());
    CHECK(remaining({maximum - 3, 10}, 1) == 5 && remaining({0, 10}, 10) == 0);
    CHECK(!remaining({100, 8}, 99) && !remaining({0, 0x80000000u}, 1));
}

void deadlines() {
    Probe p;
    const auto t = p.basic();
    p.now = maximum;
    TransportCall c;
    CHECK(start(c, t, {1, 0, 2}).ok());
    CHECK(c.writeBit(true).ok());
    p.now += 7; // Seven left. The next callback and cleanup need eight.
    CHECK(c.writeBit(false).is(Err::Timeout) && p.slots == 1);
    CHECK(c.finish().status().is(Err::Timeout) && p.unlocks == 1 && p.budget[2] == 7);
    for (auto step : {0u, 5u}) {
        Probe q;
        auto backend = q.basic();
        TransportCall run;
        CHECK(start(run, backend, {1, 0, 0, 4}).ok());
        q.step = step;
        CHECK(run.wait().is(Err::Timeout));
        CHECK(run.finish().status().is(Err::Timeout) && q.calls == 3);
    }
    Probe stopped;
    const auto frozen = stopped.basic();
    TransportCall stalled;
    stopped.step = 0;
    CHECK(start(stalled, frozen).ok() && stalled.writeBit(false).is(Err::Timeout));
    CHECK(!stalled.finish().status().ok() && stopped.calls == 3);

    Probe checks;
    auto inclusive = checks.basic();
    checks.ownerUs = 1;
    checks.step = 2;
    TransportCall exact;
    CHECK(start(exact, inclusive).ok() && exact.writeBit(false).ok());
    checks.step = 1;
    CHECK(exact.finish().status().ok() && checks.now <= 12);

    Probe slow;
    auto backend = slow.basic();
    slow.step = 4;
    slow.afterUnlockUs = 1;
    TransportCall overrun;
    CHECK(start(overrun, backend).ok() && overrun.writeBit(false).ok());
    CHECK(overrun.finish().status().is(Err::Timeout) && slow.now == 13);

    // A later owner query taking one tick must not hide clock reversal.
    for (bool delay : {true, false}) {
        Probe reversal;
        auto backwards = reversal.basic();
        reversal.now = 100;
        reversal.ownerUs = 1;
        backwards.wait = [](void* context, const Dispatch& d, std::uint32_t) {
            return Probe::get(context).next(d);
        };
        TransportCall timed;
        CHECK(start(timed, backwards, {1, 0, 1, 4}).ok());
        reversal.step = maximum;
        CHECK((delay ? timed.wait() : timed.writeBit(false)).is(Err::Timeout));
        reversal.step = 1;
        CHECK(timed.finish().status().is(Err::Timeout));
    }

    // Neither acquisition, selection nor retained recovery may hide a
    // backwards tick behind a successful owner check.
    for (unsigned phase = 0; phase < 3; ++phase) {
        Probe q;
        auto t2 = q.bridge();
        q.ownerUs = 1;
        q.now = 100;
        auto plan = one;
        if (phase == 0) q.step = maximum;
        if (phase == 1) t2.select = [](void* context, const Dispatch& d) {
            auto& x = Probe::get(context);
            --x.now;
            return Reply{Status::Ok(), d.phase};
        };
        if (phase == 2) {
            plan.recovery = true;
            q.state.lease = &key;
            q.state.reserved = q.line;
            q.step = maximum;
        }
        TransportCall run;
        CHECK(start(run, t2, plan).is(Err::Timeout));
        q.step = 1;
        CHECK(!run.writeBit(false).ok() && !q.slots && run.finish().status().is(Err::Timeout));
    }

    Probe borrowed;
    auto port = borrowed.basic();
    borrowed.state.lease = &key;
    borrowed.state.reserved = borrowed.line;
    borrowed.ownerUs = 1;
    TransportCall held;
    CHECK(start(held, port, {1, 0, 1, 0, {}, true}).ok() && held.writeBit(true).ok());
    --borrowed.now;
    CHECK(held.finish().status().is(Err::Timeout) && !borrowed.unlocks);

    for (unsigned shortfall : {0u, 1u}) {
        Probe q;
        auto backend = q.basic();
        q.state.lease = &key;
        q.state.reserved = q.line;
        q.ownerUs = 1;
        q.step = 2;
        TransportCall run;
        CHECK(start(run, backend, {1, 0, 1, 0, {}, true}).ok());
        q.now += 3 + shortfall; // Slot and final passive check each reserve four ticks.
        CHECK(run.writeBit(true).ok() == !shortfall);
        CHECK(q.slots == (shortfall ? 0u : 1u));
        CHECK(run.finish().status().ok() == !shortfall && !q.unlocks);
    }
}

void ordinary() {
    Probe p;
    auto t = p.basic();
    p.state.lease = &key;
    p.state.reserved = t.line;
    p.presence = false;
    TransportCall c;
    CHECK(start(c, t, {1, 0, 3, 0, {}, true}).ok());
    bool value = true;
    CHECK(c.reset(value).ok() && !value && p.state.generation == 1);
    CHECK(c.readBit(value).ok() && value);
    p.nested = &c;
    CHECK(c.writeBit(true).ok() && p.lastBit && p.slots == 2);
    CHECK(c.finish().status().ok() && !p.locks && !p.unlocks && p.state.lease == &key);

    for (const auto code : {Err::LineFault, Err::Timeout, Err::Transport}) {
        Probe q;
        auto backend = q.basic();
        TransportCall run;
        CHECK(start(run, backend).ok());
        q.inject = Reply{Status::Error(code, "fault", -1), ProtocolPhase::Reset};
        CHECK(run.reset(value).is(code) && value);
        CHECK(run.finish().phase == ProtocolPhase::Reset && q.unlocks == 1);
    }
    // Reset cannot establish a copy outcome or compare memory images.
    for (auto code : {Err::Uncertain, Err::VerifyMismatch, Err::StalePreimage, Err::ConflictingReads,
                      static_cast<Err>(255)}) {
        Probe q;
        auto backend = q.basic();
        TransportCall run;
        CHECK(start(run, backend).ok());
        q.inject = Reply{Status::Error(code, "impossible", -7), ProtocolPhase::Reset};
        CHECK(run.reset(value).is(Err::Protocol) && value);
        const auto result = run.finish();
        CHECK(result.primary.detail == -7 && result.phase == ProtocolPhase::Reset && q.unlocks == 1);
    }
    for (int fault = 0; fault != 4; ++fault) {
        Probe q;
        auto backend = q.basic();
        TransportCall run;
        CHECK(start(run, backend).ok());
        if (!fault) q.live.cancelled = true;
        if (fault == 1) q.live.authorized = false;
        if (fault == 2) ++q.live.connection;
        if (fault == 3) ++q.live.configuration;
        CHECK(run.writeBit(true).is(!fault ? Err::Cancelled : fault == 1 ? Err::Protected : Err::StaleBinding));
        CHECK(!run.finish().status().ok() && !q.slots && q.unlocks == 1);
    }
}

void blocks() {
    const std::uint8_t tx[]{0x96, 0x42, 0xf0};
    std::uint8_t rx[4]{};
    for (unsigned fault = 0; fault != 7; ++fault) {
        Probe p;
        auto t = p.blocks();
        TransportCall c;
        bool present{};
        CHECK(start(c, t, {1, 0, 3}).ok() && c.reset(present).ok());
        if (!fault) {
            CHECK(c.writeBlock(tx, 2).ok() && c.readBlock(rx, 3).ok() && rx[0] == 0x69);
            const auto result = c.finish();
            CHECK(result.status().ok() && result.txBytes == 2 && result.rxBytes == 3);
            continue;
        }
        const Status status = fault < 4 ? c.writeBlock(fault == 1 ? nullptr : tx, fault == 2 ? 0 : 3)
                                        : c.readBlock(fault == 4 ? nullptr : rx, fault == 5 ? 0 : 4);
        const auto result = c.finish();
        CHECK(status.is(Err::InvalidArgument) && p.calls == 3 && !result.status().ok());
        CHECK(result.phase == (fault < 4 ? ProtocolPhase::Stage : ProtocolPhase::Read));
    }
    const auto phase = ProtocolPhase::Read;
    for (const auto& reply : {Reply{Status::Ok(), phase, 2}, Reply{Status::Ok(), phase, 4},
                              Reply{Status::Ok(), ProtocolPhase::Copy, 3},
                              Reply{Status::Ok(), static_cast<ProtocolPhase>(255), 3},
                              Reply{Status::Ok(), phase, 3, CopyState::Possible},
                              Reply{Status::Ok(), phase, 3, CopyState::Unsent, false},
                              Reply{late, phase, 3}, Reply{error, phase, 1}}) {
        Probe p;
        auto t = p.blocks();
        TransportCall c;
        CHECK(start(c, t, {1, 0, 2}).ok());
        p.inject = reply;
        p.unlockStatus = error;
        CHECK(c.readBlock(rx, 3).is(reply.status.ok() ? Err::Protocol : reply.status.code));
        CHECK(!c.writeBit(true).ok() && !p.slots);
        const auto result = c.finish();
        CHECK(result.rxBytes == reply.count && result.phase == phase && result.cleanup &&
              result.cleanup->detail == -42 && result.primary.detail == reply.status.detail);
        CHECK(!c.finish().status().ok() && p.unlocks == 1);
    }
    for (auto count : {1u, 3u}) {
        Probe p;
        auto t = p.blocks();
        TransportCall c;
        CHECK(start(c, t).ok());
        p.inject = Reply{Status::Ok(), ProtocolPhase::Stage, count};
        CHECK(c.writeBlock(tx, 2).is(Err::Protocol) && c.finish().txBytes == count);
    }

    // Keep an observed position separate from the transferred prefix,
    // signed backend detail and subsequent release failure.
    for (std::size_t position : {0u, 1u, 2u, 3u}) {
        Probe p;
        auto t = p.blocks();
        TransportCall c;
        CHECK(start(c, t).ok());
        p.inject = Reply{error, ProtocolPhase::Read, 1};
        p.inject->index = position;
        p.unlockStatus = late;
        const bool valid = position <= 1;
        CHECK(c.readBlock(rx, 3).is(valid ? Err::Transport : Err::Protocol));
        const auto result = c.finish();
        CHECK(result.phase == ProtocolPhase::Read && result.rxBytes == 1);
        CHECK(valid ? result.index == position : !result.index);
        CHECK(result.primary.detail == -42 && result.cleanup && result.cleanup->detail == -13);
    }
}

void searches() {
    // At each slot, reserve all remaining slots and the exit. Elapsed
    // time between callbacks can consume the margin even after admission.
    for (bool overdrive : {false, true}) {
        for (unsigned stopAfter : {0u, 1u, 2u, 3u}) {
            Probe p;
            auto t = p.basic();
            t.overdrive = overdrive;
            if (overdrive) t.speed = p.bridge(false).speed;
            p.step = t.callbackUs;
            p.now = maximum - 5;
            p.delayAfterSlot = stopAfter;
            t.nowUs = [](void* context) {
                auto& x = Probe::get(context);
                // First two samples bracket the previous slot's post-checks.
                if (x.slots && x.slots < 3 && x.slots == x.delayAfterSlot && ++x.clockSamples == 3)
                    ++x.now;
                return x.now;
            };
            TransportCall c;
            CHECK(start(c, t, {1, 0, overdrive ? 5u : 3u}).ok());
            if (overdrive) CHECK(c.setSpeed(WireSpeed::Overdrive).ok());
            if (!stopAfter) ++p.now;
            Triplet bits{};
            const bool shortfall = stopAfter < 3;
            CHECK(c.triplet(false, bits).is(shortfall ? Err::Timeout : Err::Ok));
            CHECK(p.slots == stopAfter);
            if (shortfall) CHECK(c.triplet(true, bits).is(Err::Timeout) && p.slots == stopAfter);
            if (overdrive && !shortfall) CHECK(c.setSpeed(WireSpeed::Standard).ok());
            CHECK(c.finish().status().ok() == !shortfall);
        }
    }

    // Literal SBR, TSB and DIR cases from the master conformance table.
    for (bool preferred : {false, true}) {
        for (auto observed : {Triplet{false, false, preferred}, Triplet{false, true, false},
                              Triplet{true, false, true}, Triplet{true, true, true}}) {
            const bool absent = observed.first && observed.complement;
            for (bool fast : {false, true}) {
                Probe p;
                auto t = fast ? p.bridge(false) : p.basic();
                p.observation = observed;
                p.incoming[0] = observed.first;
                p.incoming[1] = observed.complement;
                TransportCall c;
                Triplet bits{};
                CHECK(start(c, t, {1, 0, fast ? 1u : 3u}).ok());
                CHECK(c.triplet(preferred, bits).is(absent ? Err::NoDevice : Err::Ok));
                if (!absent) CHECK(bits.first == observed.first && bits.complement == observed.complement &&
                                   bits.direction == observed.direction);
                if (fast) CHECK(p.searches == 1 && p.lastBit == preferred && !p.slots);
                else CHECK(!p.searches && p.slots == (absent ? 2u : 3u) &&
                           (absent || p.lastBit == observed.direction));
                CHECK(c.finish().status().ok() != absent);
            }
            Probe p;
            auto t = p.bridge(false);
            TransportCall c;
            p.observation = observed;
            p.observation.direction = !observed.direction;
            Triplet bits{};
            CHECK(start(c, t).ok() && c.triplet(preferred, bits).is(Err::Protocol));
            CHECK(!c.finish().status().ok() && !p.slots);
        }
    }
    for (const auto& r : {Reply{late, ProtocolPhase::Select, 2},
                          Reply{Status::Error(Err::NoDevice, "no samples"), ProtocolPhase::Select},
                          Reply{Status::Ok(), ProtocolPhase::Select, 3},
                          Reply{Status::Ok(), ProtocolPhase::Select, 2, {}, {}, Triplet{}},
                          Reply{error, ProtocolPhase::Select, 0}}) {
        Probe p;
        auto t = p.bridge(false);
        TransportCall c;
        Triplet bits{};
        CHECK(start(c, t, {1, 0, 4}).ok());
        p.inject = r;
        CHECK(!c.triplet(true, bits).ok() && !c.triplet(true, bits).ok());
        const auto status = c.finish().status();
        CHECK(!status.ok() && p.searches == 1 && !p.slots);
        if (r.status.is(Err::NoDevice)) CHECK(status.is(Err::Protocol));
    }
}

void shared() {
    Probe p;
    auto first = p.bridge();
    auto second = first;
    second.line.channel = 1;
    TransportCall a, b;
    CHECK(start(a, first, {1, 0, 5}).ok());
    CHECK(start(b, second, one, &other).is(Err::Busy) && !b.finish().status().ok());
    CHECK(p.selects == 1 && p.locks == 1 && p.state.route->channel == 0);
    CHECK(a.setSpeed(WireSpeed::Overdrive).ok() && a.setApu(true).ok());
    bool present{};
    CHECK(a.reset(present).ok() && present && p.state.generation == 1);
    p.state.invalidate();
    CHECK(p.state.generation == 2 && !p.state.route && !p.state.speed && !p.state.apu &&
          p.state.assist == Assist::Uncertain && p.state.lease == &key);
    CHECK(a.readBit(present).is(Err::StaleBinding) && !p.slots);
    CHECK(!a.finish().status().ok() && !p.unlocks);
    TransportCall blocked, recover, next;
    CHECK(!start(blocked, second, one, &other).ok() && !blocked.finish().status().ok());
    auto plan = one;
    plan.recovery = true;
    TransportCall wrongRoute;
    CHECK(start(wrongRoute, second, plan).is(Err::Busy) && !p.recoveries && p.selects == 1);
    CHECK(start(recover, first, plan).ok() && recover.reset(present).ok());
    CHECK(recover.finish().status().ok() && p.recoveries == 1 && p.unlocks == 1);
    CHECK(start(next, second).ok() && p.state.route->channel == 1 && next.finish().status().ok());
    p.state.generation = std::numeric_limits<std::uint64_t>::max();
    p.state.invalidate();
    p.state.invalidate();
    CHECK(!p.state.generation);

    Probe idle;
    auto transport = idle.bridge();
    idle.state.invalidate();
    TransportCall restored;
    CHECK(start(restored, transport, plan).ok() && idle.locks == 1 && idle.recoveries == 1);
    CHECK(restored.reset(present).ok() && restored.finish().status().ok() && idle.unlocks == 1);

    Probe unstable;
    auto lost = unstable.bridge();
    unstable.state.invalidate();
    lost.master = [](void* context) {
        auto& x = Probe::get(context);
        if (x.recoveries && ++x.holds == 2) x.state.assist = Assist::Uncertain;
        return x.state;
    };
    TransportCall failed;
    CHECK(!start(failed, lost, plan).ok() && !unstable.selects);
    CHECK(!failed.finish().status().ok() && !unstable.unlocks);

    Probe moved;
    auto foreign = moved.bridge();
    moved.state.invalidate();
    foreign.recover = [](void* context, const Dispatch& d) {
        auto& x = Probe::get(context);
        x.state.assist = Assist::Off;
        x.state.lease = &other;
        return x.next(d);
    };
    TransportCall abandoned;
    CHECK(start(abandoned, foreign, plan).is(Err::Busy));
    CHECK(!abandoned.finish().status().ok() && !moved.selects && !moved.unlocks);
    CHECK(moved.state.lease == &other && moved.state.assist == Assist::Off);

    Probe shortWindow;
    auto port = shortWindow.bridge(false);
    TransportCall limited;
    CHECK(start(limited, port, {1, 0, 2}).ok());
    shortWindow.now += 4; // Eleven ticks left for switch, restore and release.
    CHECK(limited.setSpeed(WireSpeed::Overdrive).is(Err::Timeout) && shortWindow.calls == 1);
    CHECK(limited.finish().status().is(Err::Timeout) && shortWindow.unlocks == 1);

    for (unsigned commands : {1u, 2u}) {
        Probe q;
        auto t = q.bridge(false);
        TransportCall run;
        CHECK(start(run, t, {1, 0, commands}).ok());
        const auto speed = run.setSpeed(WireSpeed::Overdrive);
        if (commands == 1) {
            CHECK(speed.is(Err::InvalidArgument) && q.state.speed == WireSpeed::Standard);
            CHECK(!run.finish().status().ok() && q.unlocks == 1);
        } else {
            CHECK(speed.ok() && run.finish().status().is(Err::StaleBinding));
            CHECK(!q.unlocks && q.state.lease == &key && q.state.assist == Assist::Uncertain);

            // Confirming idle alone leaves this dedicated master in overdrive.
            TransportCall incomplete, restored;
            CHECK(start(incomplete, t, plan).is(Err::StaleBinding));
            const auto failedRelease = incomplete.finish();
            CHECK(failedRelease.cleanup && failedRelease.cleanup->is(Err::StaleBinding));
            CHECK(!q.unlocks && q.state.lease == &key && q.state.assist == Assist::Uncertain);
            t.recover = [](void* context, const Dispatch& d) {
                auto& x = Probe::get(context);
                x.state.assist = Assist::Off;
                x.state.speed = WireSpeed::Standard;
                return x.next(d);
            };
            CHECK(start(restored, t, plan).ok() && restored.finish().status().ok());
            CHECK(q.unlocks == 1 && !q.state.lease);
        }
    }

    for (auto assist : {Assist::Armed, Assist::Active, Assist::Uncertain}) {
        Probe q;
        auto t = q.basic();
        TransportCall run;
        CHECK(start(run, t).ok());
        q.state.assist = assist;
        CHECK(run.reset(present).is(Err::PowerUnavailable) && !run.writeBit(false).ok());
        CHECK(q.calls == 1 && !run.finish().status().ok() && !q.unlocks);
        CHECK(q.state.assist == Assist::Uncertain);
    }
}

void lostReservation() {
    // A conflicting snapshot can bar unlock without granting authority
    // to quarantine another owner. Restoring the old key cannot mask it.
    for (bool recovery : {false, true}) {
        Probe p;
        auto t = p.powered();
        t.master = [](void* context) {
            auto& x = Probe::get(context);
            auto state = x.state;
            if ((x.drains || x.recoveries) && !x.selects++) state.lease = &other;
            return state;
        };
        auto plan = copy;
        if (recovery) {
            plan = one;
            plan.recovery = true;
            p.state.assist = Assist::Uncertain;
            p.state.lease = &key;
            p.state.reserved = p.line;
            p.inject = Reply{error, ProtocolPhase::Select};
        }
        p.releaseStatus = error;
        TransportCall run;
        if (recovery) CHECK(start(run, t, plan).is(Err::Transport));
        else CHECK(start(run, t, plan).ok() && run.poweredBit(false).is(Err::Transport));
        CHECK(p.state.assist == Assist::Off);
        const auto result = run.finish();
        CHECK(result.cleanup && !result.cleanup->ok() && !p.unlocks);
        CHECK(p.state.assist == Assist::Uncertain && p.state.lease == &key);
    }
}

// A synthetic SDK operation inside one read callback. Neither the queue
// entries nor abort get a fresh deadline. Only the synchronous callback
// may use dst. The observer retains times and request numbers alone.
struct QueuedRead : Probe {
    unsigned interrupt{};
    bool cancel{}, overrun{};
    unsigned aborted{}, returned{};
    test::ReturnTrace trace{};

    static Reply read(void* context, const Dispatch& d, std::uint8_t* dst, std::size_t n) {
        auto& p = static_cast<QueuedRead&>(get(context));
        CHECK(n == 1 && d.remainingUs == 64 && d.limitUs == 32);
        CHECK(test::fitsCallback(d, {{2}, {3, 2, 2}, {5, 2}, {7, 2}, {2}, {4}, {2}}));
        const Deadline cap{p.now, d.limitUs};
        const auto startUs = p.now;
        Status status{};
        unsigned phase = 0;
        for (auto us : {2u, 4u, 4u, 6u, 8u}) { // Lock, queue twice, TX, RX.
            CHECK(remaining(cap, p.now) >= us + 8);
            p.now += us;
            if (++phase == p.interrupt) {
                p.live.cancelled = p.cancel;
                status = p.cancel ? Status::Error(Err::Cancelled, "Wait cancelled") : late;
                break;
            }
        }
        if (p.overrun) p.now += 2;
        if (status.ok()) *dst = 0x69;
        const auto lastUse = p.now;
        if (!status.ok()) {
            ++p.aborted;
            p.now += 2;
        }
        p.now += 4; // Quiesce peripheral, DMA and completion handler.
        const test::Activity stopped{1, lastUse, p.now};
        p.now += 2; // Drop the internal lock.
        p.trace = {1, startUs, p.now, stopped, stopped, stopped};
        CHECK(test::quiescent(d, p.trace) == !p.overrun);
        ++p.returned;
        return {status, d.phase, status.ok() ? 1u : 0u};
    }
};

void queuedReads() {
    for (unsigned phase = 0; phase <= 5; ++phase) {
        for (bool cancel : {false, true}) {
            QueuedRead p;
            p.now = maximum - 47;
            p.interrupt = phase;
            p.cancel = cancel;
            auto t = p.blocks();
            t.callbackUs = p.step = 32;
            t.readBlock = QueuedRead::read;
            TransportCall call;
            CHECK(start(call, t).ok());
            std::uint8_t byte = 0xaa;
            const auto code = !phase ? Err::Ok : cancel ? Err::Cancelled : Err::Timeout;
            CHECK(call.readBlock(&byte, 1).is(code));
            const auto r = call.finish();
            CHECK(r.primary.is(code) && r.cleanup && r.cleanup->ok());
            CHECK(p.aborted == (phase ? 1u : 0u) && p.returned == 1);
            CHECK(byte == (phase ? 0xaa : 0x69) && r.rxBytes == (phase ? 0u : 1u));
            CHECK(p.locks == 1 && p.unlocks == 1 && !p.state.lease);
            CHECK(p.budget[1] == 64 - (p.trace.returnedUs - p.trace.startUs));
        }
    }
    QueuedRead p;
    p.interrupt = 5;
    p.overrun = true;
    auto t = p.blocks();
    t.callbackUs = p.step = 32;
    t.readBlock = QueuedRead::read;
    TransportCall call;
    std::uint8_t byte{};
    CHECK(start(call, t).ok() && call.readBlock(&byte, 1).is(Err::Timeout));
    const auto r = call.finish();
    CHECK(r.primary.detail == late.detail && r.cleanup && r.cleanup->is(Err::Timeout));
    CHECK(p.aborted == 1 && p.returned == 1 && p.unlocks == 1);
    CHECK(p.state.assist == Assist::Uncertain);
}

// Independent DS2431 A2 trace, without simulator state or timing helpers
// for the expected hold. Release after 61 us plus 1 us rise gives a
// 62 us effective low, then tREHmax is 5 us and tPROG is 10000 us.
void poweredTrace() {
    for (bool cancel : {false, true}) {
        for (bool truncated : {false, true}) {
            Probe p;
            auto t = p.powered();
            auto& c = p.circuit;
            c.switchMilliOhm = 100;
            c.edge = {1000, 1000};
            c.armUs = 20;
            c.releaseUs = 10011;
            const auto line = test::copyLine(c, false);
            p.qualify(t, line);
            t.supply->capacityUs = 10006;
            p.now = maximum - 100;
            p.cancelOnTrigger = cancel;
            p.shortHold = truncated;
            t.arm = [](void* context, const Dispatch& d, bool bit, std::uint32_t interval) {
                auto& x = Probe::get(context);
                CHECK(!bit && interval == 10006 && d.lease == &key && !d.armId);
                CHECK(x.state.assist == Assist::Off && x.state.lease == d.lease);
                ++x.arms;
                x.state.assist = Assist::Armed;
                auto r = x.next(d);
                r.armId = 41;
                x.step = 61;
                return r;
            };
            t.complete = [](void* context, const Dispatch& d) {
                auto& x = Probe::get(context);
                CHECK(d.armId == 41 && x.edge == x.now && x.state.assist == Assist::Active);
                CHECK(x.state.lease == &key && !x.unlocks && d.limitUs == 12011);
                ++x.drains;
                x.now += 10006;
                x.step = 5; // Last possible recovery tick before the first read.
                auto r = x.next(d);
                r.armId = 41;
                r.floorUs = 5;
                r.heldUs = x.shortHold ? 10005u : 10006u;
                r.safeUs = 10011;
                x.state.assist = Assist::Off;
                return r;
            };
            TransportCall call;
            CHECK(start(call, t, copy).ok());
            const auto slot = call.poweredBit(false);
            CHECK(slot.is(cancel ? Err::Cancelled : truncated ? Err::Protocol : Err::Ok));
            CHECK(call.effect() == CopyState::Possible && p.now - p.edge == 10011);
            const auto result = call.finish();
            CHECK(result.cleanup && result.cleanup->is(truncated ? Err::Protocol : Err::Ok));
            CHECK(call.finish().status().is(result.status().code));
            CHECK(p.locks == 1 && p.arms == 1 && p.sent == 1 && p.drains == 1 && !p.disarms);
            CHECK(p.unlocks == (truncated ? 0u : 1u));
            CHECK(p.state.assist == (truncated ? Assist::Uncertain : Assist::Off));
        }
    }
}

// A negative reply cannot establish non-dispatch against an active
// master. A successful drain must not hide an impossible final slot.
void disputedSlot(bool borrowed) {
    for (unsigned elapsed : {1u, 60u, 61u}) {
        Probe p;
        auto t = p.powered();
        auto plan = copy;
        plan.borrowed = borrowed;
        if (borrowed) {
            p.state.lease = &key;
            p.state.reserved = p.line;
        }
        p.circuit.edge = {1000, 1000};
        p.circuit.releaseUs = 10011;
        t.supply->capacityUs = 10006;
        const auto line = test::copyLine(p.circuit, false);
        p.qualify(t, line);
        p.step = elapsed;
        t.finalSlot = [](void* context, const Dispatch& d) {
            auto& x = Probe::get(context);
            auto r = x.next(d);
            x.state.assist = Assist::Active;
            r.status = error;
            r.armId = d.armId;
            return r;
        };
        t.complete = [](void* context, const Dispatch& d) {
            auto& x = Probe::get(context);
            ++x.drains;
            x.now += x.duration;
            x.step = 5;
            auto r = x.release(d);
            r.safeUs += 5;
            x.state.assist = Assist::Off;
            return r;
        };
        TransportCall call;
        CHECK(start(call, t, plan).ok());
        CHECK(call.poweredBit(false).detail == error.detail);
        CHECK(call.effect() == CopyState::Possible && p.drains == 1 && !p.disarms);
        const auto result = call.finish();
        // 62 us at the receiver includes up to 1 us after release.
        const bool sufficient = elapsed == 61;
        CHECK(result.cleanup && result.cleanup->ok() == sufficient);
        CHECK(p.state.assist == (sufficient ? Assist::Off : Assist::Uncertain));
        CHECK(p.unlocks == unsigned(sufficient && !borrowed));
    }
}

// An unexplained hold can be observed before open succeeds. The next
// snapshot is Off, but only recovery may establish that it ended safely.
enum class AtOpen { Admission, Stale, MissingLoan, RefusedAcquire, RecoveryAcquire, RecoverySelect };

void unsafeOpen(bool borrowed, AtOpen point, Err expected = Err::PowerUnavailable) {
    struct OpenProbe : Probe {
        std::optional<Assist> unexpected;
        AtOpen point{};
    };
    for (auto assist : {Assist::Armed, Assist::Active, Assist::Uncertain}) {
        if (point == AtOpen::RecoveryAcquire && assist == Assist::Uncertain) continue;
        OpenProbe p;
        auto t = p.bridge();
        auto plan = one;
        plan.borrowed = borrowed || point == AtOpen::MissingLoan;
        plan.recovery = point == AtOpen::RecoveryAcquire || point == AtOpen::RecoverySelect;
        if (borrowed) {
            p.state.lease = &key;
            p.state.reserved = p.line;
        }
        if (plan.recovery) p.state.assist = Assist::Uncertain;
        if (point == AtOpen::RefusedAcquire)
            p.inject = Reply{Status::Error(Err::Busy, "Refused"), ProtocolPhase::Select};
        p.unexpected = assist;
        p.point = point;
        t.master = [](void* context) {
            auto& x = static_cast<OpenProbe&>(Probe::get(context));
            auto state = x.state;
            if (x.point == AtOpen::RecoverySelect && !x.selects) return state;
            if ((x.point == AtOpen::RefusedAcquire || x.point == AtOpen::RecoveryAcquire) &&
                !x.locks) return state;
            if (x.unexpected) {
                if (x.point == AtOpen::Stale) state.generation = 0;
                state.assist = *x.unexpected;
                x.state.assist = Assist::Off;
                x.unexpected.reset();
            }
            return state;
        };
        TransportCall refused;
        CHECK(start(refused, t, plan).is(expected));
        CHECK(refused.finish().primary.is(expected));
        CHECK(p.state.assist == Assist::Uncertain && !p.unlocks);
        CHECK(p.state.lease == (borrowed || plan.recovery ? &key : nullptr));
        const auto calls = p.calls;
        plan.borrowed = borrowed;
        plan.recovery = false;
        TransportCall blocked;
        CHECK(!start(blocked, t, plan).ok() && !blocked.finish().status().ok());
        CHECK(p.calls == calls);
        plan.recovery = true;
        TransportCall restored;
        bool present{};
        CHECK(start(restored, t, plan).ok() && restored.reset(present).ok() && present);
        CHECK(restored.finish().status().ok() && p.state.assist == Assist::Off);
        CHECK(p.unlocks == unsigned(!borrowed));
    }
}

void refusedRecovery(bool peer) {
    // A failed lock attempt cannot demonstrate a safe release. Compare
    // the same refusal on a healthy master and a quarantined one.
    for (auto initial : {Assist::Off, Assist::Uncertain}) {
        Probe p;
        auto t = p.bridge();
        p.state.assist = initial;
        t.acquire = [](void* context, const Dispatch& d) {
            auto& x = Probe::get(context);
            x.state.assist = Assist::Off;
            x.next(d);
            return Reply{Status::Error(Err::Busy, "Refused"), d.phase};
        };
        // A single conflicting reservation during acquire does not
        // explain the original hold. At finish the master is idle again.
        if (peer) t.master = [](void* context) {
            auto& x = Probe::get(context);
            auto state = x.state;
            if (x.calls && !x.holds++) {
                state.lease = &other;
                state.reserved = x.line;
            }
            return state;
        };
        auto plan = one;
        plan.recovery = true;
        TransportCall refused;
        CHECK(start(refused, t, plan).is(Err::Busy) && refused.finish().primary.is(Err::Busy));
        CHECK(!p.state.lease && !p.unlocks && !p.recoveries && p.state.assist == initial);
    }
}

void unexpectedAssist() {
    Probe foreign;
    auto port = foreign.bridge();
    foreign.state.lease = &other;
    foreign.state.reserved = foreign.line;
    foreign.state.assist = Assist::Active;
    TransportCall denied;
    CHECK(start(denied, port).is(Err::Busy) && denied.finish().primary.is(Err::Busy));
    CHECK(foreign.state.assist == Assist::Active && foreign.state.lease == &other && !foreign.calls);

    for (auto assist : {Assist::Armed, Assist::Active, Assist::Uncertain}) {
        for (bool borrowed : {false, true}) {
            Probe p;
            auto t = p.basic();
            auto plan = one;
            plan.borrowed = borrowed;
            if (borrowed) {
                p.state.lease = &key;
                p.state.reserved = p.line;
            }
            TransportCall call;
            CHECK(start(call, t, plan).ok());
            p.state.assist = assist;
            bool present{};
            CHECK(call.reset(present).is(Err::PowerUnavailable));
            // A later passive Off snapshot supplies no evidence of how
            // an unexpected arm or hold ended.
            p.state.assist = Assist::Off;
            const auto result = call.finish();
            CHECK(result.cleanup && result.cleanup->is(Err::PowerUnavailable));
            CHECK(!p.unlocks && p.state.lease == &key && p.state.assist == Assist::Uncertain);
            TransportCall blocked;
            CHECK(!start(blocked, t, plan).ok() && !blocked.finish().status().ok());
            CHECK(!p.unlocks && !p.recoveries);
            plan.recovery = true;
            TransportCall recovery;
            CHECK(start(recovery, t, plan).ok() && recovery.reset(present).ok());
            CHECK(recovery.finish().status().ok() && p.recoveries == 1);
            CHECK(p.unlocks == (borrowed ? 0u : 1u) && p.state.assist == Assist::Off);
        }
    }
}

void lostPowerState() {
    // The next observation is Off with a full hold report. It cannot
    // erase an uncertain master or a changed generation during the hold.
    for (bool reset : {false, true}) {
        Probe p;
        auto t = p.powered();
        p.incoming[0] = reset;
        t.master = [](void* context) {
            auto& x = Probe::get(context);
            auto state = x.state;
            if (state.assist == Assist::Active) {
                if (x.incoming[0]) ++state.generation;
                else state.assist = Assist::Uncertain;
            }
            return state;
        };
        TransportCall call;
        CHECK(start(call, t, copy).ok());
        CHECK(call.poweredBit(false).is(reset ? Err::StaleBinding : Err::PowerUnavailable));
        const auto result = call.finish();
        CHECK(call.effect() == CopyState::Possible && p.drains == 1 && p.independent == 10005);
        CHECK(result.cleanup && !result.cleanup->ok() && !p.unlocks);
        CHECK(p.state.lease == &key && p.state.assist == Assist::Uncertain);
    }
}

void electrical() {
    Probe p;
    TransportBounds bounds{};
    auto good = p.powered();
    CHECK(estimate(good, copy, bounds).ok());
    // Reserve all four callbacks even when ordinary success needs only
    // three. A refused slot can be followed by a disputed disarm.
    CHECK(bounds.blockingUs == 10039 && bounds.power.longestUs == 10031 && bounds.power.totalUs == 10031);
    for (auto bad : {CopySupply{799, 2800, 5250, 5, 10005}, CopySupply{800, 2799, 5250, 5, 10005},
                     CopySupply{800, 2800, 5251, 5, 10005}, CopySupply{800, 2800, 5250, {}, 10005},
                     CopySupply{800, 2800, 5250, 6, 10005}, CopySupply{800, 2800, 5250, 5, 10004}}) {
        auto t = good;
        t.supply = bad;
        CHECK(estimate(t, copy, bounds).is(Err::PowerUnavailable));
    }
    auto plan = copy;
    auto od = good;
    od.overdrive = true;
    od.speed = p.bridge(false).speed;
    od.supply->speed = WireSpeed::Overdrive;
    for (auto speed : {WireSpeed::Standard, WireSpeed::Overdrive, static_cast<WireSpeed>(255)}) {
        auto mismatch = copy;
        mismatch.copy->speed = speed;
        mismatch.commands = 2;
        const auto& port = speed == WireSpeed::Standard ? od : good;
        CHECK(estimate(port, mismatch, bounds).is(Err::PowerUnavailable));
        TransportCall refused;
        CHECK(refused.open(port, mismatch, bounds, {0, 50000}, 4, &key).is(Err::PowerUnavailable));
        CHECK(refused.finish().primary.is(Err::PowerUnavailable));
        CHECK(!p.calls && !p.arms && !p.sent);
    }
    // At overdrive the DS2431 offset is zero. Only a continuous
    // supply is available for this raw callback timing check.
    plan.copy->speed = WireSpeed::Overdrive;
    plan.copy->offsetUs = 0;
    auto odCircuit = p.circuit;
    odCircuit.speed = WireSpeed::Overdrive;
    odCircuit.switched = false;
    od.circuit = &odCircuit;
    od.switched = false;
    od.supply->activationUs = 0;
    CHECK(!estimate(od, plan, bounds).ok());
    ++plan.commands;
    CHECK(!estimate(od, plan, bounds).ok());
    ++plan.commands;
    CHECK(estimate(od, plan, bounds).ok());
    for (auto shortfall : {0u, 1u}) {
        Probe fast;
        auto backend = od;
        backend.context = backend.ownerContext = &fast;
        backend.line = fast.line;
        odCircuit.line = fast.line;
        fast.live.envelopeId = odCircuit.envelopeId;
        fast.step = 4;
        TransportCall run;
        CHECK(start(run, backend, plan).ok() && run.setSpeed(WireSpeed::Overdrive).ok());
        fast.now += shortfall;
        if (shortfall) {
            CHECK(run.poweredBit(false).is(Err::Timeout) && !fast.arms && !fast.sent);
            CHECK(run.finish().status().is(Err::Timeout));
        } else {
            CHECK(run.poweredBit(false).ok() && run.setSpeed(WireSpeed::Standard).ok());
            CHECK(run.finish().status().ok() && fast.now == 10028);
        }
    }
    plan = copy;
    plan.copy->holdUs = maximum;
    CHECK(!estimate(good, plan, bounds).ok());
    plan.copy = page;
    auto continuous = good;
    continuous.supply = CopySupply{2000, 2800, 5250, 0, 5000};
    auto pageCircuit = p.circuit;
    pageCircuit.sourceUa = 2000;
    pageCircuit.sourceMinMv = pageCircuit.sourceMaxMv = 3400;
    pageCircuit.releaseUs = 5000;
    continuous.circuit = &pageCircuit;
    CHECK(!estimate(continuous, plan, bounds).ok()); // No zero-offset switched handoff.
    continuous.switched = pageCircuit.switched = false;
    CHECK(estimate(continuous, plan, bounds).ok() && bounds.jobUs == 5034);
    continuous.supply->capacityUs = 4999;
    CHECK(!estimate(continuous, plan, bounds).ok());
    good.tickUs = 4;
    p.circuit.releaseUs = 10008;
    CHECK(!estimate(good, copy, bounds).ok());
    good.supply->capacityUs = 10008;
    CHECK(estimate(good, copy, bounds).ok() && bounds.jobUs == 10042);
    TransportCall shortJob, shortPower, exact;
    CHECK(shortJob.open(good, copy, bounds, {0, 10041}, 4, &key).is(Err::Timeout) && !p.calls);
    --bounds.power.longestUs;
    CHECK(shortPower.open(good, copy, bounds, {0, 10042}, 4, &key).is(Err::Timeout) && !p.calls);
    ++bounds.power.longestUs;
    p.step = 4;
    CHECK(exact.open(good, copy, bounds, {0, 10042}, 4, &key).ok());
    CHECK(exact.poweredBit(false).ok() && exact.effect() == CopyState::Possible);
    CHECK(exact.finish().status().ok() && p.now == 10028 && p.duration == 10008 && !p.lastBit);
}

void powerFailures() {
    // An impossible index cannot establish a clean final-slot refusal.
    Probe badIndex;
    auto port = badIndex.powered();
    badIndex.final = {late, ProtocolPhase::Copy};
    badIndex.final.index = 1;
    TransportCall disputed;
    CHECK(start(disputed, port, copy).ok() && disputed.poweredBit(false).is(Err::Protocol));
    CHECK(disputed.effect() == CopyState::Possible && badIndex.drains == 1 && !badIndex.disarms);
    const auto rejected = disputed.finish();
    CHECK(!rejected.index && rejected.primary.detail == -13 && badIndex.independent == 10005);

    for (const auto& reply : {Reply{Status::Ok(), ProtocolPhase::Read, 1, CopyState::Possible},
                              Reply{Status::Ok(), ProtocolPhase::Copy, 0, CopyState::Unsent},
                              Reply{Status::Ok(), ProtocolPhase::Copy, 2, CopyState::Possible},
                              Reply{Status::Ok(), ProtocolPhase::Copy, 1, CopyState::Confirmed},
                              Reply{Status::Error(Err::Uncertain, "unknown"), ProtocolPhase::Copy},
                              Reply{late, ProtocolPhase::Copy, 0, CopyState::Possible}}) {
        Probe p;
        auto t = p.powered();
        TransportCall c;
        CHECK(start(c, t, {1, 0, 1, 0, row}).ok());
        p.final = reply;
        CHECK(c.poweredBit(false).is(reply.status.is(Err::Timeout) ? Err::Timeout : Err::Protocol));
        CHECK(c.effect() == CopyState::Possible && p.sent == 1 && p.drains == 1 && !p.disarms);
        CHECK(p.independent == 10005 && p.now - p.edge >= 10005 && !c.writeBit(true).ok());
        const auto result = c.finish();
        CHECK(result.cleanup && result.cleanup->ok() && p.unlocks == 1 && !p.slots);
        UnitResult unit{{0, 8}, Status::Ok(), false, 8};
        CHECK(unit.recordAttempt(AttemptKind::Ordinary, c.effect()).ok());
        unit.write = result.primary;
        CHECK(unit.copy == CopyState::Possible);
    }
    for (bool cancelled : {false, true}) {
        Probe p;
        auto t = p.powered();
        TransportCall c;
        CHECK(start(c, t, copy).ok());
        p.cancelOnArm = cancelled;
        p.disarmStatus = error;
        if (!cancelled) p.final = {late, ProtocolPhase::Copy};
        CHECK(c.poweredBit(false).is(cancelled ? Err::Cancelled : Err::Timeout));
        CHECK(c.effect() == CopyState::Unsent && p.disarms == 1 && !p.drains);
        auto result = c.finish();
        CHECK(result.cleanup && result.cleanup->detail == -42 && !p.unlocks && p.state.lease == &key);
        CHECK(p.state.assist == Assist::Uncertain && p.sent == (cancelled ? 0u : 1u));
    }
    for (int fault = 0; fault != 4; ++fault) {
        Probe p;
        auto t = p.powered();
        TransportCall c;
        CHECK(start(c, t, copy).ok());
        p.cancelOnTrigger = !fault;
        p.losePower = fault == 1;
        p.shortHold = fault == 2;
        if (fault == 3) {
            p.final = {late, ProtocolPhase::Copy, 0, CopyState::Possible};
            p.releaseStatus = error;
        }
        CHECK(!c.poweredBit(false).ok() && p.holds && p.independent == 10005 && !p.disarms);
        auto result = c.finish();
        CHECK(c.effect() == CopyState::Possible && p.sent == 1 && p.drains == 1);
        CHECK(result.cleanup && result.cleanup->ok() == !fault);
        if (!fault) CHECK(result.primary.is(Err::Cancelled) && p.unlocks == 1);
        else CHECK(!p.unlocks && p.state.assist == Assist::Uncertain && p.state.lease == &key);
        if (fault == 3) CHECK(result.primary.detail == -13 && result.cleanup->detail == -42);
    }
    Probe p;
    auto t = p.powered();
    TransportCall c;
    CHECK(start(c, t, copy).ok());
    p.now += 4; // Acquisition took one, leaving one tick less than the entire powered tail.
    CHECK(c.poweredBit(false).is(Err::Timeout) && !p.arms && !p.sent);
    CHECK(c.finish().status().is(Err::Timeout) && p.unlocks == 1);
}

void contradictoryPower() {
    Probe p;
    auto t = p.powered();
    t.arm = [](void* context, const Dispatch& d, bool, std::uint32_t us) {
        auto& x = Probe::get(context);
        x.duration = us;
        x.state.assist = Assist::Active;
        auto r = x.next(d, 1);
        r.armId = 1;
        r.copy = CopyState::Possible;
        return r;
    };
    TransportCall c;
    CHECK(start(c, t, copy).ok() && c.poweredBit(false).is(Err::Protocol));
    CHECK(c.effect() == CopyState::Possible && p.drains == 1 && p.independent >= 10005 && !p.disarms);
    CHECK(!c.finish().status().ok());

    Probe unexpected;
    auto off = unexpected.powered();
    off.arm = [](void* context, const Dispatch& d, bool, std::uint32_t) {
        return Probe::get(context).next(d);
    };
    TransportCall unconfirmed;
    CHECK(start(unconfirmed, off, copy).ok() && !unconfirmed.poweredBit(true).ok());
    CHECK(!unconfirmed.finish().status().ok() && !unexpected.sent && !unexpected.unlocks);
    CHECK(unexpected.state.assist == Assist::Uncertain);

    Probe refused;
    auto port = refused.powered();
    refused.final = {Status::Error(Err::Protocol, "refusal", -55), ProtocolPhase::Copy};
    TransportCall unsent;
    CHECK(start(unsent, port, copy).ok() && unsent.poweredBit(false).detail == -55);
    CHECK(unsent.effect() == CopyState::Unsent && refused.disarms == 1 && !refused.drains);
    const auto rejected = unsent.finish();
    CHECK(rejected.cleanup && rejected.cleanup->ok() && refused.unlocks == 1);

    for (bool cancelled : {false, true}) {
        Probe q;
        auto transport = q.powered();
        q.step = 4;
        q.cancelOnArm = cancelled;
        q.final = {late, ProtocolPhase::Copy};
        transport.disarm = [](void* context, const Dispatch& d) {
            auto& x = Probe::get(context);
            ++x.disarms;
            x.state.assist = Assist::Active;
            auto r = x.next(d, 1);
            r.copy = CopyState::Possible;
            x.edge = x.now;
            return r;
        };
        TransportCall run;
        CHECK(start(run, transport, copy).ok());
        CHECK(run.poweredBit(true).is(cancelled ? Err::Cancelled : Err::Timeout));
        CHECK(q.disarms == 1 && q.drains == 1 && q.now - q.edge >= 10005);
        CHECK(run.effect() == CopyState::Possible && q.sent == (cancelled ? 0u : 1u));
        const auto result = run.finish();
        CHECK(result.cleanup && result.cleanup->is(Err::Protocol) && !q.unlocks);
        CHECK(q.state.assist == Assist::Uncertain && q.now == (cancelled ? 10021u : 10025u));
    }

    Probe lost;
    auto replaced = lost.powered();
    replaced.arm = [](void* context, const Dispatch& d, bool, std::uint32_t) {
        auto& x = Probe::get(context);
        x.state.assist = Assist::Armed;
        x.state.lease = &other;
        auto r = x.next(d);
        r.armId = ++x.arms;
        return r;
    };
    TransportCall foreign;
    CHECK(start(foreign, replaced, copy).ok() && foreign.poweredBit(false).is(Err::Busy));
    CHECK(!foreign.finish().status().ok() && !lost.disarms && !lost.sent && !lost.unlocks);
    CHECK(lost.state.lease == &other && lost.state.assist == Assist::Armed);

    for (unsigned fault = 0; fault != 3; ++fault) {
        Probe q;
        auto transport = q.powered();
        q.incoming[0] = fault == 0;
        q.incoming[1] = fault == 1;
        transport.complete = [](void* context, const Dispatch& d) {
            auto& x = Probe::get(context);
            x.state.assist = Assist::Off;
            if (!x.incoming[0]) x.now += x.incoming[1] ? x.duration : d.limitUs;
            auto r = x.release(d);
            r.heldUs = x.incoming[1] ? maximum : x.duration;
            return r;
        };
        TransportCall run;
        CHECK(start(run, transport, {1, 0, 1, 0, row}).ok());
        const auto first = run.poweredBit(false);
        CHECK(!first.ok() && run.effect() == CopyState::Possible);
        bool value{};
        CHECK(run.reset(value).is(first.code));
        const auto terminal = run.finish();
        CHECK(terminal.primary.ok() && terminal.cleanup && terminal.cleanup->is(first.code));
        CHECK(!q.unlocks && q.state.assist == Assist::Uncertain);
    }
}

void powerTiming() {
    // Extra ordinary commands cannot extend the separate power window.
    for (unsigned shortfall : {0u, 1u}) {
        Probe p;
        auto port = p.powered();
        p.step = port.callbackUs;
        p.now = maximum - 6;
        p.beforeTriggerUs = shortfall;
        port.nowUs = [](void* context) {
            auto& x = Probe::get(context);
            if (x.state.assist == Assist::Armed && ++x.holds == 3) x.now += x.beforeTriggerUs;
            return x.now;
        };
        TransportCall run;
        CHECK(start(run, port, {1, 0, 6, 0, row}).ok());
        CHECK(run.poweredBit(true).is(shortfall ? Err::Timeout : Err::Ok));
        CHECK(p.arms == 1 && p.sent == 1 - shortfall && p.disarms == shortfall);
        CHECK(run.effect() == (shortfall ? CopyState::Unsent : CopyState::Possible));
        CHECK(run.finish().status().ok() == !shortfall && p.unlocks == 1);
    }

    // Underflow between the trigger and a premature completion must
    // never turn a failed clock check into proof of a full hold.
    Probe reversed;
    auto port = reversed.powered();
    port.owner = [](void* context) {
        auto& x = Probe::get(context);
        if (x.state.assist == Assist::Active && !x.holds++) x.now -= 2;
        return x.live;
    };
    port.complete = [](void* context, const Dispatch& d) {
        auto& x = Probe::get(context);
        ++x.drains;
        x.state.assist = Assist::Off;
        return x.release(d);
    };
    TransportCall early;
    CHECK(start(early, port, copy).ok() && early.poweredBit(false).is(Err::Timeout));
    CHECK(reversed.drains == 1 && early.effect() == CopyState::Possible);
    const auto release = early.finish();
    CHECK(release.cleanup && !release.cleanup->ok() && !reversed.unlocks);
    CHECK(reversed.state.assist == Assist::Uncertain && reversed.state.lease == &key);

    // A bad trigger-return sample can also manufacture a full hold if
    // the next passive check sees the clock catch up. Either callback
    // can supply the first evidence of a possible trigger.
    const auto badEdge = [&](bool onArm, bool stalled) {
        Probe edge;
        auto backend = edge.powered();
        edge.now = maximum - 1;
        edge.beforeTriggerUs = stalled ? 1u : row.offsetUs + row.holdUs;
        backend.complete = port.complete; // Claims the interval after just one tick.
        if (stalled) backend.complete = [](void* context, const Dispatch& d) {
            auto& x = Probe::get(context);
            ++x.drains;
            x.state.assist = Assist::Off;
            x.now += x.duration - x.step - 1; // One tick short of the real edge.
            return x.release(d);
        };
        backend.nowUs = [](void* context) {
            const auto& x = Probe::get(context);
            return x.state.assist == Assist::Active && !x.holds ? x.now - x.beforeTriggerUs : x.now;
        };
        if (onArm) backend.arm = [](void* context, const Dispatch& d, bool, std::uint32_t us) {
            auto& x = Probe::get(context);
            x.duration = us;
            x.state.assist = Assist::Active;
            auto r = x.next(d, 1);
            x.edge = x.now;
            r.armId = 1;
            r.copy = CopyState::Possible;
            return r;
        };
        TransportCall run;
        CHECK(start(run, backend, copy).ok());
        CHECK(run.poweredBit(false).is(onArm ? Err::Protocol : Err::Timeout));
        CHECK(run.effect() == CopyState::Possible && edge.drains == 1 && !edge.disarms);
        CHECK(edge.now - edge.edge == (stalled ? edge.duration - 1 : 1u));
        const auto result = run.finish();
        CHECK(result.cleanup && !result.cleanup->ok() && !edge.unlocks);
        CHECK(edge.state.assist == Assist::Uncertain && edge.state.lease == &key);
    };
    for (bool onArm : {false, true}) {
        badEdge(onArm, false);
        badEdge(onArm, true);
    }

    Probe backwards;
    auto t = backwards.powered();
    backwards.ownerUs = 1;
    backwards.armDelay = maximum;
    TransportCall arm;
    CHECK(start(arm, t, copy).ok() && arm.poweredBit(false).is(Err::Timeout));
    CHECK(!backwards.sent && backwards.disarms == 1 && arm.effect() == CopyState::Unsent);
    CHECK(arm.finish().status().is(Err::Timeout));

    Probe slow;
    auto delayed = slow.powered();
    delayed.owner = [](void* context) {
        auto& x = Probe::get(context);
        if (x.state.assist == Assist::Active && !x.holds++) x.now += 2;
        return x.live;
    };
    TransportCall overrun;
    CHECK(start(overrun, delayed, copy).ok());
    slow.step = 4;
    CHECK(overrun.poweredBit(false).is(Err::Timeout) && slow.drains == 1);
    CHECK(overrun.effect() == CopyState::Possible && slow.independent == 10005);
    slow.step = 1;
    CHECK(overrun.finish().status().is(Err::Timeout) && slow.unlocks == 1);

    for (unsigned shortfall : {0u, 1u}) {
        Probe p;
        auto port = p.powered();
        p.now = maximum - 3;
        p.shortHold = shortfall != 0;
        port.complete = [](void* context, const Dispatch& d) {
            auto& x = Probe::get(context);
            ++x.drains;
            x.now += x.duration - x.step - (x.shortHold ? 1u : 0u);
            auto r = x.release(d);
            r.heldUs = x.duration;
            x.state.assist = Assist::Off;
            return r;
        };
        TransportCall run;
        CHECK(start(run, port, {1, 0, 1, 0, row}).ok());
        CHECK(run.poweredBit(true).is(shortfall ? Err::Protocol : Err::Ok));
        CHECK(p.now - p.edge == 10005 - shortfall && run.effect() == CopyState::Possible);
        bool present{};
        CHECK(run.reset(present).ok() == !shortfall);
        CHECK(run.finish().status().ok() == !shortfall);
        CHECK(p.drains == 1 && p.unlocks == (shortfall ? 0u : 1u));
        if (shortfall) CHECK(p.calls == 4 && p.state.assist == Assist::Uncertain);
    }
}
} // namespace

int main() {
    qualifiedCallbacks();
    descriptors();
    bounds();
    deadlines();
    ordinary();
    blocks();
    searches();
    shared();
    lostReservation();
    queuedReads();
    poweredTrace();
    disputedSlot(false);
    disputedSlot(true);
    for (bool borrowed : {false, true}) {
        unsafeOpen(borrowed, AtOpen::Admission);
        unsafeOpen(borrowed, AtOpen::Stale, Err::StaleBinding);
        unsafeOpen(borrowed, AtOpen::RecoverySelect);
    }
    unsafeOpen(false, AtOpen::MissingLoan, Err::Busy);
    unsafeOpen(false, AtOpen::RefusedAcquire, Err::Busy);
    unsafeOpen(false, AtOpen::RecoveryAcquire);
    refusedRecovery(false);
    refusedRecovery(true);
    unexpectedAssist();
    lostPowerState();
    electrical();
    powerFailures();
    contradictoryPower();
    powerTiming();
    return failures ? 1 : 0;
}
