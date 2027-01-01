// SPDX-License-Identifier: MIT
#pragma once

#include "OneWireEEPROM/Bus.h"
#include "OneWireEEPROM/Memory.h"
#include "Eprom.h"

namespace onewireeeprom {

struct PioRequest;
struct PioResult;
enum class MemoryOp : std::uint8_t;
struct Identity;
struct MemorySource;
struct Ds2430aRead;
struct ApplicationPermit;
struct ApplicationResult;
struct MemoryRead;
struct MemoryRequest;
struct MemoryGrant;
struct MemoryPlan;
struct MemoryStorage;
struct Unit;
struct Trigger;
struct ControlCheck;
struct Provision;
struct RecoveryPermit;
struct PageRecovery;
struct Profile;
struct OperatingWindow;
struct SettingsSnapshot;
struct Session;
#ifdef OWE_OVERDRIVE_TRACE
struct OverdriveRequest;
#endif
#if defined(OWE_OVERDRIVE_TRACE) || ONEWIRE_EEPROM_PROFILE_DS28E05
bool validFastEnvelope(const LineEnvelope& e) noexcept;
#endif

#if ONEWIRE_EEPROM_PROFILE_DS28E04 || ONEWIRE_EEPROM_PROFILE_DS28EC20 || ONEWIRE_EEPROM_PROFILE_DS28EC20A
// Shared by the EEPROM register pages. Lock bytes use either marker.
constexpr Protection permission(std::uint8_t byte) noexcept {
    return byte == 0x55 ? Protection::Protected : byte == 0xaa ? Protection::Emulated : Protection::Open;
}

inline Status checkOpenBlocks(const MemoryPlan& plan, const std::uint8_t* bytes,
                              const char* message) noexcept {
    const auto blocks = plan.protectionScope.blocks;
    const auto width = plan.profile->protectionBlockBytes;
    const auto end = (blocks.offset + blocks.length) / width;
    for (auto i = blocks.offset / width; i < end; ++i)
        if (permission(bytes[i]) != Protection::Open)
            return Status::Error(Err::Protected, message, static_cast<int>(i));
    return Status::Ok();
}

#endif

inline bool fitsSharedRecovery(const Profile& p, const LineEnvelope& e) noexcept {
    if (e.recoveryNs != 5000) return e.recoveryNs > 5000;
    return p.multidropRecovery == MultidropRecovery::Standard ||
           (e.apu && p.multidropRecovery == MultidropRecovery::ExtendPassive);
}

// Call after checking that any declared population has a first entry.
inline bool fitsRecovery(const Profile& p, const LineEnvelope& e) noexcept {
    const auto* pop = e.population;
    if (!pop || (pop->size == 1 && pop->parts[0].count == 1)) return e.recoveryNs >= 5000;
    return fitsSharedRecovery(p, e);
}

// SILICON: mixed standard reset high. On a wired AND, separate
// positions can assert at 15 us and release at 60 + 240 us.
inline bool fitsSharedReset(const LineEnvelope& e, bool mixed) noexcept {
    return (!mixed || e.resetHighNs >= 480000) && e.presenceWidth.maxNs >= 285000;
}

// A missing bound allows reads. Copy planning separately requires a known bound.
// A known one must cover an ordered device edge that fits the declared line.
inline bool consistentActivation(const Transport& port) noexcept {
    if (!port.supply || !port.supply->activationUs) return true;
    const auto us = *port.supply->activationUs;
    if (!port.switched) return us == 0;
    if (!port.circuit) return us != 0;
    const auto& edge = port.circuit->edge;
    return us && edge.minNs <= edge.maxNs && 1000ULL * us >= edge.maxNs &&
           (!port.envelope || edge.maxNs <= port.envelope->riseNs);
}

bool fitsPopulation(const LineEnvelope& envelope) noexcept;
bool linePower(const Transport& port, const Profile* copying = nullptr,
               const CopyRequirement* raw = nullptr) noexcept;
bool admitsTarget(const Profile& profile, const LineEnvelope& envelope, const OperatingWindow& window) noexcept;
// Match Session::transferBlock for an unsplit TX or RX.
inline std::uint32_t callbacks(std::size_t length, std::size_t maximum) noexcept {
    return length <= maximum ? 1u : static_cast<std::uint32_t>(8 * length);
}

// Shared passive calculations and identity checks. No transport callbacks.
bool same(BusBinding a, BusBinding b) noexcept;
bool matches(const std::optional<Line>& actual, Line line) noexcept;
Status searchPlan(const Transport& port, std::size_t capacity, bool borrowed,
                  TransportPlan& plan) noexcept;
Status estimateJob(const Transport& port, TransportPlan plan, std::size_t copiesPerCall,
                   TransportBounds& bounds, bool memory = false) noexcept;
bool sameDeclaration(Identity a, const OperatingWindow& x, Identity b, const OperatingWindow& y) noexcept;
bool sameSource(const MemorySource& a, const MemorySource& b) noexcept;
Status checkWindow(const Transport& port, const Profile& profile, OperatingWindow w) noexcept;
// Merge into disjoint storage after a successful whole-unit preimage.
// True means unchanged. Preparation still forbids an equal skip.
bool mergeUnit(const std::uint8_t* preimage, const Unit& unit, const std::uint8_t* input,
               std::uint8_t* intended, std::optional<std::uint8_t> fillByte = {}) noexcept;

// Query outside a session. Latch unclaimed power without touching the wire.
MasterState inspectIdleMaster(const Transport& port) noexcept;

// The serialized owner must also exclude nested calls from its callbacks.
struct Guard {
    bool& active;
    explicit Guard(bool& flag) : active(flag) { active = true; }
    ~Guard() { active = false; }
};

// A search cursor can span resets. A selection is valid only within
// the current call until reset or a command retires its staging evidence.
struct WireStamp {
    BusBinding binding{};
    std::uint64_t connection{}, generation{}, selection{};
};

void recordHealth(SettingsSnapshot& settings, Status status, std::uint32_t timeUs,
                  WireStamp entry, bool unsafe, bool sourceLost, bool contentError = false) noexcept;

enum class RomCommand : std::uint8_t { Match = 0x55, Read = 0x33, Skip = 0xcc, Resume = 0xa5 };

// Internal, short-lived evidence. Only a fresh targeted pass followed
// by a full Match in the same session can populate it.
struct Selection {
private:
    friend struct Session;
    WireStamp wire_{};
    RomId rom_{};
};

// One verified scratchpad unit. Only the live session can consume it.
template <std::size_t Width>
class StagedScratchpad {
public:
    StagedScratchpad() = default;
    StagedScratchpad(const StagedScratchpad&) = delete;
    StagedScratchpad& operator=(const StagedScratchpad&) = delete;

private:
    friend struct Session;
    const Session* session_{};
    Selection selection_{};
    std::array<std::uint8_t, 3> fields_{};
    std::uint32_t remainingCommands_{};
};

using StagedRow = StagedScratchpad<8>;
using StagedPage = StagedScratchpad<32>;

// Caller-owned, bounded edit images for one reservation.
template <std::size_t Width, std::size_t Capacity, std::size_t Controls>
class PreparedEdit {
public:
    PreparedEdit() = default;
    PreparedEdit(const PreparedEdit&) = delete;
    PreparedEdit& operator=(const PreparedEdit&) = delete;

private:
    friend struct Session;
    const Session* session_{};
    WireStamp wire_{};
    RomId rom_{};
    const Profile* profile_{};
    Range extent_{};
    // Maximum ordinary preimage plus the shared edit scratch.
    std::array<std::uint8_t, Capacity + Controls + 2 * Width + 5> workspace_{};
};

using PreparedRows = PreparedEdit<8, 128, 8>;
using PreparedPages = PreparedEdit<32, 512, 0>;

// A sent slot still needs profile-specific completion evidence before
// the caller may advance the same UnitResult to Confirmed.
struct PoweredSlot {
    Status status{};
    CopyState effect{};
    bool sent{};
    std::optional<Status> release{};
};

// Only the outer operation owns this single-use session. Pass it by
// reference to inner helpers. Finish even on open failure.
struct Session {
    static const Transport* transport(BusBinding binding) noexcept;
    static const ExternalRom* externalRom(BusBinding binding, const RomId& rom) noexcept;
    Status observeExternal(const RomId& rom) noexcept;
    void retireExternal(const RomId& rom) noexcept;
    Status runPio(const Profile& profile, const MemorySource& source, const PioRequest& request,
                  PioResult& result) noexcept;
    static Status claim(Bus& bus, const void* owner, const RomId& rom, Claim& token,
                        const Profile* part = nullptr) noexcept;
    static bool owns(const Claim& token, const void* owner) noexcept;
    static Status release(const Claim& token, const void* owner) noexcept;

    Status openSession(Bus& bus, BusRequest request, TransportPlan plan,
                       std::optional<RomId> target = {}, std::uint64_t generation = 0,
                       std::size_t copies = 1) noexcept;
    Transfer finishSession(Status primary = Status::Ok()) noexcept;
    WireStamp stamp() const noexcept;
    Transfer progress() const noexcept { return call.result_; }
    bool sourceLost() const noexcept { return call.sourceLost_; }
    bool contentError{}; // Valid transfer, rejected device contents. Never inferred from a bridge code.
#if OWE_EPROM
    // AA addresses overlap ordinary data. Never infer the space from TA.
    MemoryOp epromOp{};
    std::uint8_t epromRedirect{};
#endif
    Status acquireRead(const Profile& profile, MemoryRead& read, Range extent, std::uint8_t* bytes,
                       bool evidence = false) noexcept;
    // Paired reads require two disjoint images. A5 uses only the first.
    // Keep an optional expected image intact for the caller's comparison.
    Status readEvidence(const Profile& profile, MemoryRead& read, Range extent,
                        std::uint8_t* first, std::uint8_t* second,
                        const std::uint8_t* expected = nullptr) noexcept;
    // Validate and retain every intended row before staging. Keep the
    // storage and the source declaration live within this reservation.
    Status prepareOrdinary(const MemoryRequest& request, const MemoryGrant& grant,
                           const ControlCheck& history, const std::uint8_t* input,
                           std::size_t inputBytes, PreparedRows& prepared) noexcept;
    Status stageOrdinary(const PreparedRows& prepared, Range row, StagedRow& staged) noexcept;
    Status takeStagedRow(StagedRow& staged, Range row, Selection& selection,
                         std::array<std::uint8_t, 3>& fields) noexcept;
    Status preparePages(const MemoryRequest& request, const MemoryGrant& grant,
                        const std::uint8_t* input, std::size_t inputBytes, PreparedPages& prepared) noexcept;
    Status stagePage(const PreparedPages& prepared, Range page, StagedPage& staged) noexcept;
    Status takeStagedPage(StagedPage& staged, Range page, Selection& selection,
                          std::array<std::uint8_t, 3>& fields) noexcept;
    Status writeRange(const MemoryRequest& request, const MemoryPlan& plan, const MemoryGrant& grant,
                      const ControlCheck& history, MemoryStorage storage, Provision* provision,
                      std::optional<std::uint8_t> fillByte) noexcept;
    Status readDs2430a(const Profile& profile, Ds2430aRead& result, bool application, bool eeprom,
                       const std::uint8_t* expected = nullptr) noexcept;
    Status programApplication(const MemoryRequest& request, const MemoryPlan& plan,
                              const ApplicationPermit& permit, ApplicationResult& result) noexcept;
    Status recoverPage(const MemoryRequest& request, const MemoryPlan& plan, const RecoveryPermit& permit,
                       PageRecovery& recovery, MemoryStorage storage) noexcept;
    Transfer finishPage(Status status, PageRecovery& recovery, UnitResult& record) noexcept;
    // Account once after finishSession, using its last bounded clock sample.
    void track(SettingsSnapshot& settings, WireStamp entry) const noexcept;
    bool current(WireStamp saved, bool selection) noexcept;
    // On success false means clean absence. No slots without a present reset.
#ifdef OWE_OVERDRIVE_TRACE
    Transfer transition(Bus& bus, BusRequest job, const OverdriveRequest& request) noexcept;
#endif
#if defined(OWE_OVERDRIVE_TRACE) || ONEWIRE_EEPROM_PROFILE_DS28E05
    Status changeSpeed(WireSpeed mode, const LineEnvelope* line) noexcept;
    Status resetLine(bool& present) noexcept { return resetLine(present, call.speed_); }
    Status resetLine(bool& present, WireSpeed speed) noexcept;
#else
    Status resetLine(bool& present, WireSpeed speed = WireSpeed::Standard) noexcept;
#endif
    std::optional<WireSpeed> speed() const noexcept;
#if ONEWIRE_EEPROM_PROFILE_DS28E04
    Status checkTarget(RomId rom, bool conditional = false) noexcept;
#else
    Status checkTarget(RomId rom) noexcept;
#endif
    // Success means the frame was sent. Check selected() for prior participation.
    Status selectRom(RomId rom, Selection& selection, RomCommand command = RomCommand::Match) noexcept;
    bool selected(const Selection& selection) noexcept;
    // Continue one reserved command sequence. Consume the live token and
    // issue another reset and Match for that same ROM without probing.
    Status reselectRom(Selection& selection) noexcept;
    // Private to driver implementations. Exact profile and operation admission
    // must precede any chip command. Keep assurance for the same target
    // through finishSession. Discard data on failure or lost evidence.
    Status transferSelected(Selection selection, const std::uint8_t* tx, std::uint8_t* rx,
                            std::size_t length) noexcept;
    Status confirmTarget(Selection selection) noexcept;
    // The session plan supplies the exact copy requirement. Send the
    // authorization byte once, reserving bit eight for backend timing.
    PoweredSlot finishPoweredSlot(Selection selection, std::uint8_t authorization) noexcept;
    Status wait(const void* requiredMaster) noexcept;

private:
    friend struct Bus;
    friend struct BusTest;
#ifdef OWE_OVERDRIVE_TRACE
    bool transitionOnly{};
#endif
#if ONEWIRE_EEPROM_PROFILE_DS28E05
    std::uint64_t directGeneration_{}; // Validated before the controller switch.
    Status stageSegment(RomId rom, Range unit, const std::uint8_t* intended,
                        Selection& selection, std::size_t& accepted) noexcept;
#endif
    TransportCall call{};
    Bus* bus_{};
    BusBinding binding_{};
    Transfer result_{};
    bool started_{}, finished_{};
    std::optional<WireSpeed> speed_{};
    bool present_{};
    std::optional<RomId> participant_{};
    std::uint64_t preparedSelection_{};

    bool matchesStamp(WireStamp saved, bool selection) const noexcept;
    void invalidateSelection() noexcept;
    // Exactly one non-null buffer. Raw slots are for ROM framing and the
    // guarded transfer above. Discard all received bytes on any error.
    Status transferBlock(const std::uint8_t* tx, std::uint8_t* rx, std::size_t length) noexcept;
    Status sendRomFrame(const std::uint8_t* bytes, std::size_t length) noexcept;
    Status searchPass(SearchCursor& path, bool& present, const RomId* target = nullptr) noexcept;
    Status requireSelection(const Selection& selection) noexcept;
    Status readPayload(Selection selection, const std::uint8_t* header, std::size_t length,
                       Range extent, std::uint8_t* bytes) noexcept;
#if OWE_EPROM
    Status readHeader(Selection selection, const std::uint8_t* header, std::size_t length) noexcept;
    Status readBytes(Selection selection, Range extent, std::uint8_t* bytes) noexcept;
    Status readEpromFrame(const Profile& profile, Selection selection, Range extent, std::uint8_t* bytes) noexcept;
#endif
    Status readFrame(const Profile& profile, Selection& selection, Range extent, std::uint8_t* bytes,
                     bool pageCrc = false) noexcept;
    Status readPreimage(const Profile& profile, const MemorySource& source, Range unit,
                        std::uint8_t* image, std::uint8_t* comparison, const std::uint8_t* expected) noexcept;
    Status verifyUnit(const Profile& profile, const MemorySource& source, UnitResult& record,
                      const std::uint8_t* intended, std::uint8_t* actual, std::uint8_t* comparison) noexcept;
    Status readPreimages(const MemoryRequest& request, const MemoryPlan& plan, const MemoryGrant& grant,
                         const ControlCheck& history, MemoryStorage storage, Provision* provision = nullptr) noexcept;
    template <std::size_t Width, std::size_t Capacity, std::size_t Controls>
    Status prepareEdit(const MemoryRequest& request, const MemoryGrant& grant,
                       const ControlCheck& history, const std::uint8_t* input, std::size_t inputBytes,
                       PreparedEdit<Width, Capacity, Controls>& prepared) noexcept;
    template <std::size_t Width, std::size_t Capacity, std::size_t Controls>
    Status preparedImage(const PreparedEdit<Width, Capacity, Controls>& prepared, Range unit,
                         const std::uint8_t*& intended) noexcept;
    Status receiveScratchpad(Selection selection, std::uint8_t* bytes, std::size_t count) noexcept;
    Status receiveCrc(Selection selection, std::uint16_t raw, const char* error, bool staging = true) noexcept;
    Status stageData(RomId rom, const std::uint8_t (&write)[3], const std::uint8_t* intended,
                     std::size_t length, Selection& selection, std::size_t& accepted) noexcept {
        auto status = checkTarget(rom);
        if (status.ok()) status = selectRom(rom, selection);
        if (status.ok()) status = transferSelected(selection, write, nullptr, sizeof write);
        if (status.ok()) {
            const auto before = call.result_.txBytes;
            status = transferSelected(selection, intended, nullptr, length);
            const auto count = call.result_.txBytes - before;
            if (!call.result_.txOverflow && count <= length) accepted = count;
        }
        return status;
    }

    Status writeScratchpad(RomId rom, Range span, const std::uint8_t* intended,
                           Selection& selection, std::size_t& accepted) noexcept;
    Status readScratchpadHeader(Selection& selection, Range span, std::uint8_t expectedStatus,
                                std::array<std::uint8_t, 3>& fields) noexcept;
    template <std::size_t Width>
    Status verifyScratchpad(Selection selection, const std::array<std::uint8_t, 3>& fields,
                            const std::uint8_t* intended, StagedScratchpad<Width>& staged,
                            std::optional<std::uint16_t> readCrc) noexcept;
    template <std::size_t Width>
    Status takeStaged(StagedScratchpad<Width>& staged, Range unit, Selection& selection,
                      std::array<std::uint8_t, 3>& fields) noexcept;
    Status stageUnit(const Profile& profile, RomId rom, Range row, const std::uint8_t* intended, StagedRow& staged,
                     std::size_t& accepted) noexcept;
    Status stageUnit(const Profile& profile, RomId rom, Range page, const std::uint8_t* intended,
                     StagedPage& staged, std::size_t& accepted) noexcept;
    Status writeUnit(const MemoryRequest& request, const MemoryPlan& plan, const MemoryGrant& grant,
                     const Unit& unit, Trigger trigger, const std::uint8_t* preimage,
                     const std::uint8_t* input, std::uint8_t* scratch, UnitResult& record,
                     Provision* provision, std::optional<std::uint8_t> fillByte) noexcept;
    Status stageDs2430a(RomId rom, bool application, const std::uint8_t* intended,
                        Selection& selection, std::size_t& accepted) noexcept;
    Status stageAndCopy(const MemoryRequest& request, const MemoryPlan& plan, const MemoryGrant& grant,
                        Trigger trigger, const std::uint8_t* intended, UnitResult& record,
                        AttemptKind kind) noexcept;
};

} // namespace onewireeeprom
