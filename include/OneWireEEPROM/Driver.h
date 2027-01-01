// SPDX-License-Identifier: MIT
#pragma once

/// @file
/// Synchronous targeted checks and passive diagnostics.

#include "OneWireEEPROM/Config.h"
#include "OneWireEEPROM/MemoryHelpers.h"
#include "OneWireEEPROM/Ds2430a.h"
#include "OneWireEEPROM/Ds28e04.h"

namespace onewireeeprom {

/// Per-binding health, independent of the current protocol phase.
enum class DriverState : std::uint8_t {
    Uninit,   ///< No successful check or fault yet.
    Ready,    ///< Successful targeted check including cleanup.
    Degraded, ///< Transport fault below threshold. Check again before access.
    Offline   ///< Absence or lockout. Requires explicit recovery.
};

/// Value copy for one claim. Generations are observations, never grants.
/// Counters count tracked calls for one target and saturate at UINT32_MAX.
struct SettingsSnapshot {
    bool available{}; ///< Current claim. False gives an empty snapshot.
    Config config{}; ///< Owner declaration, retained through absence.
    std::uint64_t epoch{}; ///< Bus binding at bind.
    std::uint64_t configuration{}; ///< Route configuration at bind.
    std::uint64_t connection{}; ///< Last tracked connection, zero if unknown.
    std::uint64_t generation{}; ///< Master generation at session entry, zero if unknown.
    bool initialized{}; ///< Target validated for this binding and generations.
    std::optional<bool> present{}; ///< Last tracked target observation, empty on fault.
    DriverState state{}; ///< Cached transport health.
    Status lastStatus{}; ///< Latest tracked result, initially Ok.
    Status lastError{}; ///< Latest tracked error, retained across success.
    std::uint32_t consecutiveFailures{}; ///< Consecutive transport faults.
    std::uint32_t totalFailures{}; ///< Transport faults.
    std::uint32_t totalSuccess{}; ///< Successful transport, including valid mismatches.
    std::uint32_t totalAbsences{}; ///< Confirmed absence with clean completion.
    std::optional<std::uint32_t> lastOkUs{}; ///< Last good transport sample, wrapping microseconds.
    std::optional<std::uint32_t> lastErrorUs{}; ///< Last error sample, wrapping microseconds.
};

/// One stationary driver per claimed ROM on a route. Externally serialize
/// all use. Supply a nonzero connection generation for each BusRequest.
/// No callback may re-enter. End before destroying the Bus.
struct Driver {
    /// Start unbound.
    Driver() = default;
    /// Claims cannot be duplicated.
    Driver(const Driver&) = delete;
    /// A binding cannot be reassigned.
    Driver& operator=(const Driver&) = delete;

    /// @param bus Borrowed stationary Bus.
    /// @param config Valid owner declaration and threshold.
    /// @return No callbacks. Failure preserves the previous binding.
    /// A repeated bind to the same target keeps history and any lockout.
    Status bind(Bus& bus, Config config) noexcept;
    /// @param recovery Include safe release and route restoration.
    /// @param borrowed Caller holds a valid reservation.
    /// @param bounds Replaced on success with one targeted check's worst case.
    /// @return Passive estimate for the current binding.
    Status estimateCheck(bool recovery, bool borrowed, TransportBounds& bounds) const noexcept;
    /// @param request Owner admission for one targeted check.
    /// @return One tracked Search ROM result. Offline requires recover.
    Transfer initialize(BusRequest request) noexcept;
    /// @param bus Borrowed stationary Bus.
    /// @param config Copied as for bind.
    /// @param request Owner admission for initialize.
    /// @return Bind then initialize. A failed check leaves the claim in place.
    Transfer begin(Bus& bus, Config config, BusRequest request) noexcept;
    /// @param request Owner admission for one targeted check.
    /// @return Observation only. Firmware must withhold access on doubt.
    Transfer probe(BusRequest request) noexcept;
    /// @param request Admission including recovery, under one lease.
    /// @return Safe release, targeted reset and search, then cleanup.
    /// Never retries or resolves an earlier write.
    Transfer recover(BusRequest request) noexcept;
    /// @param request Proposed memory job for this initialized target.
    /// @param grant Current owner permission for the operation and extent.
    /// @return Preflight only. Queries live authority and master without
    /// wire traffic. No reservation, selection or permission to send bytes.
    /// For Capture this checks the register and lock grant. Preflight the
    /// separate EEPROM grant with a full ordinary Corroborate request.
    /// Unexpected power on an unreserved master latches quarantine.
    Status checkAccess(const MemoryRequest& request, const MemoryGrant& grant) const noexcept;
    /// @param job Original deadline, reservation and limits sized by planMemory.
    /// @param request Ordinary span on a compiled readable profile. Read by default.
    /// Corroborate uses addressed CRC pages on DS28EC20/A, TI and EPROM, paired reads elsewhere.
    /// EPROM Read checks F0 twice or through memory end. ReadControls takes one aligned AA page.
    /// TI Read and Corroborate require full-page authority and CRC workspace.
    /// TI ReadControls uses this entry for a contiguous defined status span.
    /// DS2433 reads replace TA. DS24B33/A can also overwrite the scratchpad, even on interruption.
    /// @param grant Current permission covering the complete physical extent.
    /// @param buffer Exclusive caller storage until synchronous return.
    /// @return One tracked result. Empty spans require no traffic. On failure
    /// inspect the valid prefix separately and discard any proposed snapshot.
    MemoryRead read(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                    ReadBuffer buffer) noexcept;
    /// @param job One reservation and deadline for every hop and cleanup.
    /// @param request ReadTmex with a nonzero total hop limit and page-aligned data partition.
    /// @param grant Cover the partition, redirect storage and any redirect locks.
    /// @param buffer Disjoint output and planned scratch, live through cleanup.
    /// @param trace Exclusive caller storage, disjoint from request, grant and buffers.
    /// @return Logical prefix and source evidence. Physical addresses are in trace.
    MemoryRead readTmex(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                        ReadBuffer buffer, TmexTrace& trace) noexcept;
    /// @copydoc read
    /// The nonempty request must fit one programming unit.
    MemoryRead readOnce(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                        ReadBuffer buffer) noexcept;
    /// @param job Original deadline and reservation.
    /// @param request Ordinary Read or Corroborate for one byte.
    /// @param grant Current read authority for the full planned extent.
    /// @param value Output byte published only after complete success.
    /// @param workspace Scratch from planMemory.
    /// @return Range evidence through cleanup.
    MemoryRead readByte(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                        std::uint8_t& value, ReadWorkspace workspace = {}) noexcept;
    /// @param job Original deadline and reservation.
    /// @param request Ordinary Corroborate for the complete checksum range.
    /// @param grant Current read authority for the full planned extent.
    /// @param value Final CRC32 of the ascending requested bytes published only after complete success.
    /// @param workspace Scratch from planMemory.
    /// @return Range evidence through cleanup. A valid empty range yields zero without traffic.
    MemoryRead crc32(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                     std::uint32_t& value, ReadWorkspace workspace = {}) noexcept;
    /// @tparam Order Explicit storage byte order.
    /// @tparam T Fixed-width integer, bool, float or double.
    /// @param job Original deadline and reservation.
    /// @param request Ordinary Read or Corroborate of exactly the encoded width.
    /// @param grant Current authority for the full planned extent.
    /// @param value Output published only after complete success.
    /// @param workspace Scratch from planMemory.
    /// @return Range read evidence, or passive refusal for unsupported representation or width.
    template<ByteOrder Order, class T>
    MemoryRead readValue(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                         T& value, ReadWorkspace workspace = {}) noexcept {
        constexpr auto width = std::is_same_v<T, bool> ? 1u : sizeof(T);
        // Bound temporary storage even for a rejected representation.
        std::array<std::uint8_t, sizeof(std::uint64_t)> bytes{};
        const auto read = readScalar(job, request, grant, {bytes.data(), width, workspace.data, workspace.capacity},
                                     &value, sizeof value, scalarEncodingSupported<T>());
        if (read.status().ok()) decodeScalar<Order>(bytes.data(), value);
        return read;
    }

    /// @param job Original deadline and reservation.
    /// @param request Ordinary Corroborate for the complete comparison.
    /// @param grant Read authority for all touched units.
    /// @param expected Immutable bytes in request order.
    /// @param length Capacity of expected in bytes.
    /// @param workspace Disjoint scratch from planMemory.
    /// @return Comparison through cleanup, with no programming.
    MemoryVerify verify(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                        const std::uint8_t* expected, std::size_t length, ReadWorkspace workspace) noexcept;
    /// @copydoc verify
    /// The nonempty request must fit one programming unit.
    MemoryVerify verifyOnce(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                            const std::uint8_t* expected, std::size_t length, ReadWorkspace workspace) noexcept;
    /// @param job Original deadline and limits for the whole plan, including all possible copies.
    /// @param request Ordinary Edit on an original DS2431 with known marking.
    /// @param grant Current permission for every exposed row, controls and copy budget.
    /// @param history Expected control row and binding covering the edit.
    /// @param storage Disjoint payload, scratch and constructed records sized by planMemory.
    /// Optional expected bytes cover the entire risk range in address order. Keep all
    /// inputs immutable and outputs exclusive through return.
    /// @return Progress, wear and absolute chip ranges. When risk is unknown,
    /// the request retains its original partition-relative span. Empty edits send nothing.
    /// After admission inspect the first plan.records slots even on failure. No replay.
    WriteResult write(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                      const ControlCheck& history, MemoryStorage storage) noexcept;
    /// @param job Whole-operation reservation and deadline.
    /// @param request Standard Edit on DS24B33/A, DS2430A, DS28E04-100 or DS28EC20/A.
    /// @param grant Cover every page and copy. DS28EC20/A and DS28E04-100 also require protectionScope and the register page.
    /// @param storage Disjoint immutable payload, scratch and records sized by planMemory.
    /// Optional expected bytes cover every whole page in address order.
    /// @return Caller progress and whole-page effects. An equal page costs no copy.
    /// A failed copy can leave all 32 bytes uncertain. Never retry automatically.
    WriteResult write(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                      MemoryStorage storage) noexcept;
    /// @param job Original deadline and reservation for the whole edit.
    /// @param request Ordinary Edit covering the complete range.
    /// @param grant Authority for all exposed units and any control read.
    /// @param storage Scratch, optional expected image and records from planMemory. Supply the immutable payload as well.
    /// @param history DS2431 control history. Pass null for all other parts.
    /// @return Verified edit including equal skips, copy attempts and readback results.
    WriteResult update(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                       MemoryStorage storage, const ControlCheck* history = nullptr) noexcept;
    /// @copydoc update
    WriteResult writeVerify(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                            MemoryStorage storage, const ControlCheck* history = nullptr) noexcept;
    /// @copydoc update
    /// The nonempty request must fit one programming unit. Set storage.expected and its capacity
    /// to compare the entire immutable unit against the final corroborated preimage.
    WriteResult writeOnce(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                          MemoryStorage storage, const ControlCheck* history = nullptr) noexcept;
    /// @param job Original deadline and reservation for the whole edit.
    /// @param request Ordinary Edit of exactly one byte.
    /// @param grant Authority for all exposed units and any control read.
    /// @param value Desired byte.
    /// @param storage Scratch, optional expected image and records from planMemory. Payload fields are replaced.
    /// @param history DS2431 control history. Pass null for all other parts.
    /// @return Verified edit including equal skips, copy attempts and readback results.
    WriteResult writeByte(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                          std::uint8_t value, MemoryStorage storage, const ControlCheck* history = nullptr) noexcept;
    /// @copydoc writeByte
    WriteResult updateByte(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                           std::uint8_t value, MemoryStorage storage, const ControlCheck* history = nullptr) noexcept;
    /// @param job Original deadline and reservation for the whole edit.
    /// @param request Ordinary Edit covering the complete range.
    /// @param grant Authority for all exposed units and any control read.
    /// @param value Desired byte.
    /// @param storage Scratch, optional expected image and records from planMemory. Leave the payload empty.
    /// @param history DS2431 control history. Pass null for all other parts.
    /// @return Verified edit including equal skips, copy attempts and readback results.
    WriteResult fill(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                     std::uint8_t value, MemoryStorage storage, const ControlCheck* history = nullptr) noexcept;
    /// @copydoc fill
    WriteResult fillVerify(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                           std::uint8_t value, MemoryStorage storage, const ControlCheck* history = nullptr) noexcept;
    /// @tparam Order Explicit storage byte order.
    /// @tparam T Fixed-width integer, bool, float or double.
    /// @param job Original deadline and reservation.
    /// @param request Ordinary Edit of exactly the encoded width.
    /// @param grant Authority for all exposed units and any control read.
    /// @param value Desired scalar.
    /// @param storage Scratch, optional expected image and records from planMemory. Payload fields are replaced.
    /// @param history DS2431 control history. Pass null for all other parts.
    /// @return Verified edit or passive refusal for an unsupported representation or width.
    template<ByteOrder Order, class T>
    WriteResult writeValue(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                           const T& value, MemoryStorage storage, const ControlCheck* history = nullptr) noexcept {
        constexpr auto width = std::is_same_v<T, bool> ? 1u : sizeof(T);
        std::array<std::uint8_t, sizeof(std::uint64_t)> bytes{};
        const auto status = encodeScalar<Order>(value, bytes.data());
        if (!status.ok() || request.span.length != width) {
            // A refused scalar still has the same exposure as its explicit
            // edit when the profile and partition resolve. No callbacks.
            MemoryPlan plan{};
            planMemory(request, plan);
            const auto cause = status.ok() ? Status::Error(Err::InvalidArgument, "Incorrect scalar width") : status;
            return {plan.risk ? plan.physical : request.span, plan.risk, {cause}};
        }
        storage.payload = bytes.data();
        storage.payloadBytes = width;
        return update(job, request, grant, storage, history);
    }
    /// @param job Whole-operation reservation and deadline.
    /// @param request Recover on the entire original DS24B33 page, with a bounded owner gap.
    /// @param permit Fresh authority and durable acknowledgements for this attempt.
    /// @param recovery One stationary sequence bound to the original interrupted copy.
    /// @param storage Original intended payload, expected current page, disjoint workspace and
    /// two constructed records. Keep record zero intact between calls. Use planMemory for sizes.
    /// @return One attempt only. Inspect recovery.mismatch() after cleanup. Persist each result
    /// before any further reservation. Keep the same borrowed lease and deadline throughout.
    /// Never replay an uncertain attempt or change the original result.
    WriteResult recoverPage(BusRequest job, const MemoryRequest& request, const RecoveryPermit& permit,
                            PageRecovery& recovery, MemoryStorage storage) noexcept;
    /// @param job Whole-operation reservation and deadline.
    /// @param request Prepare on exactly one open page. Destructively program every row to FFh.
    /// @param permit Separate one-shot authority and live page revision.
    /// @param storage Four records and scratch sized by planMemory. No payload.
    /// @return Progress and D027 history. Never activates emulation.
    PreparedPage prepareEmulation(BusRequest job, const MemoryRequest& request, ProtectionPermit& permit,
                                  MemoryStorage storage) noexcept;
    /// @param job Whole-operation reservation and deadline.
    /// @param change Permanent emulation of one unchanged prepared page.
    /// @param permit New authority for register programming and the affected page permission.
    /// @param storage One record and scratch sized by planMemory. No payload.
    /// @return Register outcome. Never replay after uncertainty.
    ProtectionResult permanentlyActivateEmulation(BusRequest job, const EmulationActivation& change,
                                                   ProtectionPermit& permit, MemoryStorage storage) noexcept;
    /// @param job Whole-operation reservation and deadline.
    /// @param change Permanent protection for one open page.
    /// @param permit One-shot register and page permission authority.
    /// @param storage One record and scratch sized by planMemory. No payload.
    /// @return Register outcome. Never replay after uncertainty.
    ProtectionResult permanentlyProtectPage(BusRequest job, const PageProtection& change,
                                             ProtectionPermit& permit, MemoryStorage storage) noexcept;
    /// @param job Whole-operation reservation and deadline.
    /// @param change Final permanent lock on register copies and protected-page refresh.
    /// @param permit One-shot authority for this exact final configuration.
    /// @param storage One record and scratch sized by planMemory. No payload.
    /// @return Register outcome. Never replay after uncertainty.
    ProtectionResult permanentlyLockCopies(BusRequest job, const CopyLock& change,
                                            ProtectionPermit& permit, MemoryStorage storage) noexcept;
    /// @param job Whole-operation reservation and deadline.
    /// @param request EditUser within 0086h and 0087h only.
    /// @param permit One-shot authority for the register row.
    /// @param storage User input, one record and scratch sized by planMemory.
    /// @return Verified edit or refusal, including factory and copy locks.
    ProtectionResult editUserBytes(BusRequest job, const MemoryRequest& request, ProtectionPermit& permit,
                                    MemoryStorage storage) noexcept;
    /// @param job Whole-operation reservation and deadline.
    /// @param request EditEmulated within one active page. Bit clearing is permanent.
    /// @param permit One-shot authority for the exact data change.
    /// @param storage Desired bytes, records and scratch sized by planMemory.
    /// @return Verified progress or first failure. Never replay after uncertainty.
    ProtectionResult editEmulated(BusRequest job, const MemoryRequest& request, ProtectionPermit& permit,
                                   MemoryStorage storage) noexcept;
    /// @param job Original deadline and limits for one paired control read.
    /// @param request ReadControls covering DS2431 or DS28E07 0080h through 0087h.
    /// @param grant Current read permission for the entire register row.
    /// @param workspace Writable comparison buffer disjoint from all inputs through return.
    /// @param check Optional immutable owner record and proposed ordinary span.
    /// @return Fresh inspection and separate protection decision. No copy permission.
    ControlRead readControls(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                             std::array<std::uint8_t, 8>& workspace,
                             const ControlCheck* check = nullptr) noexcept;
    /// @param job One reservation and deadline covering the lock pair.
    /// @param request ReadLock on Lock byte zero.
    /// @param grant Exact lock inspection permission.
    /// @return Corroborated status only. No application data.
    Ds2430aRead readLock(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant) noexcept;
    /// @param job One reservation and deadline for the entire observation.
    /// @param request ReadApplication on Otp bytes zero through seven.
    /// @param grant Full register and additional Lock byte permission.
    /// @return Corroborated data with explicit volatile or persistent origin.
    Ds2430aRead readApplication(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant) noexcept;
    /// @param job One reservation and deadline for both regions and status.
    /// @param request Capture on Otp bytes zero through seven.
    /// @param grant Capture permission over the register and additional Lock byte.
    /// @param eeprom Separate Corroborate grant over all ordinary bytes at the same source.
    /// @return Read-only capture. Discard both regions on any failure.
    Ds2430aRead captureDs2430a(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                              const MemoryGrant& eeprom) noexcept;
    /// @param job Whole-operation reservation and deadline including release and verification.
    /// @param request CopyAndLock on Otp bytes zero through seven.
    /// @param permit Separate permission consumed before opening. Never replay a possible copy.
    /// @return Permanent register and lock evidence, independent of ordinary EEPROM.
    ApplicationResult copyAndLock(BusRequest job, const MemoryRequest& request, ApplicationPermit& permit) noexcept;

    /// @param job Original deadline and limits for both F0 reads.
    /// @param request ReadControls covering DS28EC20 registers 0A00h through 0A1Fh.
    /// @param grant Current read permission for the entire register page.
    /// @param workspace Writable comparison buffer disjoint from inputs until return.
    /// @return Paired controls and lock state. No copy permission.
    BlockControls readBlockControls(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                                     std::array<std::uint8_t, 32>& workspace) noexcept;
    /// @param job Whole-operation reservation and deadline.
    /// @param change Permanent 55h protection of one DS28EC20 block.
    /// @param permit One-shot approval for the register page and exactly one block.
    /// @param storage One record, scratch and the expected 32 register bytes. No payload.
    /// @return Register page risk and affected block. Never replay after uncertainty.
    ProtectionResult permanentlyProtectBlock(BusRequest job, const BlockProtection& change,
                                              ProtectionPermit& permit, MemoryStorage storage) noexcept;
    /// @param job Original deadline and limits for both F0 reads.
    /// @param request ReadControls covering DS28E04-100 registers 0200h through 021Fh.
    /// @param grant Current read permission for the entire register page.
    /// @param workspace Disjoint comparison storage through return.
    /// @return Paired controls and lock state. No permission to change protection.
    PageControls readPageControls(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                                  std::array<std::uint8_t, 32>& workspace) noexcept;
    /// @param request Exact DS28E04-100 operation with any sample storage.
    /// @param borrowed True if the caller already holds the reservation.
    /// @param bounds Replaced on success with limits for one entire call.
    /// @return Passive cost status for this binding. No grant or traffic.
    Status estimatePio(PioRequest request, bool borrowed, TransportBounds& bounds) const noexcept;
    /// @param job One reservation and deadline covering the estimate.
    /// @param request Explicit command, parameters and any exclusive storage.
    /// @param grant Current permission for this command and all affected channels.
    /// @return Inspect transfer.status() and effect separately. Conditional NoDevice is no hit.
    PioResult pio(BusRequest job, PioRequest request, PioGrant grant) noexcept;
    /// @return Drop this claim and cache. Retry after an active session ends.
    Status end() noexcept;

    /// @return True while this driver holds its claim on the current Bus epoch.
    bool isBound() const noexcept;
    /// @param source Expected attachment, route, ROM, profile and window. Content is independent.
    /// @param generation Expected master generation.
    /// @return Passive comparison with the last tracked session, independent of health.
    bool isCurrent(const MemorySource& source, std::uint64_t generation) const noexcept;
    /// @return Successful initialization on this binding, subject to live checks.
    bool isInitialized() const noexcept;
    /// @return Cached positive observation with Ready health.
    bool isOnline() const noexcept;
    /// @return Cached health or Uninit without a current claim.
    DriverState state() const noexcept;
    /// @return Latest tracked result, initially Ok.
    Status lastStatus() const noexcept;
    /// @return Latest tracked error, initially Ok.
    Status lastError() const noexcept;
    /// @return Independent passive copy. No queries, traffic or health update.
    SettingsSnapshot getSettings() const;

private:
    Claim claim_{};
    SettingsSnapshot settings_{};
    mutable bool busy_{};

    MemoryRead runRead(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                       ReadBuffer buffer, bool controls, bool once = false,
                       struct ReadSink* sink = nullptr) noexcept;
    MemoryRead readScalar(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                          ReadBuffer buffer, void* output, std::size_t outputBytes, bool supported) noexcept;
    MemoryVerify runVerify(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                           const std::uint8_t* expected, std::size_t length, ReadWorkspace workspace,
                           bool once) noexcept;
    ProtectionResult runWrite(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                               const ControlCheck* history, MemoryStorage storage, struct Provision* provision,
                               bool once = false, std::optional<std::uint8_t> fillByte = {}) noexcept;
    Ds2430aRead inspectDs2430a(BusRequest job, const MemoryRequest& request, const MemoryGrant& grant,
                               MemoryOp operation, const MemoryGrant* eeprom) noexcept;
    Status checkBinding(const MemorySource& source) const noexcept;
    Transfer check(BusRequest request, bool recovery) noexcept;
};

// Keep disabled calls linkable without pulling optional entry points into the core.
#if !ONEWIRE_EEPROM_PROFILE_DS28E04
inline PageControls Driver::readPageControls(BusRequest, const MemoryRequest& request, const MemoryGrant&,
                                       std::array<std::uint8_t, 32>&) noexcept {
    PageControls view{};
    view.read.source = request.source;
    view.read.result.requested = request.span.length;
    view.read.result.transfer.primary = Status::Error(Err::UnsupportedProfile, "Unsupported exact profile or operation");
    return view;
}

inline Status Driver::estimatePio(PioRequest, bool, TransportBounds&) const noexcept { return Status::Error(Err::UnsupportedProfile, "Unsupported exact profile or operation"); }
inline PioResult Driver::pio(BusRequest, PioRequest, PioGrant) noexcept { return {{Status::Error(Err::UnsupportedProfile, "Unsupported exact profile or operation")}}; }
#endif
#if !ONEWIRE_EEPROM_EPROM_READ
inline MemoryRead Driver::readTmex(BusRequest, const MemoryRequest& request, const MemoryGrant&,
                                   ReadBuffer, TmexTrace&) noexcept {
    constexpr auto unsupported = Status::Error(Err::UnsupportedProfile, "Unsupported exact profile or operation");
    return {{request.span.length, 0, {unsupported}}, request.source};
}
#endif

} // namespace onewireeeprom
