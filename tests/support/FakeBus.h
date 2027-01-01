// SPDX-License-Identifier: MIT
#pragma once

#include <OneWireEEPROM/RomId.h>
#include <OneWireEEPROM/Transport.h>

#include <initializer_list>

namespace onewireeeprom::test {

// Share time across masters. Only the caller's clock can stall.
struct Time {
    std::uint64_t us{};
    std::uint32_t caller{};
    bool frozen{};
    void advance(std::uint32_t ticks, bool stalled = false) {
        us += ticks;
        if (!frozen && !stalled) caller += ticks;
    }
};

struct Upstream {
    const void* lease{};
};

// Optional DS2431 data and literal registers.
struct ReadImage {
    std::array<std::uint8_t, 128> bytes{};
    std::array<std::uint8_t, 8> controls{};
    std::size_t frames{}; // Complete F0, TA1 and TA2 requests received.
};

// DS24B33/A and DS2433. TA is the supplied address after masking,
// distinct from the stream counter. No assumed page after 01FFh.
struct Ds24b33Image {
    std::array<std::uint8_t, 512> bytes{};
    std::array<std::uint8_t, 32> scratchpad{};
    unsigned target{};
    std::optional<unsigned> loadedPage{};
    bool staged{}; // Trace of fresh data only. Copy compares the current registers.
    unsigned scratchStatus{}, writeCrc{}, incoming{};
    std::size_t frames{}, stages{}, copyCommands{}, copies{}, completions{};
    // Independent fault inputs. By default store the authorized scratchpad.
    std::optional<std::array<std::uint8_t, 32>> nextStored{};
    std::uint8_t completion{0xaa};
    bool ds2433{}; // F0 changes TA without loading the scratchpad.
};

// Literal scratchpad responses for one staging case. Independent of bytes
// sent by the driver.
struct ScratchpadReply {
    std::array<std::uint8_t, 2> writeCrc{};
    std::array<std::uint8_t, 13> readFrame{};
};

// Optional, independently scripted DS2431 outcomes. Queue the image
// visible to subsequent F0 reads separately from the completion byte.
struct CopyReply {
    ScratchpadReply scratchpad{};
    std::array<std::uint8_t, 8> stored{};
    std::uint8_t completion{0xaa};
};

struct CopyScript {
    std::array<CopyReply, 16> replies{};
    std::size_t stages{}, copies{}, completions{};
    bool modelProtection{}; // Derive scratchpad and storage from actual 0Fh slots.
    std::array<std::uint8_t, 8> incoming{};
    ScratchpadReply live{}; // TA, E/S and data survive reset independently of the reply queue.
    bool staged{};
};

struct Responder {
    RomId rom{};
    bool present{}, participating{};
    unsigned position{};
    std::uint8_t storage{}; // Independent sentinel, never exposed by ROM traffic.
    ReadImage* image{}; // Borrowed for the lifetime of the fixture.
    const ScratchpadReply* scratchpad{}; // Borrowed for the lifetime of the fixture.
    CopyScript* script{};
    Ds24b33Image* ds24b33{}; // Borrowed instead of the DS2431 image.
#ifdef OWE_OVERDRIVE_TRACE
    bool fast{}, fastOnly{}, speedUnknown{};
    bool ds28e04{};
#endif
    // Optional fixture-specific memory protocol after ROM selection.
    // Count slots from zero on each selection. True releases the line.
    void* context{};
    bool (*selectedSlot)(void*, unsigned, bool){};
    bool (*conditional)(void*){}; // Explicit device participation on ECh only.
};

struct Wire {
    OwnerState owner{1, 1, false, true, 7, UINT32_MAX};
    std::uint64_t pageRevision{}; // Owner counter independent of connection and master generations.
    bool measurePulses{true};
    std::optional<TimingWindow> resetPulse{}; // Override the emitted reset.
    TimingWindow delay{60000, 60000}, width{240000, 240000};
    Responder devices[8]{};
    bool shorted{};
    bool samplesLow{}; // Input fault after F0, despite apparently normal idle.
    std::uint32_t unit{}; // Synthetic physical unit tag, captured at arm.
    enum class Mode { Idle, Command, ReadRom, Search, Match, Selected, ReadHeader, ReadMemory,
                      WriteScratchpad, WriteCrc, ReadScratchpad, Authorization, Completion };
    Mode mode{};
    unsigned command{}, slots{};

    void clear();
#ifdef OWE_OVERDRIVE_TRACE
    std::uint32_t supplyMv{3300};
    bool reset(TimingWindow low, bool controllerFast);
#else
    bool reset();
#endif
    bool slot(bool released);
};

enum class Op {
    Acquire, Select, Recover, Reset, ReadBit, WriteBit, Read, Write, Triplet,
    Speed, Apu, Wait, Arm, Final, Disarm, Complete, Unlock, Quarantine
};

enum class Fault {
    None, Fail, Partial, Excess, Remove, Cancel, Replace, Configure, Revoke,
    Stall, WrongChannel, StaleTriplet, StuckBusy, BridgeReset, LostRelease, EarlyReturn,
    Interrupted, ShortRecovery, WrongDirection, BackendFull, WithdrawAssurance, ShortSuccess,
    ExpiredArm, ExpiryRace, ReusedArm, LostTrigger, LateActivation, EarlyRelease, LateRelease, StaleCompletion,
    LateReturn, ShortFinalClock, UnexpectedFloor, MissingFinal, CancelAtCutoff, ReleaseTimeout, Flip, RevisePage,
    OmitRx, // Clock a full block but leave the indexed byte of the destination untouched.
    Disconnect, LongSelect, LostChannelReadback, WrongPhase, UnexpectedCopy
};

struct Injection {
    std::size_t event{}; // Zero-based modifying callback index across both channels.
    Fault fault{};
    std::size_t index{}; // First uncompleted byte, removed responder slot or Flip bit in Op::Read (LSB first).
    std::optional<Err> cause{}; // Explicit error in the reply, independent of passive state.
};

struct Poll {
    bool busy{}, sbr{}, tsb{}, dir{};
    bool firstUpdated{}, secondUpdated{}; // Simulator provenance, not register bits.
};

struct Event {
    static constexpr std::size_t block = 64;
    std::size_t sequence{};
    Op op{};
    Fault fault{};
    std::size_t faultIndex{};
    Wire::Mode mode{}; // Protocol state of this line at callback return.
    std::uint64_t start{}, end{}, upstreamStart{};
    std::optional<std::uint64_t> cancelledAt{};
    std::optional<std::uint64_t> powerLostAt{}; // Supply failure independent of the hold timer.
    std::uint64_t armId{}; // Requested ticket. Compare with the returned evidence.
    std::uint32_t upstreamUs{}, channel{}, unit{}, duration{};
    std::uint32_t lowNs{}; // Final slot, receiver falling threshold to master release.
    const void* leaseBefore{};
    const void* leaseAfter{};
    std::optional<WireSpeed> speed{};
    std::optional<bool> apu{};
    Assist before{}, after{};
    bool argument{}, shorted{};
    std::uint8_t selectCode{}, readback{};
    std::array<std::uint8_t, block> data{}; // Bytes or one slot in bit 0.
    std::size_t requested{}, transferred{};
    Poll polls[4]{};
    unsigned pollCount{};
    Reply reply{};
};

enum class Difference {
    Match, Truncated, Gap, Order, MissingCall, MissingRelease, ExtraCall, Bit
};

struct Trace {
    std::array<Event, 256> events{};
    std::size_t size{}, total{};
    std::size_t capacity{events.size()};
    std::size_t skip{}; // Optional prefix omitted from the stored trace.
    std::size_t owners{}, snapshots{}, clocks{}; // Passive queries, outside dispatch order.
    // Stream even events outside the retained window to a test owner.
    void* observer{};
    void (*observe)(void*, const Event&){};
    void append(Event event);
    Difference compare(std::initializer_list<Op> calls) const;
    Difference bit(std::size_t event, bool expected) const;
};

enum class Power { HostOnly, ExternalCutoff, Continuous };

// One two-channel master. Keep this object and both referenced resources
// stationary through release. Use distinct keys for distinct reservations.
class FakeBus {
public:
    FakeBus(Time& time, Upstream& upstream, Power power = Power::HostOnly);
    FakeBus(const FakeBus&) = delete;
    FakeBus& operator=(const FakeBus&) = delete;

    Transport port(std::uint32_t channel);
    Wire wires[2]{};
    Trace trace{};
    Injection faults[8]{};
    bool inhibited{}; // External test interlock across both channels, including recovery.
    // Let a callback and its two closing clock samples finish, then
    // simulate a caller stall before the next dispatch.
    struct Pause {
        std::size_t afterEvents{};
        std::uint32_t resumeUs{};
        unsigned samples{};
    };
    std::optional<Pause> pause{};
    // Simulate other owner work while the autonomous timer is active.
    void* executor{};
    void (*duringHold)(void*){};
    std::optional<Assist> nextAssist{}; // Override one observation without changing the timers.
    // Autonomous timers, observable without invoking a backend callback.
    // The logical interlock outlives the timer until positive confirmation.
    bool armed() const;
    std::uint64_t armExpiry() const { return armStart_ + armUs_; }
    bool powered() const;
    std::uint64_t cutoff() const { return cutoff_; }
    std::uint64_t safeAt() const { return cutoff_ + recoveryUs_; }

private:
    struct Context {
        FakeBus& bus;
        std::uint32_t channel;
    };
    Context contexts_[2]{{*this, 0}, {*this, 1}};
    Time& time_;
    Upstream& upstream_;
    Power power_;
    MasterState state_{this, 1, nullptr, {}, WireSpeed::Standard, false, Assist::Off};
    Poll status_{};
    bool finalBit_{}, triggered_{};
    std::uint32_t interval_{}, unit_{};
    std::uint64_t cutoff_{};
    std::uint64_t sequence_{}, armId_{}, armStart_{};
    std::uint32_t armUs_{}, lowNs_{}, recoveryUs_{}, floorUs_{}, errorUs_{}, releaseUs_{};

    static Context& get(void* context);
    static Reply invoke(void* context, const Dispatch& d, Op op, bool argument = false,
                        std::uint32_t duration = 0, const std::uint8_t* tx = nullptr,
                        std::uint8_t* rx = nullptr, std::size_t length = 0);
    Status execute(Event& e, const Dispatch& d,
                   const std::uint8_t* tx, std::uint8_t* rx);
    Status transfer(Event& e, const Dispatch& d, const std::uint8_t* tx, std::uint8_t* rx);
    Status arm(Event& e, const Dispatch& d);
    std::uint32_t waitUntilSafe() const;
    void invalidate();
};

} // namespace onewireeeprom::test
