// SPDX-License-Identifier: MIT
#pragma once

/// @file
/// Borrowed standard-speed GPIO master for ESP-IDF.
#include <OneWireEEPROM/OneWireEEPROM.h>

/// ESP-IDF platform bindings with application-owned electrical limits.
namespace onewireeeprom::idf {

/// Optional external sequencer. It owns the final low, atomic handoff,
/// arm expiry, hold and cutoff even if the host stops executing. All
/// functions are bounded, synchronous and return evidence for this ID.
struct Bypass {
    int pin{-1}; ///< Dedicated sequencer control pad.
    CopyCircuit circuit{}; ///< Immutable board and line evidence.
    CopySupply supply{}; ///< Guaranteed electrical and timer limits.
    bool (*safe)(void*) = nullptr; ///< Positive cutoff, idle and disarm evidence.
    Status (*reserve)(void*, std::uint64_t, bool, std::uint32_t) = nullptr; ///< Arm ticket, bit and timed interval.
    Status (*cancel)(void*, std::uint64_t) = nullptr; ///< Retire an unused ticket.
    Status (*trigger)(void*, std::uint64_t) = nullptr; ///< Start final slot and return at release.
    Reply (*drain)(void*, std::uint64_t) = nullptr; ///< Confirm hold and safe recovery for this ticket.
};

/// All pins, setup, serialization and authority belong to the application.
/// Keep the master, clock, board and owner context alive through end().
struct Board {
    int data{-1}; ///< Released, input-enabled open drain.
    int detect{-1}; ///< Optional input, negative one disables detection.
    bool detectHigh{}; ///< Level indicating connector presence.
    void* context{}; ///< Borrowed board state.
    OwnerQuery owner{}; ///< Live authority, startup and identity.
    ClockQuery clock{}; ///< Wrapping microsecond clock.
    std::uint32_t errorNs{}; ///< Combined bound for each receiver interval.
    std::uint32_t riseNs{}; ///< Worst receiver rise time.
    std::uint32_t recoveryNs{}; ///< Required high interval for the whole population.
    std::uint32_t startupUs{}; ///< Required powered interval before use.
    std::uint64_t configuration{}; ///< Nonzero configuration identity.
    std::uint64_t envelopeId{}; ///< Nonzero worksheet identity.
    void* frequencyLock{}; ///< Exclusive ESP_PM_CPU_FREQ_MAX handle for PM builds.
    const Bypass* bypass{}; ///< Absent by default, prohibits programming.
};

/// One synchronous wire action.
enum class Pulse {
    Reset, ///< Reset and presence.
    Read, ///< Read one bit.
    Zero, ///< Write zero.
    One, ///< Write one.
    Idle ///< Check idle without a reset.
};
/// Evidence after release.
struct Observation {
    bool sample{}; ///< Physical level at sample time.
    bool idle{}; ///< Line returned high.
    bool timely{}; ///< All cycle guards passed.
};

/// Synchronous platform boundary. Never receives a payload or a caller buffer.
struct Platform {
    /// Reserved Transport detail from begin when rollback still needs end.
    static constexpr std::int32_t cleanupRequired = INT32_MIN;
    Status (*begin)(const Board&); ///< Validate pads and acquire clock.
    Status (*end)(const Board&); ///< Release clock.
    Observation (*pulse)(const Board&, Pulse); ///< Execute one bounded action.
    std::optional<bool> (*detect)(const Board&); ///< Raw level or unavailable.
    bool supportsBypass{}; ///< Only S3 may opt in.
};
/// Use the pinned SDK GPIO implementation.
/// @return Synchronous GPIO callbacks.
Platform gpioPlatform();

/// Stationary master for one serialized owner and one line.
struct Master {
    /// Minimum dispatch budget for a reset, before owner and interlock overhead.
    static constexpr std::uint32_t resetBudgetUs = 1100;
    /// Construct an inactive master.
    Master() = default;
    /// Identity cannot be copied.
    Master(const Master&) = delete;
    /// Reservations cannot be transferred.
    Master& operator=(const Master&) = delete;
    /// Validate the application contract without driving the line.
    /// Transport with Platform::cleanupRequired retains only cleanup ownership.
    /// Keep the board alive and retry end until successful before another begin.
    /// @return Setup status.
    Status begin(const Board&, Platform);
    /// Release resources only after safe shutdown.
    /// @return Shutdown status, retaining ownership on failure.
    Status end();
    /// Borrow the active callback descriptor.
    /// @return Callbacks valid until end().
    Transport transport() const { return port_; }
    /// Read the logical connector hint. Disabled yields an empty value.
    /// @param present Logical presence on a successful enabled read.
    /// @return Transport error on detector failure.
    Status connector(std::optional<bool>& present) const;

private:
    Board board_{};
    Platform platform_{};
    MasterState state_{};
    LineEnvelope envelope_{};
    Transport port_{};
    bool active_{}, cleanup_{};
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
