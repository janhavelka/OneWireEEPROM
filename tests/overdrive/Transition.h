// SPDX-License-Identifier: MIT
#pragma once

#include "Session.h"

namespace onewireeeprom {

// Private host contract. Borrow the immutable line pair for the entire
// binding. One live owner ID names both independently reviewed modes.
enum class Capability { Unsupported, Dual, FastOnly };
enum class Entry { Match, Skip, Direct, Recover };

struct OverdriveLine {
    Capability capability{};
    std::uint32_t population{};
    RomId approvedTarget{};
    LineEnvelope fast{};
    std::optional<LineEnvelope> standard{};

    const LineEnvelope* initial() const noexcept { return standard ? &*standard : &fast; }
};

struct OverdriveRequest {
    const OverdriveLine& line;
    Entry entry;
    RomId target{};
    bool broadcastApproved{};
};

// Requires the actual bound port. Includes setup, selection, participation
// checks, exit, reset where applicable and lease cleanup. No copy budget.
Status planTransition(const Transport& port, const OverdriveRequest& request, bool borrowed,
                      TransportPlan& plan, TransportBounds& bounds) noexcept;

} // namespace onewireeeprom
