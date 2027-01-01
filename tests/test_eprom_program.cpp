// SPDX-License-Identifier: MIT
#include "EpromProgram.h"

namespace {
Supply synthetic(const Fixture& f) {
    return {f.chip.part.id, f.port.line, true, true, true, true, true,
            11500, 12000, 0, 0, 10000, 0, -40, 50, {500,0}, {5000,0},
            {5002,1}, {5002,1}, {490,10}, 5000};
}

struct Rig {
    Fixture f;
    PulseMaster m{f};
    Ledger ledger{f.config.rom, f.config.identity, true};
    Permit p{};
    Result result{};

    explicit Rig(const Part& part = parts[0]) : f(part, part.enabled) {
        m.supply = synthetic(f);
        p.source = f.q.source;
        p.generation = p.nextReservation = 1;
        p.span = {7,1};
        p.values[0] = 0xf0;
        p.attempts = 1;
        p.authorized = p.inspect = true;
    }

    std::size_t count(Step step) const {
        return static_cast<std::size_t>(std::count_if(m.edges.begin(), m.edges.end(),
            [step](const Edge& e) { return e.step == step; }));
    }

    Status run() {
        auto n = m.shots.size();
        Program(m, ledger, p, result).run();
        for (std::size_t i = 0; i < result.units.size(); ++i) {
            const auto& u = result.units[i];
            const auto& pulse = result.pulses[i];
            if (pulse.dispatch == DispatchState::Unsent) {
                CHECK(u.copy == CopyState::Unsent && !pulse.maximumUs);
                continue;
            }
            CHECK(u.attempt && u.copy != CopyState::Unsent && !u.skipped && u.stagedBytes == 1);
            CHECK(u.physical.offset == p.span.offset + i && u.physical.length == 1);
            CHECK(*u.attempt == (p.failed ? AttemptKind::Correction :
                                 p.space == Space::Data ? AttemptKind::Ordinary : AttemptKind::Protection));
            CHECK((u.copy == CopyState::Confirmed) == u.verify.has_value());
            if (n == m.shots.size()) {
                CHECK(m.failedDisarm && pulse.dispatch == DispatchState::Possible && !pulse.disarmed);
                continue;
            }
            const auto& shot = m.shots[n++];
            CHECK(shot.rom == p.source.rom && shot.reservation == result.reservations[i]);
            CHECK(shot.frame[0] == (p.space == Space::Data ? 0x0f : 0x55));
            CHECK(shot.frame[1] == u.physical.offset && !shot.frame[2] && shot.frame[3] == p.values[i]);
            CHECK(shot.frame[4] == crc8(shot.frame.data(), 4));
            CHECK(shot.cutoff - shot.start == pulse.maximumUs);
        }
        CHECK(n == m.shots.size());
        return result.status;
    }

    void reject() {
        const auto callbacks = f.observed;
        const auto arms = count(Step::Arm);
        CHECK(!run().ok() && callbacks == f.observed && count(Step::Arm) == arms);
    }

    void correct() {
        p.failed = ledger.at(p.space, p.span.offset).id;
        p.original = 0xff;
        p.nextReservation = ledger.serial + 1;
    }

    ~Rig() {
        const auto state = f.port.master(f.port.context);
        if (state.assist == Assist::Off) return;
        // Test teardown models external isolation and proof of no residual
        // voltage. No reset, replay, ledger change or recovery in Program.
        CHECK(state.assist == Assist::Uncertain);
        if (m.phase == Phase::Quarantined) CHECK(f.bridge.inhibited && state.lease);
        else CHECK(!f.bridge.inhibited && result.transfer.cleanup && !result.transfer.cleanup->ok());
        f.bridge.inhibited = false;
        Dispatch d{f.port.line, state.lease ? state.lease : this, ProtocolPhase::Select, 50, 10};
        if (!state.lease) CHECK(f.port.acquire(f.port.context, d).status.ok());
        CHECK(f.port.recover(f.port.context, d).status.ok());
        d.phase = ProtocolPhase::Cleanup;
        CHECK(f.port.unlock(f.port.context, d).status.ok());
    }
};

void sequence() {
    Rig r;
    const auto status = r.run();
    if (!status.ok()) std::fprintf(stderr, "%s / %s\n", status.msg, r.result.transfer.primary.msg);
    CHECK(status.ok() && r.result.verified == 1 && r.result.lastVerified == 7);
    CHECK(r.m.data[7] == 0xf0 && r.m.verifies == 8 && r.m.pointer == 8);
    CHECK(r.m.shots[0].frame[4] == 0x94); // CRC-8 of 0F 07 00 F0.
    CHECK(r.f.chip.pages == 2 && r.f.chip.statuses == 2 && !r.f.chip.streams);
    const Step order[]{Step::Admit, Step::Command, Step::Reserve, Step::Arm, Step::Delay,
                       Step::Trigger, Step::Pulse, Step::Cutoff, Step::Return, Step::Ready,
                       Step::Disarm, Step::Verify, Step::Readback};
    const auto& e = r.m.edges;
    CHECK(e.size() == std::size(order));
    for (unsigned i = 0; i < std::size(order); ++i) CHECK(e[i].step == order[i]);
    CHECK(e[4].at - e[3].at == 6 && e[6].at - e[5].at == 1 && e[7].at - e[6].at == 500);
    CHECK(e[8].at - e[7].at == 5 && e[9].at - e[8].at == 6);
    CHECK(e[3].callbacks == e[11].callbacks && e[12].callbacks == e[11].callbacks + 1);
    CHECK(r.result.pulses[0].minimumUs == 480 && r.ledger.data[7].chargedUs == 500);
}

void limits() {
    for (const auto& part : parts) {
        Rig r(part);
        auto& m = r.m;
        auto& s = m.supply;
        const auto id = part.id;
        const auto good = s;
        CHECK(s.voltage(id) == (id != ProfileId::Gx2505));
        s.minimumMv = 7000;
        s.maximumMv = 8000;
        CHECK(s.voltage(id) == (id == ProfileId::Gx2505));
        ++s.overshootMv;
        CHECK(!s.voltage(id));
        s = good;
        if (id != ProfileId::Gx2505) {
            for (auto delay : {&s.beforeNs, &s.afterNs}) {
                for (auto bad : {Interval{5000,0}, Interval{4999,0}, Interval{5001,1}}) {
                    *delay = bad;
                    CHECK(!s.delays(id));
                    r.reject();
                }
                *delay = {5001,0};
                CHECK(s.delays(id));
            }
            s = good;
            CHECK(s.delays(id) && s.voltage(id));
        }
        if (id == ProfileId::Ds2502) {
            for (auto width : {Interval{479,0}, Interval{480,1}, Interval{5000,1}, Interval{5001,0}}) {
                s.widthUs = width;
                CHECK(!s.fits(id, r.f.port.line));
                r.reject();
            }
            for (auto width : {Interval{480,0}, Interval{5000,0}}) {
                s.widthUs = width;
                CHECK(s.fits(id, r.f.port.line));
            }
            s = good;
        }
        if (!part.small()) {
            if (id == ProfileId::Gx2505) {
                s.minimumMv = 7000;
                s.maximumMv = 8000;
            }
            CHECK(s.voltage(id) && !s.fits(id, r.f.port.line));
            r.reject();
            if (part.enabled && part.pages == 64) {
                CHECK(m.isolated(id));
                const LinePart mixed[]{{ProfileId::Ds2505,1,8}, {ProfileId::Gx2505,1,8}};
                r.f.population.parts = mixed;
                r.f.population.size = 2;
                CHECK(!m.isolated(id));
                r.reject();
                r.f.population.parts = &r.f.member;
                r.f.population.size = 1;
                r.f.member.id = ProfileId::Unknown;
                CHECK(!m.isolated(id));
                r.reject();
                r.f.member.id = id;
            }
            r.p.source.identity.provenance = 0;
            r.reject();
            CHECK(!r.count(Step::Arm) && m.shots.empty());
        }
        if (part.enabled) {
            auto q = r.f.q;
            q.operation = MemoryOp::Edit;
            const auto callbacks = r.f.observed;
            CHECK(r.f.driver.write({}, q, {q.source, q.operation, q.region, {}, 1}, {})
                  .status().is(Err::UnsupportedProfile));
            CHECK(callbacks == r.f.observed && m.edges.empty());
        }
    }
}

void refusals() {
    Rig r;
    auto& s = r.m.supply;
    const auto good = s;
    CHECK(s.fits(parts[0].id, r.f.port.line));
    const auto reject = [&] {
        r.reject();
        CHECK(r.result.risk && r.result.risk->offset == 7 && r.result.risk->length == 1);
        s = good;
    };
    CHECK(r.f.port.autonomous && r.f.port.supply && r.f.port.arm);
    s = {};
    reject();
    s.path = ProfileId::Ds2505;
    reject();
    ++s.line.channel;
    reject();
    for (auto flag : {&s.authenticated, &s.qualified, &s.autonomous, &s.returnProven, &s.isolated}) {
        *flag = false;
        reject();
    }
    --s.minimumMv;
    reject();
    ++s.maximumMv;
    reject();
    ++s.lossMv;
    reject();
    ++s.overshootMv;
    reject();
    s.overshootMv = UINT32_MAX;
    reject();
    --s.minimumC;
    reject();
    ++s.maximumC;
    reject();
    --s.availableUa;
    reject();
    ++s.otherUa;
    reject();
    s.returnMv = 0;
    reject();
    for (auto edge : {&s.riseNs, &s.fallNs})
        for (auto bad : {Interval{499,0}, Interval{5001,0}, Interval{501,2}, Interval{5000,1}}) {
            *edge = bad;
            reject();
        }
    for (auto bad : {Interval{479,0}, Interval{5001,0}, Interval{480,1}, Interval{5000,1},
                     Interval{500,UINT32_MAX}}) {
        s.widthUs = bad;
        reject();
    }
    for (unsigned width : {480u,5000u}) {
        Rig x;
        x.m.supply.widthUs = {width,0};
        CHECK(x.run().ok() && x.ledger.data[7].chargedUs == width);
    }

    auto& p = r.p;
    const auto original = p;
    for (auto flag : {&p.authorized, &p.inspect, &p.speedWrite}) {
        *flag = !*flag;
        reject();
        p = original;
    }
    ++p.source.connection;
    reject();
    p = original;
    ++p.generation;
    reject();
    p = original;
    p.nextReservation = 2;
    reject();
    p = original;
    p.source.rom[2] ^= 1;
    r.reject();
    p = original;
    p.attempts = 0;
    reject();
    p = original;
    for (auto span : {Range{127,2}, Range{128,1}, Range{SIZE_MAX,1}, Range{1,SIZE_MAX}}) {
        p.span = span;
        r.reject();
        CHECK(!r.result.risk);
    }
    p = original;
    r.ledger.known = false;
    reject();
    r.ledger.known = true;
    r.ledger.data[7].reservedUs = 1;
    reject();
    r.ledger.data[7] = {};
    r.ledger.data[7].chargedUs = UINT32_MAX;
    reject();
    r.ledger.data[7] = {};
    r.ledger.serial = UINT64_MAX;
    reject();
    r.ledger.serial = 0;
    r.f.member.count = 2; // Silent peer.
    reject();
    r.f.member.count = 1;
    for (const auto& part : parts) {
        r.f.wire.devices[1] = {part.rom, true};
        reject();
    }
    r.f.wire.devices[1] = {{0x2d}, true};
    reject();
    r.f.wire.devices[1] = {};
    r.f.population.insertionControlled = false;
    reject();
    CHECK(r.m.edges.empty());
}

void preflight() {
    Rig r;
    r.p.span = {31,3};
    r.p.attempts = 3;
    r.p.values = {0x7f,0xff,0xf0};
    r.f.chip.status[0] = 0xfd;
    CHECK(r.run().is(Err::Protected) && r.f.chip.pages == 2);
    r.f.chip.status[0] = 0xff;
    r.m.data[33] = 0xe0;
    CHECK(r.run().is(Err::Protected) && !r.m.commands && !r.count(Step::Arm));
    r.m.data[33] = 0xff;
    r.ledger.data[33].chargedUs = 4501;
    r.reject();
    r.ledger.data[33].chargedUs = 4500;
    r.m.supply.widthUs = {490,11};
    r.reject();
    r.m.supply.widthUs = {490,10};
    CHECK(r.run().ok() && r.result.lastVerified == 33 && r.result.verified == 3);
    CHECK(r.result.skipped == 1 && r.result.units[1].skipped && !r.result.units[1].attempt);
    CHECK(r.m.shots.size() == 2 && r.m.data[31] == 0x7f && r.m.data[33] == 0xf0);
    CHECK(r.ledger.data[33].chargedUs == 5000 && !r.ledger.data[32].chargedUs);
    CHECK(r.result.risk && r.result.risk->offset == 31 && r.result.risk->length == 3);

    Rig partial;
    partial.p.span = {125,3};
    partial.p.attempts = 3;
    partial.p.values = {0xe0,0xf0,0xc0};
    partial.m.observe = [](PulseMaster& m, Step step) {
        if (step == Step::Trigger && m.shots.size() == 2) m.lostReturn = true;
    };
    CHECK(partial.run().is(Err::Uncertain));
    CHECK(partial.result.verified == 1 && partial.result.lastVerified == 125);
    CHECK(partial.result.ambiguous->offset == 126 && partial.m.shots.size() == 2);
    CHECK(partial.m.data[127] == 0xff && !partial.ledger.data[127].chargedUs);
}

void statusMap() {
    for (unsigned page = 0; page < 4; ++page) {
        Rig r;
        auto& p = r.p;
        p.space = Space::Lock;
        p.span = {0,1};
        p.page = page;
        r.f.chip.status[0] = 0xaf;
        p.values[0] = 0x0f;
        CHECK(r.run().is(Err::Protected) && !r.m.commands);
        p.values[0] = static_cast<Byte>(0xaf ^ (1u << page));
        r.ledger.data[0].chargedUs = 5000;
        CHECK(r.run().ok() && r.f.chip.status[0] == p.values[0] && r.f.chip.statuses == 3);
        CHECK(r.result.affectedPage->offset == page * 32 && r.result.affectedPage->length == 32);
        CHECK(r.ledger.status[0].chargedUs == 500 && r.ledger.data[0].chargedUs == 5000);
        p.space = Space::Data;
        p.nextReservation = 2;
        p.span = {page * 32 + 31,1};
        CHECK(r.run().is(Err::Protected) && r.m.shots.size() == 1);
    }
    Rig r;
    auto& p = r.p;
    p.space = Space::Redirect;
    p.page = 1;
    p.destination = 2;
    p.values[0] = 0xfd;
    for (unsigned a : {0u,1u,3u,4u,5u,6u,7u}) {
        p.span = {a,1};
        r.reject();
    }
    p.span = {2,1};
    for (unsigned dest : {0u,1u,4u}) {
        p.destination = dest;
        p.values[0] = static_cast<Byte>(255u - dest);
        CHECK(!r.run().ok() && !r.count(Step::Arm));
    }
    p.destination = 2;
    p.values[0] = 0xfd;
    r.f.chip.link(2,1);
    CHECK(!r.run().ok() && !r.count(Step::Arm));
    r.f.chip.status[3] = 0xff;
    CHECK(r.run().ok() && r.result.destination->offset == 64 && r.f.chip.status[2] == 0xfd);
    CHECK(r.m.shots[0].frame[4] == 0x9f); // CRC-8 of 55 02 00 FD.
    CHECK(r.ledger.status[2].chargedUs == 500 && !r.ledger.data[2].chargedUs);
}

void probeInterlock(PulseMaster& m) {
    auto& f = m.f;
    auto& port = f.port;
    const auto second = f.bridge.port(1);
    const auto slots = f.wire.slots;
    const auto time = f.time.us;
    Dispatch d{port.line, m.armed.lease, ProtocolPhase::Reset, 6000, 6000, &f.line};
    CHECK(port.reset(port.context, d).status.is(Err::PowerUnavailable));
    d.phase = ProtocolPhase::Copy;
    CHECK(port.arm(port.context, d, true, 5000).status.is(Err::PowerUnavailable));
    d.phase = ProtocolPhase::Select;
    CHECK(port.readBit(port.context, d).status.is(Err::PowerUnavailable));
    CHECK(port.recover(port.context, d).status.is(Err::PowerUnavailable));
    d.line = second.line;
    d.lease = &second;
    CHECK(second.acquire(second.context, d).status.is(Err::PowerUnavailable));
    CHECK(second.select(second.context, d).status.is(Err::PowerUnavailable));
    CHECK(f.wire.slots == slots && f.time.us == time);
}

void exclusion() {
    Rig r;
    r.m.observe = [](PulseMaster& m, Step step) {
        if (step < Step::Arm || step > Step::Ready) return;
        probeInterlock(m);
        auto wrong = m.armed;
        ++wrong.address;
        CHECK(!m.trigger(wrong) && !m.disarm(wrong));
        wrong = m.armed;
        ++wrong.reservation;
        CHECK(!m.trigger(wrong) && !m.disarm(wrong));
        CHECK(!m.arm(m.armed));
        if (step != Step::Delay) CHECK(!m.trigger(m.armed));
        if (step == Step::Pulse) CHECK(!m.disarm(m.armed));
    };
    CHECK(r.run().ok() && r.m.shots.size() == 1 && !r.m.trigger(r.m.armed));
    CHECK(!r.f.bridge.inhibited && !r.m.arm(r.m.armed));
    r.reject(); // Old owner request cannot authorize another transaction.
}

void interruptions() {
    // Cancel at every sequence boundary, including the last instant
    // before each independent read. Only mandatory cleanup may continue.
    for (auto at : {Step::Admit, Step::Command, Step::Reserve, Step::Arm, Step::Delay,
                    Step::Trigger, Step::Pulse, Step::Cutoff, Step::Return, Step::Ready,
                    Step::Disarm, Step::Verify, Step::Readback}) {
        Rig r;
        r.m.cancelAt = at;
        CHECK(!r.run().ok() && !r.result.verified && r.count(at) == 1);
        CHECK(r.count(Step::Arm) == r.count(Step::Disarm));
        CHECK(!r.f.bridge.inhibited && r.m.phase == Phase::Idle);
        const auto sent = at >= Step::Trigger;
        CHECK(r.m.shots.size() == (sent ? 1u : 0u));
        CHECK(r.ledger.data[7].chargedUs == (sent ? 500u : 0u));
        CHECK(!r.ledger.data[7].reservedUs && bool(r.result.ambiguous) == sent);
        CHECK(r.m.verifies == (at == Step::Readback ? 8u : 0u));
        if (sent) CHECK(r.count(Step::Cutoff) == 1 && r.count(Step::Ready) == 1);
    }
    for (auto at : {Step::Arm, Step::Trigger}) {
        Rig r;
        r.m.failedDisarm = true;
        r.m.cancelAt = at;
        CHECK(r.run().is(Err::Uncertain) && r.m.phase == Phase::Quarantined);
        CHECK(r.ledger.data[7].chargedUs == 500 && !r.m.verifies);
        CHECK(r.result.transfer.cleanup && !r.result.transfer.cleanup->ok());
        probeInterlock(r.m);
        r.reject();
    }
    for (bool lostAck : {false,true}) {
        Rig r;
        r.m.lostAck = lostAck;
        r.m.lostReturn = true;
        CHECK(r.run().is(Err::Uncertain) && r.m.phase == Phase::Quarantined);
        CHECK(r.ledger.data[7].chargedUs == 500 && !r.m.verifies && !r.count(Step::Return));
        CHECK(!r.result.pulses[0].returned && !r.result.pulses[0].ready);
        CHECK(r.f.chip.pages == 1 && r.f.chip.statuses == 1 && !r.result.verified);
        probeInterlock(r.m);
        r.correct();
        r.reject();
    }
    {
        Rig r;
        r.m.lostAck = r.m.stall = true;
        CHECK(r.run().is(Err::Uncertain) && r.m.shots.size() == 1);
        CHECK(r.m.shots[0].cutoff - r.m.shots[0].start == 500);
        CHECK(r.f.time.us - r.f.time.caller == 512 && r.m.verifies == 0);
        CHECK(r.result.pulses[0].dispatch == DispatchState::Possible && r.result.pulses[0].ready);
        Rig reboot;
        reboot.ledger = r.ledger;
        reboot.m.data = r.m.data;
        CHECK(reboot.ledger.data[7].chargedUs == 500);
        reboot.p.nextReservation = 2;
        reboot.reject();
        reboot.correct();
        reboot.reject();
    }
    for (bool unbounded : {true,false}) {
        Rig r;
        r.m.lostBound = unbounded;
        r.m.badWave = !unbounded;
        CHECK(r.run().is(Err::Uncertain) && !r.result.verified && !r.m.verifies);
        CHECK(r.ledger.known != unbounded && r.ledger.data[7].chargedUs == 500);
        r.correct();
        r.reject();
        if (unbounded) {
            r.p.failed = 0;
            r.p.span.offset = 8;
            r.reject();
        }
    }
}

void restart() {
    // Lose the call result *inside* the trigger, before bookkeeping
    // resumes. A pending attempt is already fully reserved on disk in
    // the model, including when that attempt was the one correction.
    for (bool correction : {false,true}) {
        Rig r;
        if (correction) {
            r.m.stored = 0xf8;
            CHECK(r.run().is(Err::VerifyMismatch));
            r.correct();
            r.m.stored.reset();
        }
        struct Snapshot { Ledger& live; Ledger saved{}; } snapshot{r.ledger};
        r.m.context = &snapshot;
        r.m.observe = [](PulseMaster& m, Step step) {
            if (step != Step::Pulse) return;
            auto& record = *static_cast<Snapshot*>(m.context);
            record.saved = record.live;
            m.f.time.advance(499, true);
            CHECK(m.powered());
            m.f.time.advance(1, true);
            CHECK(!m.powered());
            m.f.time.advance(200, true); // Caller returns after all three edges.
        };
        CHECK(r.run().ok());
        const auto& shot = r.m.shots.back();
        CHECK(r.m.edges[r.m.edges.size()-6].at == shot.start + 500);
        CHECK(shot.cutoff + 11 == r.m.edges[r.m.edges.size()-4].at);
        Rig reboot;
        reboot.ledger = snapshot.saved;
        reboot.m.data = r.m.data;
        const auto& pending = reboot.ledger.data[7];
        CHECK(pending.outcome == Outcome::Pending && pending.reservedUs == 500);
        CHECK(pending.chargedUs == (correction ? 500u : 0u));
        reboot.p.nextReservation = reboot.ledger.serial + 1;
        reboot.reject();
        reboot.p.failed = 1;
        reboot.p.original = 0xff;
        reboot.reject();
    }
}

void wireFaults() {
    Rig reference;
    const auto first = reference.f.observed;
    CHECK(reference.run().ok());
    const auto verify = reference.m.edges[11].callbacks;
    const auto last = reference.f.observed - 1; // Terminal unlock.
    for (auto call = first; call <= last; ++call) {
        Rig r;
        r.f.bridge.faults[0] = {call, Fault::Fail};
        CHECK(!r.run().ok());
        CHECK(r.result.verified == (call == last ? 1u : 0u));
        CHECK(bool(r.result.ambiguous) == (call >= verify && call < last));
        CHECK(r.ledger.data[7].chargedUs == (call >= verify ? 500u : 0u));
        CHECK(r.m.shots.size() == (call >= verify ? 1u : 0u));
    }
}

void disturbances() {
    {
        Rig r;
        r.m.observe = [](PulseMaster& m, Step step) {
            if (step == Step::Reserve) m.f.wire.shorted = true;
        };
        CHECK(!r.run().ok() && !r.count(Step::Arm) && r.m.shots.empty());
    }
    for (unsigned fault = 0; fault < 9; ++fault) {
        Rig r;
        r.m.observe = [](PulseMaster& m, Step step) {
            if (step != Step::Delay) return;
            switch (m.f.wire.unit) {
            case 0: ++m.f.wire.owner.connection; break;
            case 1: m.f.chip.device.rom[3] ^= 1; break;
            case 2: m.f.wire.devices[1] = {parts[1].rom, true}; break;
            case 3: m.f.wire.owner.authorized = false; break;
            case 4: ++m.supply.overshootMv; break;
            case 5: ++m.supply.widthUs.nominal; break;
            case 6: ++m.f.wire.owner.configuration; break;
            case 7: m.f.time.advance(10000000); break;
            case 8: m.f.wire.shorted = true; break;
            }
        };
        r.f.wire.unit = fault;
        CHECK(!r.run().ok() && r.m.shots.empty() && r.count(Step::Disarm) == 1);
        CHECK(r.result.units[0].copy == CopyState::Unsent && r.result.pulses[0].disarmed);
        CHECK(!r.ledger.data[7].chargedUs && !r.ledger.data[7].reservedUs);
    }
    // A stalled caller must leave room for the pulse and the verification.
    for (unsigned late : {0u, 1u}) {
        Rig r;
        TransportBounds bounds{};
        CHECK(estimate(r.f.port, {1, 0, 1200}, bounds).ok());
        const auto& s = r.m.supply;
        const auto needed = PulseMaster::ticks(s.beforeNs) + PulseMaster::ticks(s.afterNs) +
                            PulseMaster::ticks(s.riseNs) + PulseMaster::ticks(s.fallNs) +
                            s.widthUs.maximum() + 320 * r.f.port.callbackUs;
        r.f.wire.unit = r.f.time.caller + bounds.jobUs - needed + late;
        r.m.observe = [](PulseMaster& m, Step step) {
            if (step == Step::Delay) m.f.time.advance(m.f.wire.unit - m.f.time.caller);
        };
        const auto status = r.run();
        CHECK(r.m.shots.size() == 1 - late && (late ? status.is(Err::Timeout) : status.ok()));
        CHECK(r.ledger.data[7].chargedUs == (late ? 0u : 500u) && !r.ledger.data[7].reservedUs);
    }
    for (unsigned fault = 0; fault < 7; ++fault) {
        Rig r;
        r.f.wire.unit = fault;
        r.m.observe = [](PulseMaster& m, Step step) {
            if (step != Step::Readback) return;
            switch (m.f.wire.unit) {
            case 0: m.f.chip.device.present = false; break;
            case 1: m.f.chip.damage = Damage::Payload; break;
            case 2: m.f.chip.damage = Damage::Status; break;
            case 3: m.data[7] = 0xf8; break;
            case 4: m.data[8] = 0xf8; break;
            case 5: m.f.chip.status[0] = 0xfe; break;
            case 6: ++m.f.wire.owner.connection; break;
            }
        };
        CHECK(r.run().is(Err::Uncertain) && r.m.verifies == 8 && !r.result.verified);
        CHECK(r.ledger.data[7].outcome == Outcome::Unresolved);
        r.correct();
        r.reject();
    }
    for (auto fault : {Fault::Partial, Fault::Excess, Fault::OmitRx, Fault::ShortSuccess}) {
        Rig r;
        r.f.bridge.faults[0].fault = fault;
        r.f.bridge.faults[0].event = SIZE_MAX;
        r.m.observe = [](PulseMaster& m, Step step) {
            if (step == Step::Verify) m.f.bridge.faults[0].event = m.f.observed;
        };
        CHECK(r.run().is(Err::Uncertain) && !r.result.verified && r.m.shots.size() == 1);
    }
    for (bool control : {false,true}) {
        Rig r;
        if (control) {
            r.p.space = Space::Lock;
            r.p.span = {0,1};
            r.p.values[0] = 0xfe;
        }
        r.m.badCrc = true;
        CHECK(r.run().is(Err::Crc) && !r.count(Step::Arm) && r.m.commands == 1);
        const auto& u = r.result.units[0];
        CHECK(u.stagedBytes == 1 && u.write && u.write->is(Err::Crc) && !u.attempt);
    }
}

void mismatch() {
    for (Byte observed : std::array<Byte,3>{0xf0,0xe0,0xf8}) {
        Rig r;
        r.f.chip.link(0,2); // Alias must never move a debit or readback.
        r.m.stored = observed;
        const auto first = r.run();
        CHECK(first.is(observed == 0xf0 ? Err::Ok : Err::VerifyMismatch));
        CHECK(r.m.pointer == 8 && r.m.shots.size() == 1 && r.m.verifies == 8);
        CHECK(r.result.units[0].copy == CopyState::Confirmed);
        r.correct();
        if (observed != 0xf8) {
            CHECK(r.ledger.data[7].outcome == (observed == 0xf0 ? Outcome::Open : Outcome::PermanentLoss));
            r.reject();
            continue;
        }
        CHECK(r.ledger.data[7].outcome == Outcome::MissingClear);
        const auto permit = r.p;
        r.p.authorized = false;
        r.reject();
        r.p = permit;
        r.p.failed = 0;
        r.reject();
        r.p = permit;
        ++r.p.failed;
        r.reject();
        r.p = permit;
        r.p.original = 0xf8;
        r.reject();
        r.p = permit;
        r.p.values[0] = 0xe0;
        r.reject();
        r.p = permit;
        ++r.p.span.offset;
        r.reject();
        r.p = permit;
        r.m.stored.reset();
        CHECK(r.run().ok() && r.result.units[0].attempt == AttemptKind::Correction);
        CHECK(r.m.shots.size() == 2 && r.m.commands == 2 && r.m.verifies == 16);
        CHECK(r.m.shots[0].frame == r.m.shots[1].frame && r.m.data[7] == 0xf0);
        CHECK(r.m.data[8] == 0xff && r.m.data[71] == 0xff && r.ledger.data[7].chargedUs == 1000);
        CHECK(!r.ledger.data[71].chargedUs && !r.ledger.data[8].chargedUs);
    }
    for (unsigned fault = 0; fault < 5; ++fault) {
        Rig r;
        r.m.stored = 0xf8;
        if (fault == 0) r.m.data[7] = 0xf4;
        if (fault == 1) r.ledger.data[7].chargedUs = 4500;
        CHECK(r.run().is(fault ? Err::VerifyMismatch : Err::Uncertain));
        r.correct();
        if (fault < 2) {
            r.p.original = fault ? 0xff : 0xf4;
            r.reject();
        } else if (fault == 2) {
            r.m.data[7] = 0xf0;
            CHECK(r.run().is(Err::StalePreimage) && r.m.shots.size() == 1);
        } else if (fault == 3) {
            r.m.badCrc = true;
            CHECK(r.run().is(Err::Crc) && r.m.shots.size() == 1);
        } else {
            CHECK(r.run().is(Err::VerifyMismatch) && r.ledger.data[7].outcome == Outcome::Spent);
            Rig reboot;
            reboot.ledger = r.ledger;
            reboot.m.data = r.m.data;
            reboot.correct();
            reboot.reject();
            reboot.p.failed = 1;
            reboot.reject();
            reboot.p.failed = 0;
            reboot.reject();
        }
    }
}
} // namespace

int main() {
    limits();
    if (parts[0].enabled) {
        sequence();
        refusals();
        preflight();
        statusMap();
        exclusion();
        interruptions();
        restart();
        wireFaults();
        disturbances();
        mismatch();
    }
}
