// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/OneWireEEPROM.h>
#include "FakeBus.h"
#include "Session.h"
#include "TestLine.h"

#include <array>
#include <cstdio>
#include <type_traits>

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::test;

static_assert(!std::is_copy_constructible_v<Driver> && !std::is_move_constructible_v<Driver>);
static_assert(!std::is_copy_assignable_v<Driver> && !std::is_move_assignable_v<Driver>);
static_assert(std::is_same_v<decltype(&Driver::getSettings), SettingsSnapshot (Driver::*)() const>);
// Clients cannot save a release token for replay after the same driver reclaims a slot.
static_assert(std::is_same_v<decltype(&Driver::end), Status (Driver::*)() noexcept>);

int failures{};
#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); ++failures; \
} } while (false)

constexpr Config first{{0x2d, 1, 2, 3, 4, 5, 6, 0x57}, {ProfileId::Ds2431A2Plus, 17},
                       {7, ProfileId::Ds2431A2Plus, 2800, 5250, -40, 85}, true, 5, clientSelection};
constexpr Config peer{{0x2d, 1, 2, 3, 4, 5, 0x86, 0xdb}, {ProfileId::Ds2431A1, 18},
                      {7, ProfileId::Ds2431A1, 2800, 5250, -40, 85}, true, 2, clientSelection};
constexpr Config page{{0x23, 1, 2, 3, 4, 5, 6, 0x28}, {ProfileId::Ds24b33, 19},
                      {7, ProfileId::Ds24b33, 3000, 3500, -20, 70}, false, 4, clientSelection};

struct Fixture {
    Time time;
    Upstream upstream;
    FakeBus bridge{time, upstream};
    Trace& trace{bridge.trace};
    Wire& wire{bridge.wires[0]};
    Transport port{};
    LineEnvelope line{};
    ClaimSlot slots[2]{};
    Bus bus;

    Fixture() {
        wire.owner.connection = 41;
        wire.owner.configuration = 19;
        wire.devices[0] = {first.rom, true};
        wire.devices[1] = {peer.rom, true};
        port = bridge.port(0);
        port.callbackUs = 50000;
        line = searchLine(port, 5001);
        port.envelope = &line;
        CHECK(bus.bind({port, slots, 2, false, clientSelection}).ok());
    }

    auto callbacks() const {
        return std::array{trace.total, trace.owners, trace.snapshots, trace.clocks};
    }

    BusRequest job(const Driver& driver, bool recovery = false) const {
        const auto before = callbacks();
        TransportBounds bounds{};
        CHECK(driver.estimateCheck(recovery, false, bounds).ok());
        CHECK(before == callbacks());
        return {bus.binding(), wire.owner.connection, {time.caller, bounds.jobUs}, bounds};
    }

    ~Fixture() {
        CHECK(!upstream.lease && trace.size == trace.total);
        CHECK(bus.end().ok());
    }
};

void checkConfig(const Config& got, const Config& expected) {
    CHECK(got.rom == expected.rom && got.identity.profile == expected.identity.profile);
    CHECK(got.identity.provenance == expected.identity.provenance && got.unique == expected.unique);
    CHECK(got.offlineThreshold == expected.offlineThreshold);
    const auto& a = got.window;
    const auto& b = expected.window;
    CHECK(a.envelopeId == b.envelopeId && a.participant == b.participant);
    CHECK(a.minimumMv == b.minimumMv && a.maximumMv == b.maximumMv);
    CHECK(a.minimumC == b.minimumC && a.maximumC == b.maximumC);
}

void unchanged(const SettingsSnapshot& a, const SettingsSnapshot& b) {
    checkConfig(a.config, b.config);
    CHECK(a.available == b.available && a.initialized == b.initialized && a.present == b.present);
    CHECK(a.epoch == b.epoch && a.connection == b.connection && a.configuration == b.configuration);
    CHECK(a.generation == b.generation && a.state == b.state);
    CHECK(a.lastStatus.code == b.lastStatus.code && a.lastStatus.detail == b.lastStatus.detail);
    CHECK(a.lastError.code == b.lastError.code && a.lastError.detail == b.lastError.detail);
    CHECK(a.lastOkUs == b.lastOkUs && a.lastErrorUs == b.lastErrorUs);
    CHECK(a.totalFailures == b.totalFailures && a.consecutiveFailures == b.consecutiveFailures);
    CHECK(a.totalSuccess == b.totalSuccess && a.totalAbsences == b.totalAbsences);
}

SettingsSnapshot snapshot(const Fixture& f, const Driver& driver) {
    const auto before = f.callbacks();
    const auto saved = driver.getSettings();
    CHECK(saved.available == driver.isBound() && saved.initialized == driver.isInitialized());
    CHECK(saved.state == driver.state() && saved.lastStatus.code == driver.lastStatus().code);
    CHECK(saved.lastError.code == driver.lastError().code);
    CHECK(driver.isOnline() == (saved.state == DriverState::Ready));
    unchanged(saved, driver.getSettings());
    CHECK(f.callbacks() == before);
    return saved;
}

void claims() {
    Fixture f;
    auto other = f.bridge.port(1);
    other.callbackUs = 50000;
    const auto envelope = searchLine(other);
    other.envelope = &envelope;
    ClaimSlot slot;
    Bus sibling;
    Driver a, b, c, remote;
    CHECK(sibling.bind({other, nullptr, 0, false, clientSelection}).ok());
    const auto empty = f.callbacks();
    CHECK(a.bind(sibling, first).is(Err::BufferTooSmall) && !a.isBound());
    CHECK(f.callbacks() == empty);
    CHECK(sibling.bind({other, &slot, 1, false, clientSelection}).ok());
    const auto before = f.callbacks();
    CHECK(a.bind(f.bus, first).ok());
    auto otherMarking = peer;
    otherMarking.rom = first.rom;
    CHECK(b.bind(f.bus, otherMarking).is(Err::Busy));
    CHECK(b.bind(f.bus, peer).ok());
    CHECK(c.bind(f.bus, page).is(Err::BufferTooSmall));
    CHECK(remote.bind(sibling, first).ok());
    CHECK(a.bind(f.bus, peer).is(Err::Busy));
    CHECK(a.bind(sibling, first).is(Err::Busy));
    CHECK(a.bind(sibling, page).is(Err::BufferTooSmall));
    CHECK(c.bind(f.bus, first).is(Err::Busy));
    checkConfig(snapshot(f, a).config, first);
    CHECK(f.bus.end().is(Err::Busy) && sibling.end().is(Err::Busy));

    CHECK(a.end().ok() && a.bind(f.bus, first).ok());
    CHECK(c.bind(f.bus, first).is(Err::Busy));
    CHECK(a.bind(f.bus, page).ok()); // Move within a full table.
    CHECK(c.bind(f.bus, first).is(Err::BufferTooSmall));
    CHECK(remote.end().ok() && a.bind(sibling, page).ok());
    CHECK(c.bind(f.bus, page).ok()); // The old route is free only after a successful move.
    CHECK(remote.bind(sibling, page).is(Err::Busy));
    CHECK(a.end().ok() && c.end().ok() && f.bus.end().is(Err::Busy));
    CHECK(f.callbacks() == before);
    CHECK(sibling.end().ok());
    CHECK(b.initialize(f.job(b)).status().ok() && b.isOnline());
    CHECK(b.end().ok() && f.bus.end().ok());
}

void snapshots() {
    Fixture f;
    Driver a, b;
    const auto empty = snapshot(f, a);
    CHECK(!empty.available && !empty.present && !empty.initialized && empty.state == DriverState::Uninit);
    CHECK(!empty.epoch && !empty.connection && !empty.configuration && !empty.generation);
    const auto start = f.callbacks();
    auto input = first;
    CHECK(a.bind(f.bus, input).ok());
    input = page;
    const auto bound = snapshot(f, a);
    CHECK(bound.available && !bound.initialized && !bound.present && bound.state == DriverState::Uninit);
    CHECK(bound.epoch == f.bus.binding().epoch && bound.configuration == 19);
    CHECK(!bound.connection && !bound.generation && !bound.lastOkUs && !bound.lastErrorUs);
    checkConfig(bound.config, first);
    CHECK(f.callbacks() == start);
    CHECK(a.initialize(f.job(a)).status().ok());
    const auto ready = snapshot(f, a);
    CHECK(ready.available && ready.initialized && ready.present == true && ready.state == DriverState::Ready);
    CHECK(ready.epoch == bound.epoch && ready.configuration == 19 && ready.connection == 41);
    CHECK(ready.generation == 1 && ready.totalSuccess == 1 && !ready.totalFailures);

    const auto before = f.callbacks();
    const MemorySource prior{f.bus.binding(), f.port.line, 41, first.rom, first.identity, first.window};
    CHECK(a.isCurrent(prior, 1) && !a.isCurrent(prior, 2));
    auto next = prior;
    ++next.connection;
    CHECK(!a.isCurrent(next, 1));
    auto copy = a.getSettings();
    copy.config = page;
    copy.connection = 99;
    CHECK(copy.config.rom != ready.config.rom && copy.connection != ready.connection);
    unchanged(ready, snapshot(f, a));
    const auto reject = [&](auto change, Err cause = Err::UnsupportedProfile) {
        auto bad = peer;
        change(bad);
        CHECK(a.bind(f.bus, bad).is(cause));
        unchanged(ready, snapshot(f, a));
        CHECK(b.bind(f.bus, first).is(Err::Busy));
    };
    reject([](auto& c) { c.rom.back() ^= 1; }, Err::Crc);
    reject([](auto& c) { c.offlineThreshold = 0; }, Err::InvalidArgument);
    reject([](auto& c) { c.identity.provenance = 0; });
    reject([](auto& c) { c.identity.profile = ProfileId::Ds28e07; });
    reject([](auto& c) { c.identity = page.identity; c.window = page.window; });
    reject([](auto& c) { ++c.window.envelopeId; }, Err::StaleBinding);
    reject([](auto& c) { c.window.participant = first.identity.profile; });
    reject([](auto& c) { ++c.window.maximumC; });
    reject([](auto& c) { --c.window.minimumMv; });
    CHECK(b.bind(f.bus, peer).ok() && a.bind(f.bus, peer).is(Err::Busy));
    unchanged(ready, snapshot(f, a));
    CHECK(f.callbacks() == before);

    f.wire.devices[0].present = false;
    ++f.wire.owner.connection;
    CHECK(a.recover(f.job(a, true)).status().is(Err::NoDevice));
    const auto absent = snapshot(f, a);
    CHECK(absent.available && !absent.initialized && absent.present == false);
    CHECK(absent.state == DriverState::Offline && absent.lastStatus.is(Err::NoDevice));
    CHECK(absent.epoch == bound.epoch && absent.configuration == 19);
    CHECK(absent.connection == 42 && absent.generation == 1 && absent.totalAbsences == 1);
    checkConfig(absent.config, first);
    // The generation check tracks the observation, independent of Offline health.
    const auto afterAbsence = f.callbacks();
    CHECK(!a.isCurrent(prior, 1) && a.isCurrent(next, 1));
    CHECK(b.bind(f.bus, first).is(Err::Busy));
    CHECK(f.callbacks() == afterAbsence);
    f.wire.devices[0] = {page.rom, true};
    ++f.wire.owner.connection;
    const auto disconnected = f.callbacks();
    CHECK(a.bind(f.bus, input).ok());
    const auto moved = snapshot(f, a);
    checkConfig(moved.config, page);
    CHECK(moved.available && !moved.initialized && !moved.present && moved.state == DriverState::Uninit);
    CHECK(moved.epoch == bound.epoch && moved.configuration == 19 && !moved.connection && !moved.generation);
    CHECK(!a.isCurrent(next, 1));
    CHECK(f.callbacks() == disconnected);
    CHECK(a.initialize(f.job(a)).status().ok());
    const auto found = snapshot(f, a);
    CHECK(found.available && found.initialized && found.present == true && found.totalSuccess == 1);
    CHECK(found.connection == 43 && found.configuration == 19 && found.generation == 1);
    checkConfig(found.config, page);
    const auto final = f.callbacks();
    const MemorySource latest{f.bus.binding(), f.port.line, 43, page.rom, page.identity, page.window};
    CHECK(a.isCurrent(latest, 1) && !a.isCurrent(prior, 1));
    CHECK(a.end().ok() && a.end().ok() && b.end().ok());
    CHECK(!a.isCurrent(latest, 1) && f.callbacks() == final);
    unchanged(empty, snapshot(f, a));
    checkConfig(ready.config, first);
    CHECK(ready.connection == 41 && ready.state == DriverState::Ready && ready.totalSuccess == 1);
}

void replacement() {
    Fixture f;
    Driver old, current, rival;
    CHECK(old.bind(f.bus, first).ok());
    const auto previous = f.job(old);
    CHECK(old.initialize(previous).status().ok());
    CHECK(f.bus.bind({f.port, f.slots, 2, false, clientSelection}).ok());
    CHECK(f.bus.binding().epoch != previous.binding.epoch);
    CHECK(current.bind(f.bus, first).ok());
    const auto request = f.job(current);
    const auto before = f.callbacks();
    CHECK(!snapshot(f, old).available);
    CHECK(old.initialize(request).status().is(Err::StaleBinding));
    CHECK(old.recover(request).status().is(Err::StaleBinding));
    CHECK(old.probe(request).status().is(Err::StaleBinding));
    CHECK(current.initialize(previous).status().is(Err::StaleBinding));
    CHECK(old.end().ok() && rival.bind(f.bus, first).is(Err::Busy));
    CHECK(f.callbacks() == before);
    CHECK(current.initialize(request).status().ok());
    CHECK(snapshot(f, current).epoch == request.binding.epoch);
    CHECK(current.end().ok());
}

void reset() {
    Fixture f;
    Driver a, b;
    CHECK(a.bind(f.bus, first).ok() && b.bind(f.bus, peer).ok());
    CHECK(a.initialize(f.job(a)).status().ok());
    const auto saved = snapshot(f, a);
    TransportPlan plan{};
    CHECK(searchPlan(f.port, 1, false, plan).ok());
    plan.commands += 3; // Reset and one Match block followed by another reset.
    TransportBounds bounds{};
    CHECK(estimate(f.port, plan, bounds).ok());
    BusRequest job{f.bus.binding(), saved.connection, {f.time.caller, bounds.jobUs}, bounds};
    Session session;
    CHECK(session.openSession(f.bus, job, plan).ok());
    Selection token;
    CHECK(session.checkTarget(first.rom).ok() && session.selectRom(first.rom, token).ok());
    CHECK(session.selected(token));
    CHECK(a.end().is(Err::Busy) && b.bind(f.bus, page).is(Err::Busy));
    bool present{};
    CHECK(session.resetLine(present).ok() && present && !session.selected(token));
    CHECK(session.finishSession().status().ok());
    unchanged(saved, snapshot(f, a));
    CHECK(b.bind(f.bus, first).is(Err::Busy));
    CHECK(a.end().ok() && b.end().ok());
}
} // namespace

int main() {
    claims();
    snapshots();
    replacement();
    reset();
    return failures ? 1 : 0;
}
