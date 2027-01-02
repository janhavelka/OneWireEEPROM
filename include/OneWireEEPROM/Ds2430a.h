// SPDX-License-Identifier: MIT
#pragma once

/// @file
/// DS2430A application data, lock permission and read-only capture evidence.

#include "OneWireEEPROM/Memory.h"

namespace onewireeeprom {

/// Meaning of the complete C3 response under corroborated lock status.
enum class ApplicationOrigin : std::uint8_t {
    Unknown,    ///< No publishable register bytes.
    Volatile,   ///< Unlocked scratchpad. Never a durable identifier.
    Persistent  ///< Locked application register.
};

/// One synchronous observation. Only status() success publishes any data.
/// The per-region results count physical acquisitions separately from cleanup.
struct Ds2430aRead {
    MemorySource source{}; ///< One source shared by every acquisition.
    std::uint64_t generation{}; ///< Master generation at entry.
    Transfer transfer{}; ///< First error, total traffic and terminal cleanup.
    ReadResult lock{}; ///< One status byte from two 66 commands.
    ReadResult application{}; ///< Eight bytes from two C3 commands, or zero requested.
    ReadResult eeprom{}; ///< Thirty-two bytes from two F0 commands, or zero requested.
    std::optional<std::uint8_t> statusByte{}; ///< FF unlocked or FC locked on success only.
    ApplicationOrigin origin{}; ///< Provenance of bytes, unknown on status-only reads.
    std::array<std::uint8_t, 8> bytes{}; ///< Complete application data when requested.
    std::array<std::uint8_t, 32> memory{}; ///< Complete EEPROM for a successful capture.
    std::uint8_t lockAcquisitions{}; ///< Status reads with both target checks, even on invalid data or failed cleanup.

    /// @return Whole-call outcome. A default object has no observation.
    Status status() const noexcept {
        const auto result = transfer.status();
        if (!result.ok()) return result;
        const auto paired = [](const ReadResult& part, std::size_t length) {
            return part.status().ok() && part.requested == length &&
                   part.transfer.rxBytes == length * 2 && part.transfer.txBytes == (length ? 26u : 0u);
        };
        const auto expected = !application.requested ? ApplicationOrigin::Unknown :
            statusByte == 0xfc ? ApplicationOrigin::Persistent : ApplicationOrigin::Volatile;
        if ((statusByte != 0xff && statusByte != 0xfc) || origin != expected || !generation ||
            source.identity.profile != ProfileId::Ds2430a || lockAcquisitions != 2 || !paired(lock, 1) ||
            !paired(application, application.requested || eeprom.requested ? 8u : 0u) ||
            !paired(eeprom, eeprom.requested ? 32u : 0u) ||
            transfer.rxBytes != 2 * (1 + application.requested + eeprom.requested) ||
            transfer.txBytes != lock.transfer.txBytes + application.transfer.txBytes + eeprom.transfer.txBytes)
            return Status::Error(Err::Protocol, "Incomplete DS2430A observation");
        return result;
    }
};

/// One irreversible intent, backed by an owner reservation that survives
/// restart. Keep stationary and immutable through return except for live
/// revocation. Never replace a spent permit after a possible dispatch.
struct ApplicationPermit {
    /// Initially unauthorized.
    ApplicationPermit() = default;
    /// Each durable reservation has one permit.
    ApplicationPermit(const ApplicationPermit&) = delete;
    /// A consumed permit cannot be reset.
    ApplicationPermit& operator=(const ApplicationPermit&) = delete;

    MemoryGrant grant{}; ///< CopyAndLock for all eight OTP bytes and the lock, one copy.
    std::uint64_t generation{}; ///< Master generation of the owner's prior unlocked read.
    const std::uint64_t* revision{}; ///< Live nonzero content counter for the same source.
    std::array<std::uint8_t, 8> expected{}; ///< Prior unlocked scratchpad. Rechecked before staging.
    std::array<std::uint8_t, 8> intended{}; ///< Exact permanent bytes including all neighbors.
    bool authorized{}; ///< Explicit approval of both programming and permanent lock.

private:
    friend struct Driver;
    bool spent_{};
};

/// One application attempt. The lock shares the entire register's
/// exposure, wear, uncertainty and verification outcome.
struct ApplicationResult {
    WriteResult write{}; ///< OTP coordinates only. Retain even on failure.
    UnitResult unit{}; ///< One complete eight-byte chargeable unit.
    Region lock{RegionKind::Lock, {0, 1}}; ///< Collateral irreversible effect.
    std::optional<std::uint8_t> statusByte{}; ///< Corroborated readback status if conclusive.
};

} // namespace onewireeeprom
