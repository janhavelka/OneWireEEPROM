// SPDX-License-Identifier: MIT
#include "ArduinoOwner.h"
#include "Uart.h"
#include "ConsoleFake.h"
#include "IdfRegisters.h"

#include <cstdio>
#include <string>

void setup();
void loop();

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::example;
using namespace onewireeeprom::test;
using namespace onewireeeprom::idf;

int failures{};
#define CHECK(expression) do { if (!(expression)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #expression); ++failures; \
} } while (false)

static_assert(sleepTicks(0) == 0 && sleepTicks(1) == 1 && sleepTicks(1000) == 1);
static_assert(sleepTicks(1001) == 2 && sleepTicks(UINT32_MAX) == 4294968);

void replay() {
#ifdef OWE_TEST_basic
    constexpr auto name = "basic-" CONFIG_IDF_TARGET;
#else
    constexpr auto name = "multi-" CONFIG_IDF_TARGET;
#endif
    const auto writes = regs.writes;
    setup();
    Hooks passive{};
    passive.heap = [](void*, HeapStats& stats) {
        if (!serial.info.total_free_bytes) return false;
        stats = {"internal8", 4096, 3072, 1024};
        return true;
    };
    Console reference({version(), sourceRevision(), 1, 1, name}, passive);
    reference.setRxObservable(true);
    std::string expected;
    const auto step = [&](std::string_view input = {}, unsigned error = 0) {
        CHECK(input.size() <= 64);
        serial.input = input;
        serial.error = error;
        const auto delays = serial.delays;
        loop();
        CHECK(serial.delays == delays + 1 && serial.input.empty() && !serial.error && !serial.invalid);
        if (error) reference.receiveLoss();
        for (char c : input) reference.feed(static_cast<std::uint8_t>(c), serial.now);
        reference.poll(serial.now);
        reference.drain([](void* context, const char* data, std::size_t n) {
            n = std::min<std::size_t>(n, serial.room);
            static_cast<std::string*>(context)->append(data, n);
            return n;
        }, &expected, serial.now);
    };
    const auto flush = [&](const char* token) {
        for (unsigned i = 0; i < 1024 && reference.stats().queued; ++i) step();
        CHECK(!reference.stats().queued && !expected.empty() && serial.output == expected);
        CHECK(expected.find(token) != std::string::npos);
        serial.output.clear();
        expected.clear();
    };
    step("1 0 1 version\n");
    flush(name);
    step("1 1 2 heap\n");
    flush("\"heap\":null");
    serial.info = {4096, 3072, 1024, 20};
    step("1 1 3 heap\n");
    flush("\"internal8\",4096,3072,1024");
    for (unsigned bit : {1u, 2u, 4u}) {
        step("1 1 4 heap");
        step("\n", bit); // Loss immediately before dispatch.
    }
    CHECK(serial.calls == 2 && reference.stats().overflow == 3);
    serial.room = 0;
    serial.now = UINT32_MAX - 100;
    for (unsigned i = 5; i < 45; ++i) step("1 1 " + std::to_string(i) + " console\n");
    serial.now += 1000000;
    step();
    CHECK(reference.stats().timeouts == 1 && reference.stats().overflow > 3 && serial.output.empty());
    serial.room = 97;
    flush("\"console\":[1,");
    step("1 1 45 console\n");
    flush("\"console\":[1,");
    step("1 1 46 xfer_stats\n");
    flush("\"telemetry\":null");
    for (bool cr : {false, true}) {
        const auto seq = cr ? "48" : "47";
        for (unsigned length : {193u, 192u}) {
            std::string frame = std::string("1 1 ") + seq + " scan 0";
            frame.resize(length - unsigned(cr), ' ');
            frame += cr ? "\r\n" : "\n";
            const auto rejected = reference.stats().rejectedLines;
            for (std::size_t i = 0; i < frame.size(); i += 64) step(frame.substr(i, 64));
            if (length == 193) {
                CHECK(reference.stats().rejectedLines == rejected + 1 && serial.output.empty());
            } else {
                flush("\"command\":\"discover\"");
            }
        }
    }
    CHECK(regs.writes == writes);

    // Polling UART has no disconnect indication. An owner with a separate
    // session signal can discard pending output through the engine.
    Console session({version(), sourceRevision(), 1, 1, name}, passive);
    session.setRxObservable(true);
    serial.room = 0;
    serial.input = "1 0 1 version\n1 1 2 he";
    service(session, esp_timer_get_time);
    const auto dropped = session.stats().queued;
    CHECK(dropped && !session.enqueue("", 20000));
    session.reconnect(2, serial.now);
    serial.room = 128;
    serial.input = "ap\n1 0 1 version\n1 2 2 console\n";
    for (unsigned i = 0; i < 64; ++i) service(session, esp_timer_get_time);
    CHECK(serial.calls == 2 && session.stats().lost == dropped + 20000 && !session.stats().queued);
    CHECK(serial.output.find(",0," + std::to_string(dropped + 20000) + ",0,0,") != std::string::npos);
}

void bufferedStop() {
    for (bool exhaust : {false, true}) {
        serial = {};
        ConsoleFake f;
        auto now = [&] { return f.time.caller; };
        const auto send = [&](std::string_view input) {
            serial.input = input;
            while (!serial.input.empty()) service(f.console, now);
        };
        serial.room = 128;
        send("1 0 1 version\n1 1 2 select 0 2d01020304050657\n1 1 3 init\n");
        while (f.console.stats().queued) service(f.console, now);
        CHECK(f.prepareDemo(CommandId::Update, 4));
        serial.room = 0;
        // The stop is already buffered when the 64-byte service quota ends.
        const std::string first = "1 1 4 write 2 0 1 19 1 1 1\n1 1 5 help\n1 1 6 help\n";
        send(first + (exhaust ? "1 1 18446744073709551615 status\n" : "1 1 7 job cancel 4\n"));
        CHECK(f.console.stats().queued > 6144 && !f.script.copies);
        serial.room = 128;
        for (unsigned i = 0; i < 128; ++i) service(f.console, now);
        CHECK(!f.script.copies && serial.output.find("Cancelled") != std::string::npos);
    }
}

void bufferedLoss() {
    // The sticky UART flag identifies no particular byte. An LF ahead
    // of the error cannot make another already buffered command safe.
    for (unsigned bit : {1u, 2u, 4u}) {
        serial = {};
        Hooks hooks{};
        hooks.heap = heap;
        Console session({version(), sourceRevision(), 1, 1, "loss"}, hooks);
        session.setRxObservable(true);
        serial.room = 256;
        serial.input = "1 0 1 version\n";
        service(session, esp_timer_get_time);
        for (unsigned i = 0; i < 64 && session.stats().queued; ++i) service(session, esp_timer_get_time);
        CHECK(!session.stats().queued);
        serial.output.clear();
        const auto initial = session.stats().rx;
        const std::string damaged = "\n1 1 2 heap\n" + std::string(55, ' ') + "\n1 1 3 heap\n1 1 4 he";
        serial.input = damaged;
        serial.error = bit;
        service(session, esp_timer_get_time);
        CHECK(serial.input.size() == damaged.size() - 64);
        service(session, esp_timer_get_time);
        CHECK(serial.input.empty() && !serial.error && !serial.invalid);
        CHECK(!serial.calls && serial.output.empty() && !session.stats().queued);
        CHECK(session.stats().overflow == 1 && session.stats().rx == initial + damaged.size());
        serial.input = "ap\n1 1 5 heap\n";
        service(session, esp_timer_get_time);
        CHECK(serial.calls == 1 && !serial.invalid);
        serial.input = damaged;
        serial.error = bit;
        service(session, esp_timer_get_time);
        CHECK(!serial.input.empty());
        serial.input = {}; // Owner flushes the old FIFO before admitting a new session.
        session.reconnect(2, serial.now);
        serial.output.clear();
        serial.input = "1 0 1 version\n";
        service(session, esp_timer_get_time);
        CHECK(serial.output.find("\"session\":2") != std::string::npos && session.stats().overflow == 2);
    }
}

// Exercise the Arduino owner with the same physical slot model as the
// native engine, including a real discrepancy on line zero.
struct LineModel {
    Wire wire{};
    unsigned opened{}, closed{}, actions{}, faultAt{}, samples{};
    std::optional<bool> detected{};
    static LineModel& line(const Board& b) { return *static_cast<LineModel*>(b.context); }
    static Status start(const Board& b) { ++line(b).opened; return Status::Ok(); }
    static Status stop(const Board& b) { ++line(b).closed; return Status::Ok(); }
    static Observation pulse(const Board& b, Pulse kind) {
        auto& m = line(b);
        serial.now += kind == Pulse::Reset ? 1032u : 85u;
        if (++m.actions == m.faultAt) return {};
        if (kind == Pulse::Idle) return {true, true, true};
        if (kind == Pulse::Reset) return {!m.wire.reset(), true, true};
        return {m.wire.slot(kind != Pulse::Zero), true, true};
    }
    static std::optional<bool> detect(const Board& b) { return line(b).detected; }

    void configure(Setup& s, int data, bool shared) {
        const Config page{ConsolePage, {ProfileId::Ds24b33, 1}, {7, ProfileId::Ds24b33, 2800, 5250, -40, 85}, true, 3, clientSelection};
        s.target = page;
        wire.devices[0] = {ConsolePage, true};
        if (shared) {
            s.peer = page;
            s.target = {ConsoleRow, {ConsoleProfile, 1}, {7, ConsoleProfile, 2800, 5250, -40, 85}, true, 3, clientSelection};
            wire.devices[1] = {ConsoleRow, true};
        }
        wire.owner.exclusiveRom = s.target.rom;
        s.board = {data, -1, false, this,
            [](void* c) { return static_cast<LineModel*>(c)->wire.owner; },
            [](void*) { return serial.now; }, 1000, 1000, shared ? 5001u : 5000u, 2000, 1, 7};
        s.boot = s.session = 1;
        s.allow = [](void*, Request, CommandId, const Route&, const MemoryRequest* r, MemoryGrant& g) {
            if (r) g = {r->source, r->operation, r->region};
            return Status::Ok();
        };
    }
};

void topology() {
    ArduinoOwner owner;
    LineModel a, b;
    auto& first = owner.lines[0];
    auto& second = owner.lines[1];
    const Platform platform{LineModel::start, LineModel::stop, LineModel::pulse, LineModel::detect};
    a.configure(first.setup, 4, true);
    b.configure(second.setup, 5, false);
    first.setup.telemetry = [](void* context, XferStats&) {
        ++static_cast<LineModel*>(context)->samples;
        return false;
    };
    Ds24b33Image pageA{}, pageB{};
    pageA.bytes[1] = 0x7d;
    pageB.bytes[1] = 0x61;
    a.wire.devices[0].ds24b33 = &pageA;
    b.wire.devices[0].ds24b33 = &pageB;
    CHECK(!owner.start(platform, false).ok());
    second.setup.board.detect = 4;
    CHECK(!owner.start(platform, true).ok() && !a.opened && !b.opened);
    second.setup.board.detect = 6;
    second.setup.target.rom = {};
    CHECK(!owner.start(platform, true).ok() && !owner.count);
    CHECK(a.closed == 1 && b.closed == 1 && !first.driver.isBound() && !first.peer.isBound());
    second.setup.target.rom = ConsolePage;
    CHECK(owner.start(platform, true).ok() && owner.count == 2 && !a.actions && !b.actions);
    Route route{};
    CHECK(!ArduinoOwner::route(&owner, 1, route)); // Faulty detector.
    b.detected = true;
    CHECK(ArduinoOwner::route(&owner, 1, route) && route.connector == false && route.backend == 2);
    b.detected = false;
    CHECK(ArduinoOwner::route(&owner, 1, route) && route.connector == true && !b.actions);
    auto hooks = owner.hooks(nullptr);
    hooks.job.admit = [](void* c, const JobSpec& spec, const TransportBounds& bounds, BorrowedLease& lease) {
        const auto status = ArduinoOwner::admit(c, spec, bounds, lease);
        // A bad loan must not redirect rollback to the other line.
        if (status.ok() && spec.id == 21) lease.binding = ArduinoOwner::self(c).lines[0].bus.binding();
        return status;
    };
    // Reconnect between the console's selection check and its application.
    hooks.configure = [](void* c, const Target& target, Settings settings) {
        auto& board = ArduinoOwner::self(c).lines[1].setup.board;
        if (settings.callbackUs == 1350) ++static_cast<LineModel*>(board.context)->wire.owner.connection;
        return ArduinoOwner::configure(c, target, settings);
    };
    Console cli({version(), sourceRevision(), 1, 1, "multi-model"}, hooks);
    const auto issue = [&](std::string_view line, const char* token = "\"status\":\"Ok\"") {
        std::string out;
        for (char c : line) cli.feed(static_cast<std::uint8_t>(c), serial.now);
        cli.poll(serial.now);
        for (unsigned i = 0; i < 64 && cli.stats().queued; ++i)
            cli.drain([](void* c, const char* data, std::size_t n) {
                static_cast<std::string*>(c)->append(data, n);
                return n;
            }, &out, serial.now);
        if (out.find(token) == std::string::npos) std::fprintf(stderr, "%.*s: %.240s\n", int(line.size()), line.data(), out.c_str());
        CHECK(out.find(token) != std::string::npos && !cli.stats().queued);
        return out;
    };
    issue("1 0 1 version\n");
    const auto found = issue("1 1 2 discover 0\n", "2d01020304050657");
    CHECK(found.find("2301020304050628") != std::string::npos && a.actions == 402 && !b.actions);
    issue("1 1 3 select 0 2d01020304050657\n");
    issue("1 1 4 init\n");
    CHECK(first.driver.isOnline() && !first.peer.isOnline() && !second.driver.isOnline());
    a.wire.owner.exclusiveRom = ConsolePage;
    issue("1 1 5 select 0 2301020304050628\n");
    issue("1 1 6 init\n");
    issue("1 1 7 read 4 0 1 1 1\n", "Unsupported");
    CHECK(!pageA.frames); // Native IDF backend 1 cannot select this route.
    issue("1 1 8 read 4 0 2 1 1\n", "\"7d\"");
    CHECK(pageA.frames == 2 && !pageB.frames && !b.actions && !first.port.master(first.port.context).lease);
    issue("1 1 9 job take 8\n");
    issue("1 1 10 select 1 2301020304050628\n");
    ++b.wire.owner.connection;
    issue("1 1 11 probe\n", "StaleBinding");
    CHECK(!b.actions);
    issue("1 1 12 select 1 2301020304050628\n");
    issue("1 1 13 init\n");
    const auto previous = a.actions;
    b.faultAt = b.actions + 202;
    issue("1 1 14 read 4 0 2 1 1\n", "LineFault");
    CHECK(second.port.master(second.port.context).lease == &second.key && a.actions == previous);
    issue("1 1 15 job take 14\n");
    issue("1 1 16 shutdown\n", "Busy");
    issue("1 1 17 recover\n");
    CHECK(!second.port.master(second.port.context).lease && first.peer.isOnline());
    issue("1 1 18 select 1 2301020304050628\n");
    issue("1 1 19 read 4 0 2 1 1\n", "\"61\"");
    CHECK(pageB.frames == 2 && pageA.frames == 2 && previous == a.actions);
    issue("1 1 20 job take 19\n");
    const auto before = b.actions;
    issue("1 1 21 read 4 0 2 1 1\n", "\"primary\":[\"StaleBinding\",0]");
    issue("1 1 22 last\n", "\"cleanup\":[\"Ok\",0],\"release\":[\"StaleBinding\",0]");
    CHECK(!second.port.master(second.port.context).lease && b.actions == before && a.actions == previous);
    issue("1 1 23 page 511\n", "\"page\":[480,31,1]");
    const auto epoch = second.bus.binding().epoch;
    issue("1 1 24 timeout 1350\n", "\"status\":\"StaleBinding\"");
    CHECK(second.port.callbackUs == 1500 && second.bus.binding().epoch == epoch && second.driver.isInitialized());
    issue("1 1 25 select 1 2301020304050628\n");
    issue("1 1 26 timeout 1400\n");
    CHECK(second.port.callbackUs == 1400 && first.port.callbackUs == 1500 && !second.driver.isInitialized());
    issue("1 1 27 select 1 2301020304050628\n");
    issue("1 1 28 stats reset\n");
    issue("1 1 29 shutdown\n");
    CHECK(!ArduinoOwner::route(&owner, 1, route) && ArduinoOwner::route(&owner, 0, route));
    CHECK(ArduinoOwner::stop(&owner, route).ok() && a.closed == 2 && b.closed == 2);
    const auto actions = b.actions;
    const auto samples = a.samples;
    CHECK(ArduinoOwner::clock(&owner) == serial.now);
    issue("1 1 30 diag\n", "\"telemetry\":null");
    CHECK(a.samples == samples + 1 && !b.samples && a.actions == previous && b.actions == actions);
    CHECK(!pageA.stages && !pageB.stages && !pageA.copies && !pageB.copies);
}
} // namespace

int testArduino() {
    replay();
    bufferedLoss();
    bufferedStop();
    topology();
    return failures;
}
