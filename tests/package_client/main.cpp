// SPDX-License-Identifier: MIT
#ifdef ONEWIRE_TEST_ABSENT
#if __has_include(<OneWireEEPROM/OneWireEEPROM.h>)
#error "unexpected portable dependency in absent configuration"
#endif
int main() { return 0; }
#else
#include <OneWireEEPROM/OneWireEEPROM.h>
#include <cstdio>
#include <string_view>
#include <type_traits>

#ifdef ONEWIRE_TEST_ADAPTER
bool adapterMatches();
#endif

int main(int argc, char** argv) {
    using namespace onewireeeprom;
    const std::string_view expectedRevision = argc > 1 ? argv[1] : "unverified";
    const std::string_view expectedVersion = argc > 2 ? argv[2] : VERSION;
    if (expectedRevision != SOURCE_REVISION || expectedRevision != sourceRevision() ||
        expectedVersion != VERSION || expectedVersion != version()) return 1;
    std::printf("%s %s\n", version(), sourceRevision());
#ifdef ONEWIRE_TEST_ADAPTER
    if (!adapterMatches()) return 1;
#endif
    constexpr std::array<std::uint8_t, 9> sample{'1','2','3','4','5','6','7','8','9'};
    std::uint8_t encoded[2]{};
    std::uint16_t decoded{};
    if (crc32(sample.data(), sample.size()) != 0xcbf43926u ||
        !encodeScalar<ByteOrder::Big>(std::uint16_t{0x1234}, encoded).ok() ||
        encoded[0] != 0x12 || encoded[1] != 0x34 ||
        !decodeScalar<ByteOrder::Big>(encoded, decoded).ok() || decoded != 0x1234) return 1;
    constexpr ProfileId defaults[]{ProfileId::Ds2431A1, ProfileId::Ds2431A2Plus,
                                   ProfileId::Ds2431Unmarked, ProfileId::Ds24b33};
    constexpr ProfileId wrong[]{defaults[0], defaults[1], defaults[2], ProfileId::Ds24b33A};
    constexpr ProfileId reordered[]{defaults[1], defaults[0], defaults[2], defaults[3]};
    constexpr ProfileId extra[]{defaults[0], defaults[1], defaults[2], defaults[3], defaults[3]};
    constexpr auto expected = clientSelection;
    // Independent of provider definitions. Without a request, expect baseline.
#ifndef ONEWIRE_TEST_EXPECT_DS28E07
#define ONEWIRE_TEST_EXPECT_DS28E07 0
#endif
#ifndef ONEWIRE_TEST_EXPECT_DS2433
#define ONEWIRE_TEST_EXPECT_DS2433 0
#endif
#ifndef ONEWIRE_TEST_EXPECT_DS24B33A
#define ONEWIRE_TEST_EXPECT_DS24B33A 0
#endif
#ifndef ONEWIRE_TEST_EXPECT_DS2430A
#define ONEWIRE_TEST_EXPECT_DS2430A 0
#endif
#ifndef ONEWIRE_TEST_EXPECT_DS28EC20
#define ONEWIRE_TEST_EXPECT_DS28EC20 0
#endif
#ifndef ONEWIRE_TEST_EXPECT_DS28EC20A
#define ONEWIRE_TEST_EXPECT_DS28EC20A 0
#endif
#ifndef ONEWIRE_TEST_EXPECT_DS28E04
#define ONEWIRE_TEST_EXPECT_DS28E04 0
#endif
#ifndef ONEWIRE_TEST_EXPECT_DS28E05
#define ONEWIRE_TEST_EXPECT_DS28E05 0
#endif
#ifndef ONEWIRE_TEST_EXPECT_TMF0008
#define ONEWIRE_TEST_EXPECT_TMF0008 0
#endif
#ifndef ONEWIRE_TEST_EXPECT_TMF0020
#define ONEWIRE_TEST_EXPECT_TMF0020 0
#endif
#ifndef ONEWIRE_TEST_EXPECT_TMF0064
#define ONEWIRE_TEST_EXPECT_TMF0064 0
#endif
#ifndef ONEWIRE_TEST_EXPECT_DS2502
#define ONEWIRE_TEST_EXPECT_DS2502 0
#endif
#ifndef ONEWIRE_TEST_EXPECT_DS2505
#define ONEWIRE_TEST_EXPECT_DS2505 0
#endif
#ifndef ONEWIRE_TEST_EXPECT_DS2506
#define ONEWIRE_TEST_EXPECT_DS2506 0
#endif
#ifndef ONEWIRE_TEST_EXPECT_DS28E54
#define ONEWIRE_TEST_EXPECT_DS28E54 0
#endif
#ifndef ONEWIRE_TEST_EXPECT_DS2432
#define ONEWIRE_TEST_EXPECT_DS2432 0
#endif
#ifndef ONEWIRE_TEST_EXPECT_GX2431
#define ONEWIRE_TEST_EXPECT_GX2431 0
#endif
#ifndef ONEWIRE_TEST_EXPECT_GXE00
#define ONEWIRE_TEST_EXPECT_GXE00 0
#endif
#ifndef ONEWIRE_TEST_EXPECT_GX2505
#define ONEWIRE_TEST_EXPECT_GX2505 0
#endif
    constexpr RomId rowRom{0x2d, 1, 2, 3, 4, 5, 6, 0x57};
    constexpr RomId pageRom{0x23, 1, 2, 3, 4, 5, 6, 0x28};
    constexpr RomId smallRom{0x14, 1, 2, 3, 4, 5, 6, 0x8f};
    constexpr RomId blockRom{0x43, 1, 2, 3, 4, 5, 6, 0x00};
    constexpr RomId addressedRom{0x1c, 1, 2, 3, 4, 5, 6, 0xf5}; // Factory CRC assumes address 7Fh.
    constexpr RomId tmf0064Rom{0xc3, 1, 2, 3, 4, 5, 6, 0x97};
    constexpr struct { ProfileId id; bool enabled; RomId rom; std::size_t capacity; bool edit; bool read{true}; } parts[]{
        {ProfileId::Ds24b33A, ONEWIRE_TEST_EXPECT_DS24B33A, pageRom, 512, true},
        {ProfileId::Ds28e07, ONEWIRE_TEST_EXPECT_DS28E07, rowRom, 128, false},
        {ProfileId::Ds2433, ONEWIRE_TEST_EXPECT_DS2433, pageRom, 512, false},
        {ProfileId::Ds2430a, ONEWIRE_TEST_EXPECT_DS2430A, smallRom, 32, true},
        {ProfileId::Ds28ec20, ONEWIRE_TEST_EXPECT_DS28EC20, blockRom, 2560, true},
        {ProfileId::Ds28ec20A, ONEWIRE_TEST_EXPECT_DS28EC20A, blockRom, 2560, true},
        {ProfileId::Ds28e04, ONEWIRE_TEST_EXPECT_DS28E04, addressedRom, 512, true},
        {ProfileId::Ds28e05, ONEWIRE_TEST_EXPECT_DS28E05, {0x0d,1,2,3,4,5,6,0xb8}, 112, true},
        {ProfileId::Tmf0008, ONEWIRE_TEST_EXPECT_TMF0008, pageRom, 960, false},
        {ProfileId::Tmf0020, ONEWIRE_TEST_EXPECT_TMF0020, blockRom, 2560, false},
        {ProfileId::Tmf0064, ONEWIRE_TEST_EXPECT_TMF0064, tmf0064Rom, 8096, false},
        {ProfileId::Ds2502, ONEWIRE_TEST_EXPECT_DS2502, {0x09,1,2,3,4,5,6,0x4c}, 128, false},
        {ProfileId::Ds2505, ONEWIRE_TEST_EXPECT_DS2505, {0x0b,1,2,3,4,5,6,0x36}, 2048, false},
        {ProfileId::Ds2506, ONEWIRE_TEST_EXPECT_DS2506, {0x0f,1,2,3,4,5,6,0xc2}, 8192, false},
        {ProfileId::Ds28e54, ONEWIRE_TEST_EXPECT_DS28E54, rowRom, 128, true},
        {ProfileId::Ds2432, ONEWIRE_TEST_EXPECT_DS2432, {0x33, 1, 2, 3, 4, 5, 6, 0xd3}, 128, false, false},
        {ProfileId::Gx2431, ONEWIRE_TEST_EXPECT_GX2431, rowRom, 128, false},
        {ProfileId::Gxe00, ONEWIRE_TEST_EXPECT_GXE00, smallRom, 32, false},
        {ProfileId::Gx2505, ONEWIRE_TEST_EXPECT_GX2505, {0x0b,1,2,3,4,5,6,0x36}, 2048, false}};
    ProfileId selected[4 + sizeof(parts) / sizeof(*parts)]{defaults[0], defaults[1], defaults[2], defaults[3]};
    std::size_t count = 4;
    std::uint32_t mask{};
    for (const auto& part : parts) if (part.enabled) {
        selected[count++] = part.id;
        const auto bit = part.id == ProfileId::Ds24b33A ? 31u : static_cast<unsigned>(part.id) - 8u;
        mask |= std::uint32_t{1} << bit;
    }
    if (expected.optional != mask) return 1;
    if (!expected.matches() || matchesSelection(defaults, 4, WireSpeed::Standard) != (count == 4) ||
        !matchesSelection(selected, count, WireSpeed::Standard) ||
        matchesSelection(defaults, 3, WireSpeed::Standard) ||
        matchesSelection(wrong, 4, WireSpeed::Standard) ||
        matchesSelection(reordered, 4, WireSpeed::Standard) ||
        matchesSelection(extra, 5, WireSpeed::Standard) ||
        matchesSelection(defaults, 4, WireSpeed::Overdrive) ||
        matchesSelection(nullptr, 4, WireSpeed::Standard) || bool(compiledPart(2)) != (count > 4) ||
        compiledPart(count - 2) || compiledPart(SIZE_MAX))
        return 1;
    for (std::size_t n = 0; n < 4; ++n) {
        const bool b = n == 3;
        const auto* part = compiledPart(b ? 1 : 0);
        const auto* p = resolveProfile({defaults[n], 1}, b ? pageRom : rowRom);
        if (!p || !part || !part->variants || part->count != (b ? 1u : 3u) ||
            part->mode != WireSpeed::Standard || p != part->variants + (b ? 0 : n) ||
            static_cast<unsigned>(p->id) != n + 1 ||
            !supportsOperation(*p, MemoryOp::Read) || !supportsOperation(*p, MemoryOp::Corroborate) ||
            supportsOperation(*p, MemoryOp::ReadControls) != !b ||
            supportsOperation(*p, MemoryOp::Edit) != (n != 2) ||
            supportsOperation(*p, MemoryOp::Recover) != b ||
            supportsOperation(*p, static_cast<MemoryOp>(255))) return 1;
        for (auto op : {MemoryOp::Prepare, MemoryOp::Activate, MemoryOp::ProtectPage,
                        MemoryOp::LockCopies, MemoryOp::EditUser, MemoryOp::EditEmulated})
            if (supportsOperation(*p, op) != (n < 2)) return 1;
        const auto copy = *p;
        if (supportsOperation(copy, MemoryOp::Read)) return 1;
    }
    std::size_t next = 2;
    for (const auto& item : parts) {
        const auto* p = resolveProfile({item.id, 1}, item.rom);
        if (bool(p) != item.enabled) return 1;
        if (!p) continue;
        const auto* entry = compiledPart(next++);
        if (!entry || entry->count != 1 || entry->variants != p || p->capacity != item.capacity ||
            entry->mode != (item.id == ProfileId::Ds28e05 ? WireSpeed::Overdrive : WireSpeed::Standard) ||
            supportsOperation(*p, MemoryOp::Read) != item.read || supportsOperation(*p, MemoryOp::Corroborate) != item.read ||
            supportsOperation(*p, MemoryOp::Recover) || supportsOperation(*p, MemoryOp::Edit) != item.edit) return 1;
        const bool ec = item.id == ProfileId::Ds28ec20 || item.id == ProfileId::Ds28ec20A;
        if (supportsOperation(*p, MemoryOp::ProtectBlock) != ec ||
            (ec && (p->unitBytes != 32 || !supportsOperation(*p, MemoryOp::ReadControls) ||
                    supportsOperation(*p, MemoryOp::ProtectPage)))) return 1;
        for (auto op : {MemoryOp::ReadLock, MemoryOp::ReadApplication, MemoryOp::Capture, MemoryOp::CopyAndLock})
            if (supportsOperation(*p, op) != (item.id == ProfileId::Ds2430a)) return 1;
    }
    static_assert(std::is_same_v<decltype(&Status::Ok), Status (*)()>);
    static_assert(std::is_same_v<decltype(&Status::Error),
                                 Status (*)(Err, const char*, std::int32_t)>);
    static_assert(Status::Ok().ok() && Status::Error(Err::Busy, "busy").detail == 0);
    static_assert(Status::Error(Err::Transport, "bridge", -42).detail == -42);
    static_assert(!std::is_copy_constructible_v<Bus> && !std::is_move_constructible_v<Bus>);
    static_assert(std::is_same_v<decltype(&Driver::getSettings), SettingsSnapshot (Driver::*)() const>);
    Driver device;
    std::uint8_t sentinel = 0xff;
    if (device.readByte({}, {}, {}, sentinel).status().ok() || sentinel != 0xff) return 1;
    const Driver& driver = device;
    const auto unavailable = device.read({}, {}, {}, {});
    if (unavailable.status().ok() || unavailable.origin != ReadOrigin::Unknown ||
        unavailable.result.validPrefix || unavailable.acquisitions || unavailable.erasedByte) return 1;
    if (driver.getSettings().available || driver.isBound() || driver.state() != DriverState::Uninit)
        return 1;
    Bus bus;
    BusConfig invalid{};
    invalid.selection = expected;
    if (!bus.bind(invalid).is(Err::InvalidArgument) || bus.binding().bus ||
        !bus.recover({}).status().is(Err::StaleBinding) || !bus.end().ok()) return 1;
    const RomId corrupt{0x2d, 1, 2, 3, 4, 5, 6, 0x56};
    if (!bus.checkTarget({}, corrupt).status().is(Err::Crc)) return 1;
    const auto* profile = resolveProfile({ProfileId::Ds2431A2Plus, 1}, {0x2d, 1, 2, 3, 4, 5, 6, 0x57});
    Unit unit{};
    const auto* page = resolveProfile({ProfileId::Ds24b33, 1}, {0x23, 1, 2, 3, 4, 5, 6, 0x28});
    if (!page || !page->readImplemented || !page->writeImplemented || page->controls || page->erasedByte ||
        !nextUnit(*page, {RegionKind::Ordinary, {0, 512}}, 511, 1, Boundary::Programming, unit).ok() ||
        unit.physical.offset != 480 || unit.physical.length != 32 || unit.slice.offset != 511) return 1;
    const auto refused = device.write({}, {}, {}, {}, {});
    if (refused.status().ok() || refused.risk || refused.wear()) return 1;
    static_assert(!std::is_copy_constructible_v<PageRecovery> && !std::is_move_constructible_v<PageRecovery>);
    static_assert(!std::is_constructible_v<PageRecovery, InterruptedPage&&>);
    InterruptedPage interrupted{};
    PageRecovery recovery(interrupted);
    if (device.write({}, {}, {}, {}).status().ok() ||
        device.recoverPage({}, {}, {}, recovery, {}).status().ok() || recovery.mismatch()) return 1;
    ProtectionPermit permit;
    const auto protection = device.permanentlyProtectPage({}, {}, permit, {});
    if (protection.write.status().ok() || protection.write.wear() ||
        protection.outcome != ProtectionOutcome::Stopped) return 1;
    if (!profile || !profile->readImplemented || !profile->writeImplemented ||
        !nextUnit(*profile, {RegionKind::Ordinary, {0, 128}}, 7, 2, Boundary::Programming, unit).ok() ||
        unit.physical.offset != 0 || unit.physical.length != 8 || unit.slice.length != 1) return 1;
    MemoryPlan plan{};
    MemoryRequest ambiguous{};
    ambiguous.region.kind = RegionKind::Control;
    if (!planMemory(ambiguous, plan).is(Err::UnsupportedProfile) || plan.risk || plan.profile ||
        plan.regionKind != RegionKind::Control ||
        !checkGrant({}, {}).is(Err::UnsupportedProfile)) return 1;
    TransportBounds bounds{};
    const CopyCircuit circuit{};
    if (circuit.handoffLimitUs() || circuit.guaranteed) return 1;
    SearchCursor cursor{};
    const auto empty = bus.search({}, cursor, nullptr, 0);
    if (bus.estimateSearch(1, false, bounds).ok() || !empty.transfer.status().is(Err::BufferTooSmall) ||
        empty.complete || empty.canResume || empty.stored || empty.valid || cursor.lastDevice) return 1;
    if (remaining({0xfffffffeu, 5}, 1) != 2 || estimate({}, {}, bounds).ok()) return 1;
    static_assert(!std::is_copy_constructible_v<TransportCall>);
    ReadResult read{1};
    if (!read.recordChunk({0, 1}, 2, {Status::Ok(), {}, ProtocolPhase::Read, {}, 0, 2}).ok() ||
        !read.status().ok() || read.validPrefix != 1) return 1;
    const auto refusal = summarizeWrite({7, 1}, {}, nullptr, 0, {});
    if (!refusal.status().is(Err::UnsupportedProfile) || refusal.wear() != 0) return 1;
    UnitResult rows[]{{{0, 8}, Status::Ok(), true}, {{8, 8}, Status::Ok()}};
    rows[1].stagedBytes = 8;
    if (!rows[1].recordAttempt(AttemptKind::Ordinary, CopyState::Possible).ok()) return 1;
    rows[1].write = Status::Error(Err::Timeout, "copy");
    const auto partial = summarizeWrite({7, 2}, Range{0, 16}, rows, 2,
                                        {*rows[1].write, {}, ProtocolPhase::Copy, {}, 8, 16});
    if (!partial.status().is(Err::Timeout) || partial.verified != 1 || partial.wear() != 1 ||
        !partial.uncertain || partial.uncertain->offset != 8 || partial.uncertain->length != 8) return 1;
    const onewireeeprom::RomId rom{{0x02, 0x1C, 0xB8, 0x01, 0x00, 0x00, 0x00, 0xA2}};
    if (!onewireeeprom::romCrcValid(rom) || onewireeeprom::familyCode(rom) != 0x02) {
        return 1;
    }
    const std::uint8_t digits[]{'1', '2', '3', '4', '5', '6', '7', '8', '9'};
    return onewireeeprom::crc8(rom.data(), rom.size() - 1) == rom.back() &&
           onewireeeprom::crc16(digits, sizeof(digits)) == 0xBB3D ? 0 : 1;
}
#endif
