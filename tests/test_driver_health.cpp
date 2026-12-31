// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/OneWireEEPROM.h>
#include "FakeBus.h"
#include "Session.h"
#include "TestLine.h"

#include <cstdio>

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::test;

int failures{};
#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); ++failures; \
} } while (false)

constexpr Config config{{0x2d, 1, 2, 3, 4, 5, 6, 0x57}, {ProfileId::Ds2431A2Plus, 17},
                        {7, ProfileId::Ds2431A2Plus, 2800, 5250, -40, 85}, true, 2, clientSelection};
constexpr Region data{RegionKind::Ordinary, {0, 128}};

struct Fixture {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream};
    Wire& wire{bridge.wires[0]};
    Trace& trace{bridge.trace};
    Transport port{bridge.port(0)};
    LineEnvelope line{searchLine(port)};
    ClaimSlot slot;
    Bus bus;
    Driver driver;
    MemorySource source{};
    bool nested{};

    Fixture() {
        port.callbackUs = 50000;
        port.envelope = &line;
        port.ownerContext = this;
        port.owner = [](void* context) {
            auto& f = *static_cast<Fixture*>(context);
            if (f.nested) {
                f.nested = false;
                CHECK(f.driver.end().is(Err::Busy));
                CHECK(f.driver.bind(f.bus, config).is(Err::Busy));
                CHECK(f.driver.recover({}).status().is(Err::Busy));
                CHECK(f.driver.probe({}).status().is(Err::Busy));
                CHECK(f.driver.checkAccess({}, {}).is(Err::Busy));
            }
            ++f.trace.owners;
            return f.wire.owner;
        };
        wire.devices[0] = {config.rom, true};
        wire.owner.exclusiveRom = config.rom;
        CHECK(bus.bind({port, &slot, 1, false, clientSelection}).ok());
        source = {bus.binding(), port.line, 1, config.rom, config.identity, config.window};
    }

    ~Fixture() {
        CHECK(driver.end().ok() && bus.end().ok());
        CHECK(!upstream.lease && trace.size == trace.total);
    }

    BusRequest job(bool recovery = false) const {
        TransportBounds limits{};
        if (recovery) CHECK(driver.estimateCheck(true, false, limits).ok());
        else CHECK(bus.estimateSearch(1, false, limits).ok());
        return {bus.binding(), wire.owner.connection, {time.caller, limits.jobUs}, limits};
    }

    Status access(MemoryOp op = MemoryOp::Read) const {
        const auto calls = trace.total;
        const auto clocks = trace.clocks;
        const auto status = driver.checkAccess({source, op, data, {0, 1}}, {source, op, data});
        CHECK(trace.total == calls && trace.clocks == clocks);
        return status;
    }
};

void neutral(const Driver& driver, const SettingsSnapshot& before) {
    const auto now = driver.getSettings();
    CHECK(now.state == before.state && now.initialized == before.initialized && now.present == before.present);
    CHECK(now.connection == before.connection && now.generation == before.generation);
    CHECK(now.lastStatus.code == before.lastStatus.code && now.lastError.code == before.lastError.code);
    CHECK(now.totalFailures == before.totalFailures && now.totalSuccess == before.totalSuccess);
    CHECK(now.consecutiveFailures == before.consecutiveFailures && now.totalAbsences == before.totalAbsences);
    CHECK(now.lastOkUs == before.lastOkUs && now.lastErrorUs == before.lastErrorUs);
}

void absentStartup() {
    Fixture f;
    auto& d = f.driver;
    f.wire.devices[0].present = false;
    CHECK(d.begin(f.bus, config, f.job()).status().is(Err::NoDevice));
    const auto absent = d.getSettings();
    CHECK(absent.state == DriverState::Offline && !absent.initialized && absent.present == false);
    CHECK(absent.totalAbsences == 1 && !absent.totalFailures && !absent.totalSuccess);
    CHECK(!absent.lastOkUs && absent.lastErrorUs == f.time.caller);
    CHECK(f.trace.compare({Op::Acquire, Op::Select, Op::Reset, Op::Unlock}) == Difference::Match);
    ++f.wire.owner.connection;
    f.wire.devices[0].present = true;
    CHECK(d.probe(f.job()).status().ok());
    const auto before = f.trace.total;
    CHECK(d.initialize(f.job()).status().is(Err::Protected));
    CHECK(d.begin(f.bus, config, f.job()).status().is(Err::Protected));
    CHECK(f.access().is(Err::Protected) && f.access(MemoryOp::Edit).is(Err::Protected));
    CHECK(before == f.trace.total);
    neutral(d, absent);
    CHECK(d.recover(f.job(true)).status().ok());
    CHECK(d.isOnline() && d.lastStatus().ok() && d.lastError().is(Err::NoDevice));
    CHECK(f.access().is(Err::StaleBinding));
    ++f.source.connection;
    CHECK(f.access().ok());
}

void threshold() {
    Fixture f;
    auto& d = f.driver;
    f.time.caller = UINT32_MAX;
    f.bridge.faults[0] = {0, Fault::Fail};
    CHECK(d.begin(f.bus, config, f.job()).status().is(Err::Transport));
    const auto degraded = d.getSettings();
    CHECK(degraded.lastError.detail == -7 && degraded.lastErrorUs == 0 && !degraded.lastOkUs);
    CHECK(degraded.consecutiveFailures == 1 && degraded.totalFailures == 1 && !degraded.present);
    CHECK(degraded.state == DriverState::Degraded && !d.isInitialized());
    CHECK(!f.access().ok());
    auto bad = config;
    bad.offlineThreshold = 0;
    CHECK(d.begin(f.bus, bad, f.job()).status().is(Err::InvalidArgument));
    auto shortJob = f.job();
    --shortJob.deadline.budgetUs;
    CHECK(d.initialize(shortJob).status().is(Err::Timeout));
    f.wire.owner.cancelled = true;
    CHECK(d.initialize(f.job()).status().is(Err::Cancelled));
    f.wire.owner.cancelled = false;
    CHECK(f.trace.total == 1);
    neutral(d, degraded);

    // BufferTooSmall from a dispatched triplet is a backend fault.
    f.bridge.faults[1] = {f.trace.total + 4, Fault::BackendFull};
    CHECK(d.begin(f.bus, config, f.job()).status().is(Err::BufferTooSmall));
    CHECK(d.state() == DriverState::Offline && d.lastError().detail == -17);
    CHECK(d.getSettings().totalFailures == 2 && d.getSettings().consecutiveFailures == 2);
    f.bridge.faults[2] = {f.trace.total + 3, Fault::Fail};
    CHECK(d.recover(f.job(true)).status().is(Err::Transport));
    CHECK(d.state() == DriverState::Offline && d.getSettings().totalFailures == 3);
    const auto lastFailure = d.getSettings().lastErrorUs;
    CHECK(d.recover(f.job(true)).status().ok());
    const auto ready = d.getSettings();
    CHECK(ready.totalSuccess == 1 && ready.totalFailures == 3 && !ready.consecutiveFailures);
    CHECK(ready.lastOkUs == f.time.caller && ready.lastErrorUs == lastFailure && ready.lastStatus.ok());
}

void probesAndAdmission() {
    Fixture f;
    auto& d = f.driver;
    f.nested = true;
    CHECK(d.begin(f.bus, config, f.job()).status().ok() && !f.nested);
    const auto ready = d.getSettings();
    CHECK(ready.totalSuccess == 1 && d.isOnline() && f.access().ok());
    f.wire.devices[0].present = false;
    CHECK(d.probe(f.job()).status().is(Err::NoDevice));
    neutral(d, ready);
    f.wire.devices[0].present = true;
    f.wire.shorted = true;
    CHECK(d.probe(f.job()).status().is(Err::LineFault));
    f.wire.shorted = false;
    neutral(d, ready);

    // Withhold I/O after doubt, even with no change of connection.
    f.wire.owner.authorized = false;
    const auto before = f.trace.total;
    CHECK(f.access().is(Err::Protected));
    CHECK(d.recover(f.job(true)).status().is(Err::Protected));
    CHECK(f.trace.total == before);
    neutral(d, ready);
    f.wire.owner.authorized = true; // Explicitly admit only the new check.
    CHECK(d.recover(f.job(true)).status().ok());
    CHECK(d.getSettings().totalSuccess == 2);
    f.nested = true;
    CHECK(f.access().ok() && !f.nested);

    const auto current = d.getSettings();
    f.wire.owner.exclusiveRom.reset();
    CHECK(f.access().is(Err::Protected));
    f.wire.owner.exclusiveRom = config.rom;
    ++f.source.identity.provenance;
    CHECK(f.access().is(Err::StaleBinding));
    --f.source.identity.provenance;
    ++f.wire.owner.configuration;
    CHECK(f.access().is(Err::StaleBinding));
    neutral(d, current);
}

void unreservedPower() {
    for (auto assist : {Assist::Armed, Assist::Active, Assist::Uncertain}) {
        Fixture f;
        auto& d = f.driver;
        CHECK(d.begin(f.bus, config, f.job()).status().ok());
        const auto ready = d.getSettings();
        const auto before = f.trace.total;
        f.bridge.nextAssist = assist;
        CHECK(d.checkAccess({f.source, MemoryOp::Read, data, {0, 1}},
                            {f.source, MemoryOp::Read, data}).is(Err::PowerUnavailable));
        CHECK(d.probe(f.job()).status().is(Err::PowerUnavailable));
        CHECK(f.trace.total == before + 1 && f.trace.events[before].op == Op::Quarantine);
        neutral(d, ready);
        CHECK(d.recover(f.job(true)).status().ok() && d.end().ok());

        f.bridge.nextAssist = assist;
        CHECK(f.bus.end().is(Err::PowerUnavailable));
        CHECK(f.bus.end().is(Err::PowerUnavailable));
        CHECK(f.bus.recover(f.job()).status().ok());
    }
}

void neutralProbeLostMaster() {
    for (auto fault : {Fault::BridgeReset, Fault::Fail}) {
        Fixture f;
        auto& d = f.driver;
        CHECK(d.begin(f.bus, config, f.job()).status().ok());
        const auto ready = d.getSettings();
        // Lose the bridge during reset, or fail the final unlock.
        const bool lost = fault == Fault::BridgeReset;
        f.bridge.faults[0] = {f.trace.total + (lost ? 2u : 68u), fault};
        CHECK(!d.probe(f.job()).status().ok());
        neutral(d, ready);
        CHECK(f.access().is(lost ? Err::StaleBinding : Err::PowerUnavailable));
        CHECK(d.recover(f.job(true)).status().ok());
        CHECK(d.getSettings().generation == ready.generation + (lost ? 1u : 0u));
        CHECK(f.access().ok());
    }
}

void staleEvidence() {
    Fixture f;
    auto& d = f.driver;
    f.wire.owner.connection = 0;
    CHECK(d.begin(f.bus, config, f.job()).status().is(Err::StaleBinding));
    CHECK(!f.trace.total && !d.isInitialized());
    f.wire.owner.connection = 1;
    CHECK(d.initialize(f.job()).status().ok());
    const auto ready = d.getSettings();

    auto expired = f.job();
    --expired.deadline.budgetUs;
    CHECK(d.begin(f.bus, config, expired).status().is(Err::Timeout));
    neutral(d, ready);

    char key{};
    const Dispatch take{f.port.line, &key, ProtocolPhase::Select, 50, 10};
    CHECK(f.port.acquire(f.port.context, take).status.ok());
    CHECK(f.port.select(f.port.context, take).status.ok());
    auto loan = f.job();
    CHECK(d.estimateCheck(false, true, loan.limits).ok());
    loan.lease = BorrowedLease{&key, loan.binding, 1, ready.generation + 1, loan.deadline};
    const auto before = f.trace.total;
    CHECK(d.initialize(loan).status().is(Err::StaleBinding));
    CHECK(f.trace.total == before);
    neutral(d, ready);
    const Dispatch drop{f.port.line, &key, ProtocolPhase::Cleanup, 5, 5};
    CHECK(f.port.unlock(f.port.context, drop).status.ok());

    auto changed = config;
    ++changed.identity.provenance;
    f.source.identity = changed.identity;
    CHECK(d.bind(f.bus, changed).ok());
    CHECK(!d.isCurrent(f.source, ready.generation) && !d.getSettings().present);
    CHECK(d.initialize(f.job()).status().ok());
    CHECK(d.isCurrent(f.source, ready.generation));
}

void isolation() {
    Fixture f;
    auto declaration = config;
    declaration.unique = false;
    f.wire.devices[1] = {config.rom, true};
    CHECK(f.driver.begin(f.bus, declaration, f.job()).status().ok());
    CHECK(f.access().is(Err::Protected) && f.access(MemoryOp::Edit).is(Err::Protected));
    CHECK(f.driver.isOnline());
}

void saturation() {
    SettingsSnapshot s{};
    s.config = config;
    s.totalFailures = s.totalAbsences = s.totalSuccess = s.consecutiveFailures = UINT32_MAX - 1;
    const auto record = [&](Err cause) {
        recordHealth(s, Status::Error(cause, "test"), 42, {}, false, false);
    };
    record(Err::Transport);
    record(Err::LineFault);
    CHECK(s.totalFailures == UINT32_MAX && s.consecutiveFailures == UINT32_MAX);
    CHECK(s.state == DriverState::Offline && !s.present);
    record(Err::NoDevice);
    record(Err::NoDevice);
    CHECK(s.totalAbsences == UINT32_MAX && !s.consecutiveFailures && s.present == false);
    recordHealth(s, {}, 45, {}, false, false);
    record(Err::VerifyMismatch);
    CHECK(s.totalSuccess == UINT32_MAX && s.totalFailures == UINT32_MAX && s.present == true);
    CHECK(s.state == DriverState::Ready && !s.consecutiveFailures && s.lastError.is(Err::VerifyMismatch));
    CHECK(s.lastOkUs == 42 && s.lastErrorUs == 42 && s.lastStatus.is(Err::VerifyMismatch));
}
} // namespace

int main() {
    absentStartup();
    threshold();
    probesAndAdmission();
    unreservedPower();
    neutralProbeLostMaster();
    staleEvidence();
    isolation();
    saturation();
    return failures ? 1 : 0;
}
