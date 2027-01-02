// SPDX-License-Identifier: MIT
#include "ConsoleFake.h"
#include "LiveView.h"

#include <cstdio>
#include <cstring>

namespace {
using namespace onewireeeprom;
using namespace onewireeeprom::test;
using namespace onewireeeprom::example;
int failures{};
#define CHECK(expression) do { if (!(expression)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #expression); ++failures; \
} } while (false)

struct Transcript {
    std::array<char, 12288> bytes{};
    std::size_t length{};
    void clear() { length = 0; }
    bool empty() const { return length == 0; }
    bool has(std::string_view value) const {
        return std::string_view(bytes.data(), length).find(value) != std::string_view::npos;
    }
};

std::size_t collect(void* context, const char* data, std::size_t n) {
    auto& transcript = *static_cast<Transcript*>(context);
    CHECK(n <= transcript.bytes.size() - transcript.length);
    const auto copy = std::min(n, transcript.bytes.size() - transcript.length);
    std::memcpy(transcript.bytes.data() + transcript.length, data, copy);
    transcript.length += copy;
    return n;
}

std::size_t stall(void*, const char*, std::size_t) { return 0; }

void loseCompletion(void* context) {
    auto& f = *static_cast<ConsoleFake*>(context);
    CHECK(f.first.powered() && f.console.job().lease().key);
    CHECK(!f.console.enqueue("", 20000));
    f.first.faults[0] = {f.first.trace.total + 1, Fault::Fail};
}

constexpr std::array<char, 9000> blocked{};

void holdWithBackpressure(void* context) {
    const auto& f = *static_cast<ConsoleFake*>(context);
    CHECK(f.first.powered() && f.console.stats().queued == blocked.size());
}

void truncateRead(void* context, const Event& event) {
    auto& f = *static_cast<ConsoleFake*>(context);
    if (event.op == Op::Write && event.transferred == 3 && event.data[0] == 0xf0)
        f.first.faults[0] = {event.sequence + 1, Fault::ShortSuccess, 1};
}

struct Harness {
    ConsoleFake f{};
    Transcript text;
    std::uint64_t seq{};
    explicit Harness(ProfileId part = ProfileId::Ds24b33) : f(Style::Machine, part) { CHECK(f.ready && !f.wireCalls()); }
    void input(std::string_view line) {
        for (char c : line) f.console.feed(static_cast<std::uint8_t>(c), f.time.caller);
    }
    void drain() {
        while (f.console.stats().queued) f.console.drain(collect, &text, f.time.caller);
    }
    void command(std::string_view line, unsigned session = 1) {
        text.clear();
        Record frame{};
        frame.add("1 %u %llu %.*s\n", session, static_cast<unsigned long long>(++seq),
                  static_cast<int>(line.size()), line.data());
        input({frame.data.data(), frame.size});
        drain();
    }
    void jobCommand(const char* operation, std::uint64_t id) {
        Record line{};
        line.add("job %s %llu", operation, static_cast<unsigned long long>(id));
        command({line.data.data(), line.size});
    }
    void editCommand(std::string_view operation, bool confirm = false) {
        Record line{};
        line.add("%.*s%s", static_cast<int>(operation.size()), operation.data(),
                 confirm ? "! confirm" : " 2 0 1 19 1 1 1");
        command({line.data.data(), line.size});
    }
    void poll() {
        f.time.advance(1000);
        f.console.poll(f.time.caller);
        drain();
    }
    bool has(std::string_view part) const { return text.has(part); }
    void start() { command("version", 0); CHECK(has("\"profiles\":[") && has("\"session\":1")); }
    void select(bool page = false, unsigned port = 0) {
        Record line{};
        line.add("select %u %s", port, page ? "2301020304050628" : "2d01020304050657");
        command({line.data.data(), line.size}); CHECK(has("\"status\":\"Ok\""));
        command("init"); CHECK(has("\"status\":\"Ok\""));
    }
    void finish() {
        for (unsigned i = 0; i < 128 && f.console.job().state() == Job::State::Active; ++i) poll();
        CHECK(f.console.job().state() == Job::State::Terminal);
    }
    void take(std::uint64_t id) { jobCommand("take", id); CHECK(has("\"status\":\"Ok\"")); }
};

void extraDiagnostics() {
    Harness h;
    h.start(); h.select();
    const auto health = h.f.drivers[0].getSettings().totalSuccess;
    h.command("probe 2301020304050628");
    CHECK(h.has("\"target_responded\":1") && h.has("\"probe_rom\":\"2301020304050628\""));
    h.f.wire(0).devices[1].present = false;
    h.command("probe 2301020304050628");
    CHECK(h.has("NoDevice") && h.has("\"target_responded\":0"));
    h.command("status");
    CHECK(h.has("\"rom\":\"2d01020304050657\"") && h.f.drivers[0].getSettings().totalSuccess == health);
    auto calls = h.f.wireCalls();
    for (auto bad : {"probe 2301020304050629", "probe 0 2301020304050628", "page -1",
                     "timeout 0", "timeout 20001", "timeout 1", "stats clear", "stats reset 0"}) {
        h.command(bad); CHECK(h.has("InvalidArgument"));
    }
    h.f.partition = Region{RegionKind::Ordinary, {19, 16}};
    h.command("select 0 2d01020304050657");
    h.command("page 6"); CHECK(h.has("\"page\":[24,1,7]"));
    h.command("page 16"); CHECK(h.has("OutOfRange"));
    h.f.partition.reset();
    h.command("select 0 2d01020304050657");
    h.command("page 127"); CHECK(h.has("\"page\":[120,7,1]"));
    h.command("page 128"); CHECK(h.has("OutOfRange"));
    h.command("timeout"); CHECK(h.has("\"callback_us\":20000"));
    CHECK(calls == h.f.wireCalls());
    h.command("timeout 19999"); CHECK(h.has("\"status\":\"Ok\""));
    h.command("init"); CHECK(h.has("StaleBinding") && calls == h.f.wireCalls());
    h.select();
    h.command("timeout"); CHECK(h.has("\"callback_us\":19999") && h.has("\"deadline_us\":120000000"));
    h.command("read 2 0 1 0 1");
    const auto id = h.seq;
    h.command("timeout 20000"); CHECK(h.has("Busy"));
    h.command("stats reset"); CHECK(h.has("Busy"));
    h.finish(); h.take(id);
    h.command("read 2 0 1 0 1");
    const auto cancelled = h.seq;
    h.jobCommand("cancel", cancelled);
    h.take(cancelled);
    calls = h.f.wireCalls();
    h.command("stats"); CHECK(h.has("\"jobs\":[1,1,2]"));
    h.f.campaign = true;
    h.command("stats reset"); CHECK(h.has("Protected"));
    h.f.campaign = false;
    const auto counters = h.f.stats.values;
    h.command("stats reset"); CHECK(h.has("\"status\":\"Ok\""));
    h.command("stats"); CHECK(h.has("\"jobs\":[0,0,0]") && h.has("\"telemetry\":[0,0,0,0,0,0,0,0]"));
    CHECK(h.f.stats.values == counters && h.f.drivers[0].getSettings().totalSuccess == 2);
    h.command("last"); CHECK(h.has("Cancelled"));
    h.f.observed = false;
    h.command("stats reset"); CHECK(h.has("\"status\":\"Ok\""));
    h.command("stats"); CHECK(h.has("\"telemetry\":null"));
    h.f.observed = true;
    h.command("stats"); CHECK(h.has("\"telemetry\":null"));
    CHECK(calls == h.f.wireCalls());
}

void diagnostics() {
    Harness h;
    h.start();
    h.command("last"); CHECK(h.has("\"status\":\"Protocol\"") && h.has("\"result_sequence\":null"));
    h.command("help maintenance");
    CHECK(h.has("rw_suite") && !h.has("\x1b"));
    h.command("status"); CHECK(h.has("\"health_success_percent\":null"));
    h.command("heap"); CHECK(h.has("\"heap\":null"));
    h.f.heapAvailable = true;
    h.command("heap"); CHECK(h.has("\"heap\":[\"fixture\",1024,900,512]"));
    h.command("xfer_assert 1 0 0 0 0 0 0 0 0"); CHECK(h.has("\"status\":\"Ok\""));
    h.command("xfer_assert 1 1 0 0 0 0 0 0 0"); CHECK(h.has("VerifyMismatch"));
    h.command("xfer_assert 2 0 0 0 0 0 0 0 0"); CHECK(h.has("StaleBinding"));
    h.f.stats.saturated = true;
    h.command("xfer_assert 1 0 0 0 0 0 0 0 0"); CHECK(h.has("\"telemetry\":null"));
    h.f.stats.saturated = false;
    h.f.campaign = true;
    h.command("xfer_reset"); CHECK(h.has("Protected"));
    h.f.campaign = false;
    h.command("xfer_reset"); CHECK(h.has("\"status\":\"Ok\""));
    h.f.time.advance(1000);
    h.command("xfer_assert 1 0 0 0 0 0 0 0 0"); CHECK(h.has("\"status\":\"Ok\""));
    ++h.f.stats.epoch;
    h.command("xfer_assert 2 0 0 0 0 0 0 0 0"); CHECK(h.has("\"status\":\"Protocol\""));
    h.command("xfer_reset"); CHECK(h.has("\"status\":\"Ok\""));
    h.f.console.receiveLoss();
    h.input("1 1 90 discover 0\n");
    h.command("console"); CHECK(h.has("\"console\":[1,") && h.f.console.stats().overflow == 1);
    h.f.console.setRxObservable(false);
    h.command("console"); CHECK(h.has(",null,"));
    CHECK(!h.f.wireCalls());
    h.command("discover 0");
    CHECK(h.has("2d01020304050657") && h.has("2301020304050628") && h.has("\"complete\":1"));
    h.select();
    auto calls = h.f.wireCalls();
    // The owner resolves port 1, but the ROM is absent there. Do not mix
    // its route with the selected ROM or discard the previous selection.
    for (auto line : {"select 1 2301020304050776", "target 1 2301020304050776"}) {
        h.command(line);
        CHECK(h.has("InvalidArgument") && h.has("\"port\":0,\"backend\":0") &&
              h.has("\"connection\":0,\"configuration\":0,\"master\":0,\"epoch\":0,\"profile\":0,\"rom\":null"));
        h.command("status");
        CHECK(h.has("\"port\":0,\"backend\":1") && h.has("\"rom\":\"2d01020304050657\"") &&
              h.f.wireCalls() == calls);
    }
    h.command("status"); CHECK(h.has("\"geometry\":[128,32,8]") && h.has("\"health_success_percent\":100"));
    h.command("diag");
    CHECK(h.has("\"rom_crc_valid\":1") && h.has("\"family\":45") && h.has("\"serial\":\"010203040506\"") &&
          h.has("\"console\":[1,") && h.has("\"telemetry\":[") && h.has("\"health_success\":1") &&
          h.has("\"startup_us\":2000") && h.f.wireCalls() == calls);
    h.command("lock 2 0 1 on"); CHECK(h.has("InvalidArgument") && h.f.wireCalls() == calls);
    h.command("crc 5 0 1 0 8"); CHECK(h.has("UnsupportedProfile") && h.f.wireCalls() == calls);
    h.command("crc 2 1 1 0 8"); CHECK(h.has("UnsupportedProfile") && h.f.wireCalls() == calls);
    h.command("protection 2 0 1"); CHECK(h.has("\"protection\":[2,2,2,2]"));
    h.command("lock 2 0 1"); CHECK(h.has("\"copy_locked\":0") && h.has("\"acquisitions\":2"));
    h.command("crc 2 0 1 0 128"); CHECK(h.has("\"crc32\":\"24650d57\""));
    h.command("selftest 2 0 1");
    const auto id = h.seq;
    h.finish();
    CHECK(h.has("\"crc32\":\"24650d57\"") && h.has("\"bytes\":128") && h.has("\"acquisitions\":32") &&
          h.has("\"health_success_percent\":100") && h.has("\"health_failures\":0"));
    h.take(id);
    h.command("read 2 0 1 7 2"); const auto read = h.seq;
    h.finish(); CHECK(h.has("\"data\":\"0708\"") && h.has("\"steps\":2"));
    h.take(read);
    h.command("verify 2 0 1 7 2 07ff"); const auto verify = h.seq;
    h.finish(); CHECK(h.has("VerifyMismatch") && h.has("\"mismatch\":[8,255,8]"));
    h.take(verify);
    h.command("text 2 0 1 0 2"); const auto raw = h.seq;
    h.finish(); CHECK(h.has("\\u0000\\u0001"));
    h.take(raw);
    h.command("find 2 0 1 7 4 090a"); const auto find = h.seq;
    h.finish(); CHECK(h.has("\"match\":9"));
    h.take(find);
    constexpr std::string_view printable = "ABCDEF";
    std::copy(printable.begin(), printable.end(), h.f.row.bytes.begin() + 7);
    h.command("strings 2 0 1 6 8"); const auto strings = h.seq;
    h.finish(); CHECK(h.has("\"strings\":[[7,6]]"));
    h.take(strings);
    h.select(true, 1);
    calls = h.f.wireCalls();
    h.command("help lock"); CHECK(h.has("\"lock\",\"lock_info security-locked\",3,3,2,\"target\",0"));
    h.command("lock 4 0 1"); CHECK(h.has("UnsupportedProfile") && calls == h.f.wireCalls());
    h.command("selftest 4 0 1"); const auto page = h.seq;
    h.finish(); CHECK(h.has("\"crc32\":\"1c613576\"") && h.has("\"port\":1"));
    h.take(page);
    h.f.wire(0).devices[0].present = false;
    ++h.f.wire(0).owner.connection;
    h.command("discover 0");
    CHECK(h.has("2301020304050628") && !h.has("2d01020304050657"));
    h.select(true, 0);
    h.command("crc 4 0 1 0 512");
    CHECK(h.has("\"crc32\":\"1c613576\"") && h.has("\"connection\":2"));
    CHECK(!h.f.script.stages && !h.f.script.copies && !h.f.pages[0].copies && !h.f.pages[1].copies);
}

void ds2430aObservation() {
#if ONEWIRE_EEPROM_PROFILE_DS2430A
    Harness h(ProfileId::Ds2430a);
    h.start();
    h.command("select 1 140102030405068f");
    CHECK(h.has("\"profile\":10") && h.has("\"status\":\"Ok\""));
    h.command("init");
    CHECK(h.has("\"status\":\"Ok\""));
    const auto before = h.f.wireCalls();
    h.command("help lock");
    CHECK(h.has("\"lock\",\"lock_info security-locked\",3,3,2,\"target\",1"));
    h.command("help protection");
    CHECK(h.has("\"protection\",\"protect_info\",3,3,2,\"target\",0"));
    h.command("help update");
    CHECK(h.has("\"target ticket connection config master\",0"));
    for (auto line : {"lock 25 0 1", "read 25 0 1 0 1", "lock 10 1 1", "lock 10 0 2",
                      "protection 10 0 1", "write 10 0 1 19 1 1 1"}) {
        h.command(line);
        CHECK(h.has("\"status\":\"UnsupportedProfile\""));
    }
    h.command("lock 10 0 1 1");
    CHECK(h.has("InvalidArgument"));
    h.command("read 10 0 1 31 2");
    CHECK(h.has("OutOfRange"));
    h.f.live = false;
    for (auto line : {"security-locked 10 0 1", "read 10 0 1 0 1"}) {
        h.command(line);
        CHECK(h.has("\"status\":\"Protected\""));
    }
    CHECK(h.f.wireCalls() == before);
    h.f.live = true;
    auto& chip = h.f.ds2430a;
    h.command("lock_info 10 0 1");
    CHECK(chip.saw({0x66, 0x66}) && h.has("\"application_locked\":0") && !h.has("copy_locked"));
    chip.status = 0xfc;
    h.command("lock 10 0 1");
    CHECK(h.has("\"application_locked\":1") && h.has("\"tx\":26,\"rx\":2") && h.has("\"acquisitions\":2"));
    chip.status = 0xfe;
    h.command("lock 10 0 1");
    CHECK(h.has("\"status\":\"Protocol\"") && h.has("\"application_locked\":null") &&
          h.has("\"tx\":13,\"rx\":1") && h.has("\"failed\":[0,1]") && h.has("\"bytes\":0,\"acquisitions\":1"));
    chip.status = 0xff;
    CHECK(!h.f.drivers[2].isInitialized() && !h.f.retained(1));
    h.command("init");
    CHECK(h.has("\"status\":\"Ok\""));
    h.command("read 10 0 1 31 1");
    const auto read = h.seq;
    h.finish();
    CHECK(h.has("\"data\":\"1f\"") && h.has("\"tx\":26,\"rx\":64") && h.has("\"exposed\":[0,32]"));
    h.take(read);
    CHECK(chip.saw({0x66, 0x66, 0x66, 0x66, 0x66, 0xf0, 0xf0}) && !chip.locks && !chip.copies);
    const auto calls = h.f.wireCalls();
    h.f.secondOperations = 3;
    h.command("lock 10 0 1");
    CHECK(h.has("StaleBinding"));
    h.command("select 1 140102030405068f");
    h.command("help lock");
    CHECK(h.has("\"lock\",\"lock_info security-locked\",3,3,2,\"target\",0"));
    h.command("lock 10 0 1");
    CHECK(h.has("UnsupportedProfile") && h.f.wireCalls() == calls);
    h.f.secondOperations = 2051;
    h.command("select 1 140102030405068f");
    h.f.second.faults[0] = {h.f.second.trace.total + 72, Fault::Fail}; // First closing search.
    h.command("lock 10 0 1");
    CHECK(h.has("\"status\":\"Transport\"") && h.has("\"application_locked\":null") &&
          h.has("\"rx\":1") && h.has("\"bytes\":0,\"acquisitions\":0"));
    h.command("init");
    CHECK(h.has("\"status\":\"Ok\""));
    const auto prior = h.f.second.trace.total;
    h.f.second.faults[0] = {prior + 274, Fault::BackendFull}; // Unlock after both reads.
    h.command("lock 10 0 1");
    CHECK(h.f.second.trace.total == prior + 276);
    CHECK(h.has("\"cleanup\":[\"BufferTooSmall\",-17]") && h.has("\"application_locked\":null") &&
          h.has("\"tx\":26,\"rx\":2") && h.has("\"bytes\":0,\"acquisitions\":2"));
#else
    Harness h;
    h.start();
    h.command("select 1 140102030405068f");
    CHECK(h.has("InvalidArgument") && !h.f.wireCalls());
#endif
}

void gxe00Observation() {
#if ONEWIRE_EEPROM_PROFILE_GXE00
    for (unsigned fault = 0; fault < 3; ++fault) {
        Harness h(ProfileId::Gxe00);
        h.start();
        h.command("select 1 140102030405068f");
        CHECK(h.has("\"profile\":25") && h.has("\"status\":\"Ok\""));
        h.command("timeout 19999");
        CHECK(h.has("\"status\":\"Ok\""));
        h.command("select 1 140102030405068f");
        h.command("init");
        CHECK(h.has("\"status\":\"Ok\""));
        const auto before = h.f.wireCalls();
        h.command("help lock");
        CHECK(h.has("\"lock\",\"lock_info security-locked\",3,3,2,\"target\",0"));
        for (auto line : {"lock 10 0 1", "read 10 0 1 0 1", "lock_info 25 0 1", "security-locked 25 0 1",
                          "read 25 1 1 0 1", "read 25 0 2 0 1", "protection 25 0 1", "write 25 0 1 19 1 1 1"}) {
            h.command(line);
            CHECK(h.has("\"status\":\"UnsupportedProfile\""));
        }
        h.command("read 25 0 1 31 2");
        CHECK(h.has("OutOfRange"));
        h.f.live = false;
        h.command("read 25 0 1 0 1");
        CHECK(h.has("\"status\":\"Protected\"") && h.f.wireCalls() == before);
        h.f.live = true;
        auto& page = h.f.gxe00;
        page.corrupt = fault == 1;
        page.replace = fault == 2;
        h.command("read 25 0 1 31 1");
        const auto read = h.seq;
        h.finish();
        CHECK(page.header == 0xf0 && !h.f.retained(1) && !h.f.second.powered());
        if (fault) {
            CHECK(h.has(page.replace ? "\"status\":\"StaleBinding\"" : "\"status\":\"ConflictingReads\""));
            CHECK(h.has(page.replace ? "\"tx\":12,\"rx\":32" : "\"tx\":26,\"rx\":64"));
            CHECK(h.has(page.replace ? "\"bytes\":0,\"acquisitions\":0" : "\"bytes\":0,\"acquisitions\":2"));
            CHECK(h.has("\"raw_bytes\":0,\"corroborated_bytes\":0") && h.has("\"data\":null") &&
                  h.has("\"crc32\":null"));
            CHECK(page.frames == (page.replace ? 1u : 2u));
        } else {
            CHECK(page.frames == 2 && page.received == 256);
            CHECK(h.has("\"data\":\"bf\"") && h.has("\"tx\":26,\"rx\":64") &&
                  h.has("\"exposed\":[0,32]") && h.has("\"acquisitions\":2"));
            h.take(read);
        }
    }
#endif
}

void controlFailures(Harness& h, const char* query, const char* lock, bool blocks) {
    const auto nullLocks = blocks ? "\"block_locked\":null,\"register_locked\":null" : "\"copy_locked\":null";
    auto& bridge = h.f.second;
    bridge.faults[0] = {bridge.trace.total + 72, Fault::Fail}; // First closing search.
    h.command(query);
    CHECK(h.has("\"status\":\"Transport\"") && h.has(nullLocks) && !h.has("\"protection\":[") &&
          h.has(blocks ? "\"rx\":32" : "\"rx\":8") && h.has("\"bytes\":0,\"acquisitions\":0"));
    h.command("init");
    CHECK(h.has("\"status\":\"Ok\""));
    // Flip a control byte in just the second acquisition.
    const auto compare = bridge.trace.total;
    bridge.faults[0] = {compare + 2 + 136 + 69, Fault::Flip, 4};
    h.command(lock);
    CHECK(bridge.trace.total == compare + 275);
    CHECK(h.has("ConflictingReads") && h.has(nullLocks) && !h.has("\"protection\":[") &&
          h.has("\"bytes\":0,\"acquisitions\":2"));
    h.command("init");
    CHECK(h.has("\"status\":\"Ok\""));
    const auto unlock = bridge.trace.total;
    bridge.faults[0] = {unlock + 274, Fault::BackendFull};
    h.command(query);
    CHECK(bridge.trace.total == unlock + 276);
    // Both corroborated reads finished before failed cleanup. Withhold all decoded fields.
    CHECK(h.has("\"status\":\"BufferTooSmall\"") && h.has("\"cleanup\":[\"BufferTooSmall\",-17]") &&
          h.has(nullLocks) && !h.has("\"protection\":[") && h.has("\"data\":null") &&
          h.has(blocks ? "\"bytes\":32,\"acquisitions\":2,\"raw_bytes\":0,\"corroborated_bytes\":32" :
                         "\"bytes\":8,\"acquisitions\":2,\"raw_bytes\":0,\"corroborated_bytes\":8"));
    CHECK(!h.f.retained(1) && !bridge.powered());
}

void family43Observation(ProfileId part) {
    if (!resolveProfile({part, 1}, {0x43, 1, 2, 3, 4, 5, 6, 0})) return;
    const bool original = part == ProfileId::Ds28ec20;
    Harness h(part);
    h.start();
    const auto select = "select 1 4301020304050600";
    h.command(select);
    h.command("set 120000000 31 3");
    CHECK(h.has("\"status\":\"Ok\""));
    h.command(select);
    h.command("init");
    CHECK(h.has("\"status\":\"Ok\""));
    const auto query = original ? "protection 11 0 1" : "protection 12 0 1";
    const auto lock = original ? "lock 11 0 1" : "lock 12 0 1";
    const auto read = original ? "read 11 0 1 2047 2" : "read 12 0 1 2047 2";
    const auto before = h.f.wireCalls();
    h.command(query);
    CHECK(h.has("InvalidArgument") && h.f.wireCalls() == before);
    h.command("set 120000000 512 3");
    h.command(select);
    h.command("init");
    CHECK(h.has("\"status\":\"Ok\""));
    const auto config = h.f.drivers[2].getSettings().config;
    CHECK(config.identity.profile == part && config.identity.provenance == (original ? 103u : 104u));
    const auto calls = h.f.wireCalls();
    h.command(original ? "read 12 0 1 0 1" : "read 11 0 1 0 1");
    CHECK(h.has("UnsupportedProfile"));
    h.command("read 17 0 1 0 1"); // Same family and geometry as TMF0020.
    CHECK(h.has("UnsupportedProfile"));
    h.command(original ? "read 11 0 1 2559 2" : "read 12 0 1 2559 2");
    CHECK(h.has("OutOfRange"));
    h.command(original ? "read 11 0 1 1024 513" : "read 12 0 1 1024 513");
    CHECK(h.has("InvalidArgument"));
    h.command(original ? "selftest 11 0 1" : "selftest 12 0 1");
    CHECK(h.has("UnsupportedProfile"));
    h.command(original ? "stress 11 0 1 0 1 1 100" : "stress 12 0 1 0 1 1 100");
    CHECK(h.has("UnsupportedProfile"));
    h.f.observationGrant = Region{RegionKind::Control, {2560, 31}};
    h.command(query);
    CHECK(h.has("Protected") && !h.has("\"protection\":["));
    h.f.observationGrant = Region{RegionKind::Ordinary, {2016, 63}};
    h.command(read);
    CHECK(h.has("Protected") && h.has("\"data\":null"));
    h.f.observationGrant.reset();
    h.f.live = false;
    for (auto line : {query, lock, read}) {
        h.command(line);
        CHECK(h.has("Protected") && !h.has("block_locked"));
    }
    h.f.live = true;
    CHECK(h.f.wireCalls() == calls);
    h.command(read);
    h.finish();
    CHECK(h.has(original ? "\"data\":\"3151\"" : "\"data\":\"0262\"") &&
          h.has("\"tx\":28,\"rx\":68") && h.has("\"exposed\":[2016,64]") &&
          h.has("\"bytes\":2,\"acquisitions\":2,\"raw_bytes\":0,\"corroborated_bytes\":0") &&
          h.has("\"page_crc_bytes\":2"));
    h.take(h.seq);
    auto& chip = h.f.ec;
    CHECK(chip.pages == 2 && !chip.raw);
    chip.badCrc = 4;
    h.command(read);
    h.finish();
    CHECK(h.has("\"status\":\"Crc\"") && h.has("\"bytes\":1,\"acquisitions\":1") &&
          h.has("\"page_crc_bytes\":1") && h.has("\"failed\":[2048,1]") &&
          h.has("\"data\":null") && h.has("\"crc32\":null") && !h.f.retained(1));
    h.take(h.seq);
    h.command("init");
    h.command(original ? "crc 11 0 1 2559 1" : "crc 12 0 1 2559 1");
    CHECK(h.has("\"status\":\"Ok\"") && h.has("\"page_crc_bytes\":1") &&
          h.has("\"exposed\":[2528,32]") && !h.has("\"crc32\":null"));
    for (auto line : {query, lock}) {
        h.command(line);
        CHECK(h.has(original ? "\"block_locked\":1,\"register_locked\":0,\"protection\":[3,2,2,2,2,2,2,2,2,4]" :
                               "\"block_locked\":0,\"register_locked\":1,\"protection\":[4,2,2,2,2,2,2,2,2,3]"));
        CHECK(!h.has("copy_locked") && !h.has("page_crc_bytes") && h.has("\"data\":null") &&
              h.has("\"exposed\":[2560,32]") && h.has("\"tx\":28,\"rx\":64"));
    }
    CHECK(chip.pages == 5 && chip.raw == 4 && !chip.stages && !chip.attempts);
    controlFailures(h, query, lock, true);
}

void family2dObservation(ProfileId part) {
    const bool original = part == ConsoleProfile;
    const bool gx = part == ProfileId::Gx2431;
    Harness h(original ? ProfileId::Ds24b33 : part);
    h.start();
    h.select(false, original ? 0u : 1u);
    const auto before = h.f.wireCalls();
    for (auto sibling : {1u, 2u, 3u, 5u, 8u, 24u}) {
        if (sibling == unsigned(part)) continue;
        for (auto format : {"read %u 0 1 31 2", "lock %u 0 1", "protection %u 0 1"}) {
            Record line{};
            line.add(format, sibling);
            h.command({line.data.data(), line.size});
            CHECK(h.has("\"status\":\"UnsupportedProfile\"") && h.has("\"data\":null") && !h.has("copy_locked"));
        }
    }
    CHECK(h.f.wireCalls() == before);
    if (original) return;
    const auto base = h.f.drivers[0].getSettings().config;
    const auto config = h.f.drivers[2].getSettings().config;
    CHECK(base.rom == config.rom && base.identity.profile == ConsoleProfile);
    CHECK(config.identity.profile == part && config.identity.provenance == (gx ? 102u : 101u));
    CHECK(config.identity.provenance != base.identity.provenance);
    const auto lock = gx ? "lock 24 0 1" : "lock 8 0 1";
    const auto query = gx ? "protection 24 0 1" : "protection 8 0 1";
    const auto read = gx ? "read 24 0 1 31 2" : "read 8 0 1 31 2";
    h.command(gx ? "read 24 0 1 127 2" : "read 8 0 1 127 2");
    CHECK(h.has("OutOfRange"));
    h.f.live = false;
    for (auto request : {lock, query, read}) {
        h.command(request);
        CHECK(h.has("Protected") && !h.has("copy_locked"));
    }
    h.f.live = true;
    h.f.secondOperations = 3;
    h.command(lock);
    CHECK(h.has("StaleBinding"));
    h.command("select 1 2d01020304050657");
    h.command(query);
    CHECK(h.has("UnsupportedProfile") && h.f.wireCalls() == before);
    h.f.secondOperations = 7;
    h.command("select 1 2d01020304050657");
    h.command("timeout 19999");
    CHECK(h.has("\"status\":\"Ok\""));
    h.select(false, 1);
    CHECK(h.f.drivers[2].getSettings().config.identity.provenance == config.identity.provenance);
    h.command(read);
    const auto job = h.seq;
    h.finish();
    CHECK(h.has(gx ? "\"data\":\"457a\"" : "\"data\":\"ba85\"") && h.has("\"exposed\":[24,16]") &&
          h.has("\"tx\":56,\"rx\":32") && h.has("\"bytes\":2,\"acquisitions\":4"));
    h.take(job);
    for (auto request : {lock, query}) {
        h.command(request);
        CHECK(h.has(gx ? "\"copy_locked\":0,\"protection\":[2,3,4,2]" :
                         "\"copy_locked\":1,\"protection\":[4,2,2,3]"));
        CHECK(h.has("\"data\":null") && h.has("\"exposed\":[128,8]") && !h.has("application_locked") &&
              h.has("\"tx\":28,\"rx\":16") && h.has("\"bytes\":8,\"acquisitions\":2"));
    }
    CHECK(h.f.optionalImage.frames == 8 && !h.f.row.frames);
    controlFailures(h, query, lock, false);
}

void family23Observation(ProfileId part) {
    Harness h(part);
    const bool legacy = part == ProfileId::Ds2433;
    const bool original = part == ProfileId::Ds24b33;
    h.start();
    h.select(true, 1);
    auto& image = h.f.pages[1];
    const auto before = h.f.wireCalls();
    for (auto sibling : {ProfileId::Ds24b33, ProfileId::Ds24b33A, ProfileId::Ds2433}) {
        if (sibling == part) continue;
        Record line{};
        line.add("read %u 0 1 255 2", unsigned(sibling));
        h.command({line.data.data(), line.size});
        CHECK(h.has("\"status\":\"UnsupportedProfile\"") && h.has("\"data\":null"));
    }
    CHECK(h.f.wireCalls() == before && !image.frames);
    if (original) return;
    const auto baseline = h.f.drivers[1].getSettings().config;
    const auto selected = h.f.drivers[2].getSettings().config;
    CHECK(baseline.rom == selected.rom && baseline.identity.profile == ProfileId::Ds24b33);
    CHECK(selected.identity.profile == part && selected.identity.provenance != baseline.identity.provenance);
    h.command("timeout 19999");
    CHECK(h.has("\"status\":\"Ok\""));
    h.select(true, 1);
    CHECK(h.f.drivers[2].getSettings().config.identity.provenance == selected.identity.provenance);
    const auto calls = h.f.wireCalls();
    h.command(legacy ? "read 9 0 1 511 2" : "read 6 0 1 511 2");
    CHECK(h.has("OutOfRange"));
    h.command(legacy ? "write 9 0 1 19 1 1 1" : "write 6 0 1 19 1 1 1");
    CHECK(h.has("UnsupportedProfile"));
    const auto request = legacy ? "read 9 0 1 255 2" : "read 6 0 1 255 2";
    h.f.live = false;
    h.command(request);
    CHECK(h.has("Protected") && h.f.wireCalls() == calls);
    h.f.live = true;
    image.scratchpad.fill(0x77);
    image.scratchStatus = 0x9f;
    h.command(request);
    const auto read = h.seq;
    h.finish();
    CHECK(h.has("\"data\":\"1909\"") && h.has("\"tx\":56,\"rx\":128") &&
          h.has("\"exposed\":[224,64]") && h.has("\"bytes\":2,\"acquisitions\":4"));
    CHECK(image.frames == 4 && image.target == 256 && image.scratchStatus == 0x9f);
    CHECK(image.scratchpad[0] == (legacy ? 0x77 : 8));
    h.take(read);
    h.command(legacy ? "read 9 0 1 511 1" : "read 6 0 1 511 1");
    h.finish();
    CHECK(h.has("\"data\":\"11\"") && h.has("\"tx\":28,\"rx\":64") && h.has("\"exposed\":[480,32]"));
    CHECK(image.frames == 6 && image.target == 480 && !image.stages && !image.copyCommands);
    CHECK(!h.f.retained(1) && !h.f.second.powered());
}

void disabledMode() {
    Harness h;
    h.f.speed = WireSpeed::Overdrive;
    h.start();
    h.command("select 0 2d01020304050657");
    h.command("help read");
    CHECK(h.has("\"read\",\"dump\",5,5,2,\"target offset length\",0"));
    for (const auto* command : {"discover 0", "probe", "init", "recover", "read 2 1 1 0 1"}) {
        h.command(command);
        CHECK(h.has("UnsupportedProfile"));
    }
    CHECK(!h.f.wireCalls());
}

void pacing() {
    Harness h;
    h.start(); h.select();
    h.command("watch 2 0 1 0 1 3 4000"); const auto watch = h.seq;
    h.finish();
    CHECK(h.has("\"rounds\":3") && h.has("\"acquisitions\":6"));
    h.take(watch);
    h.command("watch 2 0 1 0 1 2 300000"); const auto delayed = h.seq;
    h.f.time.advance(500000); // A late first poll must not compress the next interval.
    h.poll();
    CHECK(h.f.console.job().result().steps == 1);
    h.poll();
    CHECK(h.f.console.job().result().steps == 1);
    h.f.time.advance(300000);
    h.finish(); CHECK(h.has("\"rounds\":2"));
    h.take(delayed);
    h.command("stress 2 0 1 7 2 2 100"); const auto stress = h.seq;
    h.finish(); CHECK(h.has("\"rounds\":2") && h.has("\"acquisitions\":8"));
    h.take(stress);
    h.command("job auto 0");
    h.command("selftest 2 0 1"); const auto paused = h.seq;
    auto count = h.f.wireCalls();
    h.poll(); CHECK(h.f.wireCalls() == count);
    h.jobCommand("step", paused + 1); CHECK(h.f.wireCalls() == count);
    h.jobCommand("step", paused); CHECK(h.f.console.job().result().steps == 1);
    h.f.time.advance(120000000);
    h.poll(); CHECK(h.has("Timeout") && h.has("\"crc32\":null"));
    count = h.f.wireCalls();
    h.command("read 2 0 1 0 1"); CHECK(h.has("Busy"));
    h.jobCommand("take", paused + 1); CHECK(h.has("StaleBinding"));
    CHECK(h.f.console.job().result().steps == 1 && h.f.wireCalls() == count);
    h.command("status"); CHECK(h.has("\"progress\":1"));
    h.command("last"); CHECK(h.has("Timeout") && h.has("\"steps\":1"));
    h.take(paused);
    h.jobCommand("take", paused); CHECK(h.has("StaleBinding"));
    h.command("watch 2 0 1 0 1 2 100"); const auto cancel = h.seq;
    h.jobCommand("cancel", cancel); CHECK(h.has("Cancelled"));
    h.take(cancel);
    h.command("watch 2 0 1 0 1 2 100");
    h.f.live = false;
    h.poll(); CHECK(h.has("Protected") && h.f.console.job().state() == Job::State::Terminal);
    h.f.console.reconnect(2, h.f.time.caller);
    h.text.clear();
    h.input("1 1 600 probe\n"); h.drain(); CHECK(h.has("StaleBinding"));
    h.command("version", 0); CHECK(h.has("\"session\":2"));
    h.command("last", 2); CHECK(h.has("\"result_sequence\":null") && !h.has("\"status\":\"Ok\""));
    CHECK(!h.f.script.copies && !h.f.pages[0].copies && !h.f.pages[1].copies);
}

void stopBeforeDispatch() {
    for (bool exhaust : {false, true}) {
        for (unsigned pressure : {0u, 1u, 2u}) {
            Harness h;
            h.start(); h.select();
            CHECK(h.f.prepareDemo(CommandId::Update, 4));
            h.editCommand("write");
            auto& console = h.f.console;
            CHECK(console.job().state() == Job::State::Active);
            if (pressure) {
                h.input("1 1 5 help\n1 1 6 help\n");
                CHECK(console.stats().queued > 6144);
                if (pressure == 2) CHECK(console.enqueue(blocked.data(), 12288 - console.stats().queued));
            }
            h.input(exhaust ? "1 1 18446744073709551615 status\n" : "1 1 7 job cancel 4\n");
            console.poll(h.f.time.caller);
            CHECK(!h.f.script.copies && !h.f.script.stages && !console.job().result().steps);
            CHECK(console.job().state() == Job::State::Terminal &&
                  console.job().result().status().is(Err::Cancelled));
            h.drain();
            if (pressure == 2) h.text.clear();
            h.poll();
            CHECK(h.has(exhaust ? "\"sequence\":18446744073709551615" : "\"sequence\":7"));
            CHECK(h.has("\"sequence\":4") && h.has("\"status\":\"Cancelled\""));
            CHECK(!console.stats().lost && !h.f.script.copies);
            h.text.clear();
            h.poll();
            CHECK(h.text.empty());
            h.seq = 7;
            if (!exhaust) h.take(4);
            else {
                h.command("status");
                CHECK(h.has("StaleBinding"));
            }
        }
    }
}

void blockedControls() {
    Harness h;
    h.start(); h.select();
    CHECK(h.f.prepareDemo(CommandId::Update, 4));
    h.editCommand("write");
    auto& console = h.f.console;
    CHECK(console.enqueue(blocked.data(), blocked.size()));
    h.input("1 1 5 job auto 0\n1 1 6 job step 4\n1 1 7 job auto 1\n");
    h.input("1 2 8 job cancel 4\n1 1 9 job cancel 5\n");
    h.poll();
    h.poll();
    CHECK(console.job().state() == Job::State::Active && !h.f.script.copies);
    CHECK(h.has("\"sequence\":5"));
    h.text.clear();
    CHECK(console.enqueue(blocked.data(), blocked.size()));
    h.input("1 1 10 job cancel 4\n1 1 11 job take 4\n");
    h.poll();
    h.poll();
    CHECK(h.has("Cancelled") && !h.f.script.copies);
    h.seq = 11;
    h.take(4);
}

void pausedAuthority() {
    Harness h;
    h.start(); h.select(); h.command("job auto 0");
    CHECK(h.f.prepareDemo(CommandId::Update, h.seq + 1));
    h.editCommand("write");
    const auto id = h.seq;
    h.f.speed = WireSpeed::Overdrive;
    h.jobCommand("step", id);
    CHECK(h.has("StaleBinding") && h.f.console.job().state() == Job::State::Terminal &&
          !h.f.script.stages && !h.f.script.copies);
    h.take(id);
    h.f.speed = WireSpeed::Standard;
    h.command("watch 2 0 1 0 1 2 100");
    h.input("1 1 18446744073709551615 status\n");
    h.drain();
    CHECK(!h.f.first.powered() && h.f.console.job().state() != Job::State::Active);
    h.f.console.reconnect(2, h.f.time.caller);
    h.command("version", 0); CHECK(h.has("\"session\":2"));
    h.command("read 2 0 1 0 1", 2); CHECK(h.has("StaleBinding"));
}

void reconfiguredPort() {
    Harness h;
    h.start(); h.select();
    CHECK(h.f.prepareDemo(CommandId::Update, h.seq + 4));
    h.command("set 120000000 512 1");
    h.select();
    const auto traffic = h.f.wireCalls();
    // Echoing the new generations cannot renew the old ticket.
    h.command("write 2 0 1 19 2 2 1");
    CHECK(h.has("Protected") && h.f.wireCalls() == traffic && !h.f.script.stages);
    h.command("settings");
    CHECK(h.has("\"offline_threshold\":1"));
    h.select(true, 1);
    const auto before = h.f.wireCalls();
    for (auto name : {"status", "settings", "diag"}) {
        h.command(name);
        CHECK(h.has("\"offline_threshold\":3") && h.has("\"staged_offline_threshold\":1"));
        CHECK(h.f.wireCalls() == before);
    }
}

void staleReconfiguration() {
    for (auto request : {"timeout 19999", "set 120000000 512 1"}) {
        Harness h;
        h.start(); h.select();
        auto& f = h.f;
        const auto calls = f.wireCalls();
        const auto epoch = f.buses[0].binding().epoch;
        const auto connection = f.wire(0).owner.connection;
        // Replaced after the console accepted its captured selection.
        f.replaceOnConfigure = true;
        h.command(request);
        CHECK(h.has("\"status\":\"StaleBinding\"") && f.wire(0).owner.connection == connection + 1);
        CHECK(f.ports[0].callbackUs == ConsoleFake::callbackMaxUs && f.buses[0].binding().epoch == epoch);
        CHECK(f.drivers[0].isInitialized() && f.drivers[1].isBound() && f.wireCalls() == calls);
        CHECK(f.drivers[0].getSettings().config.offlineThreshold == 3);
        f.replaceOnConfigure = false;
        h.command(request);
        CHECK(h.has("StaleBinding") || h.has("InvalidArgument"));
        h.command("select 0 2d01020304050657");
        h.command(request);
        CHECK(h.has("\"status\":\"Ok\"") && f.buses[0].binding().epoch != epoch);
    }
}

void deniedAliases() {
    Harness h;
    h.start(); h.select();
    auto calls = h.f.wireCalls();
    std::size_t count{};
    const auto* entries = catalogue(count);
    for (std::size_t i = 0; i < count; ++i) {
        const auto& c = entries[i];
        const auto checkName = [&](std::string_view name) {
            CHECK(findCommand(name) == &c);
            if (c.risk != Risk::Maintenance) return;
            h.editCommand(name);
            CHECK(h.has("Protected") && h.f.wireCalls() == calls);
            h.editCommand(name, true);
            CHECK(h.has("InvalidArgument") && h.f.wireCalls() == calls);
        };
        checkName(c.name);
        Arguments aliases{};
        if (tokenize(c.alias, aliases)) {
            for (std::size_t n = 0; n < aliases.count; ++n) checkName(aliases.values[n]);
        }
    }
    Record duplicate{};
    duplicate.add("1 1 %llu write 2 0 1 19 1 1 1\n", static_cast<unsigned long long>(h.seq));
    h.input({duplicate.data.data(), duplicate.size}); h.drain();
    CHECK(h.has("StaleBinding") && h.f.wireCalls() == calls);
}

void maintenance(bool lost, bool restoreDrift = true) {
    Harness h;
    h.start(); h.select(); h.command("job auto 0");
    // In one drift case the requested byte alone is already equal.
    if (!lost && restoreDrift) h.f.desired[1] = h.f.backup[8];
    h.f.privateSteps[0] = {{0, 1}, UnitAction::Edit, {h.f.desired.data(), 1}, {h.f.backup.data(), 8}};
    h.f.privateSteps[1] = {{8, 1}, UnitAction::Edit, {h.f.desired.data() + 1, 1}, {h.f.backup.data() + 8, 8}};
    h.f.privateCount = 2;
    h.f.authorize(CommandId::TransferDemo, h.seq + 1);
    h.command("xfer_demo 2 0 1 19 1 1 1");
    const auto id = h.seq;
    CHECK(h.f.console.job().id() == id);
    h.f.first.executor = &h.f;
    h.f.first.duringHold = lost ? loseCompletion : nullptr;
    h.jobCommand("step", id);
    CHECK(h.f.script.copies == 1 && !h.f.first.powered());
    if (!lost) {
        h.f.row.bytes[9] ^= 0x80; // Same ROM and generations, both fresh reads agree on drift.
        h.jobCommand("step", id);
        CHECK(h.has("StalePreimage") && h.has("\"requested\":[0,9]") && h.has("\"exposed\":[0,16]"));
    } else {
        CHECK(h.has("Transport") && h.has("\"possible\":1") && h.f.console.stats().lost != 0);
    }
    const auto& result = h.f.console.job().result();
    CHECK(result.steps == (lost ? 1u : 2u) && result.skipped == 0 && h.f.script.stages == 1 &&
          h.f.script.copies == 1 && h.f.backup[9] == 9);
    const auto calls = h.f.wireCalls();
    h.jobCommand("step", id); CHECK(h.f.wireCalls() == calls);
    h.take(id);
    if (lost) {
        h.editCommand("fill"); CHECK(h.has("Protected"));
        h.editCommand("write"); CHECK(h.has("Protected"));
        h.editCommand("restore"); CHECK(h.has("Protected"));
        CHECK(h.f.wireCalls() == calls && h.f.script.copies == 1);
        return;
    }
    std::copy_n(h.f.row.bytes.begin(), 8, h.f.latest.begin());
    h.f.privateSteps[0] = {{0, 1}, UnitAction::Restore, {h.f.backup.data(), 1}, {h.f.latest.data(), 8}};
    h.f.privateCount = 1;
    h.f.authorize(CommandId::Restore, h.seq + 1);
    h.command("restore 2 0 1 19 1 1 1");
    const auto restoration = h.seq;
    if (restoreDrift) h.f.row.bytes[1] ^= 0x80;
    h.jobCommand("step", restoration);
    if (restoreDrift) {
        CHECK(h.has("StalePreimage") && h.has("\"restore_status\":[\"StalePreimage\"") &&
              h.f.script.copies == 1 && h.f.script.stages == 1);
    } else {
        CHECK(h.has("\"restore_status\":[\"Ok\"") && h.f.script.copies == 2 && h.f.script.stages == 2);
        CHECK(std::equal(h.f.row.bytes.begin(), h.f.row.bytes.begin() + 8, h.f.backup.begin()));
        CHECK(h.f.row.bytes[9] == (h.f.backup[9] ^ 0x80));
    }
    CHECK(h.f.backup[1] == 1);
}

void approvedDemos() {
    for (const auto name : {"update", "fill", "scratch", "typed_demo", "rw_suite",
                            "xfer_demo", "stress_mix", "randbench"}) {
        Harness h;
        h.start(); h.select();
        const auto* command = findCommand(name);
        CHECK(command && h.f.prepareDemo(command->id, h.seq + 2));
        const auto traffic = h.f.wireCalls();
        Record preview{};
        preview.add("preview %s", name);
        h.command({preview.data.data(), preview.size});
        CHECK(h.has("\"plan\":[[") && h.f.permit && h.f.wireCalls() == traffic);
        if (command->id == CommandId::Mixed) CHECK(h.has("[2,0,8],[5,0,0],[3,0,8]"));
        const auto counters = h.f.stats.values;
        h.editCommand(name);
        const auto id = h.seq;
        h.finish();
        CHECK(h.has("\"status\":\"Ok\"") && h.has("\"backup_retained\":1") && h.f.script.copies >= 1);
        const auto& result = h.f.console.job().result();
        CHECK(h.f.stats.values[3] - counters[3] == result.confirmed);
        CHECK(h.f.stats.values[4] - counters[4] == result.transfer.txBytes);
        CHECK(h.f.stats.values[5] - counters[5] == result.transfer.rxBytes);
        const bool tail = command->id == CommandId::Suite || command->id == CommandId::Benchmark;
        const auto unaffected = tail ? 120 : 128;
        CHECK(std::equal(h.f.row.bytes.begin() + 8, h.f.row.bytes.begin() + unaffected, h.f.backup.begin() + 8));
        if (tail) CHECK(std::equal(h.f.row.bytes.begin() + 120, h.f.row.bytes.end(), h.f.tail.begin()));
        if (command->id == CommandId::TypedDemo)
            CHECK(h.f.row.bytes[0] == 0x34 && h.f.row.bytes[1] == 0x12 &&
                  h.f.row.bytes[2] == 0x12 && h.f.row.bytes[3] == 0x34);
        if (command->id == CommandId::Mixed) {
            CHECK(result.skipped == 8 && result.steps == 7 && result.confirmed == 2);
            CHECK(h.f.stats.values[1] - counters[1] == 45 && result.transfer.txBytes == 383);
            CHECK(h.has("[5,16269,1,0,0,0]") && h.f.drivers[0].getSettings().totalSuccess == 7);
        }
        h.take(id);
        if (command->id == CommandId::Mixed) {
            const auto prior = h.f.stats.values;
            h.command("stats reset");
            h.command("stats"); CHECK(h.has("\"jobs\":[0,0,0]"));
            h.command("last"); CHECK(h.has("\"confirmed\":2") && h.has("\"backup_retained\":1"));
            CHECK(h.f.script.copies == 2 && h.f.stats.values == prior && h.f.backup[0] == 0);
        }
    }
}

void mixedProbeFailure() {
    Harness h;
    h.start(); h.select();
    CHECK(h.f.prepareDemo(CommandId::Mixed, h.seq + 1));
    h.editCommand("stress_mix");
    h.poll(); h.poll(); h.poll();
    CHECK(h.f.script.copies == 1 && h.f.console.job().result().steps == 3);
    const auto health = h.f.drivers[0].getSettings();
    h.f.wire(0).devices[0].present = false;
    h.poll();
    const auto& result = h.f.console.job().result();
    CHECK(result.status().is(Err::NoDevice) && result.probes == 1 && result.steps == 4);
    CHECK(result.confirmed == 1 && result.verified == 8 && h.f.script.stages == 1 && h.f.releaseCalls == 1);
    const auto after = h.f.drivers[0].getSettings();
    CHECK(after.totalSuccess == health.totalSuccess && after.totalFailures == health.totalFailures);
}

void deniedPlan() {
    Harness h;
    h.start(); h.select();
    const auto traffic = h.f.wireCalls();
    CHECK(h.f.prepareDemo(CommandId::Suite, h.seq + 1));
    h.f.editRegion = Region{RegionKind::Ordinary, {0, 120}};
    h.editCommand("rw_suite");
    CHECK(h.has("Protected") && h.f.console.job().state() == Job::State::Idle && h.f.wireCalls() == traffic);
    CHECK(h.f.prepareDemo(CommandId::TypedDemo, h.seq + 1));
    h.f.privateSteps[0].span.offset = 124;
    h.editCommand("typed_demo");
    CHECK(h.has("OutOfRange") && h.f.console.job().state() == Job::State::Idle && h.f.wireCalls() == traffic);
    CHECK(!h.f.script.stages && !h.f.script.copies);
    CHECK(h.f.prepareDemo(CommandId::Mixed, h.seq + 1));
    --h.f.copiesReserved; // Reserve even the step expected to skip.
    h.editCommand("stress_mix");
    CHECK(h.has("Protected") && h.f.wireCalls() == traffic);
    CHECK(h.f.prepareDemo(CommandId::Mixed, h.seq + 1));
    h.f.latest[7] ^= 1;
    h.editCommand("stress_mix");
    CHECK(h.has("Protected") && h.f.wireCalls() == traffic);
}

void failClosingSearch(void* context, const Event& event) {
    auto& f = *static_cast<ConsoleFake*>(context);
    f.observeEvent(event);
    if (event.op == Op::Read && event.mode == Wire::Mode::ReadMemory)
        f.first.faults[0] = {event.sequence + 1, Fault::Fail};
}

void changeNeighbor(void* context, const Event& event) {
    auto& f = *static_cast<ConsoleFake*>(context);
    f.observeEvent(event);
    if (event.op == Op::Read && event.mode == Wire::Mode::ReadMemory && f.row.frames == 1) {
        f.row.bytes[7] ^= 1;
        f.row.bytes[15] ^= 1;
    }
}

void interruptAndFailRelease(void* context) {
    auto& f = *static_cast<ConsoleFake*>(context);
    f.first.faults[0] = {f.first.trace.total + 1, Fault::Partial, 1, Err::Timeout};
    f.first.faults[1] = {f.first.trace.total + 2, Fault::BackendFull};
}

template<Fault failure>
void failSelftestRelease(void* context, const Event& event) {
    auto& f = *static_cast<ConsoleFake*>(context);
    f.observeEvent(event);
    if (f.row.frames == 32 && event.op == Op::Triplet && event.mode == Wire::Mode::Selected)
        f.first.faults[0] = {event.sequence + 1, failure};
}

void admissionRollback() {
    for (bool page : {false, true}) {
        for (auto fault : {Fault::Cancel, Fault::Replace, Fault::Revoke, Fault::WithdrawAssurance,
                           Fault::Excess, Fault::BridgeReset}) {
            Harness h;
            h.start(); h.select(page);
            const auto first = h.f.wireCalls();
            h.f.first.faults[0] = {first, fault};
            h.command(page ? "read 4 0 1 0 1" : "read 2 0 1 0 1");
            CHECK(h.has(fault == Fault::Cancel ? "Cancelled" : fault == Fault::Excess ? "Protocol" :
                        fault == Fault::Replace || fault == Fault::BridgeReset ? "StaleBinding" : "Protected"));
            const bool unsafe = fault == Fault::BridgeReset;
            CHECK(h.f.releaseCalls == 1 && h.f.retained(0) == unsafe);
            CHECK(h.f.wireCalls() == first + (unsafe ? 1u : 2u));
        }
    }
    {
        Harness h;
        h.start(); h.select();
        const auto first = h.f.wireCalls();
        h.f.first.faults[0] = {first, Fault::Replace, 0, Err::Timeout};
        h.f.first.faults[1] = {first + 1, Fault::Excess};
        h.command("read 2 0 1 0 1");
        CHECK(h.has("\"primary\":[\"Timeout\",-7]") && h.has("\"release\":[\"Protocol\",0]"));
        CHECK(h.f.wireCalls() == first + 3 && h.f.releaseCalls == 1 && !h.f.retained(0));
    }
    {
        Harness h;
        h.start(); h.select();
        const auto first = h.f.wireCalls();
        h.f.first.faults[0] = {first + 1, Fault::Fail, 0, Err::Timeout};
        h.f.first.faults[1] = {first + 2, Fault::Excess};
        h.command("read 2 0 1 0 1");
        CHECK(h.has("\"release\":[\"Protocol\",0]") && h.has("\"cleanup\":[\"Uncertain\",0]"));
        // A malformed release leaves even a vacant master in quarantine.
        const auto state = h.f.ports[0].master(h.f.ports[0].context);
        CHECK(!state.lease && state.assist == Assist::Uncertain && h.f.wireCalls() == first + 4);
        h.command("read 2 0 1 0 1");
        CHECK(h.has("PowerUnavailable") && h.f.releaseCalls == 1 && !h.f.row.frames);
        h.command("recover");
        CHECK(h.has("\"status\":\"Ok\""));
        h.select();
        h.command("read 2 0 1 0 1");
        h.finish();
        CHECK(h.has("\"status\":\"Ok\"") && !h.f.retained(0));
    }
    for (bool mismatch : {false, true}) {
        for (bool fail : {false, true}) {
            Harness h;
            h.start(); h.select();
            auto& f = h.f;
            const auto first = f.wireCalls();
            f.mismatchLease = mismatch;
            if (!mismatch) f.first.faults[0] = {first + 1, Fault::Fail, 0, Err::Timeout};
            if (fail) f.first.faults[1] = {first + 2, Fault::Fail, 0, Err::Transport};
            if (mismatch) {
                CHECK(f.prepareDemo(CommandId::Scratch, h.seq + 1));
                h.editCommand("scratch");
            } else h.command("read 2 0 1 0 1");
            CHECK(f.console.job().state() == Job::State::Idle && !f.script.stages && !f.script.copies);
            const auto state = f.ports[0].master(f.ports[0].context);
            CHECK(state.lease == (fail ? &f.keys[0] : nullptr));
            CHECK(state.assist == (fail ? Assist::Uncertain : Assist::Off));
            const auto calls = f.wireCalls();
            for (bool last : {false, true}) {
                if (last) h.command("last");
                CHECK(h.has(mismatch ? "\"primary\":[\"StaleBinding\",0]" : "\"primary\":[\"Timeout\",-7]"));
                CHECK(h.has(fail ? "\"release\":[\"Transport\",-7]" :
                            mismatch ? "\"release\":[\"StaleBinding\",0]" : "\"release\":[\"Ok\",0]"));
                CHECK(h.has(fail ? "\"cleanup\":[\"Uncertain\",0]" : "\"cleanup\":[\"Ok\",0]"));
                CHECK(h.has("\"steps\":0") && h.has("\"confirmed\":0,\"possible\":0"));
            }
            for (auto passive : {"status", "settings", "diag", "profile", "select 0 2d01020304050657"}) {
                h.command(passive);
                CHECK(h.has("\"cleanup\":null,\"release\":null"));
            }
            CHECK(f.wireCalls() == calls && f.releaseCalls == 1);
            if (fail) {
                h.command("read 2 0 1 0 1");
                CHECK(h.has("\"status\":\"Busy\"") && h.has("\"release\":null"));
                CHECK(f.releaseCalls == 1 && f.wireCalls() == calls);
            }
        }
    }
    Harness h;
    h.start(); h.select();
    h.f.first.faults[0] = {h.f.wireCalls(), Fault::Fail, 0, Err::Timeout};
    h.command("read 2 0 1 0 1");
    CHECK(h.has("\"primary\":[\"Timeout\",-7]") && h.has("\"cleanup\":null,\"release\":null"));
    CHECK(!h.f.releaseCalls);
    // Error reported after acquisition. Selection was never attempted.
    const auto calls = h.f.wireCalls();
    h.f.first.faults[0] = {calls, Fault::BackendFull};
    h.command("read 2 0 1 0 1");
    CHECK(h.has("\"primary\":[\"BufferTooSmall\",-17]") && h.has("\"release\":[\"Ok\",0]"));
    CHECK(h.f.releaseCalls == 1 && h.f.wireCalls() == calls + 2);
}

void disputedLease() {
    using Change = LiveView::Change;
    for (bool page : {false, true}) {
        const auto* read = page ? "read 4 0 1 0 1" : "read 2 0 1 0 1";
        for (auto op : {Op::Acquire, Op::Select}) {
            for (auto change : {Change::Channel, Change::Master, Change::Lease, Change::Vacant, Change::Power})
            for (bool failed : {false, true}) {
                Harness h;
                h.start(); h.select(page);
                LiveView view(h.f.ports[0], h.f.first, h.f.time, change);
                view.after = op;
                // The backend takes the key even though it reports failure.
                if (failed) h.f.first.faults[0] = {h.f.wireCalls() + (op == Op::Select), Fault::BackendFull};
                h.command(read);
                CHECK(h.has(failed ? "\"primary\":[\"BufferTooSmall\",-17]" :
                            change == Change::Master ? "\"primary\":[\"StaleBinding\",0]" :
                            change == Change::Power ? "\"primary\":[\"PowerUnavailable\",0]" :
                                                      "\"primary\":[\"Busy\",0]"));
                CHECK(h.has("\"release\":[\"Uncertain\",0]") && h.has("\"cleanup\":[\"Uncertain\",0]"));
                // Later snapshots show the exact key and scope again.
                const auto state = h.f.ports[0].master(h.f.ports[0].context);
                CHECK(state.lease == &h.f.keys[0] && state.reserved && state.assist == Assist::Uncertain);
                CHECK(view.altered == 1 && !view.unlocks && view.latches == 1 && h.f.releaseCalls == 1);
                const auto calls = h.f.wireCalls();
                h.command(read);
                CHECK(h.has("\"status\":\"Busy\"") && h.f.wireCalls() == calls && h.f.releaseCalls == 1);
            }
        }
        {
            // Ownership is clear, so an unverified route is released again.
            Harness h;
            h.start(); h.select(page);
            LiveView view(h.f.ports[0], h.f.first, h.f.time, Change::Route);
            view.after = Op::Select;
            h.command(read);
            CHECK(h.has("\"primary\":[\"StaleBinding\",0]") && h.has("\"release\":[\"Ok\",0]"));
            CHECK(view.altered == 1 && view.unlocks == 1 && !view.latches && !h.f.retained(0));
        }
        // A refused lock can show a peer once. Without our key there is
        // nothing to release, and a peer is never quarantined.
        for (auto change : {Change::Lease, Change::Power}) {
            Harness h;
            h.start(); h.select(page);
            LiveView view(h.f.ports[0], h.f.first, h.f.time, change);
            view.after = Op::Acquire;
            view.lasting = change == Change::Lease;
            h.f.first.faults[0] = {h.f.wireCalls(), Fault::Fail, 0, Err::Timeout};
            h.command(read);
            CHECK(h.has("\"primary\":[\"Timeout\",-7]") && h.has("\"release\":null") && !h.f.releaseCalls);
            CHECK(view.altered && !view.unlocks && view.latches == (change == Change::Power));
        }
        for (auto change : {Change::Master, Change::Lease, Change::Power})
        for (bool lasting : {false, true}) {
            Harness h;
            h.start(); h.select(page);
            LiveView view(h.f.ports[0], h.f.first, h.f.time, change);
            view.after = Op::Unlock;
            view.lasting = lasting;
            h.command(read);
            h.finish();
            const auto& result = h.f.console.job().result();
            const auto code = change == Change::Master ? Err::StaleBinding : Err::Uncertain;
            CHECK(result.transfer.status().ok() && result.release && result.release->is(code));
            CHECK(!result.status().ok() && view.altered && view.unlocks == 1 && h.f.releaseCalls == 1);
            // A master that now belongs to a peer or was replaced stays alone.
            CHECK(view.latches == !lasting);
        }
    }
    Harness h;
    h.start(); h.select();
    auto& f = h.f;
    demo::Target target{};
    CHECK(f.target(0, ConsoleRow, target));
    f.wire(0).owner.exclusiveRom = ConsoleRow;
    BorrowedLease lease{};
    CHECK(demo::acquireJobLease(f.ports[0], &f.keys[0], target.source, {f.time.caller, 200000}, 0, lease).ok());
    LiveView view(f.ports[0], f.first, f.time, Change::Speed);
    view.armed = true;
    const auto released = demo::releaseJobLease(f.ports[0], &f.keys[0], lease);
    CHECK(released.status.is(Err::Busy) && released.held && f.retained(0) && !view.unlocks && view.latches == 1);
}

// Passive checks on both sides belong to the callback bound.
void leaseBounds() {
    constexpr auto bound = ConsoleFake::callbackMaxUs;
    static Control original;
    static std::uint32_t limit;
    for (auto op : {Op::Acquire, Op::Select, Op::Unlock}) {
        for (bool before : {false, true}) {
            for (std::uint32_t extra : {0u, 1u}) {
                if (before && op == Op::Select) continue; // Shares the checks after acquisition.
                Harness h;
                h.start(); h.select();
                auto& f = h.f;
                auto& port = f.ports[0];
                demo::Target target{};
                CHECK(f.target(0, ConsoleRow, target));
                f.wire(0).owner.exclusiveRom = ConsoleRow;
                auto& entry = op == Op::Unlock ? port.unlock : port.acquire;
                original = entry;
                limit = 0;
                entry = [](void* c, const Dispatch& d) noexcept { limit = d.limitUs; return original(c, d); };
                LiveView view(port, f.first, f.time, LiveView::Change::Delay);
                view.delayUs = before ? bound - 1 + extra : bound + extra;
                if (!before) view.after = op;
                const Deadline deadline{f.time.caller, 10 * bound};
                BorrowedLease lease{};
                view.armed = before && op == Op::Acquire;
                const auto status = demo::acquireJobLease(port, &f.keys[0], target.source, deadline, 0, lease);
                if (op == Op::Unlock) {
                    CHECK(status.ok());
                    view.armed = before;
                } else {
                    CHECK(extra ? status.is(Err::Timeout) : status.ok());
                    CHECK((lease.key == nullptr) == (before && extra));
                    if (!lease.key) {
                        CHECK(!limit && !f.retained(0) && view.altered == 1);
                        continue;
                    }
                }
                CHECK(op == Op::Unlock || limit == (before ? 1u : bound));
                const auto released = demo::releaseJobLease(port, &f.keys[0], lease);
                // A late release is reported, but its completion remains known.
                CHECK(op == Op::Unlock && extra ? released.status.is(Err::Timeout) : released.status.ok());
                if (op == Op::Unlock) CHECK(limit == (before && !extra ? 1u : bound));
                const bool failed = op == Op::Unlock && extra;
                CHECK(released.held == failed && view.latches == failed);
                CHECK(!f.retained(0) && view.altered == 1 && view.unlocks == 1);
            }
        }
    }
}

// The owner's direct loan follows the driver's rules between its callbacks.
void leaseEvidence() {
    using Change = LiveView::Change;
    struct Loan {
        Harness h;
        LiveView view;
        demo::Target target{};
        BorrowedLease lease{};
        explicit Loan(Change change) : view(h.f.ports[0], h.f.first, h.f.time, change) {
            h.start(); h.select();
            CHECK(h.f.target(0, ConsoleRow, target));
            h.f.wire(0).owner.exclusiveRom = ConsoleRow;
            view.selects = view.unlocks = view.latches = 0;
        }
        Status acquire() {
            return demo::acquireJobLease(h.f.ports[0], &h.f.keys[0], target.source,
                                         {h.f.time.caller, 200000}, 0, lease);
        }
        demo::JobRelease release() { return demo::releaseJobLease(h.f.ports[0], &h.f.keys[0], lease); }
    };
    // Unexplained power is quarantined even when the master is also retired.
    for (auto change : {Change::Retired, Change::Generation}) {
        Loan t(change);
        t.view.armed = true;
        CHECK(t.acquire().is(Err::StaleBinding));
        const bool power = change == Change::Retired;
        CHECK((t.lease.key == nullptr) == power && t.view.latches == power && !t.view.selects);
    }
    // A change right after the checks that follow acquisition bars selection.
    for (auto change : {Change::Cancel, Change::Revoke, Change::Connection, Change::Generation, Change::Rewind}) {
        Loan t(change);
        t.view.after = Op::Acquire;
        t.view.skip = change == Change::Generation;
        const auto status = t.acquire();
        CHECK(status.is(change == Change::Cancel ? Err::Cancelled : change == Change::Revoke ? Err::Protected :
                        change == Change::Rewind ? Err::Timeout : Err::StaleBinding));
        CHECK(t.lease.key == &t.h.f.keys[0] && t.lease.generation && !t.view.selects);
        const auto released = t.release();
        CHECK(released.status.ok() && !released.held && t.view.unlocks == 1 && !t.view.latches);
        CHECK(t.view.altered == 1 && !t.h.f.retained(0));
    }
    // A dispute or unexplained power seen only there also marks the loan.
    for (auto change : {Change::Channel, Change::Lease, Change::Power}) {
        Loan t(change);
        t.view.after = Op::Acquire;
        t.view.skip = 1;
        CHECK(!t.acquire().ok() && t.lease.key && !t.lease.generation && !t.view.selects);
        const auto released = t.release();
        CHECK(released.held && released.status.is(Err::Uncertain) && !t.view.unlocks && t.view.latches == 1);
        CHECK(t.view.altered == 1 && t.h.f.retained(0));
    }
    // Lost evidence around the unlock is reported. The unlock itself is safe.
    for (bool after : {false, true})
    for (auto change : {Change::Generation, Change::Route, Change::Apu}) {
        if (after && change != Change::Generation) continue; // A vacant master need not keep its route.
        Loan t(change);
        CHECK(t.acquire().ok());
        if (after) t.view.after = Op::Unlock;
        else t.view.armed = true;
        const auto released = t.release();
        CHECK(released.status.is(Err::StaleBinding) && !released.held && t.view.unlocks == 1);
        CHECK(!t.view.latches && t.view.altered == 1 && !t.h.f.retained(0));
    }
    // A clock that steps back during setup or release has no known duration.
    {
        Loan t(Change::Rewind);
        t.view.after = Op::Select;
        CHECK(t.acquire().is(Err::Timeout) && t.lease.key && t.view.selects == 1);
        CHECK(t.release().status.ok() && t.view.unlocks == 1);
    }
    for (bool after : {false, true}) {
        Loan t(Change::Rewind);
        CHECK(t.acquire().ok());
        if (after) t.view.after = Op::Unlock;
        else t.view.armed = true;
        const auto released = t.release();
        CHECK(released.status.is(Err::Timeout) && released.held && t.view.unlocks == 1 && t.view.latches == 1);
    }
}

void acquisitionFailures() {
    // A complete raw response without the closing search has no valid prefix.
    {
        Harness h;
        h.start(); h.select();
        CHECK(h.f.prepareDemo(CommandId::Scratch, h.seq + 1));
        h.f.first.trace.observe = failClosingSearch;
        h.editCommand("scratch");
        h.finish();
        CHECK(h.has("\"primary\":[\"Transport\",-7]") && h.has("\"tx\":13,\"rx\":8") &&
              h.has("\"raw_bytes\":0") && h.has("\"acquisitions\":0") && h.has("\"failed\":[0,8]") &&
              !h.f.script.stages && !h.f.script.copies);
    }
    // Conflict outside the requested slice is inconclusive, even if the
    // requested byte also differs from the literal comparison.
    for (const auto* command : {"verify 2 0 1 8 1 ff", "stress 2 0 1 8 1 3 100", "selftest 2 0 1"}) {
        Harness h;
        h.start(); h.select();
        h.f.first.trace.observe = changeNeighbor;
        h.command(command);
        h.finish();
        CHECK(h.has("ConflictingReads") && h.has("\"mismatch\":null") && h.has("\"steps\":1") &&
              h.has("\"acquisitions\":2") && h.has("\"corroborated_bytes\":0") && h.has("\"crc32\":null") &&
              h.has("\"rom\":\"2d01020304050657\"") && h.has("\"configuration\":1") &&
              !h.f.script.stages && !h.f.script.copies);
    }
}

void interruptedFill() {
    Harness h;
    h.start(); h.select();
    h.command("set 600000000 512 3"); h.select();
    h.f.filled.fill(0xa5);
    std::copy(h.f.filled.begin(), h.f.filled.end(), h.f.row.bytes.begin() + 32);
    h.f.backup = h.f.row.bytes;
    h.f.privateCount = h.f.copiesReserved = 9;
    for (std::size_t n = 0; n < h.f.privateCount; ++n) {
        const std::size_t size = n == 0 ? 7 : n == 8 ? 2 : 8;
        h.f.privateSteps[n] = {{n ? 8 * n : 1, size}, UnitAction::Edit,
                               {h.f.filled.data(), size}, {h.f.backup.data() + n * 8, 8}};
    }
    h.f.authorize(CommandId::Fill, h.seq + 1);
    h.command("fill 2 0 1 19 2 2 1");
    CHECK(h.f.console.job().state() == Job::State::Active);
    for (unsigned i = 0; i < 8; ++i) h.poll();
    CHECK(h.f.script.copies == 7 && h.f.console.job().result().skipped == 8);
    h.f.first.executor = &h.f;
    h.f.first.duringHold = interruptAndFailRelease;
    h.finish();
    // The final unlock is the owner's release on this borrowed path.
    CHECK(h.has("\"verified\":63,\"skipped\":8,\"confirmed\":7,\"possible\":1") &&
          h.has("\"failed\":[64,8],\"uncertain\":[64,8]") && h.has("\"backup_retained\":1") &&
          h.has("\"primary\":[\"Timeout\",-7]") && h.has("\"cleanup\":[\"Ok\",0]") &&
          h.has("\"release\":[\"BufferTooSmall\",-17]"));
    CHECK(h.f.script.stages == 8 && h.f.script.copies == 8 && !h.f.first.powered());
}

void limitsAndRecovery() {
    Harness h;
    h.start(); h.select();
    h.command("set 120000000 1 5");
    h.select();
    const auto traffic = h.f.wireCalls();
    for (const auto* command : {"selftest 2 0 1", "lock 2 0 1", "watch 2 0 1 0 1 2 100", "crc 2 0 1 0 2"}) {
        h.command(command); CHECK(h.has("InvalidArgument") && h.f.wireCalls() == traffic);
    }
    CHECK(h.f.prepareDemo(CommandId::Update, h.seq + 1));
    h.command("write 2 0 1 19 2 2 1");
    CHECK(h.has("InvalidArgument") && h.f.wireCalls() == traffic);
    h.command("probe"); CHECK(h.has("\"target_responded\":1"));
    h.f.stats.values[4] = UINT64_MAX - 1;
    h.command("recover"); CHECK(h.has("\"status\":\"Ok\"") && !h.f.script.stages);
    const auto recovered = h.f.wireCalls();
    h.command("xfer_stats"); CHECK(h.has("\"counter_saturated\":1,\"telemetry\":null"));
    h.command("probe"); CHECK(h.has("StaleBinding") && h.f.wireCalls() == recovered);
}

void pressureAndShortRead() {
    {
        Harness h;
        h.start(); h.select();
        h.command("read 2 0 1 0 8");
        CHECK(h.f.console.enqueue(blocked.data(), blocked.size()));
        h.f.console.poll(h.f.time.caller);
        CHECK(h.f.console.job().state() == Job::State::Terminal);
        h.f.console.reconnect(2, h.f.time.caller);
        h.drain();
        CHECK(h.text.empty() && h.f.console.stats().lost == blocked.size());
        h.command("version", 0); CHECK(h.has("\"session\":2") && !h.has("0001020304050607"));
        h.command("last", 2); CHECK(h.has("\"result_sequence\":null"));
    }
    {
        Harness h;
        h.start(); h.select();
        CHECK(h.f.prepareDemo(CommandId::Update, h.seq + 1));
        h.command("update 2 0 1 19 1 1 1");
        CHECK(h.f.console.enqueue(blocked.data(), blocked.size()));
        h.f.first.executor = &h.f;
        h.f.first.duringHold = holdWithBackpressure;
        h.f.console.poll(h.f.time.caller);
        CHECK(h.f.console.job().state() == Job::State::Active && h.f.script.copies == 1 && !h.f.first.powered());
        h.f.console.poll(h.f.time.caller);
        CHECK(h.f.console.job().state() == Job::State::Terminal && h.f.script.copies == 1 && !h.f.first.powered());
        h.f.console.drain(stall, nullptr, 0);
        h.f.console.drain(stall, nullptr, 1000000);
        CHECK(h.f.console.stats().timeouts == 1 && h.f.console.stats().queued == blocked.size());
        h.drain();
        h.text.clear();
        h.poll();
        CHECK(h.has("\"confirmed\":1") && h.has("\"status\":\"Ok\""));
        h.text.clear();
        h.poll();
        CHECK(h.text.empty()); // No second terminal reply.
    }
    {
        Harness h;
        h.start(); h.select();
        const auto before = h.f.wireCalls();
        h.command("stress 2 0 1 0 2 0 100"); CHECK(h.has("InvalidArgument") && h.f.wireCalls() == before);
        h.command("watch 2 0 1 0 2 2 0"); CHECK(h.has("InvalidArgument") && h.f.wireCalls() == before);
        h.command("stress 2 0 1 7 2 2 100");
        h.poll();
        h.f.first.trace.observer = &h.f;
        h.f.first.trace.observe = truncateRead;
        h.finish();
        CHECK(h.has("Protocol") && h.has("\"failed\":[8,1]") && h.has("\"rounds\":0") &&
              h.has("\"corroborated_bytes\":1"));
        CHECK(h.f.console.job().result().steps == 2 && !h.f.script.stages);
        h.take(h.seq);
        h.command("init"); CHECK(h.has("\"status\":\"Ok\""));
        h.command("selftest 2 0 1");
        h.finish();
        CHECK(h.has("Protocol") && h.has("\"crc32\":null") && h.has("\"corroborated_bytes\":0"));
    }
    {
        Harness h;
        h.start(); h.select();
        h.command("selftest 2 0 1");
        h.f.first.trace.observe = failSelftestRelease<Fault::BackendFull>;
        h.finish();
        CHECK(h.has("\"release\":[\"BufferTooSmall\",-17]") && h.has("\"corroborated_bytes\":128") &&
              h.has("\"crc32\":null"));
    }
    {
        Harness h;
        h.start(); h.select();
        h.command("selftest 2 0 1");
        h.f.first.trace.observe = failSelftestRelease<Fault::Replace>;
        h.finish();
        CHECK(h.f.wire(0).owner.connection == 2 && h.has("\"connection\":1") &&
              h.has("\"status\":\"StaleBinding\"") && h.has("\"crc32\":null"));
    }
}

void parserFree() {
    Harness h;
    h.start(); h.select();
    Target target{};
    CHECK(h.f.target(0, ConsoleRow, target));
    h.f.wire(0).owner.exclusiveRom = ConsoleRow;
    const JobUnit unit{{3, 1}, UnitAction::Read};
    std::uint8_t value{};
    JobSpec spec{};
    spec.id = 91;
    spec.driver = target.driver;
    spec.source = target.source;
    spec.generation = target.route.master;
    spec.region = target.ordinary;
    spec.deadline = {h.f.time.caller, 10000000};
    spec.units = &unit;
    spec.count = 1;
    spec.raw = {target.source, MemoryOp::Read, target.ordinary};
    spec.buffer = {&value, 1};
    Job job;
    CHECK(job.start(spec, h.f.hooks().job).ok());
    JobResult retained{};
    retained.bytes = 47;
    const auto traffic = h.f.wireCalls();
    CHECK(!stepJob(job, 92, h.f.time.caller) && !job.take(91, retained) && retained.bytes == 47);
    CHECK(h.f.wireCalls() == traffic);
    CHECK(stepJob(job, 91, h.f.time.caller) && value == 3);
    const auto closed = h.f.wireCalls();
    CHECK(!job.take(92, retained) && retained.bytes == 47 && h.f.wireCalls() == closed);
    CHECK(job.start(spec, h.f.hooks().job).is(Err::Busy) && h.f.wireCalls() == closed);
    CHECK(job.take(91, retained) && retained.bytes == 1 && retained.rawBytes == 1 && !job.take(91, retained));
    constexpr std::uint8_t expected = 1;
    const JobUnit mixed[]{{{1, 1}, UnitAction::Verify, {&expected, 1}}, {{3, 1}, UnitAction::Read}};
    std::array<std::uint8_t, 64> scratch{};
    spec.deadline.startUs = h.f.time.caller;
    spec.units = mixed;
    spec.count = 2;
    spec.paired = {target.source, MemoryOp::Corroborate, target.ordinary};
    spec.buffer = {&value, 1, scratch.data(), scratch.size()};
    value = 0xff;
    CHECK(job.start(spec, h.f.hooks().job).ok());
    CHECK(stepJob(job, 91, h.f.time.caller) && value == 0xff);
    CHECK(stepJob(job, 91, h.f.time.caller) && value == 3);
    CHECK(job.take(91, retained) && retained.bytes == 2 && retained.rawBytes == 1 &&
          retained.corroboratedBytes == 1);
    // Admission must catch cross-step aliasing before a read replaces
    // the supposedly immutable expectation of a subsequent comparison.
    const JobUnit alias[]{{{3, 1}, UnitAction::Read}, {{3, 1}, UnitAction::Verify, {&value, 1}}};
    spec.units = alias;
    const auto before = h.f.wireCalls();
    CHECK(job.start(spec, h.f.hooks().job).is(Err::InvalidArgument) && h.f.wireCalls() == before);
    h.command("set 20000000 64 5"); CHECK(h.has("\"status\":\"Ok\""));
    h.command("select 0 2d01020304050657"); CHECK(h.has("\"configuration\":2"));
    h.command("read 2 0 1 0 1"); CHECK(h.has("StaleBinding"));
    h.command("init"); CHECK(h.has("\"status\":\"Ok\""));
    h.command("shutdown"); CHECK(h.has("\"status\":\"Ok\""));
}

void frameLimit() {
    constexpr std::string_view write = "1 1 4 write 2 0 1 19 1 1 1";
    for (bool cr : {false, true}) {
        for (unsigned length : {192u, 193u}) {
            Harness h;
            h.start();
            h.select();
            CHECK(h.f.prepareDemo(CommandId::Update, 4));
            const auto calls = h.f.wireCalls();
            h.text.clear();
            h.input(write);
            for (auto i = write.size(); i < length - unsigned(cr); ++i) h.input(" ");
            if (cr) h.input("\r");
            h.input("\n");
            h.poll();
            if (length == 192) {
                h.finish();
                CHECK(h.has("\"confirmed\":1") && h.f.script.stages == 1 && h.f.script.copies == 1);
            } else {
                CHECK(h.text.empty() && h.f.console.stats().rejectedLines == 1);
                CHECK(h.f.wireCalls() == calls && !h.f.script.stages && !h.f.script.copies);
                h.command("status");
                CHECK(h.has("\"sequence\":4") && h.has("\"status\":\"Ok\""));
            }
        }
    }
}

void fuzz() {
    Harness h;
    h.start();
    // Frozen xorshift32 stream. Each trial starts a deliberately invalid
    // frame, then takes up to 260 arbitrary bytes in variable fragments.
    std::uint32_t seed = 0x17f0ab23u;
    for (std::size_t i = 0; i < 2048; ++i) {
        h.input("1 9 ");
        for (std::size_t n = 0; n < i % 261; ++n) {
            seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
            const auto byte = static_cast<std::uint8_t>(seed & 255u);
            h.f.console.feed(byte == '\n' ? 0u : byte, h.f.time.caller);
            if (n % 11 == 0) h.poll();
        }
        h.input("\n");
        h.drain();
        h.text.clear();
    }
    h.input("1 1 290 discover 18446744073709551616\n");
    h.input("1 1 291 lock 2 0 1 set\n");
    h.input("1 1 292 discover 0\rnot-a-new-line\n");
    for (std::size_t i = 0; i < MaxLine + 7; ++i) h.input("X");
    h.input("1 1 294 discover 0\n");
    h.drain();
    CHECK(h.f.wireCalls() == 0 && !h.f.script.copies);
    h.input("1 1 295 dis"); h.poll(); CHECK(!h.f.wireCalls());
    h.input("cover 0\r\n"); h.drain();
    CHECK(h.has("\"sequence\":295") && h.f.wireCalls() > 0);
    h.seq = 295;
    h.select();
    const auto traffic = h.f.wireCalls();
    h.command("write 2 0 1 18446744073709551616 1 1 1"); CHECK(h.has("Protected"));
    h.command("write 2 0 1 19 1 1 1 extra"); CHECK(h.has("InvalidArgument"));
    h.command("write 2 0 1 19 1 1 1");
    CHECK(h.has("Protected") && h.f.wireCalls() == traffic && !h.f.script.copies);
    ConsoleFake alternate(Style::Machine, ProfileId::Ds24b33, "2222222222222222222222222222222222222222");
    Transcript frame;
    for (char b : std::string_view("1 0 1 version\n"))
        alternate.console.feed(static_cast<std::uint8_t>(b), 0);
    while (alternate.console.stats().queued)
        alternate.console.drain(collect, &frame, 0);
    CHECK(frame.has("2222222222222222222222222222222222222222") && frame.has("0.1.0-dev.1") &&
          !alternate.wireCalls());
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--fuzz") fuzz();
    else if (argc != 1) return 2;
    else {
        frameLimit();
        extraDiagnostics();
        diagnostics();
        ds2430aObservation();
        gxe00Observation();
        family43Observation(ProfileId::Ds28ec20);
        family43Observation(ProfileId::Ds28ec20A);
        family2dObservation(ConsoleProfile);
#if ONEWIRE_EEPROM_PROFILE_DS28E07
        family2dObservation(ProfileId::Ds28e07);
#endif
#if ONEWIRE_EEPROM_PROFILE_GX2431
        family2dObservation(ProfileId::Gx2431);
#endif
        family23Observation(ProfileId::Ds24b33);
#if ONEWIRE_EEPROM_PROFILE_DS2433
        family23Observation(ProfileId::Ds2433);
#endif
#if ONEWIRE_EEPROM_PROFILE_DS24B33A
        family23Observation(ProfileId::Ds24b33A);
#endif
        disabledMode();
        pacing();
        pausedAuthority();
        stopBeforeDispatch();
        blockedControls();
        reconfiguredPort();
        staleReconfiguration();
        deniedAliases();
        maintenance(false);
        maintenance(false, false);
        maintenance(true);
        approvedDemos();
        mixedProbeFailure();
        admissionRollback();
        disputedLease();
        leaseBounds();
        leaseEvidence();
        deniedPlan();
        acquisitionFailures();
        interruptedFill();
        limitsAndRecovery();
        pressureAndShortRead();
        parserFree();
    }
    return failures ? 1 : 0;
}
