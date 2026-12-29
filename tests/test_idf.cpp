// SPDX-License-Identifier: MIT
#include "Owner.h"
#include "MasterConformance.h"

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
    OwnerState live{1, 1, false, true, 7, 5000, rom};
    std::optional<bool> detect{};
    bool late{}, cancelled{}, failed{}, shutdownFailure{};
    unsigned opened{}, closed{};
    Owner owner{};
    static Fixture& self(void* c) { return *static_cast<Fixture*>(c); }
    static OwnerState state(void* c) { return self(c).live; }
    static std::uint32_t clock(void* c) {
        auto& f = self(c);
        f.time += f.tick;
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
        if (f.cancelled) f.live.cancelled = true;
        if (kind == Pulse::Reset) f.position = 0;
        if (kind == Pulse::Reset || kind == Pulse::Idle) return {false, !f.failed, true};
        const auto n = f.position++;
        if (n < 8) {
            CHECK(kind == (n < 4 ? Pulse::Zero : Pulse::One)); // F0h
            return {true, true, true};
        }
        const unsigned bit = (n - 8) / 3;
        CHECK(bit < 64);
        if (bit >= 64) return {};
        const bool value = (rom[bit / 8] & (1u << (bit % 8))) != 0;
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
        owner.setup.target = {rom, {profile, 1}, {7, profile, 2800, 5250, -40, 85}, true};
        owner.setup.allow = allow;
        owner.setup.boot = owner.setup.session = 1;
    }
    Status begin() { return owner.start({start, stop, pulse, hint}); }
    BusRequest request() {
        TransportBounds bounds{};
        CHECK(owner.bus.estimateSearch(1, false, bounds).ok());
        return {owner.bus.binding(), 1, {time, bounds.jobUs}, bounds};
    }
};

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
        std::optional<bool> present;
        CHECK(f.owner.master.connector(present).is(Err::Transport) && !present);
        f.detect = !polarity;
        CHECK(f.owner.master.connector(present).ok() && present == false);
        f.detect = polarity;
        CHECK(f.owner.master.connector(present).ok() && present == true);
        CHECK(!f.pulses);
        f.shutdownFailure = true;
        CHECK(Owner::stop(&f.owner, {}).is(Err::Transport));
        f.shutdownFailure = false;
        CHECK(f.owner.master.end().ok());
    }
}

void limits() {
    Fixture f;
    CHECK(f.begin().ok());
    auto& p = f.owner.port;
    Dispatch d{p.line, &f, ProtocolPhase::Select, 0, p.callbackUs, p.envelope};
    CHECK(p.acquire(p.context, d).status.is(Err::Timeout));
    d.remainingUs = d.limitUs;
    CHECK(p.acquire(p.context, d).status.ok());
    CHECK(p.acquire(p.context, d).status.is(Err::Busy));
    CHECK(f.owner.master.end().is(Err::Busy));
    CHECK(test::fitsCallback(d, {{1032}, {468}}));
    CHECK(!test::fitsCallback(d, {{1032}, {469}}));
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
    const test::Activity stopped{1, f.time, f.time};
    CHECK(test::quiescent(d, {1, start, f.time, stopped, {1, start, start}, stopped}));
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

void shell() {
    Fixture f;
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
}
} // namespace

int main() {
    routing();
    detection();
    limits();
    shell();
    return failures ? 1 : 0;
}
