// SPDX-License-Identifier: MIT
#pragma once

/// @file
/// Provisional synchronous outcomes. No operation schedules a retry.

#include <cstdint>

namespace onewireeeprom {

/// One cause, independent of byte counts and memory effects.
enum class Err : std::uint8_t {
    Ok,                 ///< Operation succeeded.
    InvalidArgument,    ///< Invalid input or missing storage.
    OutOfRange,         ///< Range exceeds its region or wraps.
    BufferTooSmall,     ///< Caller storage cannot hold the result.
    NoDevice,           ///< Absence confirmed by a valid observation.
    LineFault,          ///< Electrical fault prevents a reliable observation.
    Transport,          ///< Backend transfer failed.
    Protocol,           ///< Frame or evidence is inconsistent.
    Crc,                ///< Required ROM or frame CRC failed.
    ConflictingReads,   ///< Independent observations disagree.
    UnsupportedProfile, ///< Exact part unresolved or unavailable.
    StaleBinding,       ///< Source or generation changed.
    Timeout,            ///< Deadline expired.
    Cancelled,          ///< Owner cancelled the request.
    Busy,               ///< Resource unavailable for this call.
    Protected,          ///< Requested change denied.
    PowerUnavailable,   ///< Required programming supply unavailable.
    StalePreimage,      ///< Expected bytes changed before staging.
    VerifyMismatch,     ///< Trustworthy readback differs from intended bytes.
    Uncertain           ///< Programming outcome could not be established.
};

/// @param code Outcome to display.
/// @return Static enumerator name or "Unknown".
const char* toString(Err code) noexcept;

/// Single outcome. All message text must have static lifetime.
struct Status {
    Err code{Err::Ok};          ///< Machine-readable cause.
    std::int32_t detail{};      ///< Producer detail, including signed backend codes.
    const char* msg{"OK"};      ///< Static text for display only.

    /// @return True only for success.
    constexpr bool ok() const { return code == Err::Ok; }

    /// @param expected Cause to test.
    /// @return True on an exact code match.
    constexpr bool is(Err expected) const { return code == expected; }

    /// @return Success with zero detail.
    static constexpr Status Ok() { return {}; }

    /// @param error Failure code. Passing Ok reports InvalidArgument.
    /// @param message Static text, or null for a static fallback.
    /// @param detail Signed producer detail.
    /// @return Failure retaining the code and diagnostic detail.
    static constexpr Status Error(Err error, const char* message, std::int32_t detail = 0) {
        return {error == Err::Ok ? Err::InvalidArgument : error, detail, message ? message : "Error"};
    }
};

} // namespace onewireeeprom
