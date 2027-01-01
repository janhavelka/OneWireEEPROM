// SPDX-License-Identifier: MIT
#pragma once

/// @file
/// Exact memory ranges, admission, caller storage and read evidence.

#include "OneWireEEPROM/Bus.h"
#include "OneWireEEPROM/Profile.h"

namespace onewireeeprom {

/// Independent address spaces. Ordinary operations cannot cross into controls.
enum class RegionKind : std::uint8_t {
    Ordinary, ///< User data, potentially partitioned by the caller.
    Control,  ///< Register row or defined TI status fields. Separate authority required.
    Otp,      ///< No direct OTP address space on either initial part.
    Reserved, ///< Inaccessible, including DS2431 0088h through 008Fh.
    Lock      ///< DS2430A application lock status byte.
};

/// A caller partition within one chip address space.
struct Region {
    RegionKind kind{}; ///< Independent region policy.
    Range physical{};  ///< Chip origin and length in bytes.
};

/// The reason for splitting a request.
enum class Boundary : std::uint8_t {
    Page,        ///< Logical page.
    Scratchpad,  ///< Staging boundary.
    Programming, ///< Whole physical exposure under driver policy.
    Protection   ///< Ordinary data block governed by a single protection control byte.
};

/// One step. Coordinates are absolute chip bytes, even for partitions.
struct Unit {
    Range physical{};        ///< Complete unit, including neighbors outside a partition.
    std::size_t alignment{}; ///< Unit start alignment in bytes.
    Range slice{};           ///< Covered bytes. Advance by this length.
};

/// @param profile Immutable record returned by resolveProfile.
/// @param region Partition within one implemented address space.
/// @param offset Partition-relative byte offset, including one past the end for zero bytes.
/// @param length Requested bytes.
/// @param physical Replaced on success with absolute chip coordinates.
/// @return Range validity only. No authority follows.
Status checkRange(const Profile& profile, Region region, std::size_t offset,
                  std::size_t length, Range& physical) noexcept;

/// @param profile Immutable record returned by resolveProfile.
/// @param region Caller partition.
/// @param offset Next offset relative to the partition.
/// @param remainingBytes Entire unprocessed length.
/// @param boundary Which hardware or driver unit to report.
/// @param unit Replaced on success. Empty only for an empty request.
/// @return Failure leaves the output unchanged. Check every neighbor before mutation.
Status nextUnit(const Profile& profile, Region region, std::size_t offset,
                std::size_t remainingBytes, Boundary boundary, Unit& unit) noexcept;

/// Intent determines acquisition counts, collateral effects and copy limits.
enum class MemoryOp : std::uint8_t {
    Read,          ///< Raw on original parts. DS28E54 pairs full rows. TI uses A5. EPROM checks F0 twice or through memory end.
    Corroborate,   ///< Two reads per unit or a fresh addressed page CRC.
    ReadControls,  ///< Paired controls or one addressed EPROM status frame.
    Edit,          ///< Ordinary data, with whole-unit preservation and verification.
    Prepare,       ///< DS2431 program an entire page to FFh, including equal rows.
    Activate,      ///< DS2431 change one page permission via its control byte.
    Recover,       ///< Original DS24B33 interrupted page, at most two further copies.
    ProtectPage,   ///< Permanent page protection, with the exact profile encoding.
    LockCopies,    ///< Final lock of the protection controls.
    EditUser,      ///< DS2431 or DS28E54 user bytes only, subject to factory and copy protection.
    EditEmulated,  ///< One emulated DS2431 page, clearing bits only.
    ReadLock,      ///< DS2430A lock status pair.
    ReadApplication, ///< DS2430A complete register with lock evidence.
    Capture,       ///< DS2430A register and lock plus separately granted corroborated EEPROM.
    CopyAndLock,   ///< DS2430A irreversible application register and lock only.
    ProtectBlock,  ///< Permanently set one DS28EC20 block control to 55h.
    ReadTmex       ///< Resolve complemented EPROM links under explicit data and status authority.
};

/// @param profile Immutable exact record from the compiled registry.
/// @param operation Requested public memory operation.
/// @return Whether the implementation is compiled for this record.
/// Still requires live admission, authority and operation-specific evidence.
bool supportsOperation(const Profile& profile, MemoryOp operation) noexcept;

/// Owner record for the target in the reviewed population. The envelope
/// covers all permitted peers, loads, timing errors and voltage extrema.
struct OperatingWindow {
    std::uint64_t envelopeId{}; ///< Same nonzero record as the bound backend.
    ProfileId participant{};    ///< Exact target admitted by that record.
    std::uint32_t minimumMv{};  ///< Lowest device supply in millivolts.
    std::uint32_t maximumMv{};  ///< Highest device supply in millivolts.
    std::int16_t minimumC{};    ///< Coldest operating temperature in degrees Celsius.
    std::int16_t maximumC{};    ///< Hottest operating temperature in degrees Celsius.
};

/// Immutable identity for one request. Keep the Bus alive throughout.
struct MemorySource {
    BusBinding binding{};   ///< Stationary Bus and current epoch.
    Line route{};           ///< Backend, channel and configuration generation.
    std::uint64_t connection{}; ///< Owner generation for this attachment.
    RomId rom{};            ///< Complete wire identity.
    Identity identity{};    ///< Owner-declared exact silicon.
    OperatingWindow window{}; ///< Reviewed conditions on this route.
    std::uint64_t content{}; ///< Owner change counter. Zero disallows reusing observations.
};

/// Caller storage for one synchronous read. Keep both ranges writable
/// and exclusive through cleanup, separate from each other, the request
/// and the grant.
struct ReadBuffer {
    std::uint8_t* data{};      ///< Destination. Only the valid prefix has checked data.
    std::size_t capacity{};    ///< Destination bytes. Zero permits a null pointer.
    std::uint8_t* workspace{}; ///< Temporary images for independent acquisitions.
    std::size_t workspaceBytes{}; ///< Available scratch bytes, as sized by planMemory.
};

/// Caller-owned scratch for corroborated helper reads. Keep it disjoint from other inputs and outputs.
struct ReadWorkspace {
    std::uint8_t* data{};   ///< Writable scratch, null for zero bytes.
    std::size_t capacity{}; ///< Capacity from planMemory.
};

/// Participation evidence, independent of payload integrity.
enum class ReadOrigin : std::uint8_t {
    Unknown, ///< No complete evidence for the acquisition or source lost.
    Targeted ///< Fresh full-ROM checks before and after the acquired bytes.
};

/// Integrity of the credited prefix.
enum class ReadIntegrity : std::uint8_t {
    None,        ///< Raw bytes or no validated prefix.
    Corroborated, ///< Two independently addressed, matching reads.
    PageCrc       ///< Fresh CRC coverage of command, address and the complete acquired extent.
};

/// Result for one data or control read. Never publish a failed call as a snapshot.
/// Keep the Bus alive when comparing the saved source with a live binding.
struct MemoryRead {
    ReadResult result{};   ///< Counts, caller-relative valid prefix, failure and cleanup.
    MemorySource source{}; ///< Requested ROM, profile, route and owner generations.
    Range physical{};      ///< Requested chip bytes once the range resolves.
    Range extent{};        ///< Required physical bytes including corroboration neighbors.
    std::uint64_t generation{}; ///< Master generation at entry, zero without a session.
    std::size_t acquisitions{}; ///< Complete bracketed frames, including conflicting ones.
    ReadOrigin origin{};   ///< Participation through the last attempted acquisition.
    ReadIntegrity integrity{}; ///< Integrity of validPrefix only.
    std::optional<std::uint8_t> erasedByte{}; ///< Sourced factory value or unknown, independent of data.

    /// @return Success only after all requested bytes and successful cleanup.
    Status status() const noexcept { return result.status(); }
};

/// Evidence for an ordinary comparison, including the first differing requested byte when conclusive.
struct MemoryVerify {
    MemoryRead read{};                   ///< Whole-unit evidence and request-relative prefix by matching slice.
    std::optional<Mismatch> mismatch{}; ///< Offset relative to the request start. Absent for conflicting reads.

    /// @return Success only if every slice matches and cleanup succeeds.
    Status status() const noexcept { return read.status(); }
};

/// Protection observations describe an extent. They never authorize a copy.
enum class Protection : std::uint8_t {
    Unknown,      ///< No current observation covering the whole extent.
    NoControls,   ///< The part has no protection controls.
    Open,         ///< Observed open.
    Protected,    ///< Write protection observed.
    Emulated,     ///< EPROM emulation observed.
    Locked        ///< Final copy lock observed.
};

/// Paired DS28EC20 register page. Inspect fields only after status succeeds.
struct BlockControls {
    MemoryRead read{}; ///< Physical counts, source and cleanup for both F0 reads.
    std::array<std::uint8_t, 32> raw{}; ///< Bytes 0A00h through 0A1Fh in address order.
    std::array<Protection, 10> blocks{}; ///< Open, Protected or Emulated per eight-page block.
    bool blockLock{}; ///< Copy protection on write-protected blocks only.
    bool registerLock{}; ///< Copy protection on the entire register page.

    /// @return Failure on missing or inconsistent paired evidence.
    Status status() const noexcept;
};

/// Meaning of control bytes 0086h and 0087h, independent of the copy lock.
enum class UserField : std::uint8_t {
    Unknown,        ///< Factory byte outside the documented patterns.
    UserBytes,      ///< Factory 55h. Both bytes are subject to the copy lock.
    ManufacturerId  ///< Factory AAh. Both bytes are read-only.
};

/// Optional owner record for evaluating a proposed ordinary edit.
/// Supply only with known lock history for this exact source and row.
/// This is neither a grant nor evidence of FFh programming.
struct ControlCheck {
    MemorySource source{}; ///< Include a nonzero owner content revision.
    std::uint64_t generation{}; ///< Master generation covered by the record.
    std::array<std::uint8_t, 8> expected{}; ///< All eight expected control bytes in address order.
    Range ordinary{}; ///< Nonempty proposed range in absolute ordinary chip bytes.
};

/// On failure keep only read diagnostics and the valid raw prefix. Never publish a failed snapshot.
/// Hardware capabilities describe the observed bits alone and confer no authority.
struct ControlRead {
    MemoryRead read{}; ///< Paired acquisition, exact source and terminal cleanup.
    std::array<std::uint8_t, 8> raw{}; ///< 0080h through 0087h, including factory and both user or ID bytes.
    std::array<Protection, 4> pages{}; ///< In address order. Protected and Emulated freeze their own controls.
    bool copyLocked{}; ///< 0084h prevents register copies and any supported protected-page refresh.
    UserField field{}; ///< Meaning of the last two bytes from read-only 0085h.
    bool userWritable{}; ///< Both user bytes permit changes at the silicon level.
    Range ordinary{}; ///< Proposed ordinary range if a check was supplied.
    Status editStatus{Status::Error(Err::Protected, "No control history")}; ///< Protection check only, never reusable.

    /// @return First read or cleanup error, or Protocol for missing paired row evidence.
    /// A successful inspection is independent of the edit decision.
    Status status() const noexcept;
    /// @param page Zero-based ordinary page number.
    /// @return Hardware permits identical refresh of this protected page.
    /// Separate authorization and fresh evidence would still be required.
    bool refreshPossible(std::size_t page) const noexcept;
};

/// Result of a corroborated, decoded control read for a specific scope.
struct ControlObservation {
    MemorySource source{}; ///< Exact source including nonzero content revision.
    Region region{};       ///< Physical extent to which the observation applies.
    Protection state{};    ///< Decoded control state for the whole extent.
};

/// All offsets are partition-relative until checked by checkRange.
struct MemoryRequest {
    MemorySource source{}; ///< Immutable owner binding.
    MemoryOp operation{};  ///< One explicit operation, never an implicit retry.
    Region region{};       ///< Physical partition within one address space.
    Range span{};          ///< Caller byte request relative to that partition.
    bool borrowed{};       ///< Hold the owner's reserved wire and master across calls.
    std::uint32_t gapUs{}; ///< Maximum owner work between D036 attempts, zero otherwise.
    std::uint16_t hopLimit{}; ///< ReadTmex only. Maximum total physical visits including terminal pages.
    std::uint8_t protectionPage{0xff}; ///< DS28E05 ProtectPage only, page 0 through 6. Otherwise leave unset.
};

/// Physical block scope, independent of the page and control grants.
struct BlockScope {
    Range blocks{}; ///< Whole touched ordinary blocks, including the final short block.
    Range lock{};   ///< TI block lock or EPROM redirect lock map. Empty when absent.
};

/// Passive worst case. A successful calculation does not enable I/O.
struct MemoryPlan {
    const Profile* profile{};     ///< Static record including geometry and implemented paths.
    Range physical{};             ///< Absolute caller bytes.
    Range extent{};               ///< Primary physical bytes to read, including preservation or corroboration.
    Unit first{};                 ///< First programming unit and caller slice, including on reads.
    std::optional<Range> risk{};  ///< Whole primary mutation extent. Absent if unresolved.
    std::optional<Region> additional{}; ///< Required control read or page permission change.
    Protection protection{};      ///< Source-bound observation, unknown or no controls.
    std::size_t acquisitions{};   ///< Total bracketed Read Memory frames including verification.
    std::size_t copies{};         ///< Maximum additional attempts, including repeated units.
    std::size_t workspaceBytes{}; ///< Byte-aligned private scratch, excluding payload and records.
    std::size_t records{};        ///< Required UnitResult slots, one per potential copy.
    std::size_t recordAlignment{alignof(UnitResult)}; ///< Byte alignment of the record array.
    std::uint32_t commandsPerCall{}; ///< Worst ordinary callback count for one synchronous call.
    std::optional<CopyRequirement> copy{}; ///< Required target power per potential trigger.
    TransportBounds bounds{};     ///< Complete job, including all copies, gaps and cleanup.
    RegionKind regionKind{};      ///< Requested address space of physical, extent and risk.
    std::size_t recoveryBytes{};  ///< D036 record, sequence (including mismatch), permit and continuity counter.
    BlockScope protectionScope{}; ///< Blocks and any separate lock byte required for preflight.
};

/// @param request Binding, partition and intent. Serialize with rebinding.
/// @param plan Replaced on every call. Known exposure survives later refusal.
/// @param observation Optional descriptive evidence. Never substitutes for fresh checks.
/// @return Worst-case planning status only. No callbacks, claims or permission.
Status planMemory(const MemoryRequest& request, MemoryPlan& plan,
                  const ControlObservation* observation = nullptr) noexcept;

/// Authority supplied by the owner for a specific operation.
struct MemoryGrant {
    MemorySource source{}; ///< Same identity, route, generations and operating window.
    MemoryOp operation{};  ///< Exact requested action.
    Region allowed{};      ///< Authorized physical bytes, including all exposed neighbors.
    std::optional<Region> additional{}; ///< Separate authority for the full related extent.
    std::size_t copies{};   ///< Maximum copies permitted in this request, including repeats.
    BlockScope protectionScope{}; ///< Cover all touched blocks and the exact lock. ProtectBlock needs one exact block.
};

/// A proposed copy under the same grant and lease.
struct Trigger {
    Range physical{};      ///< Complete next physical unit.
    std::size_t charged{}; ///< Prior attempts charged, excluding this proposed copy.
    std::size_t skipped{}; ///< Earlier verified equal units in this ordinary edit.
};

/// @param request Original immutable job.
/// @param grant Current owner permission, including exposure and wear ceiling.
/// @param trigger Omit before traffic. Supply before every trigger, including recovery.
/// Capture checks this grant for the register and lock only. Check the
/// separate ordinary grant with Corroborate. Execution requires both.
/// @return Scope and live owner check only. No traffic, copy permission or budget debit.
Status checkGrant(const MemoryRequest& request, const MemoryGrant& grant,
                  std::optional<Trigger> trigger = {}) noexcept;

/// Caller-owned disjoint storage kept alive through terminal cleanup.
struct MemoryStorage {
    const std::uint8_t* payload{}; ///< Read destination or immutable edit input.
    std::size_t payloadBytes{};    ///< Available payload capacity.
    std::uint8_t* workspace{};     ///< Exclusive byte scratch.
    std::size_t workspaceBytes{};  ///< Available scratch capacity.
    UnitResult* records{};         ///< Constructed, aligned evidence slots.
    std::size_t count{};           ///< Available slots.
    const std::uint8_t* expected{}; ///< Optional immutable whole-unit edit precondition.
    std::size_t expectedBytes{};   ///< Total expected bytes.
};

/// @param request Complete job to size again, including repeated units.
/// @param storage Caller buffers. No bytes are inspected or changed.
/// Supply empty storage for the fixed-size application and lock calls.
/// @return Storage validity only, before any I/O.
Status checkStorage(const MemoryRequest& request, MemoryStorage storage) noexcept;

/// Durable owner evidence for one interrupted ordinary DS24B33 copy.
/// Reconstruct only from a verified record. Keep it stationary through
/// both calls. The owner advances only reserved, outside synchronous
/// calls. The driver consumes the first reservation on this object once.
struct InterruptedPage {
    std::uint64_t id{}; ///< Permanent nonzero interruption ID across requests and restarts.
    MemorySource source{}; ///< Proven original part and binding including a nonzero content revision.
    std::uint64_t generation{}; ///< Original master generation.
    UnitResult original{}; ///< Original uncertain ordinary page, including its wear charge.
    Range edit{}; ///< Absolute caller slice within this page.
    std::array<std::uint8_t, 32> backup{}; ///< Complete pre-edit image.
    std::array<std::uint8_t, 32> intended{}; ///< Exact original merged page.
    bool backupVerified{}; ///< Owner verified the backup against the original preimage.
    bool interrupted{}; ///< Owner evidence of interruption during programming.
    std::size_t reserved{}; ///< Durable high-water count including unacknowledged results. Never reset.

private:
    friend struct Driver;
    // Shared by sequences constructed before the same first reservation.
    // Restart admission depends on the durable count, never this latch.
    bool spent_{};
};

/// Fresh owner evidence for just one D036 call. IDs refer to durable
/// records for this device, page, preimage and immutable intended data.
struct RecoveryPermit {
    MemoryGrant grant{}; ///< Recover only, for exactly this page and two copies in total.
    std::uint64_t interruption{}; ///< Original InterruptedPage ID.
    std::uint64_t requestId{}; ///< Fresh nonzero ID for this attempt.
    std::uint64_t resultAck{}; ///< Zero first, then the durably acknowledged first mismatch request ID.
    std::uint64_t reservationAck{}; ///< This request ID after durable debit, zero if unconfirmed.
    const std::uint64_t* continuity{}; ///< Live owner revision equal to source.content. Advance on any continuity loss.
    bool authorized{}; ///< Explicit approval of this attempt, continuously revocable.
};

/// Caller-owned live sequence. Construct before reserving attempt one.
/// Any existing reservation on construction forbids starting or resuming.
/// Keep the record, buffers and exclusive lease until the sequence ends.
struct PageRecovery {
    /// @param record Current durable evidence. Retain the same object and
    /// advance its reserved count on each durable reservation.
    explicit PageRecovery(InterruptedPage& record) noexcept : original_(record), live_(record) {}
    /// The right to continue is unique.
    PageRecovery(const PageRecovery&) = delete;
    /// A stopped sequence cannot be reset.
    PageRecovery& operator=(const PageRecovery&) = delete;

    /// @return Complete paired mismatch only while a second request can
    /// be considered. Persist it and supply a separate immutable copy as expected.
    const std::array<std::uint8_t, 32>* mismatch() const noexcept {
        return !stopped_ && firstId_ ? &mismatch_ : nullptr;
    }

private:
    friend struct Driver;
    friend struct Session;
    const InterruptedPage original_;
    InterruptedPage& live_;
    bool stopped_{};
    std::uint64_t firstId_{}, selection_{};
    std::uint32_t gapUs_{}, endedUs_{};
    BorrowedLease lease_{};
    const std::uint64_t* continuity_{};
    UnitResult* records_{};
    std::array<std::uint8_t, 32> mismatch_{};
    std::array<std::uint8_t, 2 * sizeof(std::uint64_t)> arms_{};
};

/// Owner-retained D027 preparation history, independent of activation authority.
struct Preparation {
    MemorySource source{}; ///< Binding after preparation with nonzero page content revision.
    Range page{};          ///< Entire physical data page.
    std::array<UnitResult, 4> rows{}; ///< Ordered successful FFh copies with paired verification.
    Transfer transfer{};   ///< Total preparation traffic and terminal cleanup.
    std::array<std::uint8_t, 32> verified{}; ///< Corroborated readbacks in page order.
    std::uint64_t generation{}; ///< Master generation of all four verified copies.
    std::array<std::uint8_t, 8> controls{}; ///< Register row observed under the preparation lease.
};

/// One owner decision. Supply fresh authority for each call. Keep all
/// inputs stationary and disjoint through cleanup. Never replay after uncertainty.
struct ProtectionPermit {
    /// Initially unauthorized.
    ProtectionPermit() = default;
    /// A permit cannot be copied.
    ProtectionPermit(const ProtectionPermit&) = delete;
    /// A spent permit cannot be reset.
    ProtectionPermit& operator=(const ProtectionPermit&) = delete;

    MemoryGrant grant{}; ///< Exact operation and source. Limit allowed to plan.extent and budget all copies.
    std::uint64_t generation{}; ///< Master generation for the owner's control history.
    std::array<std::uint8_t, 8> expected{}; ///< Eight controls including DS28E05 bytes 70h-77h. ProtectBlock uses MemoryStorage::expected.
    bool authorized{}; ///< Owner explicitly approves this exact effect and input.
    const std::uint64_t* pageRevision{}; ///< D027 live owner counter shared across all writers.

private:
    friend struct Driver;
    bool spent_{};
};

/// Permanent write protection of one DS28EC20 block.
struct BlockProtection {
    MemoryRequest request{}; ///< ProtectBlock on exactly one byte at 0A00h through 0A09h.
    bool permanent{}; ///< Explicitly accept loss of ordinary writes to all eight pages.
};

/// Permanently protect one page. No protected-page refresh API.
struct PageProtection {
    MemoryRequest request{}; ///< ProtectPage on the byte containing the selected page control.
    bool permanent{}; ///< Explicitly accept loss of ordinary writes to this page.
};

/// Permanently change one prepared page to one-way bit clearing.
struct EmulationActivation {
    MemoryRequest request{}; ///< Activate on exactly one page control.
    const Preparation* preparation{}; ///< Successful history for the same unchanged page.
    bool permanent{}; ///< Explicitly accept the irreversible change.
};

/// Final permanent copy lock. No page or user setting can be changed with it.
struct CopyLock {
    MemoryRequest request{}; ///< LockCopies on the byte containing the copy lock.
    std::uint8_t code{}; ///< DS2431 code 55h or AAh. DS28E05 lock nibble 1.
    std::uint8_t refreshPages{}; ///< Approve loss of refresh for exactly these protected pages, bit 0 for page 0.
    bool finalized{}; ///< Approve the complete final controls, user fields and protected data.
};

/// Interpretation of one dedicated operation. Always inspect the write status too.
enum class ProtectionOutcome : std::uint8_t {
    Stopped,        ///< No new verified result for the whole request. Preserve any prefix.
    AlreadyApplied, ///< The authorized setting was observed twice. No copy needed.
    Indeterminate,  ///< Possible dispatch or unreliable verification. Never replay.
    Mismatch,       ///< Two readbacks agree but differ from the intended row.
    Verified        ///< The whole operation including cleanup succeeded after programming.
};

/// Primary physical exposure stays in write.risk, even on refusal when calculable.
struct ProtectionResult {
    WriteResult write{}; ///< Caller progress, whole rows, wear, first cause and cleanup.
    std::optional<Region> additional{}; ///< Control read or affected page permission.
    std::optional<Range> copyLock{}; ///< Final permission change only. Never read or program the reserved row.
    std::uint8_t refreshPages{}; ///< LockCopies also blocks refresh on these protected pages.
    ProtectionOutcome outcome{}; ///< No inference of rollback on failure.
};

/// Separate evidence for the reversible but destructive FFh preparation.
struct PreparedPage {
    ProtectionResult result{}; ///< Four-row progress even on failure.
    Preparation evidence{}; ///< Usable only after complete verified success.
};

/// @param activation Separately requested control transition.
/// @param preparation Verified four-row history for the unchanged page.
/// @return Structural history consistency only. Activation separately
/// checks the live master, owner revision, controls and fresh page reads.
Status checkPreparation(const MemoryRequest& activation, const Preparation& preparation) noexcept;

} // namespace onewireeeprom
