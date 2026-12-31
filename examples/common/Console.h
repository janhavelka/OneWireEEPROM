// SPDX-License-Identifier: MIT
#pragma once

#include "Job.h"

#include <string_view>

namespace onewireeeprom::example {

inline constexpr std::size_t MaxLine = 192;
inline constexpr std::size_t MaxArguments = 16;
inline constexpr unsigned ConsoleProtocol = 1;

enum class CommandId {
    Unknown,
    Help, Version, Status, Last, Profile, Discover, Select, Probe, Init, Recover, Shutdown,
    Settings, Set, Read, Text, Find, Strings, Verify, Crc, Selftest, Stress, Watch, Protection, Lock,
    Update, Fill, Scratch, TypedDemo, Suite, TransferDemo, Mixed, Benchmark, Restore,
    Job, XferStats, XferAssert, XferReset, Console, Heap, Color, Verbose, Diag, Preview, Page, Timeout, Stats
};
enum class Risk { Passive, Control, Observe, Maintenance };
struct Command {
    CommandId id;
    std::string_view name, alias, topic, usage;
    std::uint8_t minimum, maximum;
    Risk risk;
};
const Command* findCommand(std::string_view);
const Command* catalogue(std::size_t& count);
bool number(std::string_view, std::uint64_t&, std::uint64_t max = UINT64_MAX);
bool romNumber(std::string_view, RomId&);

enum class LineEvent { Pending, Ready, Rejected };
struct LineParser {
    LineEvent push(std::uint8_t);
    std::string_view line() const { return {data_.data(), ready_}; }
    void discard();
    void reset();
private:
    std::array<char, MaxLine> data_{};
    std::size_t size_{}, ready_{};
    bool damaged_{}, cr_{};
};

struct Arguments {
    std::array<std::string_view, MaxArguments> values{};
    std::size_t count{};
};
bool tokenize(std::string_view, Arguments&);

enum class Style { Machine, Plain, Ansi };
struct BuildIdentity {
    const char* version{};
    const char* revision{};
    std::uint64_t boot{}, session{};
    // Framework/backend IDs are supplied by the owner, never inferred.
    const char* build{};
};

struct Route {
    Bus* bus{};
    std::uint32_t port{}, backend{};
    WireSpeed speed{};
    std::uint64_t connection{}, configuration{}, master{};
    unsigned operations{}; // Backend capability mask using MemoryOp bit positions.
    std::optional<bool> connector{};
    std::uint32_t callbackUs{}, ceilingUs{};
    std::optional<RomId> probeRom{}; // Explicit probe operand for owner admission.
};

// Owner binding only. Connector state and a probe operand can vary.
inline bool equalRoute(const Route& a, const Route& b) {
    return a.bus == b.bus && a.port == b.port && a.backend == b.backend && a.speed == b.speed &&
           a.connection == b.connection && a.configuration == b.configuration && a.master == b.master &&
           a.operations == b.operations && a.callbackUs == b.callbackUs && a.ceilingUs == b.ceilingUs;
}

struct Target {
    Route route{};
    Driver* driver{};
    MemorySource source{};
    Region ordinary{};
};

struct Request {
    std::uint64_t session{}, sequence{};
};

struct Settings {
    std::uint32_t deadlineUs{120000000};
    std::uint16_t limit{512};
    std::uint8_t offlineThreshold{3};
    std::uint32_t callbackUs{}; // Nonzero only for a separate timeout request.
};

struct XferStats {
    std::uint64_t epoch{};
    // Logical calls, probes, acquisitions, programming attempts, TX, RX,
    // failures and elapsed microseconds, in wire format order.
    std::array<std::uint64_t, 8> values{};
    bool saturated{};
};
struct HeapStats {
    const char* pool{};
    std::size_t free{}, minimum{}, largest{};
};
struct ConsoleStats {
    std::uint64_t rx{}, tx{}, overflow{}, lost{}, timeouts{}, truncated{}, rejectedLines{};
    std::size_t queued{}, high{};
    bool connected{true}, rxObservable{};
};

struct Maintenance {
    Request request{};
    CommandId command{};
    Target target{};
    std::uint64_t ticket{};
};

struct Hooks {
    void* context{};
    bool (*route)(void*, std::uint32_t, Route&){};
    bool (*target)(void*, std::uint32_t, RomId, Target&){};
    Status (*observe)(void*, Request, CommandId, const Route&, const MemoryRequest*, MemoryGrant&){};
    // Owner validates this complete envelope against its private, durable plan.
    // Supply immutable units and full per-unit expectations, ordinary grants,
    // checked control history and a per-unit cycle reservation.
    Status (*maintenance)(void*, const Maintenance&, JobSpec&, JobUnit*, std::size_t){};
    // Compare the captured binding with the live one before any change.
    Status (*configure)(void*, const Target&, Settings){};
    Status (*shutdown)(void*, const Route&){};
    bool (*telemetry)(void*, XferStats&){};
    bool (*heap)(void*, HeapStats&){};
    bool (*campaign)(void*){};
    JobOwner job{};
    // Passive plan inspection. No grant, payload or reservation is exposed.
    const JobUnit* (*preview)(void*, const Target&, CommandId, std::size_t& count){};
    // On explicit recovery only, attach a retained job lease and reserve
    // time for job.release. Leave the admitted request otherwise unchanged.
    Status (*recoveryLease)(void*, BusRequest&){};
};

struct Record {
    std::array<char, 6144> data{};
    std::size_t size{};
    bool valid{true};
    void add(const char*, ...);
    void hex(const std::uint8_t*, std::size_t);
};

struct Reply {
    CommandId command{};
    Target target{};
    JobResult outcome{};
    std::optional<Range> requested{}, exposed{};
    const std::uint8_t* data{};
    std::size_t dataSize{};
    const JobUnit* units{};
    const UnitResult* records{};
    const StepEvidence* evidence{};
    std::size_t count{};
    bool requestAccepted{true};
};
void emitResult(Record&, BuildIdentity, Request, const Reply&, std::string_view fields = {});

class Console {
public:
    using WriteSome = std::size_t (*)(void*, const char*, std::size_t);
    Console(BuildIdentity, Hooks, Style = Style::Machine);
    void feed(std::uint8_t, std::uint32_t nowUs);
    // Suppress automatic dispatch while a shell works through buffered input.
    void poll(std::uint32_t nowUs, bool allowDispatch = true);
    void drain(WriteSome, void*, std::uint32_t nowUs);
    // Count the next buffered bytes as received, but ignore all of their
    // delimiters. Only a subsequent LF can end the damaged line.
    void receiveLoss(std::size_t buffered = 0);
    // Retire partial input on disconnect. Flush old transport input before
    // feeding bytes from a new session. Reconnect also retires the old one.
    void disconnect(std::uint32_t nowUs);
    void reconnect(std::uint64_t newSession, std::uint32_t nowUs);
    void setRxObservable(bool value) { stats_.rxObservable = value; }
    const ConsoleStats& stats() const { return stats_; }
    const Job& job() const { return job_; }
    bool enqueue(const char*, std::size_t); // Atomic bounded shell staging.

private:
    void dispatch(Request, const Command&, const Arguments&, std::uint32_t);
    void publish(Request, Reply, const Record* fields = nullptr);
    void terminal();
    void advance(std::uint32_t nowUs, bool dispatch);
    void consoleStats(Record&) const;
    Status transfers(Record&, CommandId, const Arguments&);
    void handshake(Record&) const;
    bool selected(Target&) const;
    Status initializeJob(Request, const Command&, const Arguments&, const Target&, std::uint32_t, Reply&);
    bool jobControl(const Arguments&, std::uint32_t);
    bool available() const { return tx_.size() - stats_.queued >= record_.data.size(); }
    BuildIdentity build_{};
    Hooks hooks_{};
    Style style_{};
    Settings settings_{}, staged_{};
    LineParser parser_{};
    std::size_t damagedBytes_{};
    ConsoleStats stats_{};
    std::array<char, 12288> tx_{};
    Record record_{}, fields_{};
    std::uint32_t blockedSince_{};
    bool blocked_{}, timeoutReported_{}, automatic_{true}, verbose_{};
    bool negotiated_{}, selected_{}, emitted_{true};
    bool retired_{};
    // Only these transitions are admitted without a full reply slot.
    std::uint64_t pausedRequest_{}, cancelledRequest_{};
    std::optional<CommandId> exhaustion_{};
    std::uint64_t sequence_{};
    std::uint64_t lastSequence_{};
    Target target_{};
    Reply pending_{}, last_{};
    Request pendingRequest_{};
    XferStats baseline_{}, statsBaseline_{};
    std::uint64_t jobs_{}, successes_{}, jobBase_{}, successBase_{};
    Job job_{};
    std::array<JobUnit, MaxJobUnits> units_{};
    std::array<UnitResult, MaxJobUnits> records_{};
    std::array<StepEvidence, MaxJobUnits> stepEvidence_{};
    std::array<std::uint8_t, MaxJobBytes> data_{}, expected_{};
    std::array<std::uint8_t, 165> scratch_{};
    std::size_t patternBytes_{}, groupSteps_{};
};

} // namespace onewireeeprom::example
