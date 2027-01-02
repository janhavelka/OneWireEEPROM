// SPDX-License-Identifier: MIT
#include "Family23Cases.h"

#include <string_view>

bool rejectsOppositeDS2433(Bus&, Driver&, BusConfig, Config);
bool rejectsOppositeDS24B33A(Bus&, Driver&, BusConfig, Config);

namespace {
void declarations() {
    Writer f;
    const auto config = f.driver.getSettings().config;
    const BusConfig bus{f.port, &f.slot, 1, false, clientSelection};
    const auto owners = f.trace.owners;
    CHECK(rejectsOppositeDS2433(f.bus, f.driver, bus, config));
    CHECK(rejectsOppositeDS24B33A(f.bus, f.driver, bus, config));
    CHECK(f.trace.owners == owners && f.driver.isOnline());
    CHECK(clientSelection.matches() && bool(clientSelection.optional & 2u) == bool(ONEWIRE_EEPROM_PROFILE_DS2433));
    CHECK(bool(clientSelection.optional & 0x80000000u) == bool(ONEWIRE_EEPROM_PROFILE_DS24B33A));
    for (auto part : {legacy, variant, ProfileId::Unknown, ProfileId::Ds24b33Unresolved}) {
        const bool selected = (part == legacy && ONEWIRE_EEPROM_PROFILE_DS2433) ||
                              (part == variant && ONEWIRE_EEPROM_PROFILE_DS24B33A);
        CHECK(bool(resolveProfile({part, 43}, target)) == selected);
        CHECK(!resolveProfile({part, 0}, target));
        if (selected) continue;
        auto wrong = config;
        wrong.identity = {part, 43};
        wrong.window.participant = part;
        CHECK(f.driver.bind(f.bus, wrong).is(Err::UnsupportedProfile));
        auto& source = f.request.source;
        source.identity = wrong.identity;
        source.window = wrong.window;
        f.grant.source = source;
        for (auto op : {MemoryOp::Read, MemoryOp::Corroborate, MemoryOp::ReadControls, MemoryOp::Edit,
                        MemoryOp::Prepare, MemoryOp::Activate, MemoryOp::Recover, MemoryOp::ProtectPage,
                        MemoryOp::LockCopies, MemoryOp::EditUser, MemoryOp::EditEmulated}) {
            f.grant.operation = f.request.operation = op;
            MemoryPlan plan{};
            CHECK(planMemory(f.request, plan).is(Err::UnsupportedProfile) && !plan.risk);
            CHECK(f.driver.read({}, f.request, f.grant, {}).status().is(Err::UnsupportedProfile));
            CHECK(f.driver.write({}, f.request, f.grant, f.storage).status().is(Err::UnsupportedProfile));
        }
    }
    CHECK(!f.trace.total && !f.image.frames && !f.image.copyCommands);
    for (auto part : {legacy, variant}) {
        if (!resolveProfile({part, 99}, target)) continue;
        auto replacement = config;
        replacement.window.participant = part;
        replacement.identity = {part, part == legacy ? 99u : 100u};
        if (part == legacy) {
            const auto callbacks = f.trace.owners + f.trace.snapshots + f.trace.clocks + f.trace.total;
            CHECK(f.driver.bind(f.bus, replacement).is(Err::UnsupportedProfile));
            CHECK(f.driver.isOnline() && f.driver.getSettings().config.identity.profile == id);
            CHECK(f.trace.owners + f.trace.snapshots + f.trace.clocks + f.trace.total == callbacks);
            continue;
        }
        CHECK(f.driver.bind(f.bus, replacement).ok() && !f.driver.isOnline());
        CHECK(f.driver.getSettings().config.identity.profile == part);
    }
}

inline void unsupportedControls(Writer& f) {
    const auto& source = f.request.source;
    const Region control{RegionKind::Control, {128, 8}};
    MemoryRequest q{source, MemoryOp::ReadControls, control, {0, 8}};
    std::array<std::uint8_t, 8> work{};
    CHECK(f.driver.readControls({}, q, {source, q.operation, control}, work).status().is(Err::UnsupportedProfile));
    ProtectionPermit permit;
    permit.authorized = true;
    const auto refused = [](const ProtectionResult& result) {
        CHECK(result.write.status().is(Err::UnsupportedProfile) && !result.write.wear());
    };
    q.span = {0, 1};
    q.operation = MemoryOp::ProtectPage;
    refused(f.driver.permanentlyProtectPage({}, {q, true}, permit, f.storage));
    q.operation = MemoryOp::Activate;
    refused(f.driver.permanentlyActivateEmulation({}, {q, nullptr, true}, permit, f.storage));
    q.operation = MemoryOp::LockCopies;
    q.span = {4, 1};
    refused(f.driver.permanentlyLockCopies({}, {q, 0x55, 0, true}, permit, f.storage));
    q.operation = MemoryOp::EditUser;
    q.span = {6, 2};
    refused(f.driver.editUserBytes({}, q, permit, f.storage));
    q = {source, MemoryOp::Prepare, memory, {0, 32}};
    refused(f.driver.prepareEmulation({}, q, permit, f.storage).result);
    q.operation = MemoryOp::EditEmulated;
    refused(f.driver.editEmulated({}, q, permit, f.storage));
    CHECK(!f.trace.total && !f.image.stages && !f.image.copyCommands);
}

inline void reads(ProfileId part, bool readOnly) {
    Writer f({255, 2}, false, false, 6001, part);
    const auto* p = resolveProfile(f.request.source.identity, target);
    CHECK(p && p->capacity == 512 && p->unitBytes == 32 && p->minimumCopyBytes == 1 && !p->controls);
    if (!p) return;
    CHECK(f.driver.getSettings().config.identity.profile == part);
    CHECK(p->maximumMv == (part == legacy ? 6000u : 5250u) && p->minimumMv == 2800);
    CHECK(p->commands.readEffect == (part == legacy ? ReadEffect::OverwriteTarget :
                                                    ReadEffect::OverwriteTargetAndScratchpad));
    CHECK(p->commands.memoryCrc == FrameCrc::None && p->commands.scratchpadCrc == FrameCrc::None);
    CHECK(p->startupUs == (part == legacy ? 5u : 2000u));
    CHECK(p->writeImplemented == (part != legacy) && bool(p->copy) == (part != legacy));
    auto line = f.line;
    line.writeOne.minNs = 1000;
    CHECK(fitsProfile(*p, line));
    line.writeOne.minNs = 999;
    CHECK(!fitsProfile(*p, line));
    line = f.line;
    line.population = nullptr; // Isolate target timing from the peer's 2 ms startup.
    line.startupUs = p->startupUs - 1;
    CHECK(!fitsProfile(*p, line));
    ++line.startupUs;
    CHECK(fitsProfile(*p, line));
    if (part == legacy) {
        // Fig. 11 excludes both upper ends.
        line.slot.maxNs = 120000;
        CHECK(!fitsProfile(*p, line));
        line.slot.maxNs = 119999;
        CHECK(fitsProfile(*p, line));
        line.writeOne.maxNs = 15000;
        CHECK(!fitsProfile(*p, line));
        line.writeOne.maxNs = 14999;
        CHECK(fitsProfile(*p, line));
        line = f.line;
        line.singleTiming = true;
        line.resetHighNs = 479999;
        CHECK(!fitsProfile(*p, line));
    } else {
        line.resetLow.maxNs = 640001;
        CHECK(!fitsProfile(*p, line));
        line.beforeResetNs = 10000;
        CHECK(fitsProfile(*p, line));
    }
    f.image.scratchpad.fill(0x77);
    f.image.scratchStatus = 0x9f;
    f.request.operation = f.grant.operation = MemoryOp::Corroborate;
    f.grant.allowed.physical = {224, 63};
    std::uint8_t output[2]{};
    const ReadBuffer buffer{output, 2, f.scratch.data(), 64};
    const auto refused = f.driver.read(f.job(), f.request, f.grant, buffer);
    CHECK(refused.status().is(Err::Protected) && refused.extent.offset == 224 && refused.extent.length == 64);
    CHECK(!f.trace.total);
    f.grant.allowed = memory;
    f.trace.skip = 2;
    const auto pair = f.driver.read(f.job(), f.request, f.grant, buffer);
    CHECK(pair.status().ok() && pair.result.validPrefix == 2 && pair.acquisitions == 4);
    CHECK(output[0] == 25 && output[1] == 9 && pair.result.transfer.rxBytes == 128);
    CHECK(f.image.frames == 4 && f.image.target == 256 && f.image.scratchStatus == 0x9f);
    CHECK(f.image.scratchpad[0] == (part == legacy ? 0x77 : 8));
    for (auto pos : {header, header + acquisition}) {
        const auto& t = f.trace.events;
        CHECK(t[pos - 2].op == Op::Reset && t[pos - 1].data[0] == 0x55);
        CHECK(std::equal(target.begin(), target.end(), t[pos - 1].data.begin() + 1));
        CHECK(t[pos].data[0] == 0xf0 && t[pos].data[1] == 0xe0 && !t[pos].data[2]);
        CHECK(t[pos + 1].transferred == 32);
    }
    f.request.operation = f.grant.operation = MemoryOp::Read;
    f.request.span = {511, 1};
    f.trace.total = f.trace.size = 0;
    const auto last = f.driver.read(f.job(), f.request, f.grant, buffer);
    CHECK(last.status().ok() && last.result.transfer.rxBytes == 1 && output[0] == 17);
    CHECK(f.trace.events[header].data[1] == 0xff && f.trace.events[header].data[2] == 1);
    f.trace.total = f.trace.size = 0;
    if (part == legacy) {
        const auto job = f.job();
        TransportBounds recovery{};
        CHECK(f.driver.estimateCheck(true, false, recovery).ok());
        const auto queries = f.trace.owners + f.trace.snapshots + f.trace.clocks;
        f.line.population = nullptr;
        CHECK(f.driver.read(job, f.request, f.grant, buffer).status().is(Err::UnsupportedProfile));
        CHECK(f.driver.recover({f.bus.binding(), 1, {f.time.caller, recovery.jobUs}, recovery})
                  .status().is(Err::UnsupportedProfile));
        CHECK(!f.trace.total && f.trace.owners + f.trace.snapshots + f.trace.clocks == queries);
        f.line.population = &f.population;
    }
    for (auto span : {Range{511, 2}, Range{512, 1}, Range{0x81ff, 1}, Range{SIZE_MAX, 2}}) {
        f.request.span = span;
        CHECK(f.driver.read({}, f.request, f.grant, buffer).status().is(Err::OutOfRange));
        auto edit = f.request;
        edit.operation = MemoryOp::Edit;
        CHECK(f.driver.write({}, edit, f.grant, f.storage).status().is(Err::OutOfRange));
        CHECK(!scratchpadFrame(*p, span));
    }
    for (auto op : {MemoryOp::ReadControls, MemoryOp::Prepare, MemoryOp::Activate, MemoryOp::Recover,
                    MemoryOp::ProtectPage, MemoryOp::LockCopies, MemoryOp::EditUser, MemoryOp::EditEmulated}) {
        CHECK(!supportsOperation(*p, op));
        f.request.operation = op;
        f.request.span = {480, 32};
        MemoryPlan plan{};
        CHECK(planMemory(f.request, plan).is(Err::UnsupportedProfile));
    }
    unsupportedControls(f);
    if (readOnly) return; // No scratchpad staging in the extracted read client.
    // Scratchpad hardware masks the high address bits but computes the
    // inverted write CRC over the supplied bytes. Never issue Copy here.
    matchTarget(f.wire);
    for (auto byte : {0x0f, 0x3f, 0x80, 0x5a}) send(f.wire, static_cast<std::uint8_t>(byte));
    CHECK(receive(f.wire) == 0x2d && receive(f.wire) == 0x1c);
    matchTarget(f.wire);
    send(f.wire, 0xaa);
    CHECK(receive(f.wire) == 0x3f && receive(f.wire) == 0 && receive(f.wire) == 31);
    CHECK(receive(f.wire) == 0x5a);
    f.request.operation = MemoryOp::Recover;
    f.borrow();
    const auto before = f.trace.total;
    InterruptedPage prior{};
    PageRecovery recovery(prior);
    const auto denied = f.driver.recoverPage({}, f.request, {}, recovery, f.storage);
    CHECK(denied.status().is(Err::UnsupportedProfile) && !denied.wear() && !recovery.mismatch());
    CHECK(denied.risk && denied.risk->offset == 480 && denied.risk->length == 32);
    CHECK(!f.image.copyCommands && f.trace.total == before);
}

#if ONEWIRE_EEPROM_PROFILE_DS24B33A
void insertion() {
    PageLine f({0, 1}, false, 6001, variant);
    Driver d;
    const auto& s = f.request.source;
    CHECK(d.bind(f.bus, {target, s.identity, s.window, true, 3, clientSelection}).ok());
    TransportBounds init{};
    CHECK(d.estimateCheck(false, false, init).ok());
    const auto start = [&] {
        return d.initialize({s.binding, 1, {f.time.caller, init.jobUs}, init}).status();
    };
    // A late attachment starts charging as route selection finishes.
    f.wire.devices[0].present = false;
    f.trace.observer = &f.wire;
    f.trace.observe = [](void* context, const Event& event) {
        if (event.op != Op::Select) return;
        auto& wire = *static_cast<Wire*>(context);
        wire.devices[0].present = true;
        wire.owner.poweredUs = 0;
        ++wire.owner.configuration;
    };
    CHECK(start().is(Err::StaleBinding) && !d.isOnline());
    CHECK(f.trace.size == 3 && f.trace.events[0].op == Op::Acquire &&
          f.trace.events[1].op == Op::Select && f.trace.events[2].op == Op::Unlock);
    CHECK(d.end().ok() && f.bus.end().ok());

    // A fresh reviewed route. Age counts from VPUPMIN, not connector detect.
    PageLine fresh({0, 1}, false, 6001, variant);
    const auto& source = fresh.request.source;
    CHECK(d.bind(fresh.bus, {target, source.identity, source.window, true, 3, clientSelection}).ok());
    CHECK(d.estimateCheck(false, false, init).ok());
    const BusRequest job{fresh.bus.binding(), 1, {fresh.time.caller, init.jobUs}, init};
    for (auto age : {0u, 1999u}) {
        fresh.wire.owner.poweredUs = age;
        CHECK(d.initialize(job).status().is(Err::Busy));
        CHECK(fresh.bus.checkTarget(job, target).status().is(Err::Busy));
        CHECK(!fresh.trace.total);
    }
    fresh.wire.owner.poweredUs = 2000;
    CHECK(d.initialize(job).status().ok() && d.isOnline() && fresh.trace.events[2].op == Op::Reset);
    CHECK(d.end().ok() && fresh.bus.end().ok());
}

void peerHold() {
    Writer f({39, 1});
    f.bridge.executor = &f;
    f.bridge.duringHold = [](void* context) {
        auto& peer = *static_cast<Writer*>(context);
        CHECK(peer.bridge.powered());
        peer.wire.devices[2] = {{0x23, 2, 2, 3, 4, 5, 6, 0x71}, true};
        ++peer.wire.owner.configuration;
        peer.wire.owner.poweredUs = 0;
    };
    const auto w = f.run();
    CHECK(w.status().is(Err::StaleBinding) && !w.verified && w.wear() == 1);
    CHECK(w.uncertain && w.uncertain->offset == 32 && w.uncertain->length == 32);
    const auto& t = f.trace.events;
    CHECK(t[release].reply.heldUs == 5001 && t[release].reply.safeUs == 5006);
    CHECK(f.bridge.cutoff() == t[finalBit].end + 5001 && t[release + 1].op == Op::Unlock);
    CHECK(t[release + 1].start >= f.bridge.safeAt() && !f.driver.isOnline() && !f.image.completions);
    const auto events = f.trace.total;
    CHECK(!f.run().status().ok() && f.trace.total == events && f.image.copies == 1);
}

void limits() {
    for (bool switched : {false, true}) {
        PageLine bad({511, 1}, false, 6001, variant);
        CHECK(bad.bus.end().ok());
        if (switched) {
            bad.port.switched = bad.circuit.switched = true;
            bad.port.supply->activationUs = 1;
        } else {
            // 2 mA plus the fixture peer, one microamp short.
            bad.circuit.sourceUa = 2399;
            bad.line = copyLine(bad.circuit, true);
        }
        CHECK(bad.bus.bind({bad.port, &bad.slot, 1, false, clientSelection}).ok());
        bad.request.source.binding = bad.bus.binding();
        MemoryPlan plan{};
        CHECK(planMemory(bad.request, plan).is(Err::PowerUnavailable));
        CHECK(plan.risk && plan.risk->offset == 480 && plan.risk->length == 32 && !bad.trace.total);
        CHECK(bad.bus.end().ok());
    }
    Writer tooShort({511, 1}, false, false, 5001, variant);
    const auto w = tooShort.driver.write({}, tooShort.request, tooShort.grant, tooShort.storage);
    CHECK(w.status().is(Err::PowerUnavailable) && !w.wear() && !tooShort.trace.total);
    CHECK(w.risk && w.risk->offset == 480 && w.risk->length == 32);
    Writer a({511, 1}, false, false, 6001, variant);
    auto job = a.job();
    job.deadline.budgetUs = 638u * 50000u + 10u + 5006u;
    CHECK(a.driver.write(job, a.request, a.grant, a.storage).status().is(Err::Timeout));
    CHECK(!a.trace.total && !a.image.copyCommands);
}
#endif
} // namespace

int main(int argc, char** argv) {
    const bool readOnly = argc == 2 && std::string_view(argv[1]) == "--read-only";
    if (argc != 1 && !readOnly) return 2;
    declarations();
#if ONEWIRE_EEPROM_PROFILE_DS2433
    reads(legacy, readOnly);
#endif
#if ONEWIRE_EEPROM_PROFILE_DS24B33A
    reads(variant, readOnly);
#endif
    if (readOnly) return failures != 0;
    pageVector(id, 0xb4, 0x2232, 5000, 2000);
#if ONEWIRE_EEPROM_PROFILE_DS2433
    Writer f({255, 2}, false, false, 6001, legacy);
    // Even a continuous source with ample capacity cannot turn a typical
    // value into a guaranteed limit.
    const auto w = f.driver.write({}, f.request, f.grant, f.storage);
    CHECK(w.status().is(Err::UnsupportedProfile) && !w.wear() && !f.trace.total);
    CHECK(w.risk && w.risk->offset == 224 && w.risk->length == 64 && !f.image.copyCommands);
#endif
#if ONEWIRE_EEPROM_PROFILE_DS24B33A
    pageVector(variant, 0x6a, 0x7ab2, 6000, 2000);
    pageFaults(variant);
    limits();
    insertion();
    peerHold();
#endif
    return failures ? 1 : 0;
}
