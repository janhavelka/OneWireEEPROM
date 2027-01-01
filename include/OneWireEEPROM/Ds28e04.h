// SPDX-License-Identifier: MIT
#pragma once

/// @file
/// DS28E04-100 control and PIO requests. No PIO command is a memory operation.

#include "OneWireEEPROM/Memory.h"

namespace onewireeeprom {

/// Corroborated nonvolatile register page. Reserved bytes have no interpretation.
struct PageControls {
    MemoryRead read{}; ///< Check read.status() before using any field.
    std::array<std::uint8_t, 32> raw{}; ///< Entire EEPROM register page, 0200h through 021Fh.
    std::array<Protection, 16> pages{}; ///< Permission of each ordinary page.
    bool copyLocked{}; ///< Register page and write-protected pages reject copies.
};

/// Independent DS28E04-100 operation permissions.
enum class PioOp : std::uint8_t {
    None,          ///< No authority.
    Conditional,   ///< Directed Conditional Search for this ROM and paired status on response.
    Settings,      ///< Read mask, polarity and status together twice.
    Activity,      ///< One live activity sample. No reset.
    Samples,       ///< Consecutive complete 32-sample CRC frames.
    WriteOutputs,  ///< Replace both output latches. One releases the open drain.
    Pulse,         ///< Pulse the selected outputs. Requires continuous VCC.
    ResetActivity, ///< Clear both activity latches.
    WriteMask,     ///< Replace the conditional channel selection.
    WritePolarity, ///< Replace the conditional polarity selection.
    WriteControl,  ///< Set CT and PLS. Also requires explicit PORL clear permission.
    ClearPorl      ///< Clear PORL preserving CT and PLS.
};

/// Caller-owned samples in wire order. Bits 0 and 1 are P0 and P1.
struct PioFrame {
    std::array<std::uint8_t, 32> samples{}; ///< Upper six bits always high on a valid sample.
};

/// Supply only the fields needed by the requested command.
struct PioRequest {
    PioOp operation{}; ///< One operation. No automatic retries.
    std::uint8_t value{}; ///< Two-bit output state, pulse mask or register value. Zero for other operations.
    PioFrame* frames{}; ///< Exclusive sample storage disjoint from all other inputs through cleanup.
    std::uint8_t count{}; ///< Number of constructed frames to fill. Nonzero only for Samples.
};

/// Live owner approval for one call. Withdraw owner authorization on any loss of assurance.
struct PioGrant {
    MemorySource source{}; ///< Bound target, route and current generations.
    PioOp operation{}; ///< Must match the explicit request. Includes necessary status reads.
    std::uint8_t outputs{}; ///< Authorized output bits, including both for WriteOutputs.
    std::uint8_t activity{}; ///< Authorized latch effects, including both for ResetActivity.
    bool clearPorl{}; ///< Permit loss of POR evidence on any write to 0225h.
    bool continuousVcc{}; ///< Independent VCC guarantee through the full pulse, even after return.
};

/// Confirmation describes the command. No physical waveform measurement is implied.
enum class PioEffect : std::uint8_t {
    Unsent,    ///< No mutating frame attempted.
    Possible,  ///< Attempted, execution or subsequent evidence uncertain.
    Confirmed  ///< Required acknowledgement or readback and closing checks passed.
};

/// Per-device observations. Discard failed snapshots. Never automatically repeat a possible effect.
struct PioResult {
    Transfer transfer{}; ///< Primary and cleanup results with physical byte counts.
    PioEffect effect{}; ///< Independent of EEPROM wear.
    std::uint8_t outputs{}; ///< Possible output exposure, including preserved levels.
    std::uint8_t activity{}; ///< Activity bits that could be set or cleared.
    std::uint16_t writtenRegister{}; ///< Possible volatile register exposure, zero if none.
    std::uint8_t checkedFrames{}; ///< Complete CRC-checked prefix, diagnostic on failure.
    std::optional<std::uint8_t> sample{}; ///< Live pin or activity byte, depending on operation.
    std::uint8_t mask{}; ///< Conditional selection from a successful Settings request.
    std::uint8_t polarity{}; ///< Conditional polarity from a successful Settings request.
    std::optional<std::uint8_t> control{}; ///< Paired 0225h. Bit 7 is VCCP and bit 3 is PORL.
    bool responded{}; ///< Directed conditional hit only. Never denotes a complete inventory.
    bool unfiltered{true}; ///< True unless this responder has corroborated clear PORL.
};

} // namespace onewireeeprom
