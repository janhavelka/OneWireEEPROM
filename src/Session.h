// SPDX-License-Identifier: MIT
#pragma once

#include "OneWireEEPROM/Bus.h"

namespace onewireeeprom {

// Private driver token. No authority or assurance of physical uniqueness.
struct Claim {
    Bus* bus{};
    std::uint64_t epoch{}, serial{};
    std::size_t index{};
};

// A search cursor can span resets. A selection is valid only within
// the current call and until the next reset attempt.
struct WireStamp {
    BusBinding binding{};
    std::uint64_t connection{}, generation{}, selection{};
};

// Only the outer operation owns this single-use session. Pass it by
// reference to inner helpers. Finish even on open failure.
struct Session {
    static Status claim(Bus& bus, const void* owner, const RomId& rom, Claim& token) noexcept;
    static bool owns(const Claim& token, const void* owner) noexcept;
    static Status release(const Claim& token, const void* owner) noexcept;

    Status openSession(Bus& bus, BusRequest request, TransportPlan plan) noexcept;
    Transfer finishSession(Status primary = Status::Ok()) noexcept;
    WireStamp stamp() const noexcept;
    bool current(WireStamp saved, bool selection) noexcept;
    Status reset(bool& present) noexcept;
    Status wait(const void* requiredMaster) noexcept;
    TransportCall call{};

private:
    Bus* bus_{};
    BusBinding binding_{};
    Transfer result_{};
    bool started_{}, finished_{};

    void invalidateSelection() noexcept;
};

} // namespace onewireeeprom
