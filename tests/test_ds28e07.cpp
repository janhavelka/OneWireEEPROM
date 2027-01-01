// SPDX-License-Identifier: MIT
#include "Ds2431Fixture.h"

bool rejectsOppositeDS28E07(onewireeeprom::Bus& bus, onewireeeprom::Driver& driver,
                     onewireeeprom::BusConfig b, onewireeeprom::Config c);

namespace {
constexpr auto part = ProfileId::Ds28e07;
constexpr std::size_t rowIndex = 2 + ONEWIRE_EEPROM_PROFILE_DS24B33A;
constexpr bool selected = ONEWIRE_EEPROM_PROFILE_DS28E07;

void selection() {
    ProfileId ids[23]{a1, a2, ProfileId::Ds2431Unmarked, ProfileId::Ds24b33};
    std::size_t n = 4;
    if (ONEWIRE_EEPROM_PROFILE_DS24B33A) ids[n++] = ProfileId::Ds24b33A;
    if (selected) ids[n++] = part;
    if (ONEWIRE_EEPROM_PROFILE_DS2433) ids[n++] = ProfileId::Ds2433;
    if (ONEWIRE_EEPROM_PROFILE_DS2430A) ids[n++] = ProfileId::Ds2430a;
    if (ONEWIRE_EEPROM_PROFILE_DS28EC20) ids[n++] = ProfileId::Ds28ec20;
    if (ONEWIRE_EEPROM_PROFILE_DS28EC20A) ids[n++] = ProfileId::Ds28ec20A;
    if (ONEWIRE_EEPROM_PROFILE_DS28E04) ids[n++] = ProfileId::Ds28e04;
    if (ONEWIRE_EEPROM_PROFILE_DS28E05) ids[n++] = ProfileId::Ds28e05;
    if (ONEWIRE_EEPROM_PROFILE_TMF0008) ids[n++] = ProfileId::Tmf0008;
    if (ONEWIRE_EEPROM_PROFILE_TMF0020) ids[n++] = ProfileId::Tmf0020;
    if (ONEWIRE_EEPROM_PROFILE_TMF0064) ids[n++] = ProfileId::Tmf0064;
    if (ONEWIRE_EEPROM_PROFILE_DS2502) ids[n++] = ProfileId::Ds2502;
    if (ONEWIRE_EEPROM_PROFILE_DS2505) ids[n++] = ProfileId::Ds2505;
    if (ONEWIRE_EEPROM_PROFILE_DS2506) ids[n++] = ProfileId::Ds2506;
    if (ONEWIRE_EEPROM_PROFILE_DS28E54) ids[n++] = ProfileId::Ds28e54;
    if (ONEWIRE_EEPROM_PROFILE_DS2432) ids[n++] = ProfileId::Ds2432;
    if (ONEWIRE_EEPROM_PROFILE_GX2431) ids[n++] = ProfileId::Gx2431;
    if (ONEWIRE_EEPROM_PROFILE_GXE00) ids[n++] = ProfileId::Gxe00;
    if (ONEWIRE_EEPROM_PROFILE_GX2505) ids[n++] = ProfileId::Gx2505;
    CHECK(matchesSelection(ids, 4, WireSpeed::Standard) == (n == 4));
    CHECK(matchesSelection(ids, n, WireSpeed::Standard));
    CHECK(!matchesSelection(ids, n, WireSpeed::Overdrive));
    CHECK(bool(compiledPart(2)) == (n > 4) && !compiledPart(n - 2));
    CHECK((compiledPart(rowIndex) && compiledPart(rowIndex)->variants->id == part) == selected);
    if (!selected) {
        ids[4] = part;
        CHECK(!matchesSelection(ids, 5, WireSpeed::Standard));
    }
    CHECK(bool(resolveProfile({part, 1}, target)) == selected);
    CHECK(!resolveProfile({part, 0}, target) && !resolveProfile({ProfileId::Unknown, 1}, target));
    Fixture f;
    auto config = f.driver.getSettings().config;
    CHECK(rejectsOppositeDS28E07(f.bus, f.driver, {f.port, &f.slot, 1}, config));
    auto wrong = config.selection;
    wrong.optional ^= 1u;
    CHECK(!wrong.matches());
    CHECK(f.bus.bind({f.port, &f.slot, 1, false, wrong}).is(Err::UnsupportedProfile));
    config.selection = wrong;
    CHECK(f.driver.bind(f.bus, config).is(Err::UnsupportedProfile));
    for (auto id : {ProfileId::Unknown, part}) {
        config.selection = clientSelection;
        config.identity.profile = config.window.participant = id;
        config.window.minimumMv = 3000;
        if (id == part && selected) continue;
        CHECK(f.driver.bind(f.bus, config).is(Err::UnsupportedProfile));
        f.request.source.identity = config.identity;
        f.request.source.window = config.window;
        f.history.source = f.grant.source = f.request.source;
        CHECK(f.driver.write({}, f.request, f.grant, f.history, f.storage).status().is(Err::UnsupportedProfile));
        f.grant.operation = f.request.operation = MemoryOp::Read;
        CHECK(f.driver.read({}, f.request, f.grant, {f.input.data(), 1}).status().is(Err::UnsupportedProfile));
        f.grant.operation = f.request.operation = MemoryOp::Edit;
    }
    CHECK(!f.trace.total && !f.script.stages && !f.image.frames);
}

#if ONEWIRE_EEPROM_PROFILE_DS28E07
struct Device : Fixture {
    explicit Device(ProfileId id = part) : Fixture(id, false, false, 12507, 3000) {
        trace.skip = 0;
    }

    ControlRead inspect() {
        request.operation = grant.operation = MemoryOp::ReadControls;
        request.region = grant.allowed = controls;
        request.span = {0, 8};
        history.expected = image.controls;
        Row work{};
        return driver.readControls(job(), request, grant, work, &history);
    }
};

void facts() {
    Device f;
    const auto* p = resolveProfile({part, 19}, target);
    CHECK(p && compiledPart(rowIndex) && p == compiledPart(rowIndex)->variants);
    if (!p) return;
    CHECK(p->manufacturer == Manufacturer::AnalogDevices && p->documentRevision == 7 && p->family == 0x2d);
    CHECK(p->minimumMv == 3000 && p->maximumMv == 5250 && p->minimumC == -40 && p->maximumC == 85);
    CHECK(p->capacity == 128 && p->pageBytes == 32 && p->unitBytes == 8 && p->controls && !p->erasedByte);
    CHECK(p->minimumCopyBytes == 8 && p->scratchpadBytes == 8 && p->startupUs == 2000);
    CHECK(p->commands.readEffect == ReadEffect::Preserve && p->commands.memoryCrc == FrameCrc::None);
    CHECK(p->commands.scratchpadCrc == FrameCrc::Inverted16 && p->commands.fixedZeroMask == 0x58);
    CHECK(p->commands.origin == CopyOrigin::LastEsRisePlusReh && !p->overdriveOffsetUs && !p->copy);
    CHECK(!p->writeImplemented && supportsOperation(*p, MemoryOp::ReadControls));
    for (auto op : {MemoryOp::Edit, MemoryOp::Prepare, MemoryOp::Activate, MemoryOp::ProtectPage,
                    MemoryOp::LockCopies, MemoryOp::EditEmulated, MemoryOp::EditUser, MemoryOp::Recover})
        CHECK(!supportsOperation(*p, op));
    auto line = f.line;
    CHECK(fitsProfile(*p, line));
    line.writeZero.minNs = 59999;
    CHECK(line.valid() && !fitsProfile(*p, line) && fitsProfile(*resolveProfile({a2, 19}, target), line));
    line = f.line;
    line.resetLow.maxNs = 640001;
    CHECK(!fitsProfile(*p, line));
    line = f.line;
    line.speed = WireSpeed::Overdrive;
    CHECK(!fitsProfile(*p, line));
    for (std::size_t n = 0; n < 128; ++n) {
        const auto row = scratchpadFrame(*p, {n, 8});
        CHECK(bool(row) == (n % 8 == 0));
        if (row) CHECK(row->endingOffset == 7 && row->writeCrc == FrameCrc::Inverted16);
        CHECK(!scratchpadFrame(*p, {n, 7}));
    }
}

void refusals() {
    Device f;
    const auto write = [&] { return f.driver.write({}, f.request, f.grant, f.history, f.storage); };
    const auto denied = write();
    CHECK(denied.status().is(Err::UnsupportedProfile) && !denied.wear());
    CHECK(denied.risk && denied.risk->offset == 32 && denied.risk->length == 8);
    f.request.span = {127, 2};
    CHECK(write().status().is(Err::OutOfRange));
    f.request.operation = f.grant.operation = MemoryOp::Read;
    CHECK(f.driver.read({}, f.request, f.grant, {f.input.data(), 2}).status().is(Err::OutOfRange));
    // Q013: neither a plausible value nor FFh in the caller buffer is evidence.
    f.request.region = f.grant.allowed = {RegionKind::Reserved, {255, 1}};
    f.request.span = {0, 1};
    for (std::uint8_t supplied : {std::uint8_t{0xff}, std::uint8_t{0xa1}}) {
        auto value = supplied;
        const auto revision = f.driver.read({}, f.request, f.grant, {&value, 1});
        CHECK(revision.status().is(Err::UnsupportedProfile) && !revision.result.validPrefix);
        CHECK(value == supplied && !revision.acquisitions);
    }
    f.request.region = f.grant.allowed = controls;
    f.request.operation = f.grant.operation = MemoryOp::Activate;
    ProtectionPermit permit;
    permit.grant = f.grant;
    permit.authorized = true;
    const auto activation = f.driver.permanentlyActivateEmulation({}, {f.request, nullptr, true}, permit, {});
    CHECK(activation.write.status().is(Err::UnsupportedProfile) && !activation.write.wear());
    CHECK(activation.write.risk && activation.write.risk->offset == 128 && activation.write.risk->length == 8);
    CHECK(activation.additional && activation.additional->physical.length == 32);
    CHECK(!f.trace.total && !f.image.frames && !f.script.stages && !f.script.copies);
}

void reads() {
    Device f;
    f.grant.operation = f.request.operation = MemoryOp::Read;
    f.request.span = {127, 1};
    ReadBuffer buffer{f.input.data(), 2, f.scratch.data(), 16};
    const auto raw = f.driver.read(f.job(), f.request, f.grant, buffer);
    CHECK(raw.status().ok() && raw.acquisitions == 1 && f.input[0] == 7 && !raw.erasedByte);
    CHECK(f.trace.events[70].data[0] == 0xf0 && f.trace.events[70].data[1] == 127);
    f.request.span = {7, 2};
    f.grant.operation = f.request.operation = MemoryOp::Corroborate;
    f.trace.total = f.trace.size = 0;
    const auto pair = f.driver.read(f.job(), f.request, f.grant, buffer);
    CHECK(pair.status().ok() && pair.result.validPrefix == 2 && pair.acquisitions == 4);
    CHECK(pair.extent.offset == 0 && pair.extent.length == 16 && pair.result.transfer.rxBytes == 32);
    CHECK(pair.integrity == ReadIntegrity::Corroborated && f.input[0] == 7 && !f.input[1]);
    f.trace.total = f.trace.size = 0;
    f.bridge.faults[0] = {2 + acquisition + 69, Fault::Flip, 0};
    const auto conflict = f.driver.read(f.job(), f.request, f.grant, buffer);
    CHECK(conflict.status().is(Err::ConflictingReads) && !conflict.result.validPrefix);
    CHECK(f.image.frames == 7 && !f.script.stages);
}

void registers() {
    for (auto id : {a2, part}) {
        Device f(id);
        f.image.controls = {0, 0x55, 0xaa, 0xff, 0x55, 0xaa, 0x12, 0x34};
        const auto result = f.inspect();
        CHECK(result.status().ok() && result.raw == f.image.controls && result.copyLocked);
        CHECK(result.field == UserField::ManufacturerId && !result.userWritable && !result.editStatus.ok());
        CHECK(result.read.acquisitions == 2 && result.read.result.transfer.rxBytes == 16);
        CHECK(f.image.frames == 2 && f.trace.total == 3 + 2 * acquisition);
        for (auto i : {70u, 206u}) {
            const auto& header = f.trace.events[i];
            CHECK(header.op == Op::Write && header.transferred == 3);
            CHECK(header.data[0] == 0xf0 && header.data[1] == 128 && !header.data[2]);
            CHECK(f.trace.events[i + 1].transferred == 8);
        }
    }
    Device f;
    f.trace.capacity = 0;
    for (unsigned code = 0; code <= 255; ++code) {
        f.image.controls.fill(static_cast<std::uint8_t>(code));
        const auto result = f.inspect();
        CHECK(result.status().ok() && !result.editStatus.ok());
        for (auto state : result.pages)
            CHECK(state == (code == 0x55 ? Protection::Protected :
                            code == 0xaa ? Protection::Emulated : Protection::Open));
        CHECK(result.copyLocked == (code == 0x55 || code == 0xaa));
        CHECK(result.field == (code == 0x55 ? UserField::UserBytes :
                               code == 0xaa ? UserField::ManufacturerId : UserField::Unknown));
    }
    f.trace.total = 0;
    f.bridge.faults[0] = {2 + acquisition + 69, Fault::Flip, 4};
    const auto conflict = f.inspect();
    CHECK(conflict.status().is(Err::ConflictingReads) && conflict.field == UserField::Unknown);
    CHECK(!conflict.read.result.validPrefix && !f.script.stages && !f.script.copies);
}
#endif
} // namespace

int main() {
    selection();
#if ONEWIRE_EEPROM_PROFILE_DS28E07
    facts();
    refusals();
    reads();
    registers();
#endif
    return failures != 0;
}
