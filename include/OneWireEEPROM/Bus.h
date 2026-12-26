// SPDX-License-Identifier: MIT
#pragma once

/// @file
/// Caller-owned route, reservation scope and explicit recovery.

#include "OneWireEEPROM/RomId.h"
#include "OneWireEEPROM/Transport.h"

namespace onewireeeprom {

struct Bus;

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
};

/// One physical line. Contexts and storage are borrowed through shutdown.
struct BusConfig {
    Transport transport{}; ///< Copied descriptor. Without an envelope only passive binding and claims are possible.
    ClaimSlot* slots{};    ///< Exclusive caller array, null for zero capacity.
    std::size_t capacity{}; ///< Number of constructed slots.
    bool apu{};             ///< Required verified active pull-up setting at entry.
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
    Status bind(BusConfig config) noexcept;
    /// @return Current passive binding token, empty when unbound.
    BusBinding binding() const noexcept;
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
