// SPDX-License-Identifier: MIT
#include "OneWireEEPROM/OneWireEEPROM.h"
#include "TestLine.h"

#include <cstdio>

namespace {
using namespace onewireeeprom;

int failures{};
#define CHECK(test) do { if (!(test)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #test); ++failures; \
} } while (false)

// Literal stage 3 targets. A collision uses exactly the same ROM bytes.
constexpr RomId d{0x2d, 1, 2, 3, 4, 5, 6, 0x57};
constexpr RomId b{0x23, 1, 2, 3, 4, 5, 6, 0x28};

void identity() {
    CHECK(romCrcValid(d) && romCrcValid(b));
    for (const auto& rom : {d, b}) {
        for (auto id : {ProfileId::Unknown, ProfileId::Ds2431Automotive, ProfileId::Ds24b33A,
                        ProfileId::Ds24b33Unresolved, ProfileId::Ds28e07, ProfileId::Ds2433,
                        static_cast<ProfileId>(255)})
            CHECK(bool(resolveProfile({id, 1}, rom)) ==
                  ((ONEWIRE_EEPROM_PROFILE_DS28E07 && id == ProfileId::Ds28e07 && rom == d) ||
                   (ONEWIRE_EEPROM_PROFILE_DS2433 && id == ProfileId::Ds2433 && rom == b) ||
                   (ONEWIRE_EEPROM_PROFILE_DS24B33A && id == ProfileId::Ds24b33A && rom == b)));
    }
    for (auto id : {ProfileId::Ds2431A1, ProfileId::Ds2431A2Plus,
                    ProfileId::Ds2431Unmarked, ProfileId::Ds24b33}) {
        const auto& rom = id == ProfileId::Ds24b33 ? b : d;
        const auto* p = resolveProfile({id, 1}, rom);
        CHECK(p && p->id == id && knownProfile(*p));
        CHECK(!resolveProfile({id, 0}, rom));
        CHECK(!resolveProfile({id, 1}, id == ProfileId::Ds24b33 ? d : b));
        auto bad = rom;
        bad.back() ^= 1;
        CHECK(!resolveProfile({id, 1}, bad));
        if (!p) continue;
        CHECK(p->readImplemented);
        CHECK(p->writeImplemented == (id == ProfileId::Ds2431A1 || id == ProfileId::Ds2431A2Plus ||
                                      id == ProfileId::Ds24b33));
        CHECK(!p->erasedByte);
        CHECK(p->minimumC == -40 && p->maximumC == 85);
        CHECK(p->minimumMv == 2800 && p->maximumMv == 5250 && p->startupUs == 2000);
        CHECK(p->commands.addressOrder == AddressOrder::Ta1Ta2 && p->pageBytes == 32);
        CHECK(p->commands.memoryCrc == FrameCrc::None && p->commands.copyCrc == FrameCrc::None);
        CHECK(p->commands.completion == 0xaa);
        CHECK(p->copy.has_value() == (id != ProfileId::Ds2431Unmarked));
        if (p->copy) {
            CHECK(p->copy->speed == WireSpeed::Standard && p->overdriveOffsetUs == 0);
            CHECK(p->copy->floorMv == 2800 && p->copy->ceilingMv == 5250);
        }
    }
}

void refusedControls() {
    Driver driver;
    ProtectionPermit permit;
    permit.expected[0] = 0x55;
    for (auto id : {ProfileId::Ds2431A1, ProfileId::Ds2431A2Plus, ProfileId::Ds2431Unmarked,
                    ProfileId::Ds24b33, ProfileId::Ds28e07, ProfileId::Ds28e04, ProfileId::Ds2432,
                    ProfileId::Ds28e54}) {
        MemoryRequest q{};
        q.source.identity = {id, 1};
        q.source.rom = id == ProfileId::Ds24b33 ? b : d;
        const bool external = id == ProfileId::Ds28e04;
        if (external) q.source.rom = {0x1c, 1, 2, 3, 4, 5, 6, 0xf5};
        if (id == ProfileId::Ds2432) {
            q.source.rom[0] = 0x33;
            q.source.rom.back() = crc8(q.source.rom.data(), 7);
        }
        const auto* p = resolveProfile(q.source.identity, q.source.rom);
        if (!p) continue;
        q.operation = MemoryOp::LockCopies;
        q.region = {RegionKind::Control, external ? Range{512, 32} : Range{128, 8}};
        q.span = {external ? 16u : 4u, 1};
        const auto lock = driver.permanentlyLockCopies({}, {q, 0x55, 1, true}, permit, {});
        CHECK(!lock.write.status().ok());
        const bool row = !external && id != ProfileId::Ds24b33 && id != ProfileId::Ds2432;
        if (external)
            CHECK(lock.write.risk && lock.write.risk->offset == 512 && lock.write.risk->length == 32);
        CHECK(bool(lock.copyLock) == row);
        if (row) CHECK(lock.copyLock && lock.copyLock->offset == 128 && lock.copyLock->length == 16);
        CHECK(lock.refreshPages == (row && id != ProfileId::Ds28e54 ? 1 : 0));
        if (!external && !row) continue;
        q.operation = MemoryOp::ProtectPage;
        for (auto index : {0u, 1u, external ? 15u : 3u}) {
            q.span = {index, 1};
            const auto page = driver.permanentlyProtectPage({}, {q, true}, permit, {});
            CHECK(!page.write.status().ok());
            CHECK(page.additional && page.additional->kind == RegionKind::Ordinary &&
                  page.additional->physical.offset == index * 32 && page.additional->physical.length == 32);
        }
    }
}

void controlsAndRows(const Profile& p) {
    // DS2431 Rev 16 pp. 3-4, 7-12, 21. Q018 excludes partial frames.
    CHECK(p.manufacturer == Manufacturer::MaximIntegrated && p.documentRevision == 16);
    CHECK(p.family == 0x2d && p.controls && p.capacity == 128);
    CHECK(p.unitBytes == 8 && p.scratchpadBytes == 8 && p.minimumCopyBytes == 8);
    CHECK(p.commands.endingMask == 7 && p.commands.fixedZeroMask == 0x58);
    CHECK(p.commands.scratchpadCrc == FrameCrc::Inverted16);
    CHECK(p.commands.readEffect == ReadEffect::Preserve);
    CHECK(p.commands.origin == CopyOrigin::LastEsRisePlusReh);
    if (p.copy) {
        CHECK(p.copy->loadUa == 800 && p.copy->offsetUs == 5);
        CHECK(p.copy->holdUs == (p.id == ProfileId::Ds2431A1 ? 12500u : 10000u));
    }
    for (std::size_t address = 0; address < 144; ++address) {
        for (std::size_t length = 0; length <= 9; ++length) {
            const auto frame = scratchpadFrame(p, {address, length});
            CHECK(frame.has_value() == (address < 128 && address % 8 == 0 && length == 8));
            if (!frame) continue;
            CHECK(frame->endingOffset == 7 && frame->fullUnit);
            CHECK(frame->writeCrc == FrameCrc::Inverted16);
        }
    }
}

void pages(const Profile& p) {
    // Original DS24B33 Rev 6 pp. 3-4, 8-13, 22. Check each start and
    // finish, including a one-byte copy ending at 31 with a write CRC.
    CHECK(p.manufacturer == Manufacturer::AnalogDevices && p.documentRevision == 6);
    CHECK(p.family == 0x23 && !p.controls && p.capacity == 512);
    CHECK(p.unitBytes == 32 && p.scratchpadBytes == 32 && p.minimumCopyBytes == 1);
    CHECK(p.commands.endingMask == 0x1f && p.commands.fixedZeroMask == 0x40);
    CHECK(p.commands.scratchpadCrc == FrameCrc::None);
    CHECK(p.commands.readEffect == ReadEffect::OverwriteTargetAndScratchpad);
    CHECK(p.commands.origin == CopyOrigin::LastEsRise);
    CHECK(p.copy && p.copy->loadUa == 2000 && p.copy->offsetUs == 0 && p.copy->holdUs == 5000);
    for (std::size_t address = 0; address < 512; ++address) {
        for (std::size_t length = 0; length <= 33; ++length) {
            const auto frame = scratchpadFrame(p, {address, length});
            const auto end = address % 32 + length;
            CHECK(frame.has_value() == (length > 0 && end <= 32));
            if (!frame) continue;
            CHECK(frame->endingOffset == end - 1);
            CHECK(frame->writeCrc == (end == 32 ? FrameCrc::Inverted16 : FrameCrc::None));
            CHECK(frame->fullUnit == (length == 32));
        }
    }
    CHECK(!scratchpadFrame(p, {0x200, 1}));
    CHECK(!scratchpadFrame(p, {SIZE_MAX, 32}));
    CHECK(!scratchpadFrame(p, {32, SIZE_MAX}));
}

void waveforms(const Profile& row, const Profile& page) {
    Transport port{};
    port.line = {&failures, 0, 1};
    const auto both = test::searchLine(port);
    const auto alone = test::testLine(port);
    CHECK(fitsProfile(row, both) && fitsProfile(page, both) && fitsProfile(row, alone));
    auto copy = page;
    copy.id = ProfileId::Ds2431A1;
    CHECK(!knownProfile(copy) && !fitsProfile(copy, both) && !scratchpadFrame(copy, {0, 32}));

    // DS2431 pp. 2-4, original DS24B33 pp. 2-4. These synthetic
    // substitutions change only the indicated timing guarantee.
    auto e = both;
    e.resetLow.maxNs = 640000;
    CHECK(fitsProfile(row, e) && fitsProfile(page, e));
    e.resetLow.maxNs = 960000;
    e.beforeResetNs = 9999;
    CHECK(!fitsProfile(page, e));
    e.beforeResetNs = 10000;
    CHECK(fitsProfile(page, e) && !fitsProfile(row, e));
    ++e.resetLow.maxNs;
    CHECK(!fitsProfile(page, e));
    e = both;
    e.writeOne.minNs = 1000;
    CHECK(fitsProfile(row, e) && !fitsProfile(page, e));
    --e.writeOne.minNs;
    CHECK(!fitsProfile(row, e));
    e = both;
    e.writeZero.minNs = 52100;
    CHECK(fitsProfile(row, e) && !fitsProfile(page, e));
    --e.writeZero.minNs;
    CHECK(!fitsProfile(row, e));
    e = both;
    e.writeZero = {55000, 55000};
    e.slot.minNs = 65000;
    CHECK(fitsProfile(row, e));
    --e.slot.minNs;
    CHECK(e.valid() && !fitsProfile(row, e));
    e = both;
    e.speed = WireSpeed::Overdrive;
    CHECK(!fitsProfile(row, e) && !fitsProfile(page, e));

    const auto reject = [&](auto change) {
        auto bad = both;
        change(bad);
        CHECK(bad.valid() && !fitsProfile(row, bad) && !fitsProfile(page, bad));
    };
    reject([](auto& line) { line.startupUs = 1999; });
    reject([](auto& line) { line.recoveryNs = 4999; });
    reject([](auto& line) { line.presenceDelay.maxNs = 59999; });
    reject([](auto& line) { line.presenceWidth.minNs = 60001; });
    reject([](auto& line) { line.readLow.minNs = 4999; });
    reject([](auto& line) { line.readSample.maxNs = 15001; });
    reject([](auto& line) { line.writeOne.maxNs = 15001; });
    reject([](auto& line) { line.writeZero.maxNs = 120001; line.slot = {130000, 130000}; });
}
} // namespace

int main() {
    identity();
    refusedControls();
    const auto* page = resolveProfile({ProfileId::Ds24b33, 1}, b);
    if (!page) return 1;
    pages(*page);
    for (auto id : {ProfileId::Ds2431A1, ProfileId::Ds2431A2Plus, ProfileId::Ds2431Unmarked}) {
        const auto* row = resolveProfile({id, 1}, d);
        if (!row) return 1;
        controlsAndRows(*row);
        waveforms(*row, *page);
    }
    return failures ? 1 : 0;
}
