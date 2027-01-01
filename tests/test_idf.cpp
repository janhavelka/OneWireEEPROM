// SPDX-License-Identifier: MIT
#include "Owner.h"
#include "MasterConformance.h"
#include "TestLine.h"
#include "IdfRegisters.h"

#include <cstdio>
#include <cstring>

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::idf;
using namespace onewireeeprom::example;
int failures{};
#define CHECK(expression) do { if (!(expression)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #expression); ++failures; \
} } while (false)

constexpr RomId rom{0x2d, 1, 2, 3, 4, 5, 6, 0x57};
struct Fixture {
    std::uint32_t time{}, pulses{}, position{}, tick{};
    std::uint32_t resets{}, lastSlot{}, cancelAt{}, failAt{};
    bool expireLock{}, paired{};
    OwnerState live{1, 1, false, true, 7, 5000, rom};
    std::optional<bool> detect{};
    bool late{}, cancelled{}, failed{}, shutdownFailure{};
    bool armed{}, active{}, cancelArm{}, failedDisarm{}, failedDrain{}, lostTrigger{};
    std::uint64_t ticket{};
    std::uint32_t due{}, duration{};
    unsigned triggers{}, drains{}, cancels{};
    unsigned opened{}, closed{};
    Owner owner{};
    static Fixture& self(void* c) { return *static_cast<Fixture*>(c); }
    static OwnerState state(void* c) { return self(c).live; }
    static std::uint32_t clock(void* c) {
        auto& f = self(c);
        f.time += f.tick;
        if (f.expireLock && f.owner.port.master(f.owner.port.context).lease) {
            f.expireLock = false;
            f.time += 1501;
        }
        return f.time;
    }
    static Status start(const Board& b) { ++self(b.context).opened; return Status::Ok(); }
    static Status stop(const Board& b) {
        auto& f = self(b.context);
        ++f.closed;
        if (f.shutdownFailure) return Status::Error(Err::Transport, "Lock release");
        return Status::Ok();
    }
    static std::optional<bool> hint(const Board& b) { return self(b.context).detect; }
    static Observation pulse(const Board& b, Pulse kind) {
        auto& f = self(b.context);
        ++f.pulses;
        f.time += f.late ? 1501u : kind == Pulse::Reset ? 1032u : 85u;
        f.lastSlot = f.time;
        if (f.failAt == f.pulses) f.failed = true;
        if (f.cancelled || f.cancelAt == f.pulses) f.live.cancelled = true;
        if (kind == Pulse::Reset) {
            ++f.resets;
            f.position = 0;
        }
        if (kind == Pulse::Reset || kind == Pulse::Idle) return {false, !f.failed, true};
        const auto n = f.position++;
        const auto& id = f.owner.setup.target.rom;
        if (f.resets == 3 || (f.paired && f.resets == 6)) {
            // A raw request starts at 0x11. The console acquires the
            // entire aligned row twice, with a target check on each side.
            const auto address = static_cast<std::uint8_t>(f.paired ? 0x10 : 0x11);
            const std::uint8_t frame[]{0x55, id[0], id[1], id[2], id[3], id[4], id[5], id[6], id[7],
                                       0xf0, address, 0, 0x3c, 0xa5, 0x61, 0x88, 0xfe, 0x00, 0x01, 0x02};
            const auto bits = f.paired ? 160u : 112u;
            CHECK(n < bits);
            if (n >= bits) return {};
            const bool bit = (frame[n / 8] & (1u << (n % 8))) != 0;
            CHECK(kind == (n >= 96 ? Pulse::Read : bit ? Pulse::One : Pulse::Zero));
            return {bit, true, true};
        }
        if (n < 8) {
            CHECK(kind == (n < 4 ? Pulse::Zero : Pulse::One)); // F0h
            return {true, true, true};
        }
        const unsigned bit = (n - 8) / 3;
        CHECK(bit < 64);
        if (bit >= 64) return {};
        const bool value = (id[bit / 8] & (1u << (bit % 8))) != 0;
        const auto phase = (n - 8) % 3;
        CHECK(kind == (phase == 2 ? (value ? Pulse::One : Pulse::Zero) : Pulse::Read));
        return {phase == 1 ? !value : value, true, true};
    }
    static Status allow(void*, Request, CommandId, const Route&, const MemoryRequest* req, MemoryGrant& grant) {
        if (req) grant = {req->source, req->operation, req->region};
        return Status::Ok();
    }
    Fixture() {
        owner.setup.board = {4, -1, false, this, state, clock, 1000, 1000, 5000, 2000, 1, 7};
        constexpr auto profile = ProfileId::Ds2431A2Plus;
        owner.setup.target = {rom, {profile, 1}, {7, profile, 2800, 5250, -40, 85}, true, 3, clientSelection};
        owner.setup.allow = allow;
        owner.setup.boot = owner.setup.session = 1;
    }
    Status begin(bool supports = false) { return owner.start({start, stop, pulse, hint, supports}); }
    // Independent one-shot. The owner need not poll or request release.
    void advance(std::uint32_t us) {
        time += us;
        if (time >= due) active = armed = false;
    }
    static bool safe(void* c) { return !self(c).armed && !self(c).active; }
    static Status arm(void* c, std::uint64_t id, bool bit, std::uint32_t us) {
        auto& f = self(c);
        const auto marking = f.owner.setup.target.identity.profile;
        CHECK(safe(c) && id > f.ticket && !bit && us == (marking == ProfileId::Ds2431A1 ? 12507u : 10007u));
        f.ticket = id;
        f.armed = true;
        f.due = f.time + 100;
        f.duration = us;
        if (f.cancelArm) f.live.cancelled = true;
        return Status::Ok();
    }
    static Status cancel(void* c, std::uint64_t id) {
        auto& f = self(c);
        CHECK(id == f.ticket && !f.active);
        ++f.cancels;
        if (f.failedDisarm) return Status::Error(Err::Transport, "Disarm failed");
        f.armed = false;
        return Status::Ok();
    }
    static Status fire(void* c, std::uint64_t id) {
        auto& f = self(c);
        CHECK(id == f.ticket && f.armed && !f.active);
        ++f.triggers;
        f.time += 65;
        f.armed = false;
        f.active = true;
        f.due = f.time + f.duration;
        return f.lostTrigger ? Status::Error(Err::Timeout, "Lost acknowledgment") : Status::Ok();
    }
    static onewireeeprom::Reply drain(void* c, std::uint64_t id) {
        auto& f = self(c);
        ++f.drains;
        CHECK(f.ticket == id);
        if (f.time < f.due + 5) f.advance(f.due + 5 - f.time);
        onewireeeprom::Reply r{Status::Ok(), ProtocolPhase::Cleanup};
        r.armId = id;
        r.heldUs = f.duration;
        r.safeUs = f.duration + 5;
        r.floorUs = 3;
        if (f.failedDrain || !f.triggers) r.status = Status::Error(Err::Transport, "Missing hold");
        return r;
    }
    void sequencer(Bypass& sw) {
        auto circuit = test::syntheticCircuit({&owner.master, 0, 1});
        circuit.edge = {500, 1000};
        circuit.armUs = 100;
        circuit.switchMilliOhm = 150;
        circuit.sourceUa = 3000;
        circuit.timerErrorUs = 1;
        circuit.releaseUs = 10013;
        sw = {6, circuit, {3000, 2800, 5250, 3, 10007}, safe, arm, cancel, fire, drain};
        owner.setup.board.bypass = &sw;
    }
    BusRequest request() {
        TransportBounds bounds{};
        CHECK(owner.bus.estimateSearch(1, false, bounds).ok());
        return {owner.bus.binding(), 1, {time, bounds.jobUs}, bounds};
    }
};

void failedOpen() {
    for (unsigned retries : {0u, 3u}) {
        Fixture f;
        auto& m = f.owner.master;
        auto platform = gpioPlatform();
        f.owner.setup.board.frequencyLock = &f;
        regs.mhz = 80;
        regs.release = 1;
#if !CONFIG_PM_ENABLE
        // Pinned Arduino has no PM lock. Check the real clock refusal,
        // then model retained ownership at the shared platform boundary.
        CHECK(f.owner.start(platform).is(Err::Transport) && !regs.locks);
        CHECK(m.end().is(Err::StaleBinding));
        platform.begin = [](const Board& b) {
            esp_pm_lock_acquire(b.frequencyLock);
            CHECK(esp_pm_lock_release(b.frequencyLock) != ESP_OK);
            return Status::Error(Err::Transport, "CPU clock", Platform::cleanupRequired);
        };
        platform.end = [](const Board& b) {
            const auto rc = esp_pm_lock_release(b.frequencyLock);
            return rc ? Status::Error(Err::Transport, "PM release", rc) : Status::Ok();
        };
#endif
        const auto first = f.owner.start(platform);
        CHECK(first.is(Err::Transport) && !std::strcmp(first.msg, "CPU clock") &&
              first.detail == Platform::cleanupRequired);
        CHECK(regs.locks == 1 && !m.transport().master && !f.owner.bus.binding().epoch);
        CHECK(regs.acquires == 1 && regs.releases == 1);
        std::optional<bool> present;
        CHECK(m.connector(present).is(Err::StaleBinding));
        regs.mhz = CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ;
        for (unsigned n = 0; n < retries; ++n) {
            const auto retry = m.end();
            CHECK(retry.is(Err::Transport) && retry.detail == 1 && regs.locks == 1);
            CHECK(regs.releases == n + 2);
        }
        regs.release = 0;
        CHECK(f.owner.start(platform).is(Err::Busy) && regs.locks == 1);
        CHECK(m.end().ok() && !regs.locks);
        CHECK(m.end().is(Err::StaleBinding) && !regs.locks);
        CHECK(regs.acquires == 1 && regs.releases == retries + 2 && !regs.writes);
        CHECK(f.owner.start(gpioPlatform()).ok() && regs.locks == CONFIG_PM_ENABLE);
        CHECK(Owner::stop(&f.owner, {}).ok() && !regs.locks && !regs.writes);
        regs = {};
    }
}

void registers() {
    Fixture f;
    auto& board = f.owner.setup.board;
    const auto platform = gpioPlatform();
    constexpr unsigned mhz = CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ;
    CHECK(platform.supportsBypass == bool(CONFIG_IDF_TARGET_ESP32S3));
#if CONFIG_PM_ENABLE
    CHECK(f.owner.start(platform).is(Err::InvalidArgument));
    board.frequencyLock = &f;
#endif
    board.data = GPIO_NUM_MAX;
    CHECK(f.owner.start(platform).is(Err::InvalidArgument));
    for (int pin = 22; pin <= 25; ++pin) {
        board.data = pin;
        CHECK(f.owner.start(platform).is(Err::InvalidArgument));
        board.data = 4;
        board.detect = pin;
        CHECK(f.owner.start(platform).is(Err::InvalidArgument));
        board.detect = -1;
    }
#if !CONFIG_IDF_TARGET_ESP32S3
    board.data = 46;
    CHECK(f.owner.start(platform).is(Err::InvalidArgument));
#endif
    CHECK(!regs.locks && !regs.writes);
    board.data = 4;
#if CONFIG_PM_ENABLE
    regs.acquire = 1;
    CHECK(f.owner.start(platform).is(Err::Transport) && !regs.locks && !regs.writes);
    regs.acquire = 0;
#endif
    regs.mhz = 80;
    CHECK(f.owner.start(platform).is(Err::Transport) && !regs.locks && !regs.writes);
    regs.mhz = mhz;
    CHECK(f.owner.start(platform).ok() && regs.locks == CONFIG_PM_ENABLE && !regs.writes);
    auto& pad = regs.pads[board.data];
    // Distinguish a held-low bus from a reset with no responders.
    pad.released = false;
    const auto stuck = platform.pulse(board, Pulse::Reset);
    CHECK(!stuck.idle && !stuck.timely && !regs.writes && !regs.depth && regs.masked == regs.restored);
    pad.released = true;
    regs.counter = UINT32_MAX - 100u * mhz;
    const auto absent = platform.pulse(board, Pulse::Reset);
    CHECK(absent.sample && absent.idle && absent.timely && pad.released && regs.counter < 1020u * mhz);
    for (auto action : {Pulse::Read, Pulse::One, Pulse::Zero, Pulse::Reset, Pulse::Idle}) {
        const auto count = regs.writes;
        pad.sampleLow = action == Pulse::Read || action == Pulse::Reset;
        const auto start = regs.counter;
        const auto observed = platform.pulse(board, action);
        CHECK(observed.timely && observed.idle && !regs.failed && !regs.depth);
        CHECK(regs.masked == regs.restored && pad.released);
        if (action == Pulse::Idle) CHECK(regs.writes == count);
        else {
            const auto low = action == Pulse::Reset ? 520u : action == Pulse::Zero ? 65u : 7u;
            CHECK(regs.writes == count + 2 && pad.high - pad.low >= low * mhz);
            CHECK(pad.high - pad.low <= low * mhz + 2);
            const auto duration = (action == Pulse::Reset ? 1020u : 85u) * mhz;
            CHECK(regs.counter - pad.low >= duration && regs.counter - pad.low <= duration + 2);
            if (action == Pulse::Reset) CHECK(pad.low - start >= 12u * mhz);
            if (pad.sampleLow) {
                const auto sample = (action == Pulse::Reset ? 590u : 12u) * mhz;
                CHECK(!observed.sample && pad.firstSample - pad.low >= sample);
                CHECK(pad.firstSample - pad.low <= sample + 2);
            }
        }
    }
    // A counter jump across a sample deadline invalidates the slot,
    // even if the line was already released.
    regs.jumpAt = regs.counter + 12u * mhz;
    CHECK(!platform.pulse(board, Pulse::Read).timely);
    CHECK(pad.released && !regs.depth && regs.masked == regs.restored);
    regs.jumpAt = ~0u;
    // Stop the counter inside the pre-reset guard, low, sample, recovery
    // and terminal wait respectively. Every path restores the prior mask.
    for (unsigned point : {6u, 13u, 550u, 900u, 1030u}) {
        regs.counter = 0;
        regs.stallAt = point * mhz;
        const auto observed = platform.pulse(board, Pulse::Reset);
        CHECK(!observed.timely && pad.released && !regs.failed && !regs.depth);
        CHECK(regs.masked == regs.restored);
    }
    for (auto action : {Pulse::Read, Pulse::One, Pulse::Zero}) {
        for (unsigned point : {4u, 11u, 74u, 84u}) {
            regs.counter = 0;
            regs.stallAt = point * mhz;
            const auto observed = platform.pulse(board, action);
            CHECK(!observed.timely && pad.released && !regs.failed && !regs.depth);
            CHECK(regs.masked == regs.restored);
        }
    }
#if CONFIG_PM_ENABLE
    regs.release = 1;
    CHECK(Owner::stop(&f.owner, {}).is(Err::Transport) && regs.locks == 1);
    CHECK(f.owner.start(platform).is(Err::Busy) && regs.locks == 1);
    regs.release = 0;
    CHECK(f.owner.master.end().ok() && !regs.locks);
#else
    CHECK(Owner::stop(&f.owner, {}).ok() && !regs.locks);
#endif
}

void pinSelection() {
    const auto platform = gpioPlatform();
    Board board{};
    for (int pin : {31, 32}) {
        board.data = pin;
        const auto neighbour = static_cast<unsigned>(pin) ^ 1u;
        for (auto action : {Pulse::Read, Pulse::One, Pulse::Zero, Pulse::Reset, Pulse::Idle}) {
            regs = {};
            regs.counter = UINT32_MAX - 100u;
            // Hold the adjacent line low throughout the selected pin's pulse.
            const auto mask = portSET_INTERRUPT_MASK_FROM_ISR();
            gpio_ll_set_level(&GPIO, neighbour, 0);
            portCLEAR_INTERRUPT_MASK_FROM_ISR(mask);
            const auto result = platform.pulse(board, action);
            const auto& pad = regs.pads[pin];
            CHECK(result.timely && result.idle && pad.released && !regs.pads[neighbour].released);
            // Even the check during the driven low must sample this pin.
            CHECK(pad.reads && pad.reads == regs.reads);
            CHECK(pad.writes == (action == Pulse::Idle ? 0u : 2u) && regs.writes == pad.writes + 1);
            const auto check = portSET_INTERRUPT_MASK_FROM_ISR();
            CHECK(!gpio_ll_get_level(&GPIO, neighbour));
            CHECK(gpio_ll_get_level(&GPIO, static_cast<unsigned>(pin)));
            portCLEAR_INTERRUPT_MASK_FROM_ISR(check);
            CHECK(!regs.failed && !regs.depth && regs.masked == regs.restored);
        }
        regs = {};
        board.detect = pin ^ 1;
        regs.pads[neighbour].hint = true;
        CHECK(platform.detect(board) == true && !regs.failed);
    }
    regs = {};
}

void padFaults() {
    constexpr unsigned mhz = CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ;
    enum Scenario { Empty, HighReset, HighRead, HighOne, HighZero, NormalZero, LateZero, LostIdle };
    for (auto mode : {Empty, HighReset, HighRead, HighOne, HighZero, NormalZero, LateZero, LostIdle}) {
        regs = {};
        Fixture f;
        auto& board = f.owner.setup.board;
        board.frequencyLock = &f;
        board.clock = [](void*) -> std::uint32_t { return regs.counter / mhz; };
        CHECK(f.owner.start(gpioPlatform()).ok());
        auto& p = f.owner.port;
        auto& pad = regs.pads[board.data];
        pad.failedDrive = mode == HighReset || mode == HighRead || mode == HighOne || mode == HighZero;
        pad.lostIdle = mode == LostIdle;
        Dispatch d{p.line, &f, ProtocolPhase::Select, 1500, 1500, p.envelope};
        if (mode == Empty || mode == HighReset) {
            SearchCursor cursor{};
            RomObservation found{};
            const auto result = f.owner.bus.search(f.request(), cursor, &found, 1);
            CHECK(!result.stored && result.complete == (mode == Empty));
            if (mode == Empty) CHECK(result.transfer.status().ok() && !p.master(p.context).lease);
            else CHECK(result.transfer.status().is(Err::LineFault));
            CHECK(pad.high - pad.low >= 520u * mhz && regs.counter - pad.high >= 499u * mhz);
            d.lease = p.master(p.context).lease;
        } else {
            CHECK(p.acquire(p.context, d).status.ok());
            // The slave's zero is gone by 16 us. Inject latency in the pad access itself.
            if (mode == NormalZero || mode == LateZero) pad.zeroUntil = 16u * mhz;
            if (mode == LateZero) pad.sampleDelay = 5u * mhz;
            const bool write = mode == HighOne || mode == HighZero;
            d.phase = write ? ProtocolPhase::Stage : ProtocolPhase::Read;
            const auto reply = write ? p.writeBit(p.context, d, mode == HighOne) : p.readBit(p.context, d);
            if (mode == LateZero) CHECK(pad.firstSample - pad.low >= pad.zeroUntil);
            if (mode == NormalZero) CHECK(reply.status.ok() && reply.sample && !*reply.sample);
            else CHECK(reply.status.is(Err::LineFault) && !reply.sample && !reply.count);
        }
        CHECK(regs.writes == 2 && pad.released && !regs.failed && !regs.depth && regs.masked == regs.restored);
        if (pad.failedDrive) CHECK(pad.lowCheck > pad.low && pad.high - pad.lowCheck <= 4u * mhz);
        if (mode != Empty && mode != NormalZero) {
            CHECK(d.lease && p.master(p.context).assist == Assist::Uncertain);
            CHECK(p.unlock(p.context, d).status.is(Err::Busy));
            pad.failedDrive = pad.lostIdle = false;
            CHECK(p.recover(p.context, d).status.ok());
        }
        if (d.lease) CHECK(p.unlock(p.context, d).status.ok());
        CHECK(Owner::stop(&f.owner, {}).ok() && !regs.locks);
    }
    regs = {};
}

void routing() {
    Fixture f;
    CHECK(f.begin().ok() && !f.pulses);
    std::optional<bool> present;
    CHECK(f.owner.master.connector(present).ok() && !present);
    auto request = f.request();
    RomObservation found{};
    SearchCursor cursor{};
    auto result = f.owner.bus.search(request, cursor, &found, 1);
    CHECK(result.transfer.status().ok() && result.complete && result.valid == 1 && found.rom == rom);
    CHECK(f.pulses == 201 && !f.owner.port.master(f.owner.port.context).lease);
    request = f.request();
    f.time += request.deadline.budgetUs;
    cursor = {};
    CHECK(f.owner.bus.search(request, cursor, &found, 1).transfer.status().is(Err::Timeout));
    CHECK(f.pulses == 201);
    auto& port = f.owner.port;
    TransportBounds bounds{};
    CHECK(estimate(port, {1, 0, 1, 0, CopyRequirement{800, 2800, 5250, 0, 10000}}, bounds)
          .is(Err::PowerUnavailable));
    CHECK(!port.supply && !port.finalSlot);
    CHECK(Owner::stop(&f.owner, {}).ok() && f.closed == 1);
    const Dispatch retired{port.line, &f, ProtocolPhase::Select, 1500, 1500};
    CHECK(port.acquire(port.context, retired).status.is(Err::StaleBinding));
}

void memory() {
    for (auto part : {ProfileId::Ds2431A1, ProfileId::Ds2431A2Plus, ProfileId::Ds2431Unmarked,
                      ProfileId::Ds24b33}) for (bool cancel : {false, true}) {
        Fixture f;
        auto& o = f.owner;
        if (part == ProfileId::Ds24b33) o.setup.target.rom = {0x23, 1, 2, 3, 4, 5, 6, 0x28};
        o.setup.target.identity = {part, 1};
        o.setup.target.window.participant = part;
        f.live.exclusiveRom = o.setup.target.rom;
        CHECK(f.begin().ok());
        CHECK(o.driver.initialize(f.request()).status().ok());
        Target target{};
        CHECK(Owner::target(&o, 0, o.setup.target.rom, target));
        MemoryRequest request{target.source, MemoryOp::Read, target.ordinary, {17, 2}};
        MemoryPlan plan{};
        CHECK(planMemory(request, plan).ok());
        std::uint8_t data[2]{};
        if (cancel) f.cancelAt = 2 * 201 + 1 + 96 + 9;
        const auto read = o.driver.read({o.bus.binding(), 1, {f.time, plan.bounds.jobUs}, plan.bounds},
            request, {target.source, request.operation, target.ordinary}, {data, 2});
        if (cancel) {
            CHECK(read.result.status().is(Err::Cancelled) && f.pulses == f.cancelAt);
            CHECK(!read.result.validPrefix);
        } else {
            CHECK(read.result.status().ok() && f.pulses == 3 * 201 + 113);
            CHECK(data[0] == 0x3c && data[1] == 0xa5);
        }
        CHECK(f.lastSlot == f.time && !o.port.master(o.port.context).lease);
        CHECK(Owner::stop(&o, {}).ok());
    }
}

void detection() {
    for (bool polarity : {false, true}) {
        Fixture f;
        auto& b = f.owner.setup.board;
        b.detect = b.data;
        CHECK(f.begin().is(Err::InvalidArgument) && !f.opened);
        b.detect = 5;
        b.detectHigh = polarity;
        b.errorNs = 1001;
        CHECK(f.begin().is(Err::InvalidArgument) && !f.opened);
        b.errorNs = 1000;
        CHECK(f.begin().ok());
        CHECK(f.begin().is(Err::Busy) && f.opened == 1);
        std::optional<bool> present;
        CHECK(f.owner.master.connector(present).is(Err::Transport) && !present);
        Route route{};
        CHECK(!Owner::route(&f.owner, 0, route));
        f.detect = !polarity;
        CHECK(f.owner.master.connector(present).ok() && present == false);
        CHECK(Owner::route(&f.owner, 0, route) && route.connector == false);
        f.detect = polarity;
        CHECK(f.owner.master.connector(present).ok() && present == true);
        CHECK(!f.pulses);
        f.shutdownFailure = true;
        CHECK(Owner::stop(&f.owner, {}).is(Err::Transport));
        f.shutdownFailure = false;
        CHECK(f.owner.master.end().ok());
        CHECK(f.owner.master.connector(present).is(Err::StaleBinding) && !present);
    }
}

void limits() {
    Fixture f;
    CHECK(f.begin().ok());
    auto& p = f.owner.port;
    f.expireLock = true;
    SearchCursor expired{};
    RomObservation unused{};
    CHECK(f.owner.bus.search(f.request(), expired, &unused, 1).transfer.status().is(Err::Timeout));
    CHECK(!f.expireLock && !p.master(p.context).lease && !f.pulses);
    Dispatch d{p.line, &f, ProtocolPhase::Select, 0, p.callbackUs, p.envelope};
    CHECK(p.acquire(p.context, d).status.is(Err::Timeout));
    d.remainingUs = 9;
    CHECK(p.acquire(p.context, d).status.is(Err::Timeout) && !p.master(p.context).lease);
    d.remainingUs = d.limitUs;
    CHECK(p.acquire(p.context, d).status.ok());
    CHECK(p.acquire(p.context, d).status.is(Err::Busy));
    CHECK(f.owner.master.end().is(Err::Busy));
    CHECK(test::fitsCallback(d, {{1032}, {468}}));
    CHECK(!test::fitsCallback(d, {{1032}, {469}}));
    d.remainingUs = 149;
    CHECK(p.readBit(p.context, d).status.is(Err::Timeout));
    CHECK(p.writeBit(p.context, d, true).status.is(Err::Timeout));
    CHECK(p.recover(p.context, d).status.is(Err::Timeout) && !f.pulses);
    d.phase = ProtocolPhase::Reset;
    d.remainingUs = 1099;
    CHECK(p.reset(p.context, d).status.is(Err::Timeout) && !f.pulses);
    d.remainingUs = d.limitUs;
    f.late = true;
    CHECK(p.reset(p.context, d).status.is(Err::Timeout) && f.pulses == 1);
    f.late = false;
    f.failed = true;
    CHECK(p.reset(p.context, d).status.is(Err::LineFault));
    CHECK(p.unlock(p.context, d).status.is(Err::Busy));
    CHECK(!p.recover(p.context, d).status.ok());
    f.failed = false;
    CHECK(p.recover(p.context, d).status.ok());
    CHECK(p.wait(p.context, d, 4).status.is(Err::Timeout));
    f.tick = 1;
    CHECK(p.wait(p.context, d, 4).status.ok());
    f.tick = 30;
    d.limitUs = 20;
    CHECK(p.wait(p.context, d, 4).status.is(Err::Timeout));
    d.limitUs = p.callbackUs;
    f.tick = 0;
    CHECK(p.unlock(p.context, d).status.ok());
    f.cancelled = true;
    const auto start = f.time;
    SearchCursor cursor{};
    RomObservation observation{};
    const auto result = f.owner.bus.search(f.request(), cursor, &observation, 1);
    CHECK(result.transfer.status().is(Err::Cancelled));
    CHECK(!p.master(p.context).lease && f.time - start == 1032);
    // The slot engine has no DMA or retained payload, even on cancellation.
    const test::Activity stopped{1, f.lastSlot, f.lastSlot};
    CHECK(test::quiescent(d, {1, start, f.time, stopped, {1, start, start}, stopped}));
}

void bypassInterlock() {
    Fixture f;
    Bypass sw{};
    f.sequencer(sw);
    // The board's idle check consumes part of the callback budget.
    sw.safe = [](void* c) {
        auto& board = Fixture::self(c);
        board.time += 400;
        return !board.failed && Fixture::safe(c);
    };
    f.owner.setup.board.detect = sw.pin;
    CHECK(f.begin(true).is(Err::PowerUnavailable) && !f.opened);
    f.owner.setup.board.detect = -1;
    CHECK(f.begin(true).ok());
    auto& p = f.owner.port;
    Dispatch d{p.line, &f, ProtocolPhase::Select, 1500, 1500, p.envelope};
    CHECK(p.acquire(p.context, d).status.ok());
    d.phase = ProtocolPhase::Reset;
    d.remainingUs = 1499;
    CHECK(p.reset(p.context, d).status.is(Err::Timeout) && !f.pulses);
    d.remainingUs = 1500;
    d.limitUs = 1499;
    CHECK(p.reset(p.context, d).status.is(Err::Timeout) && !f.pulses);
    d.limitUs = 1500;
    CHECK(p.reset(p.context, d).status.ok() && f.pulses == 1);

    f.failed = true;
    CHECK(p.reset(p.context, d).status.is(Err::PowerUnavailable));
    d.phase = ProtocolPhase::Select;
    CHECK(p.recover(p.context, d).status.is(Err::PowerUnavailable));
    CHECK(p.master(p.context).assist == Assist::Uncertain && f.pulses == 1);
    d.phase = ProtocolPhase::Cleanup;
    CHECK(p.unlock(p.context, d).status.is(Err::Busy));
    f.failed = false;
    d.phase = ProtocolPhase::Select;
    CHECK(p.recover(p.context, d).status.ok() && f.pulses == 2 && f.resets == 1);
    d.phase = ProtocolPhase::Cleanup;
    CHECK(p.unlock(p.context, d).status.ok() && !p.master(p.context).lease);
    CHECK(Owner::stop(&f.owner, {}).ok());
}

void assist() {
    constexpr TransportPlan plan{1, 0, 0, 0, CopyRequirement{800, 2800, 5250, 5, 10000}};
    constexpr TransportPlan page{1, 0, 0, 0, CopyRequirement{2000, 2800, 5250, 0, 5000}};
    for (unsigned scenario = 0; scenario < 5; ++scenario) {
        Fixture f;
        Bypass sw{};
        f.sequencer(sw);
        CHECK(f.begin().is(Err::PowerUnavailable));
        sw.pin = 4;
        CHECK(f.begin(true).is(Err::PowerUnavailable) && !f.opened);
        sw.pin = 6;
        sw.drain = nullptr;
        CHECK(f.begin(true).is(Err::PowerUnavailable));
        sw.drain = Fixture::drain;
        CHECK(f.begin(true).ok());
        auto& p = f.owner.port;
        TransportBounds bounds{};
        CHECK(estimate(p, page, bounds).is(Err::PowerUnavailable) && !f.ticket && !f.pulses);
        CHECK(estimate(p, plan, bounds).ok());
        TransportCall call;
        CHECK(call.open(p, plan, bounds, {f.time, bounds.jobUs}, 1, &f).ok());
        f.cancelArm = scenario == 1 || scenario == 2;
        f.failedDisarm = scenario == 2;
        f.failedDrain = scenario == 3;
        f.lostTrigger = scenario == 4;
        const auto status = call.poweredBit(false);
        const auto result = call.finish();
        CHECK(status.ok() == (scenario == 0) && result.status().ok() == (scenario == 0));
        CHECK(f.cancels == unsigned(f.cancelArm) && f.triggers == unsigned(!f.cancelArm));
        CHECK(f.drains == unsigned(scenario != 1) && Fixture::safe(&f));
        CHECK((call.effect() == CopyState::Unsent) == (scenario == 1));
        const auto state = p.master(p.context);
        CHECK(bool(state.lease) == (f.failedDisarm || f.failedDrain));
        if (state.lease) {
            CHECK(state.assist == Assist::Uncertain);
            Dispatch d{p.line, &f, ProtocolPhase::Select, 1500, 1500, p.envelope};
            CHECK(p.reset(p.context, d).status.is(Err::Busy) && !f.pulses);
            CHECK(p.recover(p.context, d).status.ok() && p.unlock(p.context, d).status.ok());
        }
        CHECK(Owner::stop(&f.owner, {}).ok());
    }
}

void powerAdmission() {
    // At nominal 3.3 V, a 10007 us sequencer cannot cover the A1 marking.
    Fixture f;
    Bypass sw{};
    f.sequencer(sw);
    auto& o = f.owner;
    o.setup.target.identity = {ProfileId::Ds2431A1, 1};
    o.setup.target.window.participant = ProfileId::Ds2431A1;
    CHECK(f.begin(true).ok());
    const TransportPlan a1{1, 0, 0, 0, CopyRequirement{800, 2800, 5250, 5, 12500}};
    TransportBounds bounds{};
    CHECK(estimate(o.port, a1, bounds).is(Err::PowerUnavailable) && !f.ticket && !f.pulses);
    CHECK(Owner::stop(&o, {}).ok());
    sw.supply.capacityUs = 12507;
    sw.circuit.releaseUs = 12513;
    CHECK(f.begin(true).ok() && estimate(o.port, a1, bounds).ok());
    TransportCall call;
    CHECK(call.open(o.port, a1, bounds, {f.time, bounds.jobUs}, 1, &f).ok());
    CHECK(call.poweredBit(false).ok());
    CHECK(call.finish().status().ok() && f.duration == 12507 && f.triggers == 1 && f.drains == 1);
    CHECK(Owner::stop(&o, {}).ok());

    // Exercise the public write path. Both a missing switch and the
    // unproven zero-offset handoff must stop before any scratchpad traffic.
    for (bool fitted : {false, true}) {
        Fixture page;
        Bypass bypass{};
        if (fitted) page.sequencer(bypass);
        auto& owner = page.owner;
        constexpr auto part = ProfileId::Ds24b33;
        owner.setup.target = {{0x23, 1, 2, 3, 4, 5, 6, 0x28}, {part, 1}, {7, part, 2800, 5250, -40, 85}, true, 3, clientSelection};
        page.live.exclusiveRom = owner.setup.target.rom;
        CHECK(page.begin(true).ok() && owner.driver.initialize(page.request()).status().ok());
        Target target{};
        CHECK(Owner::target(&owner, 0, owner.setup.target.rom, target));
        MemoryRequest request{target.source, MemoryOp::Edit, target.ordinary, {17, 1}};
        MemoryGrant grant{target.source, request.operation, target.ordinary, {}, 1};
        std::uint8_t data{42}, scratch[101]{};
        UnitResult record{};
        const auto before = page.pulses;
        const auto result = owner.driver.write({}, request, grant, {&data, 1, scratch, sizeof scratch, &record, 1});
        CHECK(result.status().is(Err::PowerUnavailable) && !result.wear());
        CHECK(before == 201 && page.pulses == before && !page.ticket);
        CHECK(Owner::stop(&owner, {}).ok());
    }
}

void stalledCaller() {
    Fixture f;
    Bypass sw{};
    f.sequencer(sw);
    CHECK(f.begin(true).ok());
    auto& p = f.owner.port;
    Dispatch d{p.line, &f, ProtocolPhase::Select, 1500, 1500, p.envelope, p.circuit, &*p.supply};
    CHECK(p.acquire(p.context, d).status.ok());
    d.phase = ProtocolPhase::Copy;
    d.armId = p.arm(p.context, d, false, 10007).armId;
    CHECK(f.armed && !f.active && d.armId);
    CHECK(p.writeBit(p.context, d, true).status.is(Err::Busy));
    f.advance(100);
    CHECK(!f.armed && p.finalSlot(p.context, d).status.is(Err::Timeout) && !f.triggers);
    CHECK(p.disarm(p.context, d).status.ok());
    const auto fresh = p.arm(p.context, d, false, 10007);
    CHECK(p.finalSlot(p.context, d).status.is(Err::StaleBinding) && !f.triggers);
    d.armId = fresh.armId;
    CHECK(p.finalSlot(p.context, d).status.ok() && f.active);
    f.advance(10006);
    CHECK(f.active && p.reset(p.context, d).status.is(Err::Busy));
    f.advance(1);
    CHECK(!f.active && !f.pulses && p.unlock(p.context, d).status.is(Err::Busy));
    d.remainingUs = 0;
    d.phase = ProtocolPhase::Cleanup;
    CHECK(p.complete(p.context, d).status.ok() && p.unlock(p.context, d).status.ok());
    CHECK(Owner::stop(&f.owner, {}).ok());
}

struct Output {
    std::array<char, 4096> text{};
    std::size_t size{};
    static std::size_t append(void* c, const char* data, std::size_t n) {
        auto& out = *static_cast<Output*>(c);
        if (out.size + n >= out.text.size()) return 0;
        std::memcpy(out.text.data() + out.size, data, n);
        out.size += n;
        return n;
    }
};

void shellRead() {
    for (bool withdraw : {false, true}) {
        Fixture f;
        f.paired = true;
        CHECK(f.begin().ok());
        Console console({version(), sourceRevision(), 1, 1, "idf-test"}, f.owner.hooks(nullptr));
        Output out{};
        const auto feed = [&](std::string_view input) {
            for (char c : input) console.feed(static_cast<std::uint8_t>(c), f.time);
        };
        const auto drain = [&]() {
            for (unsigned n = 0; n < 16 && console.stats().queued; ++n)
                console.drain(Output::append, &out, f.time);
            CHECK(!console.stats().queued);
        };
        for (auto line : {"1 0 1 version\n", "1 1 2 select 0 2d01020304050657\n"}) {
            feed(line);
            drain();
            out = {};
        }
        feed("1 1 3 probe");
        console.receiveLoss();
        feed("\n");
        drain();
        CHECK(!f.pulses);
        feed("1 1 4 init\n");
        drain();
        CHECK(f.pulses == 201);
        out = {};
        feed("1 1 5 read 2 0 1 17 2\n");
        const auto& port = f.owner.port;
        CHECK(console.job().state() == Job::State::Active && port.master(port.context).lease);
        f.live.authorized = !withdraw;
        console.poll(f.time);
        drain();
        CHECK(console.job().state() == Job::State::Terminal && !port.master(port.context).lease);
        const auto& result = console.job().result();
        if (withdraw) {
            CHECK(!result.status().ok() && !result.bytes && f.pulses == 201);
        } else {
            CHECK(result.status().ok() && result.acquisitions == 2 && result.corroboratedBytes == 2);
            CHECK(f.pulses == 5 * 201 + 2 * 161 && std::strstr(out.text.data(), "a561"));
        }
        CHECK(Owner::stop(&f.owner, {}).ok());
    }
}

void shellRecovery() {
    Fixture f;
    auto& owner = f.owner;
    auto& port = owner.port;
    f.paired = true;
    CHECK(f.begin().ok());
    auto hooks = owner.hooks(nullptr);
    hooks.job.admit = [](void* c, const JobSpec& spec, const TransportBounds& b, BorrowedLease& lease) {
        const auto status = Owner::admit(c, spec, b, lease);
        if (status.ok() && spec.id == 13) ++lease.generation;
        return status;
    };
    // Reconnect between the console's selection check and its application.
    hooks.configure = [](void* c, const Target& target, Settings settings) {
        if (settings.callbackUs == 1350) ++Fixture::self(Owner::self(c).setup.board.context).live.connection;
        return Owner::configure(c, target, settings);
    };
    Console console({version(), sourceRevision(), 1, 1, "idf-test"}, hooks);
    const auto issue = [&](std::string_view input, const char* expected) {
        Output out{};
        for (char c : input) console.feed(static_cast<std::uint8_t>(c), f.time);
        console.poll(f.time);
        for (unsigned n = 0; n < 16 && console.stats().queued; ++n)
            console.drain(Output::append, &out, f.time);
        CHECK(!console.stats().queued && std::strstr(out.text.data(), expected));
    };
    const auto retained = [&] {
        const auto state = port.master(port.context);
        return state.lease == &owner.key && state.assist == Assist::Uncertain && owner.driver.isBound();
    };
    constexpr auto ok = "\"status\":\"Ok\"";
    issue("1 0 1 version\n", ok);
    issue("1 1 2 select 0 2d01020304050657\n", ok);
    issue("1 1 3 init\n", ok);
    // Fail on the reset for the first memory frame, after target search.
    f.failAt = 2 * 201 + 1;
    issue("1 1 4 read 2 0 1 17 2\n", "\"status\":\"LineFault\"");
    const auto release = console.job().result().release;
    CHECK(retained() && f.pulses == 403 && release && release->is(Err::Busy));
    issue("1 1 5 job take 4\n", ok);
    issue("1 1 6 shutdown\n", "\"status\":\"Busy\"");
    CHECK(retained() && !f.closed && f.pulses == 403);

    TransportBounds bounds{};
    CHECK(owner.driver.estimateCheck(true, true, bounds).ok());
    BusRequest shortCall{owner.bus.binding(), 1, {f.time, bounds.jobUs + port.callbackUs - 1}, bounds};
    CHECK(Owner::recoveryLease(&owner, shortCall).is(Err::Timeout) && !shortCall.lease);
    issue("1 1 7 recover\n", "\"status\":\"LineFault\"");
    CHECK(retained() && f.pulses == 404 && f.resets == 3);
    f.failed = false;
    issue("1 1 8 select 0 2d01020304050657\n", ok);
    issue("1 1 9 recover\n", ok);
    CHECK(f.pulses == 606 && f.resets == 4 && owner.driver.isOnline());
    CHECK(!port.master(port.context).lease && port.master(port.context).assist == Assist::Off);

    // A foreign lease cannot be borrowed or unlocked by this shell.
    Dispatch d{port.line, &f, ProtocolPhase::Select, 1500, 1500, port.envelope};
    CHECK(port.acquire(port.context, d).status.ok());
    issue("1 1 10 select 0 2d01020304050657\n", ok);
    issue("1 1 11 recover\n", "\"status\":\"Busy\"");
    CHECK(port.master(port.context).lease == &f && f.pulses == 606);
    CHECK(port.unlock(port.context, d).status.ok());
    issue("1 1 12 select 0 2d01020304050657\n", ok);
    issue("1 1 13 read 2 0 1 17 2\n", "\"primary\":[\"StaleBinding\",0]");
    issue("1 1 14 status\n", "\"cleanup\":null,\"release\":null");
    issue("1 1 15 last\n", "\"cleanup\":[\"Ok\",0],\"release\":[\"StaleBinding\",0]");
    CHECK(!port.master(port.context).lease && f.pulses == 606);
    issue("1 1 16 page 127\n", "\"page\":[120,7,1]");
    issue("1 1 17 timeout 1501\n", "InvalidArgument");
    issue("1 1 18 timeout 1099\n", "InvalidArgument");
    CHECK(owner.driver.isOnline());
    const auto epoch = owner.bus.binding().epoch;
    issue("1 1 19 timeout 1350\n", "\"status\":\"StaleBinding\"");
    CHECK(owner.port.callbackUs == 1500 && owner.bus.binding().epoch == epoch && owner.driver.isInitialized());
    issue("1 1 20 select 0 2d01020304050657\n", ok);
    issue("1 1 21 timeout 1400\n", ok);
    CHECK(owner.port.callbackUs == 1400 && !owner.driver.isInitialized() && f.pulses == 606);
    issue("1 1 22 select 0 2d01020304050657\n", ok);
    issue("1 1 23 stats reset\n", ok);
    issue("1 1 24 init\n", ok);
    issue("1 1 25 shutdown\n", ok);
    CHECK(f.closed == 1 && !owner.driver.isBound());
}

#ifndef OWE_TEST_ARDUINO
std::uint32_t idleClock() { return 123456; }
bool countTelemetry(void* c, XferStats&) {
    ++Fixture::self(c).time;
    return true;
}

void retiredBoard() {
    for (bool fail : {false, true}) {
        Fixture f;
        auto& owner = f.owner;
        CHECK(serviceClock<idleClock>(&owner) == idleClock());
        CHECK(!consoleHooks<idleClock>(owner, nullptr).telemetry);
        owner.setup.board.detect = 5;
        owner.setup.board.detectHigh = true;
        f.detect = true;
        CHECK(f.begin().ok());
        f.tick = 1;
        f.shutdownFailure = fail;
        owner.setup.telemetry = countTelemetry;
        const auto hooks = consoleHooks<idleClock>(owner, nullptr);
        XferStats stats{};
        CHECK(hooks.telemetry);
        if (!hooks.telemetry) return;
        CHECK(serviceClock<idleClock>(&owner) != idleClock() && hooks.telemetry(&owner, stats));
        Console console({version(), sourceRevision(), 1, 1, "idf-test"}, hooks);
        const auto issue = [&](std::string_view input, const char* expected) {
            Output out{};
            for (char c : input) console.feed(static_cast<std::uint8_t>(c), idleClock());
            console.poll(idleClock());
            for (unsigned n = 0; n < 16 && console.stats().queued; ++n)
                console.drain(Output::append, &out, idleClock());
            CHECK(!console.stats().queued && std::strstr(out.text.data(), expected));
        };
        issue("1 0 1 version\n", "\"status\":\"Ok\"");
        issue("1 1 2 select 0 2d01020304050657\n", "\"status\":\"Ok\"");
        issue("1 1 3 diag\n", "\"connector\":1");
        issue("1 1 4 shutdown\n", fail ? "\"status\":\"Transport\"" : "\"status\":\"Ok\"");
        CHECK(!owner.bus.binding().epoch && f.closed == 1);
        const auto retired = f.time;
        CHECK(serviceClock<idleClock>(&owner) == idleClock());
        CHECK(!hooks.telemetry(&owner, stats) && f.time == retired);
        issue("1 1 5 diag\n", "\"connector\":null");
        issue("1 1 6 settings\n", "\"connector\":null");
        issue("1 1 7 status\n", "\"connector\":null");
        // Even a refused observation computes elapsed time through job.now.
        issue("1 1 8 discover 0\n", "\"status\":\"InvalidArgument\"");
        issue("1 1 9 probe\n", "\"status\":\"StaleBinding\"");
        CHECK(f.time == retired && !f.pulses);
        Route route{};
        CHECK(!Owner::route(&owner, 0, route));
        if (fail) {
            f.shutdownFailure = false;
            CHECK(owner.master.end().ok() && f.closed == 2);
        }
    }
}
#endif

void shell() {
    Fixture f;
    const auto passive = f.owner.hooks(nullptr);
    CHECK(!passive.route && !passive.observe && !passive.job.now);
    CHECK(f.begin().ok());
    Console console({version(), sourceRevision(), 1, 1, "idf-test"}, f.owner.hooks(nullptr));
    console.setRxObservable(true);
    Output out{};
    for (const auto line : {"1 0 1 version\n", "1 1 2 heap\n"}) {
        for (char c : std::string_view(line)) console.feed(static_cast<std::uint8_t>(c), f.time);
        while (console.stats().queued) console.drain(Output::append, &out, f.time);
    }
    CHECK(std::strstr(out.text.data(), "\"heap\":null") && std::strstr(out.text.data(), sourceRevision()));
    console.receiveLoss();
    CHECK(!console.enqueue("", 20000));
    CHECK(console.stats().overflow == 1 && console.stats().lost == 20000 && !f.pulses);
    console.receiveLoss(100);
    for (unsigned i = 0; i < 64; ++i) console.feed(' ', f.time);
    console.reconnect(1, f.time); // A stale session cannot end the discard.
    for (char c : std::string_view("\n1 1 3 heap\n")) console.feed(static_cast<std::uint8_t>(c), f.time);
    CHECK(!console.stats().queued);
    console.disconnect(f.time); // The caller discards the remaining old input.
    console.reconnect(2, f.time);
    out = {};
    for (char c : std::string_view("1 0 1 version\n")) console.feed(static_cast<std::uint8_t>(c), f.time);
    while (console.stats().queued) console.drain(Output::append, &out, f.time);
    CHECK(std::strstr(out.text.data(), "\"session\":2") && console.stats().overflow == 2 && !f.pulses);
    auto heap = [](void*, HeapStats& stats) {
        stats = {"internal8", 4096, 3072, 1024};
        return true;
    };
    Console session({version(), sourceRevision(), 1, 1, "idf-test"}, f.owner.hooks(heap));
    out = {};
    for (const auto line : {"1 0 1 version\n", "1 1 2 heap\n", "1 1 3 select 0 2d01020304050657\n",
                            "1 1 4 probe\n"}) {
        for (char c : std::string_view(line)) session.feed(static_cast<std::uint8_t>(c), f.time);
        while (session.stats().queued) session.drain(Output::append, &out, f.time);
    }
    CHECK(std::strstr(out.text.data(), "\"internal8\",4096,3072,1024"));
    CHECK(std::strstr(out.text.data(), "\"target_responded\":1") && f.pulses == 201);
    CHECK(Owner::stop(&f.owner, {}).ok());
}
} // namespace

#ifdef OWE_TEST_ARDUINO
int testArduino();
#endif
int main() {
#ifndef OWE_TEST_ARDUINO
    retiredBoard();
#endif
    for (std::size_t i = 0; const auto* part = compiledPart(i); ++i) {
        if (part->variants[0].manufacturer != Manufacturer::TexasInstruments) continue;
        Fixture f;
        CHECK(f.begin().ok());
        if (f.owner.port.envelope)
            CHECK(!fitsProfile(part->variants[0], *f.owner.port.envelope));
        CHECK(!f.pulses && Owner::stop(&f.owner, {}).ok());
    }
    failedOpen();
    registers();
    pinSelection();
    padFaults();
    routing();
    memory();
    detection();
    limits();
    bypassInterlock();
    assist();
    powerAdmission();
    stalledCaller();
    shell();
    shellRead();
    shellRecovery();
#ifdef OWE_TEST_ARDUINO
    failures += testArduino();
#endif
    return failures ? 1 : 0;
}
