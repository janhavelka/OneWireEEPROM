// SPDX-License-Identifier: MIT
#pragma once

/// @file
/// Synchronous 1-Wire callbacks for one serialized owner.

#include "OneWireEEPROM/RomId.h"
#include "OneWireEEPROM/Types.h"

namespace onewireeeprom {

/// Monotonic microseconds modulo 2^32. No observation gap may span half a cycle.
struct Deadline {
    std::uint32_t startUs{};   ///< Original clock sample, unchanged across calls.
    std::uint32_t budgetUs{};  ///< 1 through 0x7fffffff microseconds.
};

/// @param deadline Original finite job deadline.
/// @param nowUs Current sample in the same clock domain.
/// @return Microseconds available, zero on expiry, reversal or invalid budget.
std::uint32_t remaining(Deadline deadline, std::uint32_t nowUs) noexcept;

/// Live values supplied by the owner at each checkpoint.
struct OwnerState {
    std::uint64_t connection{};    ///< Changes on replacement.
    std::uint64_t configuration{}; ///< Changes with any relevant line setting.
    bool cancelled{};              ///< Stop before further ordinary dispatch.
    bool authorized{};             ///< Current authority for this exact operation.
    std::uint64_t envelopeId{};    ///< Live reviewed route ID, zero on withdrawal.
    std::uint32_t poweredUs{};     ///< Guaranteed age since minimum supply, saturating. Zero if unknown.
    std::optional<RomId> exclusiveRom{}; ///< Owner assures this ROM is unique or isolated on this live route.
};

/// Stable route and owner configuration, independent of bridge resets.
struct Line {
    const void* master{};          ///< Unique backend master identity.
    std::uint32_t channel{};       ///< Physical line index, zero on a dedicated master.
    std::uint64_t configuration{}; ///< Owner configuration epoch.
};

/// Configured slot timing.
enum class WireSpeed : std::uint8_t {
    Standard, ///< Required initial mode.
    Overdrive ///< Requires explicit backend and participant support.
};

/// Inclusive interval at the receiver, including all uncertainty.
struct TimingWindow {
    std::uint32_t minNs{}; ///< Earliest edge or shortest duration in nanoseconds.
    std::uint32_t maxNs{}; ///< Latest edge or longest duration in nanoseconds.
};

enum class ProfileId : std::uint8_t;

/// Maximum simultaneous population of one exact part, including silent devices.
struct LinePart {
    ProfileId id{};              ///< Compiled exact profile, never a family code.
    std::uint16_t count{};       ///< Positive number of positions.
    std::uint16_t idleUa{};      ///< Reviewed upper bound per position in uA. Required iff Profile::idleNa is zero.
#if ONEWIRE_EEPROM_CONFIG_DS28E04 || ONEWIRE_EEPROM_PROFILE_DS28E04
    const struct ExternalRom* external{}; ///< One independent address record per position.
#endif
};

/// Immutable owner declaration for the entire configuration epoch.
struct LinePopulation {
    const LinePart* parts{};     ///< Caller-owned, one entry per distinct exact profile.
    std::size_t size{};          ///< Number of entries, not positions.
    std::uint32_t minimumMv{};   ///< Common pull-up rail including negative excursions.
    std::uint32_t maximumMv{};   ///< Common rail including overshoot.
    std::int16_t minimumC{};     ///< Coldest participant temperature.
    std::int16_t maximumC{};     ///< Hottest participant temperature.
    std::uint32_t availableUa{}; ///< Guaranteed line current for all simultaneous loads.
    std::uint32_t pullupOhm{};    ///< Nominal external resistor.
    std::uint32_t tolerancePpm{}; ///< Worst resistor tolerance in parts per million.
    std::uint32_t cablePf{};      ///< Upper bound on total cable capacitance in pF.
    bool noAddedCapacitor{};      ///< No decoupling or bypass capacitor on SDQ.
    bool startupVerified{};       ///< Settling, charging and recovery reviewed at full population.
    bool insertionControlled{};   ///< Insertion excluded or isolated during programming.
};

/// Immutable result of intersecting a reviewed route with its entire permitted
/// population. All waveform windows include clock, load and edge errors.
/// A bound is a guarantee, never a measurement of an individual transaction.
struct LineEnvelope {
    Line line{};                  ///< Configuration epoch covers all electrical and timing inputs.
    std::uint64_t id{};           ///< Nonzero owner reference to the qualification record.
    WireSpeed speed{};            ///< Only standard is currently admitted.
    bool apu{};                   ///< Active pull-up setting used in qualification.
    std::uint32_t tickUs{};       ///< Reviewed backend clock quantum.
    std::uint32_t startupUs{};    ///< Supply settling and spontaneous presence exclusion.
    std::uint32_t riseNs{};       ///< Worst rise to all applicable high thresholds.
    std::uint32_t recoveryNs{};   ///< Required idle above threshold after a slot.
    std::uint32_t beforeResetNs{}; ///< Guaranteed idle above threshold before reset low.
    std::uint32_t resetHighNs{};  ///< Reset-high minimum after rise. Also budget rise after the presence pulse.
    bool singleTiming{};          ///< Entire population proven eligible for the shorter high interval.
    TimingWindow resetLow{};      ///< Standard reset low.
    TimingWindow presenceDelay{}; ///< Allowed delay from threshold crossing.
    TimingWindow presenceWidth{}; ///< Allowed observed pulse width.
    TimingWindow presenceSample{}; ///< Master sample after release.
    TimingWindow writeZero{};     ///< Effective write-zero low.
    TimingWindow writeOne{};      ///< Effective write-one low.
    TimingWindow readLow{};       ///< Master read initiation low.
    TimingWindow readSample{};    ///< Read sample from start of slot.
    TimingWindow slot{};          ///< Entire slot including loaded recovery.
    std::uint32_t presenceEndNs{}; ///< Latest end from reset rise, including overlapping participants.

    const LinePopulation* population{}; ///< Keep this and its entries alive and immutable while bound.

    /// @return Internal consistency of the derived bounds. The owner validates their provenance.
    bool valid() const noexcept;
};

/// Shared copy interlock, including continuous supply reservations.
enum class Assist : std::uint8_t {
    Off,      ///< Release and idle recovery confirmed.
    Armed,    ///< Only the reserved final slot may run.
    Active,   ///< Powered interval in progress.
    Uncertain ///< Quarantine until explicit safe recovery.
};

/// Snapshot of backend state. Store once in the backend across all channels.
struct MasterState {
    const void* identity{};           ///< Independent of route.
    std::uint64_t generation{1};      ///< Zero permanently retires this master.
    const void* lease{};              ///< Unique live reservation key or null.
    std::optional<Line> route{};      ///< Verified selection, absent after configuration loss.
    std::optional<WireSpeed> speed{}; ///< Verified speed, absent if unknown.
    std::optional<bool> apu{};        ///< Verified active pull-up setting.
    Assist assist{Assist::Uncertain}; ///< Includes loss of release evidence.
    std::optional<Line> reserved{};   ///< Lease scope, survives loss of the selected route.

    /// Backend notification of bridge reset or lost configuration. Keep any lease.
    /// A wire reset affects wire selection only and never calls this function.
    void invalidate() noexcept;
};

/// Observations from a single search command.
struct Triplet {
    bool first{};     ///< First sample.
    bool complement{}; ///< Second sample.
    bool direction{}; ///< Actual third slot.
};

/// Worst-case guarantees for one reviewed programming circuit. Zero loss
/// means a reviewed zero. Include tolerances and simultaneous activity.
/// These fields describe a resistive supply, never an EPROM pulse.
struct CopyCircuit {
    Line line{};                   ///< Route and configuration in the owner record.
    std::uint64_t envelopeId{};    ///< Same nonzero record as the slot timing.
    WireSpeed speed{};             ///< Reviewed programming speed.
    bool guaranteed{};             ///< All limits guaranteed, including no low-drive overlap.
    bool switched{};               ///< Use the low-impedance bypass while programming.
    std::uint32_t sourceMinMv{};   ///< Minimum source voltage before the listed losses.
    std::uint32_t sourceMaxMv{};   ///< Maximum source voltage before overshoot.
    std::uint32_t sourceUa{};      ///< Minimum available source current.
    std::uint32_t peerUa{};        ///< Maximum other participant current including leakage.
    std::uint32_t chargingUa{};    ///< Maximum simultaneous charging current.
    std::uint32_t boardUa{};       ///< Maximum remaining board load.
    std::uint32_t sourceMilliOhm{}; ///< Maximum source impedance.
    std::uint32_t switchMilliOhm{}; ///< Maximum bypass on-resistance.
    std::uint32_t loopMilliOhm{};  ///< Maximum round-trip wire resistance.
    std::uint32_t pullupMilliOhm{}; ///< Maximum ordinary pull-up resistance.
    std::uint32_t fixedMv{};       ///< Maximum fixed drop.
    std::uint32_t droopMv{};       ///< Maximum transient drop.
    std::uint32_t overshootMv{};   ///< Maximum positive transient.
    std::uint32_t floorMv{};       ///< Highest required participant minimum.
    std::uint32_t ceilingMv{};     ///< Lowest permitted participant maximum.
    TimingWindow edge{};           ///< Device rising edge from final low release, including error.
    std::uint32_t armUs{};         ///< Independent lifetime of an unused arm.
    std::uint32_t timerErrorUs{};  ///< Maximum early or late cutoff error.
    std::uint32_t settleUs{};      ///< Minimum idle after cutoff. Cannot shorten the line recovery.
    std::uint32_t releaseUs{};     ///< Latest safe idle from low release, including recovery.

    /// @return Zero for all hardware. D051 permits a synthetic bound in host tests only.
    std::uint32_t handoffLimitUs() const noexcept { return handoffUs_; }

private:
    friend struct BusTest;
    std::uint32_t handoffUs_{};
};

struct CopySupply;

/// One terminal callback report. Slots and bytes never mix in count.
struct Reply {
    Status status{Status::Error(Err::Transport, "Missing result")}; ///< Terminal outcome. Report absence via samples.
    ProtocolPhase phase{};          ///< Must match the dispatched phase.
    std::size_t count{};            ///< Completed slots, block bytes or zero for control.
    CopyState copy{};               ///< Only the final slot can report Possible.
    std::optional<bool> sample{};   ///< Required on successful reset (presence) and read slot.
    std::optional<Triplet> bits{};  ///< Required only for a complete accelerated triplet.
    std::uint32_t heldUs{};         ///< Earliest possible loss of adequate power from final low release.
    std::optional<std::size_t> index{}; ///< Known failed byte or slot, zero-based within this callback.
    std::uint32_t idleNs{};        ///< Guaranteed final idle above threshold, including interrupted slots.
    std::uint32_t beforeResetNs{}; ///< Guaranteed idle above threshold preceding reset low.
    std::uint32_t resetHighNs{};   ///< Guaranteed free interval after reset rise, even on failure.
    std::optional<TimingWindow> resetLow{}; ///< Measured low only if observed, including measurement error.
    std::optional<TimingWindow> presenceDelay{}; ///< Measured delay only if observed.
    std::optional<TimingWindow> presenceWidth{}; ///< Measured width only if observed.
    std::uint64_t armId{};          ///< Nonzero, never reused by this master. Echo on all power callbacks.
    std::optional<std::uint32_t> floorUs{}; ///< Latest switched floor attainment from release, zero if continuous.
    std::uint32_t safeUs{};         ///< Latest confirmed safe idle from release, including recovery.
};

/// Input to one bounded callback. Validate the reservation before touching hardware.
struct Dispatch {
    Line line{};                 ///< Required route.
    const void* lease{};         ///< Unique key supplied by the serialized owner.
    ProtocolPhase phase{};       ///< Requested phase.
    std::uint32_t remainingUs{}; ///< Job and call time left, possibly zero in mandatory cleanup.
    std::uint32_t limitUs{};     ///< Independent callback bound including abort and quiescence.
    const LineEnvelope* envelope{}; ///< Required guarantees for a qualified line operation.
    const CopyCircuit* circuit{};  ///< Borrowed during reviewed programming operations.
    const CopySupply* supply{};    ///< Admitted capability for the circuit.
    std::uint64_t armId{};         ///< Match the current arm on final, disarm and completion.
};

/// Validate a direct acquire, select or unlock reply with the driver's
/// zero-count control rules. The owner must still confirm master state.
/// @param reply Complete reply of the callback.
/// @param phase Phase passed in its Dispatch.
/// @return Reported failure, or Protocol if the reply contradicts its phase.
Status checkControlReply(const Reply& reply, ProtocolPhase phase) noexcept;

/// Check the live owner snapshot before ordinary dispatch. Supply the
/// qualified envelope and required ROM for a target-specific lease.
/// @param live Snapshot taken directly before this check.
/// @param request Expected line, envelope and circuit.
/// @param connection Owner generation captured with the target.
/// @param requiredRom Exact ROM that needs uniqueness or isolation, if any.
/// @return StaleBinding, Protected, Busy during startup, Cancelled or success.
Status checkOwner(OwnerState live, const Dispatch& request, std::uint64_t connection,
                  std::optional<RomId> requiredRom) noexcept;

/// Synthetic or derived copy requirement. Voltage limits are passive comparisons only.
struct CopyRequirement {
    std::uint32_t loadUa{};      ///< Maximum target current. The circuit supplies all other loads.
    std::uint32_t floorMv{};     ///< Minimum loaded device voltage in millivolts.
    std::uint32_t ceilingMv{};   ///< Maximum participant voltage including overshoot.
    std::uint32_t offsetUs{};    ///< Guaranteed time from trailing edge to programming start.
    std::uint32_t holdUs{};      ///< Full required duration after offset.
    WireSpeed speed{};           ///< Profile speed for reviewed copy admission.
    bool residualProof{};        ///< Typed copy has a separate residual-voltage proof. Ignored for raw calls.
};

/// Bounds at the device under load for this line and speed.
struct CopySupply {
    std::uint32_t availableUa{}; ///< Guaranteed deliverable current.
    std::uint32_t minimumMv{};   ///< Worst loaded minimum.
    std::uint32_t maximumMv{};   ///< Worst loaded maximum.
    std::optional<std::uint32_t> activationUs{}; ///< Latest switched floor from release. Zero if continuous.
    std::uint32_t capacityUs{};  ///< Longest autonomous timer setting from low release.
    WireSpeed speed{};           ///< Only valid for this verified mode.
};

/// Callback with no additional payload.
using Control = Reply (*)(void*, const Dispatch&);
/// Sole live owner query, safe even during power.
using OwnerQuery = OwnerState (*)(void*);
/// Sole passive backend snapshot.
using MasterQuery = MasterState (*)(void*);
/// Monotonic clock in microseconds.
using ClockQuery = std::uint32_t (*)(void*);
/// Latch uncertainty without touching the line or cancelling timers.
using Quarantine = void (*)(void*);
/// One binary argument, specific to the selected operation.
using BitControl = Reply (*)(void*, const Dispatch&, bool);
/// Minimum delay in microseconds.
using Delay = Reply (*)(void*, const Dispatch&, std::uint32_t);
/// Send bytes in order, least significant bit first.
using BlockWriter = Reply (*)(void*, const Dispatch&, const std::uint8_t*, std::size_t);
/// Receive bytes in order, least significant bit first.
using BlockReader = Reply (*)(void*, const Dispatch&, std::uint8_t*, std::size_t);
/// Change and verify slot timing.
using SpeedControl = Reply (*)(void*, const Dispatch&, WireSpeed);
/// Reserve the final bit and independent interval in microseconds.
using ArmCopy = Reply (*)(void*, const Dispatch&, bool, std::uint32_t);

/// Borrowed descriptor. Keep it immutable, with all contexts alive until safe
/// release. All callbacks are synchronous, independently bounded, non-reentrant,
/// and terminal even on errors. No retries, hidden recovery or retention of
/// arguments, buffers, peripheral references or outstanding DMA after return.
/// Owner, master and clock queries are passive and included in the bounds.
struct Transport {
    Line line{};                    ///< One physical route.
    void* context{};                ///< Borrowed backend context.
    void* ownerContext{};           ///< Borrowed authorization context.
    OwnerQuery owner{};             ///< Current owner state.
    MasterQuery master{};           ///< Current backend state.
    ClockQuery nowUs{};             ///< Job clock.
    std::uint32_t tickUs{};         ///< Timer quantum for minimum waits and holds.
    std::uint32_t callbackUs{};     ///< Worst callback including checkpoints, excluding explicit delays.
    std::uint32_t upstreamUs{};     ///< Maximum occupancy per callback, zero for no upstream bus.
    Control acquire{};              ///< Reserve master only, safe even during quarantine.
    Control unlock{};               ///< Drop only this lease after verified safe return.
    Quarantine quarantine{};        ///< Latch Uncertain across channels without disturbing power.
    Control recover{};              ///< Confirm safe idle under the retained lease, never issue a reset.
    Control reset{};                ///< Reset and observe presence independently of faults.
    Control readBit{};              ///< One sampled read slot.
    BitControl writeBit{};          ///< One output slot.
    Delay wait{};                   ///< Minimum rounded microseconds.
    std::size_t maxTxBytes{};       ///< Exact block maximum including framing, zero disables.
    std::size_t maxRxBytes{};       ///< Exact block maximum, zero disables.
    BlockWriter writeBlock{};       ///< Exact transmit callback.
    BlockReader readBlock{};        ///< Exact receive callback.
    bool triplet{};                 ///< Complete search command available.
    BitControl search{};            ///< Preference in, both samples and direction out.
    bool shared{};                  ///< One lease across selectable channels.
    Control select{};               ///< Configure and verify the reserved route.
    bool overdrive{};               ///< Speed changes available.
    SpeedControl speed{};           ///< Verified timing transition.
    bool activePullup{};            ///< Configurable APU, independent of copy power.
    BitControl apu{};               ///< Change and verify APU.
    bool switched{};                ///< Copy uses a switched low-impedance assist.
    bool autonomous{};              ///< Independent hold and bounded safe return despite host stalls.
    std::optional<CopySupply> supply{}; ///< Absent on ordinary read-only descriptors.
    ArmCopy arm{};                  ///< Reserve bit and rounded interval.
    Control disarm{};               ///< Confirm unused arm cancelled without sending a slot.
    Control finalSlot{};            ///< Emit only the reserved bit and start independent timing atomically.
    Control complete{};             ///< Confirm autonomous hold, release and recovery. Never cut power.
    const LineEnvelope* envelope{};  ///< Required by Bus. Borrow immutable through safe teardown.
    const CopyCircuit* circuit{};    ///< Required for every copy plan. Borrow immutable through safe teardown.
};

/// Conservative maximum usage of a resource in one job.
struct Occupancy {
    std::uint32_t totalUs{};   ///< Sum over the job.
    std::uint32_t longestUs{}; ///< Longest uninterrupted reservation.
};

/// Passive estimate or owner limits. Zero allows no use.
struct TransportBounds {
    std::uint32_t jobUs{};       ///< All calls, gaps and owner work.
    std::uint32_t blockingUs{};  ///< Entire synchronous call including cleanup.
    Occupancy wire{};            ///< Line reservation.
    Occupancy master{};          ///< Master lease, even between upstream transfers.
    Occupancy cpu{};             ///< Conservative exclusion for the entire call.
    Occupancy upstream{};        ///< Must release between callbacks.
    Occupancy power{};           ///< Arm through confirmed release, including a disputed disarm.
};

/// Synthetic profile for repeated equal calls. Counts are maxima per call.
struct TransportPlan {
    std::uint32_t calls{1};     ///< Number of synchronous calls in the job.
    std::uint32_t gapUs{};      ///< Owner work and scheduling between calls.
    std::uint32_t commands{};   ///< Ordinary callbacks, including three for a fallback triplet.
    std::uint32_t waitUs{};     ///< One additional minimum wait, zero omits it.
    std::optional<CopyRequirement> copy{}; ///< At most one terminal slot per call.
    bool borrowed{};            ///< Owner already reserves the configured route across the job.
    bool recovery{};            ///< Confirm safe state under retained or new ownership before route use.
};

/// Validate callbacks and compute resource bounds without calling the backend.
/// @param transport Immutable descriptor.
/// @param plan Maximum work.
/// @param bounds Replaced only on success.
/// @return Failure for missing, contradictory, insufficient or overflowing guarantees.
Status estimate(const Transport& transport, TransportPlan plan, TransportBounds& bounds) noexcept;

/// Checked callback boundary for one synchronous invocation. Serialize externally.
/// Always call finish, including after a failed open. Never copy a live call.
struct TransportCall {
    /// Fresh single-use call.
    TransportCall() = default;
    /// No duplicate reservation.
    TransportCall(const TransportCall&) = delete;
    /// No reassignment of a live call.
    TransportCall& operator=(const TransportCall&) = delete;

    /// @param transport Immutable descriptor borrowed through finish.
    /// @param plan Maximum work to admit before acquisition.
    /// @param limits Owner windows.
    /// @param deadline Original job deadline.
    /// @param connection Required connection generation.
    /// @param lease Unique non-null reservation key, live through recovery.
    /// @return Admission and acquisition or borrowed reservation check.
    Status open(const Transport& transport, TransportPlan plan, TransportBounds limits,
                Deadline deadline, std::uint64_t connection, const void* lease) noexcept;
    /// A temporary descriptor would expire before finish.
    Status open(const Transport&&, TransportPlan, TransportBounds,
                Deadline, std::uint64_t, const void*) noexcept = delete;
    /// @param present Valid only on success, false for clean absence.
    /// @return Reset observation status.
    Status reset(bool& present) noexcept;
    /// @param bit Updated only for one good sample.
    /// @return Read slot status.
    Status readBit(bool& bit) noexcept;
    /// @param bit Value to send.
    /// @return Write slot status.
    Status writeBit(bool bit) noexcept;
    /// @param bytes Borrowed destination. Discard the whole block on error.
    /// @param length Nonzero byte count within maxRxBytes.
    /// @return Exact receive status.
    Status readBlock(std::uint8_t* bytes, std::size_t length) noexcept;
    /// @param bytes Borrowed source.
    /// @param length Nonzero byte count within maxTxBytes.
    /// @return Exact transmit status.
    Status writeBlock(const std::uint8_t* bytes, std::size_t length) noexcept;
    /// @param preferred Branch on a discrepancy.
    /// @param bits Updated only for a valid completed search choice.
    /// @return NoDevice on 11. Never retry a dispatched command.
    Status triplet(bool preferred, Triplet& bits) noexcept;
    /// @param speed Participant-approved mode.
    /// @return Verified speed change status. Reserve a command to restore standard before finish.
    Status setSpeed(WireSpeed speed) noexcept;
    /// @param enabled Desired APU setting.
    /// @return Verified APU change status.
    Status setApu(bool enabled) noexcept;
    /// @return Completion of the admitted wait, at most once.
    Status wait() noexcept;
    /// @param bit Authorized final bit. No voltage or pulse control.
    /// @return Trigger and hold status. Does not verify memory completion.
    Status poweredBit(bool bit) noexcept;
    /// @return Unsent or Possible, including after malformed terminal evidence.
    CopyState effect() const noexcept { return effect_; }
    /// @return Terminal counts, first cause and independent cleanup result.
    Transfer finish() noexcept;

private:
    friend struct Session;
    const Transport* port_{};
    TransportPlan plan_{};
    Deadline job_{}, call_{};
    Dispatch request_{};
    Transfer result_{};
    std::uint64_t connection_{}, generation_{};
    std::optional<RomId> requiredRom_{};
    // Optional live owner conditions on a memory session. The caller
    // serializes updates with dispatch and keeps storage alive through finish.
    const bool* authorized_{};
    const std::uint64_t* liveRevision_{};
    std::uint64_t expectedRevision_{};
    WireSpeed speed_{};
    bool apu_{}, acquired_{}, unsafe_{}, sourceLost_{}, finished_{}, busy_{}, opened_{}, dispatched_{};
    std::uint32_t lastUs_{}, intervalUs_{}, releaseUs_{}, powerUs_{};
    CopyState effect_{};
    bool sent_{};
    // Raw calls admit one powered slot. Only a memory session can
    // reserve multiple intervals and authorize each row separately.
    std::size_t copiesLeft_{1};
    std::uint8_t* armIds_{}; // Memory session only, in consumed preimage storage.
    std::size_t armCount_{};
    bool completing_{}, cancelled_{};

    Status fail(Status status) noexcept;
    Status ownerStatus() noexcept;
    bool configured(const MasterState& state) const noexcept;
    Status checkpoint(Assist required, MasterState* snapshot = nullptr) noexcept;
    Status checkSession() noexcept;
    Status budget(std::uint32_t limitUs, std::uint32_t reserveUs = 0,
                  std::optional<std::uint32_t> start = {}) noexcept;
    bool prepare(ProtocolPhase phase, std::optional<WireSpeed> nextSpeed = {},
                 std::uint32_t followingSlots = 0) noexcept;
    Status clockStatus(std::uint32_t minimumUs = 0) noexcept;
    Status command(Reply reply, std::size_t count, bool sampled = false, bool search = false,
                   std::optional<bool> lastWrite = {}, const std::uint8_t* received = nullptr) noexcept;
    Status block(ProtocolPhase phase, const std::uint8_t* tx, std::uint8_t* rx, std::size_t length) noexcept;
    Status slot(bool read, bool& bit, std::uint32_t followingSlots = 0,
                bool* completed = nullptr) noexcept;
    Status transferSlots(const std::uint8_t* tx, std::uint8_t* rx, std::size_t length) noexcept;
    Status searchBit(bool preferred, Triplet& bits, bool requirePreferred) noexcept;
    Status cleanup(Control callback, std::optional<std::uint32_t> trigger = {},
                   std::optional<std::uint32_t> unlockStart = {}, bool badClock = false) noexcept;
    void quarantine(const MasterState& state) noexcept;
};

} // namespace onewireeeprom
