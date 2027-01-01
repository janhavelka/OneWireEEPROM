// SPDX-License-Identifier: MIT
#pragma once

/// @file
/// Caller-owned route, reservation scope and explicit recovery.

#include "OneWireEEPROM/RomId.h"
#include "OneWireEEPROM/Profile.h"

namespace onewireeeprom {

struct Bus;

/// Internal driver claim receipt. Grants no physical or memory authority.
struct Claim {
    Bus* bus{};             ///< Stationary owner, kept alive through driver end.
    std::uint64_t epoch{};  ///< Bus incarnation.
    std::uint64_t serial{}; ///< Unique within this epoch.
    std::size_t index{};    ///< Caller slot number.
};

/// Opaque storage for one driver on one route. Dedicate the array to the
/// Bus until successful replacement or end. Never edit or relocate live slots.
struct ClaimSlot {
    /// Initially unused.
    ClaimSlot() = default;
    /// No duplicate claims.
    ClaimSlot(const ClaimSlot&) = delete;
    /// No reassignment.
    ClaimSlot& operator=(const ClaimSlot&) = delete;

private:
    friend struct Bus;
    friend struct Session;
    const Bus* bus_{};
    const void* owner_{};
    RomId rom_{};
    std::uint64_t serial_{};
    const Profile* profile_{};
};

/// Immutable owner declaration for a device whose ROM includes address pins.
/// Rebind and advance connection on wiring, supply or identity changes.
struct ExternalRom {
    RomId rom{}; ///< Expected complete raw ROM, including the factory CRC.
    Identity identity{}; ///< Exact part and independent provenance.
    std::optional<std::uint8_t> pins{}; ///< A0 through A6 from wiring evidence independent of ROM reads.
    std::uint32_t minimumMv{2800}; ///< Guaranteed VPUP minimum for reset and presence timing.
    std::optional<bool> vcc{}; ///< False for parasite. True guarantees VCC = VPUP under load. Unknown forbids programming.
};

/// One physical line. Contexts and storage are borrowed through shutdown.
struct BusConfig {
    Transport transport{}; ///< Copied descriptor. Without an envelope only passive binding and claims are possible.
    ClaimSlot* slots{};    ///< Exclusive caller array, null for zero capacity.
    std::size_t capacity{}; ///< Number of constructed slots.
    bool apu{};             ///< Required verified active pull-up setting at entry.
    ProfileSelection selection{}; ///< Client expectation checked before any callbacks.
};

/// Passive binding identity. Discard all tokens before destroying the Bus.
struct BusBinding {
    const Bus* bus{};      ///< Stationary owner of the route.
    std::uint64_t epoch{}; ///< Nonzero only while bound.
};

/// Caller-held reservation. Keep the unique key alive through safe release.
/// Capture once after acquiring the line and verifying its configuration.
struct BorrowedLease {
    const void* key{};          ///< Non-null backend lease, unique across live observations.
    BusBinding binding{};       ///< Bus and route at reservation.
    std::uint64_t connection{}; ///< Owner generation at reservation.
    std::uint64_t generation{}; ///< Master generation at reservation.
    Deadline deadline{};        ///< Original job window including gaps.
};

/// Owner admission for a synchronous operation.
struct BusRequest {
    BusBinding binding{};       ///< Expected epoch and Bus.
    std::uint64_t connection{}; ///< Expected live connection generation.
    Deadline deadline{};        ///< Original job deadline, unchanged between calls.
    TransportBounds limits{};   ///< Independent resource ceilings.
    std::optional<BorrowedLease> lease{}; ///< Absent for library acquisition or retained recovery.
};

/// One full Search ROM path. No profile, uniqueness or access authority.
struct RomObservation {
    RomId rom{};   ///< Raw wire bytes retained even on an integrity error.
    Status status{Status::Error(Err::NoDevice, "No observation")}; ///< Sample and declared or ordinary ROM integrity.
};

/// Caller-owned depth-first traversal. Start with {}. Between calls keep
/// all fields intact. Resume only when SearchResult::canResume is true.
struct SearchCursor {
    BusBinding binding{};       ///< Bus and route epoch of the first pass.
    std::uint64_t connection{}; ///< Owner generation.
    std::uint64_t generation{}; ///< Shared master generation.
    WireSpeed speed{};          ///< Inventory speed, including simulated direct overdrive.
    std::uint8_t command{0xf0}; ///< Normal Search ROM. Conditional search is separate.
    std::optional<std::uint8_t> filter{}; ///< Only unfiltered inventory is supported.
    RomId rom{};                ///< Last completed path, including a rejected ROM.
    std::uint64_t discrepancies{}; ///< Prior 00 pairs, bit zero for wire position one.
    std::uint8_t lastDiscrepancy{}; ///< Last zero choice, one-based. Zero means no pending branch.
    std::uint8_t lastFamilyDiscrepancy{}; ///< Last pending family choice, or zero.
    bool lastDevice{};          ///< Traversal exhausted, including an empty line.
    bool rejected{};            ///< At least one rejected ROM in this traversal.
};

/// One bounded page of observations over time. Even a complete scan
/// cannot prove physical uniqueness or an atomic view of the topology.
struct SearchResult {
    Transfer transfer{};  ///< Wire and cleanup evidence, independent of each ROM's CRC.
    std::size_t stored{}; ///< Number of initialized observations in this page.
    std::size_t valid{};  ///< Paths with a high sample, nonzero family and valid ROM CRC under the declared rule.
    bool complete{};      ///< All paths exhausted with no rejection or transfer failure.
    bool canResume{};     ///< Only a full, successfully closed page with a pending branch.
};

/// One stationary Bus per physical route. Serialize externally, including
/// binding and shutdown. End drivers first. No destructor touches hardware.
struct Bus {
    /// Start unbound.
    Bus() = default;
    /// No duplicate bindings.
    Bus(const Bus&) = delete;
    /// No assignment of live bindings.
    Bus& operator=(const Bus&) = delete;

    /// @param config Valid descriptor and dedicated storage.
    /// @return Success invalidates prior bindings and claims. Failure preserves them.
    /// Unexpected unreserved power latches quarantine during bind and end.
    Status bind(BusConfig config) noexcept;
    /// @return Current passive binding token, empty when unbound.
    BusBinding binding() const noexcept;
    /// @param capacity Maximum passes in one search call.
    /// @param borrowed True if the caller already holds the reservation.
    /// @param bounds Replaced on success with the worst-case cost of this page.
    /// @return Passive admission estimate for the bound transport.
    Status estimateSearch(std::size_t capacity, bool borrowed, TransportBounds& bounds) const noexcept;
    /// @param request Owner admission for the whole page under one lease.
    /// @param cursor Fresh or unchanged from a previous page on this route.
    /// @param observations Exclusive caller array, may be null for zero capacity.
    /// @param capacity Number of constructed array elements and maximum passes.
    /// @return Inspect stored entries even on failure. Only canResume permits
    /// another page. A backend can also report BufferTooSmall on failure.
    /// Clean initial absence completes an empty traversal.
    SearchResult search(BusRequest request, SearchCursor& cursor, RomObservation* observations,
                        std::size_t capacity) noexcept;
    /// @param request Owner admission for one pass, sized by estimateSearch(1, borrowed, bounds).
    /// @param rom Full target in wire order, including its factory CRC.
    /// @return Success records participation during this pass only. NoDevice
    /// means absence or a missing branch. No selection, uniqueness, profile
    /// or memory permission follows from a successful probe.
    Transfer checkTarget(BusRequest request, RomId rom) noexcept;
    /// @param request Owner admission for safe release, route restoration and one reset.
    /// @return Transfer and cleanup evidence. Clean absence permits recovery.
    /// Requires a live reviewed envelope and completed startup. The
    /// callback must reserve reset high and confirm idle before returning.
    /// This establishes neither target identity nor completion of an earlier write.
    Transfer recover(BusRequest request) noexcept;
    /// @return Failure while claimed, reserved or unsafe. Keep all resources
    /// alive on failure and explicitly retry after resolving the cause.
    Status end() noexcept;

private:
    friend struct Session;
    friend struct BusTest;
    BusConfig config_{};
    std::uint64_t epoch_{}, serial_{}, selection_{};
    bool active_{};
    char key_{};

    Status replace(BusConfig config) noexcept;
};

} // namespace onewireeeprom
