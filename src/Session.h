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
    // On success false means clean absence. No slots without a present reset.
    Status resetLine(bool& present, WireSpeed speed = WireSpeed::Standard) noexcept;
    std::optional<WireSpeed> speed() const noexcept;
    // Exactly one non-null buffer. Discard all received bytes on any error.
    Status transferBlock(const std::uint8_t* tx, std::uint8_t* rx, std::size_t length) noexcept;
    Status searchPass(SearchCursor& path, bool& present) noexcept;
    Status wait(const void* requiredMaster) noexcept;

private:
    friend struct BusTest;
    TransportCall call{};
    Bus* bus_{};
    BusBinding binding_{};
    Transfer result_{};
    bool started_{}, finished_{};
    std::optional<WireSpeed> speed_{};
    bool present_{};

    void invalidateSelection() noexcept;
};

} // namespace onewireeeprom
