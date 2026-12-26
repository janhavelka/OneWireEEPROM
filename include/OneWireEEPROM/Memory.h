// SPDX-License-Identifier: MIT
#pragma once

/// @file
/// Passive bounds for exact devices. No probes or memory commands.

#include "OneWireEEPROM/Bus.h"
#include "OneWireEEPROM/Profile.h"

namespace onewireeeprom {

/// Independent address spaces. Ordinary operations cannot cross into controls.
enum class RegionKind : std::uint8_t {
    Ordinary, ///< User data, potentially partitioned by the caller.
    Control,  ///< DS2431 register row, accessible only by dedicated operations.
    Otp,      ///< No direct OTP address space on either initial part.
    Reserved  ///< Inaccessible, including DS2431 0088h through 008Fh.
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
    Programming  ///< Whole physical exposure under driver policy.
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

} // namespace onewireeeprom
