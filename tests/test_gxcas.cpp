// SPDX-License-Identifier: MIT
#include "EpromFixture.h"

bool rejectsOppositeGXE00(Bus&, Driver&, BusConfig, Config);
bool rejectsOppositeGX2505(Bus&, Driver&, BusConfig, Config);

namespace {
constexpr auto eeprom = ProfileId::Gxe00;
constexpr auto eprom = ProfileId::Gx2505;
constexpr RomId smallRom{0x14,1,2,3,4,5,6,0x8f};
constexpr RomId largeRom{0x0b,1,2,3,4,5,6,0x36};
constexpr RomId peer{0x2d,1,2,3,4,5,6,0x57};
static_assert(unsigned(eeprom) == 25 && unsigned(eprom) == 28);

// GXE00 V2.0 pp. 7-8, 21. F0, one address byte, data LSB first.
// A second address byte, a wrap or a stray application command fails.
struct Page {
    Wire& wire;
    unsigned header{}, frames{}, received{};
    bool corrupt{}, replace{};
    static bool slot(void* context, unsigned bit, bool high) {
        auto& self = *static_cast<Page*>(context);
        if (!bit) self.header = self.received = 0;
        if (bit < 16) {
            if (high) self.header |= 1u << bit;
            if (bit == 15) {
                CHECK((self.header & 255) == 0xf0);
                ++self.frames;
            }
            return high;
        }
        const auto address = (self.header >> 8) + (bit - 16) / 8;
        CHECK(high && address < 32);
        ++self.received;
        if (self.replace && bit == 23) ++self.wire.owner.connection;
        const bool flip = self.corrupt && self.frames == 2 && bit == 16;
        return bool((0xa0u + address) & (1u << (bit % 8))) != flip;
    }
};

void ordinary(bool corrupt, bool replace) {
    Time time;
    Upstream upstream;
    FakeBus bridge(time, upstream);
    auto& wire = bridge.wires[0];
    Page page{wire};
    wire.devices[0] = {smallRom, true};
    wire.devices[0].context = &page;
    wire.devices[0].selectedSlot = Page::slot;
    wire.devices[1] = {peer, true};
    wire.owner.exclusiveRom = smallRom;
    auto port = bridge.port(0);
    auto line = searchLine(port);
    LinePart members[]{{eeprom, 1}, {ProfileId::Ds2431A2Plus, 1}};
    LinePopulation pop{members, 2, 2800, 5250, -40, 85, 22, 1500, 0, 0, true, true, true};
    line.recoveryNs = line.beforeResetNs = 6000;
    port.envelope = &line;
    port.callbackUs = 50000;
    ClaimSlot slot;
    Bus bus;
    Driver driver;
    Config config{smallRom, {eeprom, 51}, {7, eeprom, 2800, 5250, -40, 85}, true, 3, clientSelection};
    const auto* p = resolveProfile(config.identity, smallRom);
    CHECK(bool(p) == bool(ONEWIRE_EEPROM_PROFILE_GXE00));
    CHECK(bool(clientSelection.optional & (1u << 17)) == bool(p));
    CHECK(!resolveProfile({eeprom, 0}, smallRom) && !resolveProfile(config.identity, largeRom));
    line.population = &pop;
    if (!p) {
        CHECK(!bus.bind({port, &slot, 1, false, clientSelection}).ok());
        line.population = nullptr;
    } else {
        CHECK(p->manufacturer == Manufacturer::Gxcas && p->documentRevision == 2 && !p->copy);
        CHECK(p->idleNa == 15000 && p->minimumSlotNs == 65360);
        // 5250 mV rail, VOL 400 mV at 4 mA. Bracket 1212.5 ohms.
        pop.pullupOhm = 1212;
        CHECK(!line.valid());
        pop.pullupOhm = 1213;
        CHECK(line.valid());
        pop.pullupOhm = 1500;
        pop.availableUa = 21;
        CHECK(!line.valid());
        pop.availableUa = 22;
        line.recoveryNs = 5000;
        CHECK(!line.valid());
        line.apu = true;
        CHECK(line.valid());
        line.apu = false;
        line.recoveryNs = 6000;
        auto edge = line;
        edge.writeOne = {15000, 15000}; // Effective low including the rise.
        CHECK(edge.valid());
        ++edge.writeOne.maxNs;
        CHECK(!edge.valid());
        pop.size = 1;
        edge = line;
        edge.recoveryNs = 5000;
        edge.resetLow.maxNs = 960000;
        CHECK(edge.valid());
        ++edge.resetLow.maxNs;
        CHECK(!edge.valid());
        --edge.resetLow.maxNs;
        members[0].count = 2;
        pop.availableUa = 30;
        CHECK(!edge.valid());
        edge.recoveryNs = 5001;
        CHECK(edge.valid());
        members[0].count = 1;
        pop.availableUa = 22;
        pop.size = 2;
        pop.maximumMv = 5251;
        CHECK(!line.valid());
        pop.maximumMv = 5250;
        pop.startupVerified = false;
        CHECK(!line.valid());
        pop.startupVerified = true;
    }
    CHECK(bus.bind({port, &slot, 1, false, clientSelection}).ok());
    CHECK(rejectsOppositeGXE00(bus, driver, {port, &slot, 1}, config));
    CHECK(rejectsOppositeGX2505(bus, driver, {port, &slot, 1}, config));
    MemoryRequest q{{bus.binding(), port.line, 1, smallRom, config.identity, config.window, 27},
                    MemoryOp::Corroborate, {RegionKind::Ordinary, {0, 32}}, {31, 1}};
    MemoryGrant grant{q.source, q.operation, q.region};
    if (!p) {
        CHECK(driver.bind(bus, config).is(Err::UnsupportedProfile));
        CHECK(driver.read({}, q, grant, {}).status().is(Err::UnsupportedProfile));
        CHECK(!bridge.trace.total && bus.end().ok());
        return;
    }
    const auto job = [&](TransportBounds b) { return BusRequest{bus.binding(), 1, {time.caller, b.jobUs}, b}; };
    TransportBounds init{};
    CHECK(bus.estimateSearch(2, false, init).ok());
    RomObservation found[2]{};
    SearchCursor cursor{};
    const auto scan = bus.search(job(init), cursor, found, 2);
    CHECK(scan.complete && scan.valid == 2 && !page.frames);
    CHECK(driver.begin(bus, config, job(init)).status().ok());
    auto wrong = config;
    wrong.identity.profile = wrong.window.participant = ProfileId::Ds2430a;
    CHECK(driver.bind(bus, wrong).is(Err::UnsupportedProfile));
    std::uint8_t out = 0, work[64]{};
    ReadBuffer buffer{&out, 1, work, sizeof work};
    MemoryPlan plan{};
    CHECK(planMemory(q, plan).ok() && plan.workspaceBytes == 64 && plan.acquisitions == 2);
    CHECK(plan.extent.length == 32 && !plan.extent.offset && !plan.copy);
    const auto before = bridge.trace.total;
    auto shortGrant = grant;
    shortGrant.allowed.physical = {31, 1};
    CHECK(driver.read(job(plan.bounds), q, shortGrant, buffer).status().is(Err::Protected));
    for (auto span : {Range{31,2}, Range{32,1}, Range{SIZE_MAX,1}, Range{1,SIZE_MAX}}) {
        auto bad = q;
        bad.span = span;
        CHECK(driver.read({}, bad, grant, buffer).status().is(Err::OutOfRange));
    }
    for (auto op : {MemoryOp::Edit, MemoryOp::ReadControls, MemoryOp::ReadLock, MemoryOp::Capture,
                    MemoryOp::ReadApplication, MemoryOp::CopyAndLock, MemoryOp::ProtectPage}) {
        CHECK(!supportsOperation(*p, op));
        auto denied = q;
        denied.operation = op;
        if (op == MemoryOp::CopyAndLock) {
            denied.region = {RegionKind::Otp, {0, 8}};
            denied.span = {0, 8};
            ApplicationPermit permit{};
            CHECK(driver.copyAndLock({}, denied, permit).write.status().is(Err::UnsupportedProfile));
        }
        if (op == MemoryOp::Edit)
            CHECK(driver.write({}, denied, {q.source, op, q.region, {}, 1}, {}).status().is(Err::UnsupportedProfile));
    }
    CHECK(bridge.trace.total == before && !page.frames);
    page.corrupt = corrupt;
    page.replace = replace;
    const auto r = driver.read(job(plan.bounds), q, grant, buffer);
    CHECK(page.header == 0x00f0 && !upstream.lease && !bridge.powered());
    if (replace) {
        CHECK(r.status().is(Err::StaleBinding) && !r.result.validPrefix && page.frames == 1);
    } else if (corrupt) {
        CHECK(r.status().is(Err::ConflictingReads) && !r.result.validPrefix && page.frames == 2);
    } else {
        CHECK(r.status().ok() && r.result.validPrefix == 1 && out == 0xbf && page.frames == 2);
        CHECK(r.result.transfer.txBytes == 26 && r.result.transfer.rxBytes == 64 && page.received == 256);
        CHECK(r.integrity == ReadIntegrity::Corroborated && r.origin == ReadOrigin::Targeted);
        q.operation = grant.operation = MemoryOp::Read;
        CHECK(planMemory(q, plan).ok() && plan.acquisitions == 1);
        const auto raw = driver.read(job(plan.bounds), q, grant, buffer);
        CHECK(raw.status().ok() && raw.integrity == ReadIntegrity::None && raw.result.validPrefix == 1);
        CHECK(page.header == 0x1ff0 && page.received == 8 && page.frames == 3 && out == 0xbf);
        CHECK(raw.result.transfer.txBytes == 13 && raw.result.transfer.rxBytes == 1);
    }
    CHECK(driver.end().ok() && bus.end().ok());
}

void addOnly() {
    const auto& part = parts[3];
    CHECK(part.id == eprom && bool(clientSelection.optional & (1u << 20)) == part.enabled);
    Fixture f(part, false);
    auto ambiguous = f.q;
    ambiguous.source.identity.profile = ProfileId::Unknown;
    CHECK(f.driver.read({}, ambiguous, f.grant, f.buffer).status().is(Err::UnsupportedProfile));
    CHECK(!f.chip.count && !f.observed);
    if (!part.enabled) return;
    const auto* p = resolveProfile(f.config.identity, largeRom);
    CHECK(p && p->manufacturer == Manufacturer::Gxcas && p->documentRevision == 2 && !p->idleNa);
    auto edge = f.line;
    edge.slot.maxNs = 120000;
    CHECK(!edge.valid());
    edge = f.line;
    edge.startupUs = 1999;
    CHECK(!edge.valid());
    CHECK(f.driver.begin(f.bus, f.config, f.probe()).status().ok());
    auto other = f.config;
    other.identity.profile = other.window.participant = ProfileId::Ds2505;
    CHECK(f.driver.bind(f.bus, other).is(Err::UnsupportedProfile));
    // GXCAS pp. 9, 11-12, 21-22. Fresh A5 at 07E0h, link FF.
    f.q.span = {2047,1};
    const auto r = f.read();
    CHECK(r.status().ok() && r.result.validPrefix == 1 && f.data[0] == 31);
    CHECK(f.chip.frame[0] == 0xa5 && f.chip.frame[1] == 0xe0 && f.chip.frame[2] == 7);
    CHECK(f.chip.frame[3] == 0xff && f.chip.frame[4] == 0x9e && f.chip.frame[5] == 0xb5);
    CHECK(f.chip.frame[38] == 0x95 && f.chip.frame[39] == 0x3c);
}

void mixedInventory() {
    Time time;
    Upstream upstream;
    FakeBus bridge(time, upstream);
    auto port = bridge.port(0);
    port.callbackUs = 50000;
    auto line = searchLine(port);
    LinePart members[]{{eprom, 1, 8}, {ProfileId::Unknown, 1, 8}};
    LinePopulation pop{members, 2, 3000, 6000, -40, 85, 1000, 5000, 0, 0, true, true, true};
    line.population = &pop;
    port.envelope = &line;
    Bus bus;
    ClaimSlot slot;
    auto& devices = bridge.wires[0].devices;
    devices[0] = {largeRom, true};
    devices[1] = {{11,7,2,3,4,5,6,0x84}, true};
    for (auto& d : devices)
        d.selectedSlot = [](void*, unsigned, bool) { CHECK(false); return false; };
    const BusConfig config{port, &slot, 1, false, clientSelection};
    CHECK(!bus.bind(config).ok() && !bridge.trace.total);
    members[1].id = ProfileId::Ds2505;
    if (!ONEWIRE_EEPROM_PROFILE_GX2505 || !ONEWIRE_EEPROM_PROFILE_DS2505) {
        CHECK(!bus.bind(config).ok() && !bridge.trace.total);
        return;
    }
    CHECK(bus.bind(config).ok());
    TransportBounds bounds{};
    CHECK(bus.estimateSearch(2, false, bounds).ok());
    SearchCursor cursor{};
    RomObservation found[2]{};
    const auto scan = bus.search({bus.binding(), 1, {time.caller, bounds.jobUs}, bounds}, cursor, found, 2);
    CHECK(scan.complete && scan.valid == 2 && found[0].rom != found[1].rom);
    CHECK(found[0].rom[0] == 11 && found[1].rom[0] == 11);
    const auto before = bridge.trace.total;
    Driver driver;
    Config target{largeRom, {eprom, 123}, {7, eprom, 3000, 6000, -40, 85}, true, 3, clientSelection};
    CHECK(driver.bind(bus, target).ok());
    target.identity.profile = target.window.participant = ProfileId::Ds2505;
    CHECK(driver.bind(bus, target).is(Err::UnsupportedProfile));
    CHECK(bridge.trace.total == before && !upstream.lease && !bridge.armed() && !bridge.powered());
    CHECK(driver.end().ok() && bus.end().ok());
}

// Checkout-only hazard screen for D035. No arm or trigger interface.
// The positive control below is hypothetical, including all upper time
// bounds. Neither Q019 nor Q020 supplies real limits or a qualified path.
enum class Gate { Identity, Path, Population, Voltage, Current, Temperature,
                  Duration, History, Exhausted, Source, Stale, Mismatch, NoBackend };
struct Review {
    Identity target{eprom, 123};
    ProfileId route{eprom}, peerPart{eprom};
    unsigned peerCeilingMv{8000}, minimumMv{7100}, maximumMv{7800}, overshootMv{200};
    unsigned availableUa{11000}, otherUa{1000};
    std::optional<int> cold{-40}, hot{50};
    unsigned shortestUs{480}, longestUs{490};
    std::optional<unsigned> widthLimit, cumulativeLimit;
    struct Debit { RomId rom; RegionKind region; unsigned address, spent, reserved; };
    std::optional<Debit> history;
    bool authenticated{}, unique{true}, isolated{true}, mismatch{};
    unsigned generation{1};
};

Gate screen(const Review& r, const MemorySource& source) {
    if (!r.unique || !r.target.provenance || r.target.provenance != source.identity.provenance ||
        r.target.profile != source.identity.profile || source.rom != largeRom) return Gate::Identity;
    if (r.generation != source.connection) return Gate::Stale;
    if (r.mismatch) return Gate::Mismatch;
    if (r.route != r.target.profile) return Gate::Path;
    if (!r.isolated || r.peerPart != r.target.profile) return Gate::Population;
    // Independent exclusion windows, SILICON D035. Never offer an ADI
    // programmer to a GX part. No maximum width derived from a minimum.
    const auto peak = std::uint64_t{r.maximumMv} + r.overshootMv;
    if (!r.minimumMv || r.minimumMv > r.maximumMv || peak > r.peerCeilingMv) return Gate::Voltage;
    if (r.target.profile == ProfileId::Ds2505)
        return r.minimumMv < 11500 || peak > 12000 ? Gate::Voltage : Gate::Source;
    if (r.target.profile != eprom) return Gate::Identity;
    if (r.minimumMv < 7000 || peak > 8000) return Gate::Voltage;
    if (r.availableUa < 10000ULL + r.otherUa) return Gate::Current;
    if (!r.cold || !r.hot || *r.cold < -40 || *r.hot > 50 || *r.hot < *r.cold) return Gate::Temperature;
    if (!r.widthLimit || r.shortestUs < 480 || r.shortestUs > r.longestUs ||
        r.longestUs > *r.widthLimit) return Gate::Duration;
    if (!r.history || !r.cumulativeLimit || r.history->rom != source.rom ||
        r.history->region != RegionKind::Ordinary || r.history->address != 31) return Gate::History;
    if (r.history->spent > *r.cumulativeLimit || r.history->reserved > *r.cumulativeLimit - r.history->spent ||
        r.longestUs > *r.cumulativeLimit - r.history->spent - r.history->reserved) return Gate::Exhausted;
    return r.authenticated ? Gate::NoBackend : Gate::Source;
}

void pulseRefusals() {
    for (const auto& part : parts) {
        if (part.id != eprom && part.id != ProfileId::Ds2505) continue;
        Fixture f(part, part.enabled);
        auto edit = f.q;
        edit.operation = MemoryOp::Edit;
        edit.span = {31,1};
        const auto refuse = [&](Review input, Gate reason) {
            CHECK(screen(input, edit.source) == reason);
            // Even complete synthetic evidence cannot make a real edit
            // reachable. Fixture observes every callback including power.
            const auto before = f.observed;
            auto q = edit;
            q.source.identity = input.target;
            q.source.connection = input.generation;
            MemoryPlan plan{};
            CHECK(planMemory(q, plan).is(Err::UnsupportedProfile) && !plan.copy);
            const auto result = f.driver.write({}, q, {q.source, q.operation, q.region, {}, 1}, {});
            CHECK(result.status().is(Err::UnsupportedProfile) && !result.wear() && !result.verified);
            CHECK(f.observed == before && !f.bridge.armed() && !f.bridge.powered());
        };
        Review control{};
        control.target = edit.source.identity;
        control.peerPart = control.route = part.id;
        if (part.id == ProfileId::Ds2505) {
            control.peerCeilingMv = 12000;
            refuse(control, Gate::Voltage);
            control.minimumMv = 11500;
            control.maximumMv = 11800;
            refuse(control, Gate::Source);
            continue;
        }
        refuse(control, Gate::Duration);
        control.widthLimit = 490;
        control.history = Review::Debit{largeRom, RegionKind::Ordinary, 31, 500, 10};
        refuse(control, Gate::History);
        control.cumulativeLimit = 1000;
        refuse(control, Gate::Source);
        control.authenticated = true;
        refuse(control, Gate::NoBackend);
        auto r = control;
        r.minimumMv = 11500;
        r.maximumMv = 11800;
        r.peerCeilingMv = 12000;
        refuse(r, Gate::Voltage);
        r = control;
        r.overshootMv = 201;
        r.peerCeilingMv = 9000;
        refuse(r, Gate::Voltage);
        r = control;
        --r.peerCeilingMv;
        refuse(r, Gate::Voltage);
        r = control;
        r.route = ProfileId::Ds2505;
        refuse(r, Gate::Path);
        r = control;
        r.peerPart = ProfileId::Ds2505;
        refuse(r, Gate::Population);
        r.peerPart = ProfileId::Unknown;
        refuse(r, Gate::Population);
        r = control;
        r.target.provenance = 0;
        refuse(r, Gate::Identity);
        r = control;
        --r.availableUa;
        refuse(r, Gate::Current);
        r = control;
        r.hot.reset();
        refuse(r, Gate::Temperature);
        r = control;
        --r.shortestUs;
        refuse(r, Gate::Duration);
        r = control;
        ++r.history->reserved;
        refuse(r, Gate::Exhausted);
        r.history->spent = UINT32_MAX;
        refuse(r, Gate::Exhausted);
        r.history->region = RegionKind::Control;
        refuse(r, Gate::History);
        if (part.enabled) {
            f.chip.damage = Damage::Payload;
            CHECK(f.read().status().is(Err::Crc));
        }
        r = control;
        r.mismatch = true;
        refuse(r, Gate::Mismatch);
        r = control;
        ++r.generation;
        refuse(r, Gate::Stale);
    }
}
} // namespace

int main() {
    ordinary(false, false);
    if (ONEWIRE_EEPROM_PROFILE_GXE00) {
        ordinary(true, false);
        ordinary(false, true);
    }
    addOnly();
    mixedInventory();
    pulseRefusals();
}
