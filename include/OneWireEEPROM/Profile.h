// SPDX-License-Identifier: MIT
#pragma once

/// @file
/// Passive silicon facts. No query probes a ROM or permits a command.

#include "OneWireEEPROM/Transport.h"
#include <array>

#ifdef ONEWIRE_EEPROM_CONFIG_DS28E07
#ifndef ONEWIRE_EEPROM_PROFILE_DS28E07
#define ONEWIRE_EEPROM_PROFILE_DS28E07 ONEWIRE_EEPROM_CONFIG_DS28E07
#elif ONEWIRE_EEPROM_PROFILE_DS28E07 != ONEWIRE_EEPROM_CONFIG_DS28E07
#error "Conflicting DS28E07 profile selection"
#endif
#endif
#ifdef ONEWIRE_EEPROM_PROFILE_DS28E07
static_assert(ONEWIRE_EEPROM_PROFILE_DS28E07 == 0 || ONEWIRE_EEPROM_PROFILE_DS28E07 == 1,
              "Select DS28E07 with 0 or 1");
#endif

#ifdef ONEWIRE_EEPROM_CONFIG_DS2433
#ifndef ONEWIRE_EEPROM_PROFILE_DS2433
#define ONEWIRE_EEPROM_PROFILE_DS2433 ONEWIRE_EEPROM_CONFIG_DS2433
#elif ONEWIRE_EEPROM_PROFILE_DS2433 != ONEWIRE_EEPROM_CONFIG_DS2433
#error "Conflicting DS2433 profile selection"
#endif
#endif
#ifdef ONEWIRE_EEPROM_PROFILE_DS2433
static_assert(ONEWIRE_EEPROM_PROFILE_DS2433 == 0 || ONEWIRE_EEPROM_PROFILE_DS2433 == 1,
              "Select DS2433 with 0 or 1");
#endif

#ifdef ONEWIRE_EEPROM_CONFIG_DS24B33A
#ifndef ONEWIRE_EEPROM_PROFILE_DS24B33A
#define ONEWIRE_EEPROM_PROFILE_DS24B33A ONEWIRE_EEPROM_CONFIG_DS24B33A
#elif ONEWIRE_EEPROM_PROFILE_DS24B33A != ONEWIRE_EEPROM_CONFIG_DS24B33A
#error "Conflicting DS24B33A profile selection"
#endif
#endif
#ifdef ONEWIRE_EEPROM_PROFILE_DS24B33A
static_assert(ONEWIRE_EEPROM_PROFILE_DS24B33A == 0 || ONEWIRE_EEPROM_PROFILE_DS24B33A == 1,
              "Select DS24B33A with 0 or 1");
#endif

#ifdef ONEWIRE_EEPROM_CONFIG_DS2430A
#ifndef ONEWIRE_EEPROM_PROFILE_DS2430A
#define ONEWIRE_EEPROM_PROFILE_DS2430A ONEWIRE_EEPROM_CONFIG_DS2430A
#elif ONEWIRE_EEPROM_PROFILE_DS2430A != ONEWIRE_EEPROM_CONFIG_DS2430A
#error "Conflicting DS2430A profile selection"
#endif
#endif
#ifdef ONEWIRE_EEPROM_PROFILE_DS2430A
static_assert(ONEWIRE_EEPROM_PROFILE_DS2430A == 0 || ONEWIRE_EEPROM_PROFILE_DS2430A == 1,
              "Select DS2430A with 0 or 1");
#endif

#ifdef ONEWIRE_EEPROM_CONFIG_DS28EC20
#ifndef ONEWIRE_EEPROM_PROFILE_DS28EC20
#define ONEWIRE_EEPROM_PROFILE_DS28EC20 ONEWIRE_EEPROM_CONFIG_DS28EC20
#elif ONEWIRE_EEPROM_PROFILE_DS28EC20 != ONEWIRE_EEPROM_CONFIG_DS28EC20
#error "Conflicting DS28EC20 profile selection"
#endif
#endif
#ifdef ONEWIRE_EEPROM_PROFILE_DS28EC20
static_assert(ONEWIRE_EEPROM_PROFILE_DS28EC20 == 0 || ONEWIRE_EEPROM_PROFILE_DS28EC20 == 1,
              "Select DS28EC20 with 0 or 1");
#endif

#ifdef ONEWIRE_EEPROM_CONFIG_DS28EC20A
#ifndef ONEWIRE_EEPROM_PROFILE_DS28EC20A
#define ONEWIRE_EEPROM_PROFILE_DS28EC20A ONEWIRE_EEPROM_CONFIG_DS28EC20A
#elif ONEWIRE_EEPROM_PROFILE_DS28EC20A != ONEWIRE_EEPROM_CONFIG_DS28EC20A
#error "Conflicting DS28EC20A profile selection"
#endif
#endif
#ifdef ONEWIRE_EEPROM_PROFILE_DS28EC20A
static_assert(ONEWIRE_EEPROM_PROFILE_DS28EC20A == 0 || ONEWIRE_EEPROM_PROFILE_DS28EC20A == 1,
              "Select DS28EC20A with 0 or 1");
#endif

#ifdef ONEWIRE_EEPROM_CONFIG_TMF0008
#ifndef ONEWIRE_EEPROM_PROFILE_TMF0008
#define ONEWIRE_EEPROM_PROFILE_TMF0008 ONEWIRE_EEPROM_CONFIG_TMF0008
#elif ONEWIRE_EEPROM_PROFILE_TMF0008 != ONEWIRE_EEPROM_CONFIG_TMF0008
#error "Conflicting TMF0008 profile selection"
#endif
#endif
#ifdef ONEWIRE_EEPROM_PROFILE_TMF0008
static_assert(ONEWIRE_EEPROM_PROFILE_TMF0008 == 0 || ONEWIRE_EEPROM_PROFILE_TMF0008 == 1,
              "Select TMF0008 with 0 or 1");
#endif

#ifdef ONEWIRE_EEPROM_CONFIG_TMF0020
#ifndef ONEWIRE_EEPROM_PROFILE_TMF0020
#define ONEWIRE_EEPROM_PROFILE_TMF0020 ONEWIRE_EEPROM_CONFIG_TMF0020
#elif ONEWIRE_EEPROM_PROFILE_TMF0020 != ONEWIRE_EEPROM_CONFIG_TMF0020
#error "Conflicting TMF0020 profile selection"
#endif
#endif
#ifdef ONEWIRE_EEPROM_PROFILE_TMF0020
static_assert(ONEWIRE_EEPROM_PROFILE_TMF0020 == 0 || ONEWIRE_EEPROM_PROFILE_TMF0020 == 1,
              "Select TMF0020 with 0 or 1");
#endif

#ifdef ONEWIRE_EEPROM_CONFIG_TMF0064
#ifndef ONEWIRE_EEPROM_PROFILE_TMF0064
#define ONEWIRE_EEPROM_PROFILE_TMF0064 ONEWIRE_EEPROM_CONFIG_TMF0064
#elif ONEWIRE_EEPROM_PROFILE_TMF0064 != ONEWIRE_EEPROM_CONFIG_TMF0064
#error "Conflicting TMF0064 profile selection"
#endif
#endif
#ifdef ONEWIRE_EEPROM_PROFILE_TMF0064
static_assert(ONEWIRE_EEPROM_PROFILE_TMF0064 == 0 || ONEWIRE_EEPROM_PROFILE_TMF0064 == 1,
              "Select TMF0064 with 0 or 1");
#endif

#ifdef ONEWIRE_EEPROM_OVERDRIVE
static_assert(ONEWIRE_EEPROM_OVERDRIVE == 0, "OneWireEEPROM overdrive is unavailable");
#endif

namespace onewireeeprom {

/// Stable owner declarations. A family code never selects an entry.
enum class ProfileId : std::uint8_t {
    Unknown = 0,           ///< Inventory only.
    Ds2431A1 = 1,          ///< Original DS2431 branded A1.
    Ds2431A2Plus = 2,      ///< Original DS2431 branded A2 or later.
    Ds2431Unmarked = 3,    ///< Proven original DS2431, marking unresolved. No programming.
    Ds24b33 = 4,           ///< Proven original DS24B33.
    Ds2431Automotive = 5,  ///< Excluded DS2431-A1 automotive ordering part.
    Ds24b33A = 6,          ///< Optional ADI DS24B33A, Rev 6.
    Ds24b33Unresolved = 7, ///< Original versus A unknown. Inventory only.
    Ds28e07 = 8,           ///< Optional ADI DS28E07, Rev 7. Standard reads only.
    Ds2433 = 9,            ///< Optional Maxim DS2433, October 2010. Reads only.
    Ds2430a = 10,          ///< Optional ADI DS2430A, March 2026. Standard only.
    Ds28ec20 = 11,         ///< ADI DS28EC20 Rev 10, original.
    Ds28ec20A = 12,        ///< ADI DS28EC20A Rev 10, separate startup load.
    Tmf0008 = 16,          ///< Optional TI TMF0008, SLVSIV3.
    Tmf0020 = 17,          ///< Optional TI TMF0020, SLVSJQ4.
    Tmf0064 = 18           ///< Optional TI TMF0064, SLVSJQ6A.
};

/// Owner evidence for one ROM. Retire the binding when the record changes.
struct Identity {
    ProfileId profile{};        ///< Exact declaration including marking class.
    std::uint64_t provenance{}; ///< Nonzero owner record for maker, part, package and revision.
};

/// Manufacturer as listed on the applicable data sheet.
enum class Manufacturer : std::uint8_t {
    MaximIntegrated, ///< DS2431 Rev 16 or DS2433 10/10.
    AnalogDevices,   ///< DS24B33 and A Rev 6, DS28E07 Rev 7, DS2430A or DS28EC20/A.
    TexasInstruments ///< TI SDQ FRAM.
};

/// Wire address layout.
enum class AddressOrder : std::uint8_t {
    Ta1Ta2, ///< Two bytes, low then high.
    Single  ///< One starting address byte, no E/S authorization.
};

/// Integrity field at the end of one memory command.
enum class FrameCrc : std::uint8_t {
    None,      ///< No payload CRC.
    Inverted16 ///< Inverted CRC-16, low byte first, including opcode and excluding ROM selection.
};

/// Read Memory effects on an existing scratchpad.
enum class ReadEffect : std::uint8_t {
    Preserve,                    ///< Leaves target address, flags and scratchpad intact.
    OverwriteTargetAndScratchpad, ///< Masks address to nine bits, replaces TA and loads pages while reading.
    OverwriteTarget,             ///< DS2433 replaces TA, leaves E/S unchanged. Retire staging.
    ReloadScratchpad,            ///< DS2430A reloads all ordinary bytes on F0.
    InvalidateCopy,              ///< TI forbids Copy after either memory read until restaged.
    BadSequence                  ///< F0 and A5 set internal BS until a new Write Scratchpad address.
};

/// Programming clock reference at the device.
enum class CopyOrigin : std::uint8_t {
    LastEsRise,       ///< Trailing rising edge of the final E/S slot.
    LastEsRisePlusReh, ///< Same edge plus the speed-specific maximum tREH.
    LastLowZero,       ///< DS2433 assist deadline is measured from the end of the final zero low.
    LastKeyRisePlusReh, ///< Final validation key slot rise plus maximum tREH.
    AuthorizationEnd   ///< TI idle interval following the authorization byte.
};

/// Command evidence independent of the selected edit policy.
struct MemoryCommands {
    ReadEffect readEffect{};  ///< Read Memory side effects.
    CopyOrigin origin{};      ///< Start of the specified programming interval.
    FrameCrc scratchpadCrc{}; ///< Read Scratchpad covers actual TA, E/S and returned data if present.
    std::uint8_t endingMask{}; ///< E/S bits holding the last complete byte offset.
    std::uint8_t fixedZeroMask{}; ///< E/S reserved bits required clear.
    AddressOrder addressOrder{AddressOrder::Ta1Ta2}; ///< Both original parts transmit TA1 first.
    FrameCrc memoryCrc{};     ///< Page evidence CRC. TI also requires it for Read. F0 has none.
    FrameCrc copyCrc{};       ///< Copy Scratchpad integrity field.
    std::uint8_t completion{0xaa}; ///< First alternating byte, or zero when no completion is sent.
};

/// Immutable records returned by resolveProfile and compiledPart. Geometry and copy
/// requirements describe the part independently of compiled operations.
struct Profile {
    ProfileId id{};              ///< Exact part and revision class.
    Manufacturer manufacturer{}; ///< Source manufacturer.
    /// Data sheet revision. Zero for DS2433 and initial TI sheets, 1 for TI A,
    /// year suffix 26 for DS2430A.
    std::uint8_t documentRevision{};
    std::uint8_t family{};       ///< Necessary ROM consistency check only.
    std::size_t capacity{};      ///< Ordinary data bytes, excluding controls.
    std::size_t pageBytes{};     ///< Logical page size.
    std::size_t scratchpadBytes{}; ///< Physical staging buffer.
    std::size_t minimumCopyBytes{}; ///< Smallest silicon copy within one scratchpad.
    std::size_t unitBytes{};     ///< Driver edit size and alignment, including D026.
    bool controls{};             ///< Separate protection registers govern page permissions.
    MemoryCommands commands{};   ///< Command evidence for this exact revision.
    std::optional<CopyRequirement> copy{}; ///< Standard speed only. Absent for unresolved power, timing or load.
    std::uint32_t overdriveOffsetUs{}; ///< Silicon offset only. Overdrive unavailable.
    std::uint32_t startupUs{2000}; ///< Exclude power-up presence, allow additional charging time.
    std::int16_t minimumC{-40};  ///< Lower operating temperature in degrees Celsius.
    std::int16_t maximumC{85};   ///< Upper operating temperature in degrees Celsius.
    std::uint32_t minimumMv{2800}; ///< Lower bound only. DS28EC20 also requires an exact supply table.
    std::uint32_t maximumMv{5250}; ///< Maximum voltage at the part.
    std::optional<std::uint8_t> erasedByte{}; ///< No guaranteed factory blank value for either part.
    bool readImplemented{};      ///< Compiled memory read path.
    bool writeImplemented{};     ///< Compiled memory programming path.
    std::uint32_t idleNa{};      ///< Maximum idle input current in nanoamps, before summing peers.
    bool (*timing)(const LineEnvelope&) noexcept{}; ///< Additional board and waveform conditions.
    bool (*supplyTable)(const struct OperatingWindow&) noexcept{}; ///< Disjoint tables require a declared line.
    bool (*residual)(const CopyCircuit&) noexcept{}; ///< Proof for a table-defined programming floor.
};

/// One compiled part. The marking classes reference the same records
/// used by resolveProfile. Inclusion confers no authority on a line.
struct CompiledPart {
    const Profile* variants{}; ///< Static array in selection order.
    std::size_t count{};       ///< Number of exact declarations.
    WireSpeed mode{};         ///< Compiled wire mode for this part.
};

/// @param index Zero-based part number in the linked library.
/// @return Immutable entry, or null at and beyond the end.
const CompiledPart* compiledPart(std::size_t index) noexcept;

/// Compare the complete selection before binding any hardware.
/// @param ids Expected exact IDs in part and then variant order.
/// @param count Number of entries in ids.
/// @param mode Expected wire mode.
/// @return False for a missing, extra, reordered or incompatible selection.
bool matchesSelection(const ProfileId* ids, std::size_t count, WireSpeed mode) noexcept;

/// Client's expected registry in part and variant order. Construct this
/// value in the client, independently of the linked library's records.
struct ProfileSelection {
    /// Standard build, including the read-only DS2431 declaration.
    std::array<ProfileId, 4> ids{ProfileId::Ds2431A1, ProfileId::Ds2431A2Plus,
                                 ProfileId::Ds2431Unmarked, ProfileId::Ds24b33};
    WireSpeed mode{WireSpeed::Standard}; ///< Expected mode of every listed part.
    /// Optional exact IDs. Bits 0-30 denote IDs 8-38. Bit 31 is the preassigned ID 6.
    std::uint32_t optional{};

    /// @return True only for an exact match to the linked registry.
    bool matches() const noexcept;
};

/// Selection compiled in this translation unit. Pass to both bindings when
/// using optional profiles. An empty ProfileSelection always means baseline.
static constexpr ProfileSelection clientSelection = [] {
    ProfileSelection value{};
#if defined(ONEWIRE_EEPROM_PROFILE_DS28E07) && ONEWIRE_EEPROM_PROFILE_DS28E07
    value.optional |= std::uint32_t{1} << 0;
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_DS2433) && ONEWIRE_EEPROM_PROFILE_DS2433
    value.optional |= std::uint32_t{1} << 1;
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_DS24B33A) && ONEWIRE_EEPROM_PROFILE_DS24B33A
    value.optional |= std::uint32_t{1} << 31;
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_DS2430A) && ONEWIRE_EEPROM_PROFILE_DS2430A
    value.optional |= std::uint32_t{1} << 2;
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_DS28EC20) && ONEWIRE_EEPROM_PROFILE_DS28EC20
    value.optional |= std::uint32_t{1} << 3;
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_DS28EC20A) && ONEWIRE_EEPROM_PROFILE_DS28EC20A
    value.optional |= std::uint32_t{1} << 4;
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_TMF0008) && ONEWIRE_EEPROM_PROFILE_TMF0008
    value.optional |= std::uint32_t{1} << 8;
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_TMF0020) && ONEWIRE_EEPROM_PROFILE_TMF0020
    value.optional |= std::uint32_t{1} << 9;
#endif
#if defined(ONEWIRE_EEPROM_PROFILE_TMF0064) && ONEWIRE_EEPROM_PROFILE_TMF0064
    value.optional |= std::uint32_t{1} << 10;
#endif
    return value;
}();

/// @param identity Declaration backed by the caller's provenance record.
/// @param rom Full ROM in wire order.
/// @return Static facts or null for missing provenance, unsupported silicon,
/// mismatched family or invalid CRC. No presence or uniqueness inference.
const Profile* resolveProfile(Identity identity, const RomId& rom) noexcept;

/// @param profile Reference to the original immutable record.
/// @return True only for a library record. A copied or fabricated record
/// cannot substitute different geometry or timing for an exact ID.
bool knownProfile(const Profile& profile) noexcept;

/// @param profile Record from resolveProfile.
/// @param envelope Reviewed receiver timings including uncertainty and all peers.
/// @return Whether this part's standard timing limits fit. Population, supply,
/// temperature, backend, provenance and owner checks remain separate.
bool fitsProfile(const Profile& profile, const LineEnvelope& envelope) noexcept;

/// Data or one complete DS28EC20 control page. Silicon may accept shorter spans.
struct ScratchpadFrame {
    std::uint8_t endingOffset{}; ///< Last staged offset. No E/S byte on a single-address part.
    FrameCrc writeCrc{};         ///< Write Scratchpad covers TA and transmitted bytes if present.
    bool fullUnit{};             ///< Meets the driver's full aligned edit policy. No copy authority.
};

/// @param profile Record from resolveProfile.
/// @param physical Proposed staging span in physical chip coordinates.
/// @return Wire evidence for a legal silicon copy range or empty for an
/// invalid range. A CRC alone cannot satisfy full-page staging.
std::optional<ScratchpadFrame> scratchpadFrame(const Profile& profile, Range physical) noexcept;

} // namespace onewireeeprom
