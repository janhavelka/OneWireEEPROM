// SPDX-License-Identifier: MIT
#include "TmfFixture.h"

bool rejectsOppositeTMF0008(onewireeeprom::Bus&, onewireeeprom::Driver&,
                     onewireeeprom::BusConfig, onewireeeprom::Config);
bool rejectsOppositeTMF0020(onewireeeprom::Bus&, onewireeeprom::Driver&,
                     onewireeeprom::BusConfig, onewireeeprom::Config);
bool rejectsOppositeTMF0064(onewireeeprom::Bus&, onewireeeprom::Driver&,
                     onewireeeprom::BusConfig, onewireeeprom::Config);

namespace {
void selection(const Part& p) {
    Fixture f(p, false);
    CHECK(clientSelection.matches());
    if (!f.line.population) {
        auto declared = f.line;
        declared.population = &f.population;
        auto port = f.port;
        port.envelope = &declared;
        Bus other;
        ClaimSlot slot{};
        CHECK(!declared.valid() && !other.bind({port, &slot, 1, false, clientSelection}).ok());
    }
    CHECK(rejectsOppositeTMF0008(f.bus, f.driver, {f.port, &f.slot, 1}, f.config));
    CHECK(rejectsOppositeTMF0020(f.bus, f.driver, {f.port, &f.slot, 1}, f.config));
    CHECK(rejectsOppositeTMF0064(f.bus, f.driver, {f.port, &f.slot, 1}, f.config));
    auto mismatch = clientSelection;
    mismatch.optional ^= std::uint32_t{1} << (static_cast<unsigned>(p.id) - 8);
    CHECK(!mismatch.matches());
    CHECK(f.bus.bind({f.port, &f.slot, 1, false, mismatch}).is(Err::UnsupportedProfile));
    f.config.selection = mismatch;
    CHECK(f.driver.bind(f.bus, f.config).is(Err::UnsupportedProfile));
    CHECK(bool(resolveProfile({p.id, 19}, p.rom)) == p.enabled);
    CHECK(!resolveProfile({p.id, 0}, p.rom));
    for (auto id : {ProfileId::Unknown, p.id}) {
        f.config.selection = clientSelection;
        f.config.identity.profile = f.q.source.identity.profile = id;
        f.grant.source = f.q.source;
        if (!p.enabled || id == ProfileId::Unknown) {
            CHECK(f.driver.bind(f.bus, f.config).is(Err::UnsupportedProfile));
            CHECK(f.driver.read({}, f.q, f.grant, {}).status().is(Err::UnsupportedProfile));
        }
        f.q.operation = f.grant.operation = MemoryOp::Edit;
        const auto w = f.driver.write({}, f.q, f.grant, f.storage);
        CHECK(w.status().is(Err::UnsupportedProfile) && !w.wear());
        if (p.enabled && id == p.id)
            CHECK(w.risk && w.risk->offset == p.size - 32 && w.risk->length == 32);
        f.q.operation = f.grant.operation = MemoryOp::Read;
    }
    CHECK(!f.trace.total);
}

void admission(const Part& p) {
    Fixture f(p, false);
    const auto* profile = resolveProfile(f.config.identity, p.rom);
    CHECK(profile && profile->capacity == p.size && profile->unitBytes == 32 && !profile->copy);
    if (!profile) return;
    CHECK(profile->manufacturer == Manufacturer::TexasInstruments && profile->controls);
    CHECK(profile->commands.readEffect == ReadEffect::InvalidateCopy);
    CHECK(profile->commands.memoryCrc == FrameCrc::Inverted16);
    for (auto op : {MemoryOp::Read, MemoryOp::ReadControls, MemoryOp::Corroborate})
        CHECK(supportsOperation(*profile, op));
    for (auto op : {MemoryOp::Edit, MemoryOp::Recover, MemoryOp::Prepare, MemoryOp::Activate,
                    MemoryOp::ProtectPage, MemoryOp::LockCopies, MemoryOp::EditUser, MemoryOp::EditEmulated})
        CHECK(!supportsOperation(*profile, op));
    const auto reject = [&](auto change) {
        auto e = f.line;
        change(e);
        CHECK(!fitsProfile(*profile, e));
    };
    CHECK(fitsProfile(*profile, f.line));
    reject([](auto& e) { e.population = nullptr; });
    const auto rejectBoard = [&](auto change) {
        auto board = f.population;
        change(board);
        reject([&](auto& e) { e.population = &board; });
    };
    rejectBoard([](auto& board) { board.pullupOhm = 501; });
    rejectBoard([](auto& board) { board.tolerancePpm = 10001; });
    rejectBoard([](auto& board) { board.cablePf = 1701; });
    rejectBoard([](auto& board) { board.noAddedCapacitor = false; });
    rejectBoard([](auto& board) { board.startupVerified = false; });
    reject([](auto& e) { e.resetLow.maxNs = 550001; });
    reject([](auto& e) { e.speed = WireSpeed::Overdrive; });
    auto config = f.config;
    config.window.maximumMv = 5250;
    CHECK(f.driver.bind(f.bus, config).is(Err::UnsupportedProfile));
    config.window.minimumMv = 4750;
    CHECK(f.driver.bind(f.bus, config).is(Err::UnsupportedProfile));
    f.population.minimumMv = 4750;
    f.population.maximumMv = 5250;
    f.circuit.sourceMinMv = f.circuit.sourceMaxMv = 5000;
    f.port.supply = CopySupply{800, 4750, 5250, 0, 1001};
    CHECK(f.bus.bind({f.port, &f.slot, 1, false, clientSelection}).ok());
    CHECK(f.driver.bind(f.bus, config).ok());
    config.window.minimumC = -11;
    CHECK(f.driver.bind(f.bus, config).is(Err::UnsupportedProfile));
    f.wire.owner.poweredUs = 10000;
    CHECK(!f.driver.initialize(f.probeJob()).status().ok() && !f.trace.total);
    f.wire.owner.poweredUs = 15000;
    f.wire.devices[0].present = false;
    CHECK(f.driver.initialize(f.probeJob()).status().is(Err::NoDevice));
    CHECK(f.driver.recover(f.probeJob(true)).status().is(Err::NoDevice));
    unsigned resets{};
    for (std::size_t n = 0; n < f.trace.size; ++n) {
        const auto& e = f.trace.events[n];
        if (e.op != Op::Reset) continue;
        ++resets;
        CHECK(e.reply.resetLow && e.reply.resetLow->minNs >= 480000 && e.reply.resetLow->maxNs <= 550000);
    }
    CHECK(resets == 2 && !f.chip.count);
}

void bounds(const Part& p) {
    Fixture f(p);
    const auto& profile = *resolveProfile(f.config.identity, p.rom);
    for (unsigned a = 0; a < 8192; ++a) {
        Range range{};
        CHECK(checkRange(profile, {RegionKind::Control, {a, 1}}, 0, 1, range).ok() == f.chip.defined(a));
        CHECK(checkRange(profile, f.q.region, a, 1, range).ok() == (a < p.size));
    }
    Unit unit{};
    CHECK(nextUnit(profile, f.q.region, p.size - 1, 1, Boundary::Protection, unit).ok());
    CHECK(unit.physical.offset == (p.blocks - 1) * p.width && unit.slice.length == 1);
    CHECK(unit.physical.length == p.size - unit.physical.offset && unit.alignment == p.width);
    f.q.span = {p.size - 1, 2};
    CHECK(f.driver.read({}, f.q, f.grant, {}).status().is(Err::OutOfRange));
    f.q.span = {p.size - 1, 1};
    f.grant.allowed.physical = f.q.span;
    CHECK(f.driver.read(f.job(), f.q, f.grant, {}).status().is(Err::Protected));
    for (const auto a : {p.size, 0xa00u, 0x1faau, p.lock + 5, p.lock + 6, 0xffffu}) {
        if (f.chip.defined(a)) continue;
        f.q.operation = f.grant.operation = MemoryOp::ReadControls;
        f.q.region = f.grant.allowed = {RegionKind::Control, {a, 1}};
        f.q.span = {0, 1};
        CHECK(f.driver.read({}, f.q, f.grant, {}).status().is(Err::OutOfRange));
    }
    CHECK(!f.trace.total);
}

void reads(const Part& p) {
    Fixture f(p);
    auto r = f.read();
    CHECK(r.status().ok() && r.result.validPrefix == 1 && f.data[0] == 31);
    CHECK(r.acquisitions == 1 && r.integrity == ReadIntegrity::PageCrc && r.result.transfer.rxBytes == 34);
    CHECK(f.chip.pages == 1 && f.chip.addresses[0] == p.size - 32);
    CHECK(f.chip.frame[35] + 256u * f.chip.frame[36] == p.lastCrc);
    f.q.operation = f.grant.operation = MemoryOp::Corroborate;
    f.q.span = {p.size - 33, 2};
    r = f.read();
    CHECK(r.status().ok() && r.acquisitions == 2 && f.data[0] == 31 && !f.data[1]);
    CHECK(r.result.transfer.rxBytes == 68 && r.extent.length == 64);
    CHECK(f.chip.pages == 3 && f.chip.addresses[1] == p.size - 64 && f.chip.addresses[2] == p.size - 32);
    // Each acquisition has two 66-command searches, Match and three memory callbacks.
    f.bridge.faults[0] = {f.trace.total + 137 + 72, Fault::Flip, 0};
    r = f.read();
    CHECK(r.status().is(Err::Crc) && r.result.validPrefix == 1 && f.chip.pages == 5);
    CHECK(!f.chip.statuses);
}

void controls(const Part& p) {
    Fixture f(p);
    f.q.operation = f.grant.operation = MemoryOp::ReadControls;
    for (const auto fields : {Range{p.controls, p.blocks}, Range{p.lock, 5}}) {
        f.q.region = f.grant.allowed = {RegionKind::Control, fields};
        f.q.span = {0, fields.length};
        f.chip.bytes[fields.offset] = 0xaa;
        f.chip.bytes[fields.offset + fields.length - 1] = 0x55;
        const auto r = f.read();
        CHECK(r.status().ok() && r.result.transfer.rxBytes == 2 * fields.length);
        CHECK(r.acquisitions == 2 && r.integrity == ReadIntegrity::Corroborated);
        CHECK(f.data[0] == 0xaa && f.data[fields.length - 1] == 0x55);
    }
    f.bridge.faults[0] = {f.trace.total + 136 + 71, Fault::Flip, 0};
    const auto r = f.read();
    CHECK(r.status().is(Err::ConflictingReads) && !r.result.validPrefix);
    CHECK(f.chip.statuses == 6 && !f.chip.pages && !f.chip.stages);
    if (p.id != ProfileId::Tmf0020) {
        Fixture full(p);
        full.q.operation = full.grant.operation = MemoryOp::ReadControls;
        full.q.region = full.grant.allowed = {RegionKind::Control, {p.controls, p.lock + 5 - p.controls}};
        full.q.span = {0, full.q.region.physical.length};
        const auto all = full.read();
        CHECK(all.status().ok() && all.result.validPrefix == full.q.span.length && full.chip.statuses == 2);
    }
}
} // namespace

int main() {
    for (const auto& p : parts) {
        selection(p);
        if (!p.enabled) continue;
        admission(p);
        bounds(p);
        reads(p);
        controls(p);
    }
    return failures != 0;
}
