// SPDX-License-Identifier: MIT
#pragma once

#include <OneWireEEPROM/OneWireEEPROM.h>

namespace onewireeeprom::idf {

// Optional external sequencer. It owns the final low, atomic handoff,
// arm expiry, hold and cutoff even if the host stops executing. All
// functions are bounded, synchronous and return evidence for this ID.
struct Bypass {
    int pin{-1};
    CopyCircuit circuit{};
    CopySupply supply{};
    bool (*safe)(void*){};
    Status (*reserve)(void*, std::uint64_t, bool, std::uint32_t){};
    Status (*cancel)(void*, std::uint64_t){};
    Status (*trigger)(void*, std::uint64_t){};
    Reply (*drain)(void*, std::uint64_t){};
};

// All pins, setup, serialization and authority belong to the application.
// Keep the master, clock, board and owner context alive through end().
struct Board {
    int data{-1}, detect{-1};
    bool detectHigh{};
    void* context{};
    OwnerQuery owner{};
    ClockQuery clock{};
    // A qualified owner excludes competing peripheral, flash and clock
    // activity and bounds combined edge and sample uncertainty (see guide).
    std::uint32_t errorNs{}, riseNs{}, recoveryNs{}, startupUs{};
    std::uint64_t configuration{}, envelopeId{};
    // Borrow an exclusive ESP_PM_CPU_FREQ_MAX handle in PM builds.
    void* frequencyLock{};
    const Bypass* bypass{};
};

enum class Pulse { Reset, Read, Zero, One, Idle };
struct Observation {
    bool sample{}, idle{}, timely{};
};

// Synchronous platform boundary. Never receives a payload or a caller buffer.
struct Platform {
    Status (*begin)(const Board&);
    Status (*end)(const Board&);
    Observation (*pulse)(const Board&, Pulse);
    std::optional<bool> (*detect)(const Board&);
    bool supportsBypass{};
};
Platform gpioPlatform();

struct Master {
    Master() = default;
    Master(const Master&) = delete;
    Master& operator=(const Master&) = delete;
    Status begin(const Board&, Platform);
    Status end();
    Transport transport() const { return port_; }
    Status connector(std::optional<bool>& present) const;

private:
    Board board_{};
    Platform platform_{};
    MasterState state_{};
    LineEnvelope envelope_{};
    Transport port_{};
    bool active_{};
    std::uint64_t ticket_{};
    std::uint32_t armedAt_{};
    static Master& self(void* context) { return *static_cast<Master*>(context); }
    static MasterState snapshot(void*);
    static std::uint32_t now(void*);
    static void quarantine(void*);
    static Reply acquire(void*, const Dispatch&);
    static Reply unlock(void*, const Dispatch&);
    static Reply recover(void*, const Dispatch&);
    static Reply reset(void*, const Dispatch&);
    static Reply read(void*, const Dispatch&);
    static Reply write(void*, const Dispatch&, bool);
    static Reply wait(void*, const Dispatch&, std::uint32_t);
    static Reply arm(void*, const Dispatch&, bool, std::uint32_t);
    static Reply disarm(void*, const Dispatch&);
    static Reply finalSlot(void*, const Dispatch&);
    static Reply complete(void*, const Dispatch&);
    bool route(const Dispatch&) const;
    bool owns(const Dispatch&) const;
    Reply pulse(const Dispatch&, Pulse);
};

} // namespace onewireeeprom::idf
