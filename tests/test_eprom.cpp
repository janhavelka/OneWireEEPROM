// SPDX-License-Identifier: MIT
#include "EpromFixture.h"
#include <string_view>

bool rejectsOppositeDS2502(Bus&, Driver&, BusConfig, Config);
bool rejectsOppositeDS2505(Bus&, Driver&, BusConfig, Config);
bool rejectsOppositeDS2506(Bus&, Driver&, BusConfig, Config);

namespace {
void admission(const Part& p) {
    Fixture f(p, false);
    CHECK(static_cast<unsigned>(p.id) == (p.id == ProfileId::Gx2505 ? 28u : p.small() ? 19u : p.pages == 64 ? 20u : 21u));
    CHECK(clientSelection.matches());
    for (auto reject : {rejectsOppositeDS2502, rejectsOppositeDS2505, rejectsOppositeDS2506})
        CHECK(reject(f.bus, f.driver, {f.port, &f.slot, 1}, f.config));
    auto ambiguous = f.config;
    ambiguous.identity.profile = ProfileId::Unknown;
    CHECK(f.driver.bind(f.bus, ambiguous).is(Err::UnsupportedProfile));
    CHECK(!resolveProfile({p.id, 0}, p.rom));
    const auto* part = resolveProfile(f.config.identity, p.rom);
    CHECK(bool(part) == p.enabled);
    if (!part) {
        CHECK(f.driver.bind(f.bus, f.config).is(Err::UnsupportedProfile));
        CHECK(f.driver.read({}, f.q, f.grant, {}).status().is(Err::UnsupportedProfile));
        f.tmex(1);
        CHECK(f.driver.readTmex({}, f.q, f.grant, {}, f.trace).status().is(Err::UnsupportedProfile));
        CHECK(!f.observed);
        return;
    }
    CHECK(part->eprom && !part->copy && !part->writeImplemented && part->capacity == p.pages * 32);
    CHECK(!scratchpadFrame(*part, {0, 32}));
    for (auto op : {MemoryOp::Edit, MemoryOp::Prepare, MemoryOp::Activate, MemoryOp::ProtectPage,
                    MemoryOp::ProtectBlock, MemoryOp::Recover, MemoryOp::LockCopies, MemoryOp::EditUser,
                    MemoryOp::EditEmulated, MemoryOp::CopyAndLock, MemoryOp::Capture}) {
        CHECK(!supportsOperation(*part, op));
        auto q = f.q;
        q.operation = op;
        MemoryPlan plan{};
        CHECK(planMemory(q, plan).is(Err::UnsupportedProfile));
    }
    auto edit = f.q;
    edit.operation = MemoryOp::Edit;
    CHECK(f.driver.write({}, edit, {edit.source, edit.operation, edit.region, {}, 1}, {})
          .status().is(Err::UnsupportedProfile));
    CHECK(!f.observed);
    // Search ROM can succeed at a voltage where EPROM data is unreliable.
    CHECK(f.bus.checkTarget(f.probe(), p.rom).status().ok());
    const auto before = f.observed;
    for (auto low : {0u, p.floor - 1, 2500u}) {
        auto cfg = f.config;
        cfg.window.minimumMv = low;
        CHECK(f.driver.bind(f.bus, cfg).is(Err::UnsupportedProfile));
        auto q = f.q;
        q.source.window = cfg.window;
        CHECK(f.driver.read({}, q, f.grant, f.buffer).status().is(Err::UnsupportedProfile));
    }
    auto high = f.config;
    high.window.maximumMv = 6001;
    CHECK(f.driver.bind(f.bus, high).is(Err::UnsupportedProfile));
    auto line = f.line;
    line.resetHighNs = 479999;
    CHECK(!fitsProfile(*part, line));
    CHECK(f.observed == before && !f.chip.count);
}

void physical(const Part& p) {
    Fixture f(p);
    const auto& profile = *resolveProfile(f.config.identity, p.rom);
    CHECK(profile.erasedByte == 0xff);
    Range out{};
    for (unsigned a = 0; a <= 8192; ++a) {
        CHECK(checkRange(profile, {RegionKind::Control, {a,1}}, 0, 1, out).ok() == p.implemented(a));
        CHECK(checkRange(profile, f.q.region, a, 1, out).ok() == (a < 32 * p.pages));
    }
    const auto last = 32 * (p.pages - 1);
    for (auto range : {Range{last+31,2}, Range{last+32,1}, Range{SIZE_MAX,1}, Range{1,SIZE_MAX}}) {
        f.q.span = range;
        CHECK(f.driver.read({}, f.q, f.grant, f.buffer).status().is(Err::OutOfRange));
    }
    f.q.span = {last+32,0};
    CHECK(f.driver.read(f.job(), f.q, f.grant, {}).status().ok());
    CHECK(!f.chip.count);
    for (auto a : {0u,last}) {
        f.q.span = {a,32};
        const auto r = f.read();
        CHECK(r.status().ok() && r.acquisitions == 1 && r.result.validPrefix == 32);
        CHECK(r.result.transfer.rxBytes == (p.small() ? 34u : 37u) && r.generation);
        CHECK(r.erasedByte == 0xff);
        CHECK(r.integrity == ReadIntegrity::PageCrc && r.origin == ReadOrigin::Targeted);
        CHECK(f.chip.lastAddress == a && f.chip.dataCrc == (p.small() ? 0xd4u : 0x3c95u));
        for (unsigned i = 0; i < 32; ++i) CHECK(f.data[i] == i);
    }
    CHECK(f.chip.headerCrc == p.lastHeader && !f.chip.statuses);
    f.chip.link(1,1);
    f.q.span = {31,2};
    auto r = f.read();
    CHECK(r.status().ok() && r.acquisitions == 2 && f.data[0] == 31 && f.data[1] == 1);
    CHECK(!f.chip.statuses && f.chip.pages == 4);
    f.q.operation = f.grant.operation = MemoryOp::Read;
    f.q.span = {32,2};
    r = f.read();
    CHECK(r.status().ok() && r.acquisitions == 2 && f.data[0] == 1 && !f.chip.statuses);
    CHECK(r.integrity == ReadIntegrity::Corroborated && r.result.transfer.rxBytes == (p.small() ? 6u : 4u));
    f.q.span = {last+30,2};
    r = f.read();
    CHECK(r.status().ok() && r.acquisitions == 1 && r.result.transfer.rxBytes == 4 && f.data[1] == 31);
    CHECK(r.integrity == ReadIntegrity::PageCrc);
    f.q.operation = f.grant.operation = MemoryOp::ReadControls;
    f.q.span = {0,8};
    for (unsigned a = 0; a <= 512; a += 8) {
        f.q.region = f.grant.allowed = {RegionKind::Control, {a,8}};
        if (!p.implemented(a)) {
            const auto before = f.observed;
            CHECK(f.driver.read({}, f.q, f.grant, f.buffer).status().is(Err::OutOfRange));
            CHECK(f.observed == before);
            continue;
        }
        r = f.read();
        CHECK(r.status().ok() && r.acquisitions == 1 && r.result.transfer.rxBytes == 10);
        CHECK(!r.erasedByte);
        CHECK(std::equal(f.data.begin(), f.data.begin()+8, f.chip.status.begin()+a));
        if (p.small()) CHECK(f.chip.headerCrc == 0x9c);
        if (a == 32) CHECK(f.chip.dataCrc == 0xcb9c);
    }
}

void faults(const Part& p) {
    for (auto fault : {Damage::Header, Damage::StatusHeader, Damage::Payload}) {
        if (!p.small() && fault != Damage::Payload) continue;
        Fixture f(p);
        f.chip.damage = fault;
        const bool terminal = fault == Damage::Payload;
        f.q.operation = f.grant.operation = MemoryOp::Read;
        f.q.span = {terminal ? 32 * p.pages - 2 : 1u, 2};
        if (terminal) f.chip.failPage = p.pages - 1;
        if (fault == Damage::StatusHeader) {
            f.q.operation = f.grant.operation = MemoryOp::ReadControls;
            f.q.region = f.grant.allowed = {RegionKind::Control, {0,8}};
            f.q.span = {0,8};
        }
        const auto r = f.read();
        CHECK(r.status().is(Err::Crc) && !r.result.validPrefix && !r.acquisitions);
        CHECK(r.result.transfer.rxBytes == (terminal ? 4u : 1u) && f.chip.count == 1);
    }
    {
        Fixture f(p);
        f.q.operation = f.grant.operation = MemoryOp::Read;
        f.q.span = {9,2};
        f.chip.damage = Damage::Drift;
        const auto r = f.read();
        CHECK(r.status().is(Err::ConflictingReads) && r.result.transfer.index == 1);
        CHECK(!r.result.validPrefix && r.acquisitions == 2 && f.chip.streams == 2);
    }
    for (auto fault : {Damage::Header, Damage::Payload, Damage::Status, Damage::Continuation, Damage::Conflict}) {
        if (p.small() && (fault == Damage::Continuation || fault == Damage::Conflict)) continue;
        Fixture f(p);
        f.chip.damage = fault;
        f.tmex(2);
        const auto r = f.read();
        CHECK(r.status().is(fault == Damage::Conflict ? Err::ConflictingReads : Err::Crc));
        CHECK(!r.result.validPrefix && !f.trace.count && f.chip.count <= p.frames());
        CHECK(r.result.failed && !r.result.failed->offset && r.result.failed->length == 32);
        CHECK(f.trace.statusSpace == (fault == Damage::Status || fault == Damage::Continuation ||
                                      fault == Damage::Conflict));
    }
    if (!p.small()) {
        Fixture f(p);
        f.chip.damage = Damage::Continuation;
        CHECK(f.read().status().is(Err::Crc) && !f.chip.statuses);
    } else {
        Fixture f(p);
        f.tmex(1);
        f.chip.status[7] = 1;
        CHECK(f.read().status().is(Err::Protocol) && !f.chip.pages);
    }
    for (auto fault : {Damage::Payload, Damage::Remove}) {
        Fixture f(p);
        f.tmex(3);
        f.q.span = {31,2};
        f.chip.link(1,2);
        f.chip.damage = fault;
        f.chip.failPage = 2;
        const auto r = f.read();
        CHECK(r.status().is(fault == Damage::Payload ? Err::Crc : Err::NoDevice));
        CHECK(r.result.validPrefix == 1 && f.data[0] == 31 && r.result.failed && r.result.failed->offset == 1);
        CHECK(f.trace.count == 2 && f.trace.page == 2 && !f.trace.statusSpace && f.trace.address == 64);
    }
}

void consistency(const Part& p) {
    // The first result is only the suffix. Even a synthetic equal-sum
    // change on the next visit must agree with that published byte.
    // EarlySwap keeps the sum and the published byte. Only the CRC differs.
    for (auto change : {Change::None, Change::Swap, Change::EarlySwap}) {
        Fixture f(p);
        f.tmex(3);
        f.q.span = {31, 2};
        f.chip.link(0, 1);
        f.chip.change = change;
        const auto r = f.read();
        CHECK(f.data[0] == 31 && f.chip.count == 3 * p.frames());
        if (change == Change::None) {
            CHECK(r.status().ok() && r.result.validPrefix == 2 && f.data[1] == 1);
        } else {
            CHECK(r.status().is(Err::ConflictingReads) && r.result.validPrefix == 1);
            CHECK(!f.trace.statusSpace && f.trace.page == 1 && f.trace.address == 32);
        }
    }
    for (auto change : {Change::None, Change::PriorLink, Change::PriorLock,
                        Change::Link, Change::Lock, Change::Data, Change::SameCrc,
                        Change::NextLink, Change::NextLock}) {
        const bool next = change == Change::NextLink || change == Change::NextLock;
        const bool prior = next || change == Change::PriorLink || change == Change::PriorLock;
        const bool data = change == Change::Data || change == Change::SameCrc;
        const bool lock = change == Change::PriorLock || change == Change::Lock || change == Change::NextLock;
        if (p.small() && lock) continue;
        Fixture f(p);
        f.tmex(4);
        f.q.span = {0, prior ? 32u : 64u};
        f.chip.link(0, 1);
        f.chip.change = change;
        const auto r = f.read();
        if (change == Change::None) {
            CHECK(r.status().ok() && r.result.validPrefix == 64 && f.trace.count == 3);
            CHECK(f.data[0] == 1 && f.data[32] == 1 && f.chip.count == 3 * p.frames());
            continue;
        }
        CHECK(r.status().is(Err::ConflictingReads));
        CHECK(r.result.validPrefix == (prior ? 0u : 32u) && r.result.failed);
        CHECK(r.result.failed->offset == r.result.validPrefix && r.result.failed->length == 32);
        if (!prior) CHECK(f.data[0] == 1);
        const auto checked = prior ? 1u : 2u;
        CHECK(f.trace.count == checked && f.trace.page == (prior && !next ? 0u : 1u));
        CHECK(f.trace.statusSpace == !data);
        CHECK(f.trace.address == (lock || data ? 32u : p.link() + f.trace.page));
        const auto frames = data ? p.frames() : lock ? 2u : 1u;
        CHECK(f.chip.count == checked * p.frames() + frames);
    }
}

void bridgeFailures(const Part& p) {
    for (auto code : {Err::Protocol, Err::OutOfRange, Err::BufferTooSmall}) {
        Fixture f(p);
        f.tmex(1);
        f.bridge.faults[0] = {f.bridge.trace.total + 4, Fault::Fail, 0, code};
        const auto r = f.read();
        CHECK(r.status().is(code) && !f.driver.isInitialized());
        CHECK(f.driver.getSettings().totalFailures == 1 && f.driver.state() == DriverState::Degraded);
    }
}

void traversal(const Part& p) {
    {
        Fixture f(p);
        f.tmex(p.pages);
        for (unsigned page = 0; page+1 < p.pages; ++page) f.chip.link(page, page+1);
        if (!p.small()) {
            f.chip.status[32] = 0xfe;
            f.chip.status[32+p.pages/8-1] = 0x7f;
        }
        const auto r = f.read();
        CHECK(r.status().ok() && r.acquisitions == p.frames()*p.pages && f.trace.count == p.pages);
        CHECK(r.result.transfer.rxBytes == p.pages * (p.small() ? 44u : 57u));
        for (unsigned i = 0; i < p.pages; ++i) {
            const auto& hop = f.trace.hops[i];
            CHECK(!hop.logical && hop.physical == i && hop.redirect == f.chip.status[p.link()+i]);
            CHECK(hop.writeProtected == (!p.small() && (!i || i == p.pages-1)));
        }
    }
    {
        Fixture f(p);
        f.tmex(2);
        f.chip.link(0,2);
        CHECK(f.read().status().ok() && f.data[0] == 2 && f.trace.count == 2);
        CHECK(f.trace.hops[1].redirect == 255 && !f.trace.hops[0].writeProtected);
    }
    {
        Fixture f(p);
        f.tmex(2);
        f.q.span = {31,2};
        f.chip.link(0,2);
        const auto r = f.read();
        CHECK(r.status().is(Err::BufferTooSmall) && r.result.validPrefix == 1);
        CHECK(r.result.failed && r.result.failed->offset == 1 && r.result.failed->length == 1);
        CHECK(f.trace.page == 1 && f.trace.count == 2 && f.chip.pages == 2);
    }
    for (unsigned kind = 0; kind < 4; ++kind) {
        Fixture f(p);
        f.q.span = {32,1};
        f.tmex(kind == 2 ? 1u : 3u);
        f.chip.link(1, kind == 0 ? 1u : 2u);
        if (kind == 1) f.chip.link(2,1);
        if (kind == 3) {
            if (p.small() || p.pages == 64) f.chip.link(1,p.pages);
            else f.q.region.physical.length = 64;
        }
        const auto r = f.read();
        CHECK(r.status().is(kind == 3 ? Err::OutOfRange : kind == 2 ? Err::BufferTooSmall : Err::Protocol));
        CHECK(f.trace.count == (kind == 1 ? 2u : 1u) && !r.result.validPrefix);
        CHECK(f.chip.pages == f.trace.count);
        if (kind != 2) CHECK(f.trace.statusSpace && f.trace.address == p.link() + f.trace.count);
        const auto health = f.driver.getSettings();
        CHECK(f.driver.isInitialized() && f.driver.isOnline() && health.lastError.is(r.status().code));
        CHECK(!health.totalFailures && !health.consecutiveFailures && health.totalSuccess == 2);
        f.q.operation = MemoryOp::ReadControls;
        f.q.region = {RegionKind::Control, {p.small() ? 0u : 256u, 8}};
        f.q.span = {0,8};
        f.grant = {f.q.source, f.q.operation, f.q.region};
        CHECK(f.read().status().ok() && f.data[p.small() ? 2 : 1] == f.chip.status[p.link() + 1]);
    }
}

void refusal(const Part& p) {
    Fixture f(p);
    const auto before = f.observed;
    f.tmex(2);
    auto grant = f.grant;
    grant.additional.reset();
    CHECK(f.driver.readTmex(f.job(), f.q, grant, f.buffer, f.trace).status().is(Err::Protected));
    if (!p.small()) {
        grant = f.grant;
        grant.protectionScope.lock.offset = 0;
        CHECK(f.driver.readTmex(f.job(), f.q, grant, f.buffer, f.trace).status().is(Err::Protected));
    }
    CHECK(f.driver.read(f.job(), f.q, f.grant, f.buffer).status().is(Err::UnsupportedProfile));
    f.buffer.workspaceBytes = 39;
    CHECK(f.read().status().is(Err::BufferTooSmall));
    f.buffer.workspaceBytes = 40;
    f.buffer.data = reinterpret_cast<std::uint8_t*>(&f.trace);
    CHECK(f.read().status().is(Err::InvalidArgument));
    CHECK(before == f.observed);
}

// Drive the real parser with deterministic, bounded graphs. A separate
// array model walks the graph using destination numbers, including cycles.
void fuzz(const Part& p, unsigned rounds) {
    unsigned seed = 0x250249u;
    const auto draw = [&]() { seed = seed * 1664525u + 1013904223u; return seed >> 8; };
    for (unsigned r = 0; r < rounds; ++r) {
        Fixture f(p);
        const unsigned n = 1 + draw() % std::min(p.pages, 16u);
        const unsigned limit = 1 + draw() % n;
        f.tmex(limit);
        f.q.region.physical.length = n * 32;
        unsigned to[16]{};
        for (unsigned i = 0; i < n; ++i) {
            to[i] = draw() % (n+1);
            if (to[i]) f.chip.link(i,to[i]);
        }
        if (r % 9 < 3) {
            const auto before = f.observed;
            if (r % 9 == 0) f.buffer.workspaceBytes = draw() % 40;
            else f.tmex(r % 9 == 1 ? 0 : 257);
            const auto bad = f.driver.readTmex(f.probe(), f.q, f.grant, f.buffer, f.trace);
            CHECK(bad.status().is(r % 9 == 0 ? Err::BufferTooSmall : Err::InvalidArgument));
            CHECK(f.observed == before);
            continue;
        }
        const auto result = f.read();
        bool visited[16]{};
        unsigned page = 0, length = 0;
        Err expected = Err::Ok;
        for (;;) {
            if (page >= n) { expected = Err::OutOfRange; break; }
            if (visited[page]) { expected = Err::Protocol; break; }
            if (length == limit) { expected = Err::BufferTooSmall; break; }
            visited[page] = true;
            CHECK(length < f.trace.count && f.trace.hops[length].physical == page);
            ++length;
            if (!to[page]) break;
            page = to[page];
        }
        CHECK(result.status().is(expected) && f.trace.count == length);
        CHECK(f.chip.count == length * p.frames());
        CHECK(result.result.validPrefix == (expected == Err::Ok ? 32u : 0u));
    }
}

// The write figures draw both maxima as open ends on all four parts.
void endpoints(const Part& p) {
    Fixture f(p, false);
    auto line = f.line;
    line.slot.maxNs = 119999;
    line.writeOne.maxNs = 14999;
    CHECK(line.valid());
    ++line.slot.maxNs;
    CHECK(!line.valid());
    --line.slot.maxNs;
    ++line.writeOne.maxNs;
    CHECK(!line.valid());
}
} // namespace

int main(int argc, char** argv) {
    for (const auto& p : parts) {
        if (argc == 1) {
            admission(p);
            if (!p.enabled) continue;
            endpoints(p);
            physical(p);
            faults(p);
            consistency(p);
            bridgeFailures(p);
            traversal(p);
            refusal(p);
        } else if (p.enabled) {
            CHECK(argc == 2);
            const std::string_view mode = argv[1];
            CHECK(mode == "--full" || mode == "--fuzz");
            fuzz(p, mode == "--full" ? 1024u : 64u);
        }
    }
}
