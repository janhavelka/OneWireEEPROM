// SPDX-License-Identifier: MIT
#pragma once

#include "EpromFixture.h"
#include "Session.h"
#include <vector>

namespace {
using Byte = std::uint8_t;
enum class Space { Data, Lock, Redirect };
enum class DispatchState { Unsent, Sent, Possible };
enum class Step { Admit, Reserve, Command, Arm, Delay, Trigger, Pulse, Cutoff,
                  Return, Ready, Disarm, Verify, Readback };
enum class Phase { Idle, Armed, Active, Returned, Ready, Unsafe, Quarantined };

struct Interval {
    std::uint32_t nominal{}, error{};
    bool within(std::uint32_t low, std::uint32_t high) const {
        return nominal >= low && nominal <= high && error <= nominal - low && error <= high - nominal;
    }
    std::uint32_t maximum() const { return nominal + error; } // Only after within().
};

// Synthetic guarantees at all endpoints, including tolerances and simultaneous
// loads. Values are test inputs, never a rating for a master.
struct Supply {
    ProfileId path{};
    Line line{};
    bool authenticated{}, isolated{}, qualified{}, autonomous{}, returnProven{};
    unsigned minimumMv{}, maximumMv{}, lossMv{}, overshootMv{}, availableUa{}, otherUa{};
    int minimumC{}, maximumC{};
    Interval riseNs{}, fallNs{}, beforeNs{}, afterNs{}, widthUs{};
    unsigned returnMv{};

    // DS2502 Rev 3/15 Fig. 12 p. 20, DS2505 071107 Fig. 11 p. 21,
    // DS2506 062100 Fig. 11 p. 22. Strict diagram inequalities.
    bool delays(ProfileId id) const {
        return (id == ProfileId::Ds2502 || id == ProfileId::Ds2505 || id == ProfileId::Ds2506) &&
               beforeNs.within(5001, UINT32_MAX) && afterNs.within(5001, UINT32_MAX);
    }

    bool voltage(ProfileId id) const {
        const bool gx = id == ProfileId::Gx2505;
        if (!gx && id != ProfileId::Ds2502 && id != ProfileId::Ds2505 && id != ProfileId::Ds2506)
            return false;
        return minimumMv <= maximumMv &&
               minimumMv >= std::uint64_t{lossMv} + (gx ? 7000u : 11500u) &&
               std::uint64_t{maximumMv} + overshootMv <= (gx ? 8000u : 12000u);
    }

    bool fits(ProfileId id, Line route) const {
        // D035, Q019/Q020. No maximum width or cumulative allowance
        // established for either larger ADI part or the GXCAS candidate.
        return path == id && matches(line, route) && authenticated && isolated && qualified &&
               autonomous && returnProven && returnMv == 5000 && voltage(id) && delays(id) &&
               availableUa >= 10000ULL + otherUa && minimumC >= -40 && maximumC <= 50 &&
               minimumC <= maximumC && riseNs.within(500, 5000) && fallNs.within(500, 5000) &&
               id == ProfileId::Ds2502 && widthUs.within(480, 5000);
    }
};

struct Ticket {
    MemorySource source{};
    const void* lease{};
    std::uint64_t generation{}, reservation{};
    Space space{};
    std::size_t address{};
    Byte before{}, value{};
    unsigned debitUs{};

    bool matchesTicket(const Ticket& t) const {
        return reservation && reservation == t.reservation && lease == t.lease &&
               generation == t.generation && sameSource(source, t.source) &&
               space == t.space && address == t.address && value == t.value &&
               before == t.before && debitUs == t.debitUs;
    }
};

struct PulseReply {
    DispatchState dispatch{};
    unsigned minimumUs{}, maximumUs{};
    bool bounded{true}, returned{}, ready{}, disarmed{}, waveform{};
};

struct Edge {
    Step step;
    std::uint64_t at;
    std::size_t callbacks;
};

// Independent trace from the wire latch and backend clock.
struct Shot {
    std::array<Byte, 5> frame;
    RomId rom;
    std::uint64_t reservation, start, cutoff;
};

struct PulseMaster {
    Fixture& f;
    Supply supply{};
    Phase phase{};
    Ticket armed{};
    PulseReply reply{};
    std::vector<Edge> edges;
    std::vector<Shot> shots;
    std::array<Byte, 128> data{};
    unsigned pointer{}, verifies{}, commands{};
    bool badCrc{}, lostAck{}, lostReturn{}, lostBound{}, badWave{}, failedDisarm{}, stall{};
    std::optional<Byte> stored{};
    std::optional<Step> cancelAt{};
    void* context{};
    void (*observe)(PulseMaster&, Step){};
    std::uint64_t lastReservation{}, armTime{}, cutoffAt{};

    explicit PulseMaster(Fixture& fixture) : f(fixture) {
        data.fill(0xff);
        f.chip.smallImage = &data;
        f.chip.device.context = this;
        f.chip.device.selectedSlot = [](void* p, unsigned bit, bool high) {
            return static_cast<PulseMaster*>(p)->slot(bit, high);
        };
        // Keep the stage 49 observer's ban on ordinary copy commands.
        // Count explicitly rejected interlock probes too.
        f.bridge.trace.observe = [](void* context, const Event& e) {
            auto& fixtureRef = *static_cast<Fixture*>(context);
            if (e.op == Op::Arm || e.op == Op::Final || e.op == Op::Complete || e.op == Op::Disarm)
                CHECK(fixtureRef.bridge.inhibited && !e.reply.status.ok());
            ++fixtureRef.observed;
        };
    }

    void mark(Step step, std::optional<std::uint64_t> at = {}) {
        edges.push_back({step, at.value_or(f.time.us), f.observed});
        if (cancelAt == step) f.wire.owner.cancelled = true;
        if (observe) observe(*this, step);
    }

    // Autonomous edges take effect at absolute backend ticks. A stalled
    // caller can observe several elapsed events at once. Never restart
    // a timer from the late observation or move the caller clock back.
    bool powered() const {
        return phase == Phase::Active && f.time.us - shots.back().start < cutoffAt - shots.back().start;
    }

    void advanceTo(std::uint64_t tick) {
        const auto left = tick - f.time.us;
        if (left <= UINT32_MAX) f.time.advance(static_cast<unsigned>(left), stall);
    }

    // Only the two addressed writes are new. All read frames, including
    // both CRCs and the AA factory byte, still come from Chip::slot.
    bool slot(unsigned bit, bool high) {
        auto& chip = f.chip;
        auto& bytes = chip.frame;
        if (bit < 8 || (bytes[0] != 0x0f && bytes[0] != 0x55)) return chip.slot(bit, high);
        const auto mask = static_cast<Byte>(1u << (bit % 8));
        if (bit < 32) {
            if (bit == 8) bytes[3] = 0;
            if (high) bytes[bit / 8] |= mask;
            if (bit == 31) {
                ++commands;
                pointer = bytes[1] + 256u * bytes[2];
                chip.checksum(0, 4, badCrc);
            }
            return high;
        }
        if (bit < 40) return (bytes[4] & mask) != 0;
        CHECK(bit < 48 && phase == Phase::Idle && reply.ready && reply.disarmed);
        const auto value = cell();
        ++verifies;
        if (bit == 47) ++pointer;
        return (value & mask) != 0;
    }

    Byte& cell() {
        const bool status = f.chip.frame[0] == 0x55;
        CHECK(pointer < (status ? 8u : 128u));
        return status ? f.chip.status[pointer] : data[pointer];
    }

    bool isolated(ProfileId id) const {
        const auto* pop = f.line.population;
        if (!pop || !pop->insertionControlled || !pop->parts || pop->size != 1 ||
            pop->parts[0].id != id || !pop->parts[0].idleUa || pop->parts[0].count != 1)
            return false;
        for (const auto& d : f.wire.devices)
            if (&d != &f.chip.device && d.present) return false;
        return true;
    }

    bool live(const Ticket& t) const {
        const auto state = f.port.master(f.port.context);
        const auto& s = t.source;
        const auto& device = f.chip.device;
        const auto* pop = f.line.population;
        return !f.wire.shorted && isolated(s.identity.profile) && supply.fits(s.identity.profile, s.route) &&
               pop->minimumMv <= supply.returnMv && pop->maximumMv >= supply.returnMv &&
               fitsPopulation(f.line) && linePower(f.port) &&
               t.lease && state.lease == t.lease && state.generation == t.generation &&
               matches(state.reserved, s.route) && matches(state.route, s.route) &&
               state.assist == Assist::Off && state.speed == WireSpeed::Standard &&
               f.driver.isCurrent(s, t.generation) && sameSource(s, f.q.source) &&
               checkOwner(f.wire.owner, {s.route, t.lease, {}, 0, 0, &f.line}, s.connection, s.rom).ok() &&
               device.present && device.participating && device.rom == s.rom &&
               f.wire.mode == Wire::Mode::Selected && f.wire.slots == 40 &&
               f.chip.frame[0] == (t.space == Space::Data ? 0x0f : 0x55) &&
               pointer == t.address && f.chip.frame[3] == t.value &&
               t.debitUs == supply.widthUs.maximum();
    }

    bool arm(const Ticket& t) {
        if (phase != Phase::Idle || f.bridge.inhibited ||
            t.reservation <= lastReservation || !live(t)) return false;
        lastReservation = t.reservation;
        armed = t;
        reply = {};
        f.bridge.inhibited = true;
        phase = Phase::Armed;
        armTime = f.time.us;
        mark(Step::Arm);
        return true;
    }

    static unsigned ticks(Interval ns) {
        return (ns.maximum() - 1) / 1000 + 1;
    }

    void preDelay() {
        CHECK(phase == Phase::Armed);
        f.time.advance(ticks(supply.beforeNs));
        mark(Step::Delay);
    }

    bool trigger(const Ticket& t) {
        if (phase != Phase::Armed || !f.bridge.inhibited || !armed.matchesTicket(t) || !live(t) ||
            f.time.us - armTime < ticks(supply.beforeNs)) return false;
        phase = Phase::Active;
        const auto wave = supply;
        const auto width = wave.widthUs;
        const auto start = f.time.us + ticks(wave.riseNs);
        cutoffAt = start + width.maximum();
        const auto returnedAt = cutoffAt + ticks(wave.fallNs);
        const auto readyAt = returnedAt + ticks(wave.afterNs);
        Shot shot{{}, f.chip.device.rom, t.reservation, start, 0};
        std::copy_n(f.chip.frame.begin(), 5, shot.frame.begin());
        shots.push_back(shot);
        reply.dispatch = lostAck ? DispatchState::Possible : DispatchState::Sent;
        reply.minimumUs = lostAck ? 0u : width.nominal - width.error;
        reply.maximumUs = width.maximum();
        mark(Step::Trigger);
        // Entire interval runs on Time::us even if the caller disappears.
        advanceTo(start);
        mark(Step::Pulse, start);
        advanceTo(cutoffAt);
        CHECK(!powered());
        cell() = stored.value_or(static_cast<Byte>(cell() & shot.frame[3]));
        shots.back().cutoff = cutoffAt;
        mark(Step::Cutoff, cutoffAt);
        reply.bounded = !lostBound;
        reply.waveform = !badWave && reply.bounded;
        advanceTo(returnedAt);
        if (lostReturn || f.wire.shorted) phase = Phase::Unsafe;
        else {
            phase = Phase::Returned;
            reply.returned = true;
            mark(Step::Return, returnedAt);
            advanceTo(readyAt);
            phase = Phase::Ready;
            reply.ready = true;
            mark(Step::Ready, readyAt);
        }
        return true;
    }

    bool disarm(const Ticket& t) {
        if (!armed.matchesTicket(t) || (phase != Phase::Armed && phase != Phase::Ready &&
                                      phase != Phase::Unsafe)) return false;
        if (failedDisarm || phase == Phase::Unsafe) {
            if (reply.dispatch == DispatchState::Unsent) {
                reply.dispatch = DispatchState::Possible;
                reply.maximumUs = armed.debitUs;
            }
            phase = Phase::Quarantined;
            f.port.quarantine(f.port.context);
        } else {
            phase = Phase::Idle;
            reply.disarmed = true;
            f.bridge.inhibited = false;
        }
        mark(Step::Disarm);
        return reply.disarmed;
    }
};
} // namespace
