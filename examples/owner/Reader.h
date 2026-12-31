// SPDX-License-Identifier: MIT
#pragma once

#include "Port.h"

namespace onewireeeprom::example {

// Local callback shapes for an independent adapter. Borrow all arguments
// through return only. Keep the driver's full evidence beside the count.
struct Destination {
    std::uint8_t* data{};
    std::size_t size{};
};
struct ChunkResult {
    Status status{};
    std::size_t transferred{};
};
struct ReadSource {
    void* context{};
    ChunkResult (*read)(void*, std::size_t, Destination) noexcept{};
    std::size_t capacity{}, maxTransfer{};
    Status (*check)(void*) noexcept{};
};

// A synchronous loop, with no scheduling points. Scratch may be dirty on failure.
Status readSnapshot(ReadSource, Range, Destination scratch) noexcept;

// Direct chip inspection, independent of the capture loop. Use distinct
// caller scratch. Keep the full diagnostic prefix even if delivery fails.
Status readChip(const Port&, Deadline, Windows, MemoryOp, Range, bool once,
                ReadBuffer scratch, MemoryRead& evidence) noexcept;

struct CapturePart {
    Port port{};
    Range span{};
    std::size_t chunk{};
};
struct Capture {
    // One or two targets on one serialized line.
    std::array<CapturePart, 2> parts{};
    std::size_t count{};
    std::uint32_t ownerUs{}; // All checks, comparisons and publication.
    // Optional Class 1 hook. Enter digital mode (false) and settle. On
    // exit (true) confirm quiescence, restore measurement and settle.
    void* context{};
    Status (*measurement)(void*, bool) noexcept{};
    std::uint32_t transitionUs{}; // Bound per transition including settling.
    void (*observe)(void*, std::size_t part, const MemoryRead&) noexcept{};
};

using Images = std::array<std::array<std::uint8_t, MaxJobBytes>, 2>;
struct CaptureScratch {
    Images first{}, second{};
};
struct CaptureReport {
    TransportBounds bounds{};
    Status primary{};
    std::optional<Status> release{}, restoration{};
    std::array<MemoryRead, 2> last{}; // Latest raw evidence per target.
    std::array<std::size_t, 2> chunks{}, received{};

    Status status() const noexcept {
        if (!primary.ok()) return primary;
        if (release && !release->ok()) return *release;
        return restoration.value_or(Status::Ok());
    }
};

// Keep the plan and ports immutable and the executor reserved through
// publication. Only consume the requested lengths on success. A failure
// leaves the old bytes intact and unsuitable for fresh consumption.
CaptureReport capture(const Capture&, Deadline, Windows, CaptureScratch&, Images& published) noexcept;

} // namespace onewireeeprom::example
