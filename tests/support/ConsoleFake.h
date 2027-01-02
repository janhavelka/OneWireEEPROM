// SPDX-License-Identifier: MIT
#pragma once

#include "Console.h"
#include "Ds2430aChip.h"
#include "Ds28ec20Chip.h"
#include "FakeBus.h"
#include "Family23Read.h"
#include "Gxe00Page.h"
#include "TestLine.h"

#include <algorithm>
#include <cstdio>

namespace onewireeeprom::test {

namespace demo = onewireeeprom::example;
inline constexpr RomId ConsoleRow{0x2d, 1, 2, 3, 4, 5, 6, 0x57};
inline constexpr RomId ConsolePage{0x23, 1, 2, 3, 4, 5, 6, 0x28};
inline constexpr RomId ConsoleFamily14{0x14, 1, 2, 3, 4, 5, 6, 0x8f};
inline constexpr ProfileId ConsoleProfile = ProfileId::Ds2431A2Plus;
inline constexpr std::array<std::uint8_t, 8> ConsoleControls{255,255,255,255,255,0x55,0x12,0x34};
inline constexpr Region ConsoleControlRegion{RegionKind::Control, {128, 8}};

struct ConsoleFake {
    static constexpr std::uint32_t callbackMaxUs = 20000;
    std::optional<Region> partition{}, observationGrant{};
    Time time{};
    Upstream upstream{};
    FakeBus first{time, upstream, Power::Continuous};
    const ProfileId secondProfile;
    FakeBus second;
    Transport ports[2]{first.port(0), second.port(0)};
    CopyCircuit circuits[2]{syntheticCircuit(ports[0].line), syntheticCircuit(ports[1].line)};
    LineEnvelope lines[2]{};
    ClaimSlot claims[2][2]{};
    Bus buses[2]{};
    Driver drivers[3]{};
    ReadImage row{}, optionalImage{};
    // Single synthetic participant. GX2431 requires an explicit idle-current bound.
    LinePart rowPart{secondProfile, 1};
    LinePopulation rowPopulation{&rowPart, 1, 3300, 3300, 0, 70, 2000, 1000, 0, 0, true, true, true};
    CopyScript script{};
    Ds24b33Image pages[2]{};
    // As in PageLine, the DS2433 position has a synthetic 8 uA bound.
    // DS24B33A uses its published maximum instead.
    LinePart pageParts[2]{{secondProfile, 1}, {ProfileId::Ds2431A2Plus, 1}};
    LinePopulation pagePopulation{pageParts, 2, 2800, 5250, -40, 85, 2500, 1213, 0, 0, true, true, true};
    Ds2430aChip ds2430a{};
    Ds28ec20Chip ec{};
    Gxe00Page gxe00{second.wires[0]};
    unsigned secondOperations{15};
    std::array<demo::JobUnit, 9> privateSteps{};
    std::size_t privateCount{};
    std::array<std::uint8_t, 128> backup{};
    std::array<std::uint8_t, 8> latest{};
    std::array<std::uint8_t, 8> tail{};
    std::array<std::uint8_t, 8> filled{};
    std::array<std::uint8_t, 8> desired{0x34,0x12,0x12,0x34,0xa5,0xa5,0x5a,0x5a};
    ControlCheck history{};
    std::optional<Region> editRegion{};
    demo::Request authority{};
    demo::Target authorizedTarget{};
    RomId authorizedRom{ConsoleRow};
    std::uint32_t authorizedPort{};
    demo::CommandId admittedCommand{demo::CommandId::Update};
    std::uint64_t ticket{19};
    std::size_t copiesReserved{2};
    bool verifiedBackup{}, permit{}, live{true}, cancellation{}, campaign{}, observed{true}, heapAvailable{}, ready{};
    char keys[2]{};
    bool mismatchLease{}, replaceOnConfigure{};
    std::size_t releaseCalls{};
    WireSpeed speed{WireSpeed::Standard};
    demo::XferStats stats{1};
    demo::Console console;

    static bool optionalRow(ProfileId part) {
        return part == ProfileId::Ds28e07 || part == ProfileId::Gx2431;
    }

    static bool blockDevice(ProfileId part) {
        return part == ProfileId::Ds28ec20 || part == ProfileId::Ds28ec20A;
    }

    static bool optionalPage(ProfileId part) {
        return part == ProfileId::Ds2433 || part == ProfileId::Ds24b33A;
    }

    explicit ConsoleFake(demo::Style style = demo::Style::Machine, ProfileId part = ProfileId::Ds24b33,
                         const char* revision = "1111111111111111111111111111111111111111",
                         const char* buildVersion = "0.1.0-dev.1")
        : secondProfile(part), second(time, upstream,
              (optionalRow(part) || optionalPage(part) || blockDevice(part) || part == ProfileId::Gxe00)
                  ? Power::HostOnly : Power::Continuous),
          console({buildVersion, revision, 21, 1, "native-fake"}, hooks(), style) {
        row.controls = ConsoleControls;
        script.modelProtection = true;
        for (std::size_t n = 0; n < row.bytes.size(); ++n) row.bytes[n] = static_cast<std::uint8_t>(n);
        backup = row.bytes;
        for (auto& page : pages)
            for (std::size_t n = 0; n < page.bytes.size(); ++n) page.bytes[n] = static_cast<std::uint8_t>(n % 256);
        first.wires[0].devices[0] = {ConsoleRow, true};
        first.wires[0].devices[0].image = &row;
        first.wires[0].devices[0].script = &script;
        first.wires[0].devices[1] = {ConsolePage, true};
        first.wires[0].devices[1].ds24b33 = &pages[0];
        auto& device = second.wires[0].devices[0];
        if (part == ProfileId::Gxe00) {
            gxe00.attach(ConsoleFamily14, ConsoleRow);
            secondOperations = 3;
        } else if (part == ProfileId::Ds2430a) {
            ds2430a.readOnly = true;
            ds2430a.attach(device, ConsoleFamily14);
            secondOperations = 3u | (1u << static_cast<unsigned>(MemoryOp::ReadLock));
        } else if (blockDevice(part)) {
            const bool original = part == ProfileId::Ds28ec20;
            device = {{0x43, 1, 2, 3, 4, 5, 6, 0}, true};
            device.context = &ec;
            device.selectedSlot = Ds28ec20Chip::slot;
            for (unsigned i = 0; i < 2560; ++i)
                ec.bytes[i] ^= static_cast<std::uint8_t>((i / 32) ^ (original ? 0x11 : 0x22));
            ec.bytes[2560] = original ? 0x55 : 0xaa;
            ec.bytes[2569] = original ? 0xaa : 0x55;
            ec.bytes[original ? 2590 : 2591] = 0x55;
            secondOperations = 7;
        } else if (optionalRow(part)) {
            const bool gx = part == ProfileId::Gx2431;
            if (gx) rowPart.idleUa = 2;
            device = {ConsoleRow, true};
            device.image = &optionalImage;
            for (std::size_t n = 0; n < optionalImage.bytes.size(); ++n)
                optionalImage.bytes[n] = static_cast<std::uint8_t>(n ^ (gx ? 0x5a : 0xa5));
            // GX's last user byte is frozen even though copy protection is clear.
            if (gx) optionalImage.controls = {0, 0x55, 0xaa, 0xff, 0, 0x55, 0xde, 0xaa};
            else optionalImage.controls = {0xaa, 0, 0xff, 0x55, 0x55, 0xaa, 0x12, 0x34};
            secondOperations = 7;
        } else if (optionalPage(part)) {
            attachFamily23(second.wires[0], pages[1], part, ConsolePage, ConsoleRow);
            if (part == ProfileId::Ds2433) pageParts[0].idleUa = 8;
            secondOperations = 3;
        } else if (part == ProfileId::Ds24b33) {
            device = {ConsolePage, true};
            device.ds24b33 = &pages[1];
        } else return;
        ready = true;
        for (std::size_t n = 0; n < 2; ++n) {
            auto& circuit = circuits[n];
            circuit.switched = false;
            circuit.sourceUa = 2500;
            circuit.peerUa = 400;
            circuit.sourceMinMv = 3600;
            circuit.sourceMaxMv = 5250;
            circuit.edge = {500, 1000};
            circuit.releaseUs = 10012;
            setLine(n);
            ports[n].envelope = &lines[n];

            ports[n].maxTxBytes = ports[n].maxRxBytes = 32;
            ports[n].callbackUs = callbackMaxUs;
            const auto bound = buses[n].bind({ports[n], claims[n], 2, false, clientSelection});
            if (!bound.ok()) std::fprintf(stderr, "fixture bus %zu: %s (%s)\n", n, toString(bound.code), bound.msg);
            ready &= bound.ok();
            bridge(n).trace.observer = this;
            bridge(n).trace.observe = traceHook;
        }
        for (std::size_t n = 0; n < 3; ++n) {
            const auto port = n == 2 ? 1u : 0u;
            const auto profile = port ? secondProfile : n ? ProfileId::Ds24b33 : ConsoleProfile;
            const auto rom = port ? device.rom : n ? ConsolePage : ConsoleRow;
            // The same synthetic ROM on the other port has a separate owner record.
            const auto record = profile == ProfileId::Ds2433 ? 99u : profile == ProfileId::Ds24b33A ? 100u : 19u;
            Config config{rom, {profile, record}, {lines[port].id, profile, 2800, 5250, -40, 85},
                          true, 3, clientSelection};
            if (optionalRow(profile) || blockDevice(profile)) {
                config.identity.provenance = profile == ProfileId::Ds28e07 ? 101u : profile == ProfileId::Gx2431 ? 102u :
                                             profile == ProfileId::Ds28ec20 ? 103u : 104u;
                config.window = {lines[port].id, profile, 3300, 3300, 0, 70};
            }
            const auto bound = drivers[n].bind(buses[port], config);
            if (!bound.ok()) std::fprintf(stderr, "fixture driver %zu: %s (%s)\n", n, toString(bound.code), bound.msg);
            ready &= bound.ok();
        }
        console.setRxObservable(true);
    }

    bool family14() const { return secondProfile == ProfileId::Ds2430a || secondProfile == ProfileId::Gxe00; }

    void setLine(std::size_t n) {
        if (n && secondProfile == ProfileId::Gxe00) {
            lines[n] = gxe00.line(ports[n]);
            return;
        }
        if (n && (optionalRow(secondProfile) || blockDevice(secondProfile))) {
            lines[n] = searchLine(ports[n]);
            lines[n].population = &rowPopulation;
            return;
        }
        if (n && optionalPage(secondProfile)) {
            lines[n] = searchLine(ports[n], 6000);
            lines[n].population = &pagePopulation;
            return;
        }
        lines[n] = copyLine(circuits[n], true, 1000, 5001);
        ports[n].circuit = &circuits[n];
        ports[n].supply = CopySupply{2500, 2800, 5250, 0, 10006};
    }

    FakeBus& bridge(std::size_t n) { return n ? second : first; }
    Wire& wire(std::size_t n) { return bridge(n).wires[0]; }
    std::size_t wireCalls() const { return first.trace.total + second.trace.total; }
    bool retained(std::size_t n) const {
        return ports[n].master(ports[n].context).lease == &keys[n];
    }

    bool route(std::uint32_t port, demo::Route& route) {
        if (port > 1 || !buses[port].binding().epoch) return false;
        auto& current = wire(port).owner;
        route = {&buses[port], port, 1, speed, current.connection, current.configuration, 1,
                 port ? secondOperations : 15u, {}, ports[port].callbackUs, callbackMaxUs};
        return true;
    }

    bool target(std::uint32_t port, RomId rom, demo::Target& target) {
        if (!route(port, target.route)) return false;
        const auto n = port ? 2u : rom == ConsoleRow ? 0u : 1u;
        const auto snapshot = drivers[n].getSettings();
        if (snapshot.config.rom != rom) return false;
        target.driver = &drivers[n];
        target.source = {buses[port].binding(), ports[port].line, target.route.connection, rom,
                         snapshot.config.identity, snapshot.config.window, 27};
        const auto* profile = resolveProfile(snapshot.config.identity, rom);
        if (!profile) return false;
        target.ordinary = partition.value_or(Region{RegionKind::Ordinary, {0, profile->capacity}});
        return true;
    }

    Status readAdmission(demo::CommandId command, const demo::Route& selected,
                         const MemoryRequest* request, MemoryGrant& grant) {
        if (!live || selected.connection != wire(selected.port).owner.connection)
            return Status::Error(Err::Protected, "No fixture observation authority");
        if (retained(selected.port)) return Status::Error(Err::Busy, "Retained job lease");
        (void)command;
        if (request) {
            wire(selected.port).owner.exclusiveRom = request->source.rom;
            grant = {request->source, request->operation, observationGrant.value_or(request->region)};
        }
        count(0);
        return Status::Ok();
    }

    demo::Hooks hooks() {
        return {this, routeHook, targetHook, readHook, maintenanceHook, configureHook, shutdownHook,
                telemetryHook, heapHook, campaignHook, {this, admitHook, currentHook, releaseHook, clockHook},
                previewHook};
    }

    void authorize(demo::CommandId command, std::uint64_t sequence) {
        admittedCommand = command;
        authority = {1, sequence};
        verifiedBackup = permit = target(authorizedPort, authorizedRom, authorizedTarget);
    }

    // Prepared on the fake owner's side, independently of terminal input.
    // The host runner can select one fixture at process startup for one ID.
    bool prepareDemo(demo::CommandId command, std::uint64_t sequence) {
        using demo::CommandId;
        using demo::UnitAction;
        if (command == CommandId::Restore || !sequence) return false;
        filled.fill(0x5a);
        desired = {0x34,0x12,0x12,0x34,0xa5,0xa5,0x5a,0x5a};
        if (command == CommandId::TypedDemo) {
            if (!encodeScalar<ByteOrder::Little>(std::uint16_t{0x1234}, desired.data()).ok() ||
                !encodeScalar<ByteOrder::Big>(std::uint16_t{0x1234}, desired.data() + 2).ok()) return false;
        }
        if (command == CommandId::Benchmark) {
            std::uint32_t seed = 0x12345678;
            for (auto* image : {&desired, &tail}) {
                for (auto& value : *image) {
                    seed = seed * 1664525u + 1013904223u;
                    value = static_cast<std::uint8_t>(seed >> 24);
                }
            }
        }
        privateCount = 0;
        if (command == CommandId::Scratch || command == CommandId::TransferDemo || command == CommandId::Mixed ||
            command == CommandId::Suite || command == CommandId::Benchmark)
            privateSteps[privateCount++] = {{0, 8}, UnitAction::Read};
        const auto* payload = command == CommandId::Fill ? filled.data() : desired.data();
        const auto length = command == CommandId::Update ? 1u : 8u;
        privateSteps[privateCount++] = {{0, length}, UnitAction::Edit, {payload, length}, {backup.data(), 8}};
        if (command != CommandId::Benchmark)
            privateSteps[privateCount++] = {{0, length}, UnitAction::Verify, {payload, length}};
        if (command == CommandId::Mixed)
            privateSteps[privateCount++] = {{}, UnitAction::Probe};
        if (command == CommandId::TransferDemo || command == CommandId::Mixed || command == CommandId::Suite) {
            // Equal update first, then a different verified fill. Both
            // carry the full expected image from the preceding planned edit.
            latest = desired;
            if (command != CommandId::TransferDemo)
                privateSteps[privateCount++] = {{0, 8}, UnitAction::Edit, {payload, 8}, {latest.data(), 8}};
            privateSteps[privateCount++] = {{0, 8}, UnitAction::Edit, {filled.data(), 8}, {latest.data(), 8}};
            privateSteps[privateCount++] = {{0, 8}, UnitAction::Verify, {filled.data(), 8}};
        }
        if (command == CommandId::Suite || command == CommandId::Benchmark) {
            constexpr std::size_t offset = 120;
            if (command == CommandId::Suite) tail = filled;
            privateSteps[privateCount++] = {{offset, 8}, UnitAction::Edit, {tail.data(), 8}, {backup.data() + offset, 8}};
            if (command == CommandId::Benchmark)
                privateSteps[privateCount++] = {{0, 8}, UnitAction::Verify, {desired.data(), 8}};
            privateSteps[privateCount++] = {{offset, 8}, UnitAction::Verify, {tail.data(), 8}};
        }
        copiesReserved = 0;
        for (std::size_t n = 0; n < privateCount; ++n)
            if (privateSteps[n].action == UnitAction::Edit) ++copiesReserved;
        authorize(command, sequence);
        return true;
    }

    void count(std::size_t index, std::uint64_t delta = 1) {
        auto& value = stats.values[index];
        if (delta >= UINT64_MAX - value) {
            value = UINT64_MAX;
            stats.saturated = true;
        } else value += delta;
    }

    // Both masters share the fixture's exclusive upstream lease. A read
    // ending at 01FFh (or 0087h) returns in Idle, not ReadMemory.
    Wire::Mode previousMode{};
    void observeEvent(const Event& e) {
        if (e.op == Op::Write && e.transferred == 1 && e.data[0] == 0xf0) count(1);
        if (e.op == Op::Read && (previousMode == Wire::Mode::ReadMemory ||
            (family14() && previousMode == Wire::Mode::Selected) ||
            (blockDevice(secondProfile) && previousMode == Wire::Mode::Selected && e.transferred == 32))) count(2);
        previousMode = e.mode;
        if (e.op == Op::Final && (e.transferred || e.fault == Fault::LostTrigger)) {
            count(3);
            if (e.transferred) count(4); // Eighth slot completes the authorization byte.
        }
        if (e.op == Op::Write) count(4, e.transferred);
        if (e.op == Op::Read) count(5, e.transferred);
        if (!e.reply.status.ok()) count(6);
        count(7, e.end - e.start);
    }

private:
    static ConsoleFake& self(void* context) { return *static_cast<ConsoleFake*>(context); }
    static void traceHook(void* c, const Event& event) { self(c).observeEvent(event); }
    static bool routeHook(void* c, std::uint32_t p, demo::Route& r) { return self(c).route(p, r); }
    static bool targetHook(void* c, std::uint32_t p, RomId rom, demo::Target& t) {
        return self(c).target(p, rom, t);
    }
    static Status readHook(void* c, demo::Request, demo::CommandId id, const demo::Route& r,
                           const MemoryRequest* m, MemoryGrant& g) {
        return self(c).readAdmission(id, r, m, g);
    }
    static Status maintenanceHook(void* c, const demo::Maintenance& m, demo::JobSpec& spec,
                                  demo::JobUnit* units, std::size_t capacity) {
        auto& f = self(c);
        const auto& original = f.authorizedTarget;
        if (!f.permit || !f.verifiedBackup || m.ticket != f.ticket || m.command != f.admittedCommand ||
            m.request.session != f.authority.session || m.request.sequence != f.authority.sequence ||
            m.target.driver != original.driver || m.target.route.speed != original.route.speed ||
            m.target.route.backend != original.route.backend || m.target.route.master != original.route.master ||
            !original.driver->isCurrent(original.source, original.route.master) ||
            m.target.source.rom != f.authorizedRom || m.target.route.port != f.authorizedPort || f.privateCount > capacity)
            return Status::Error(Err::Protected, "No exact fixture authorization");
        f.permit = false;
        f.wire(f.authorizedPort).owner.exclusiveRom = f.authorizedRom;
        spec.count = f.privateCount;
        spec.reservedCopies = f.copiesReserved;
        spec.backupVerified = f.verifiedBackup;
        const bool row = f.authorizedRom == ConsoleRow;
        spec.edit = {m.target.source, MemoryOp::Edit, f.editRegion.value_or(m.target.ordinary),
                     row ? std::optional<Region>{ConsoleControlRegion} : std::nullopt, f.copiesReserved};
        spec.paired = {m.target.source, MemoryOp::Corroborate, m.target.ordinary};
        spec.raw = {m.target.source, MemoryOp::Read, m.target.ordinary};
        f.history = {m.target.source, m.target.route.master, ConsoleControls, {0, 128}};
        if (row) spec.controls = &f.history;
        std::copy_n(f.privateSteps.begin(), f.privateCount, units);
        f.count(0);
        return Status::Ok();
    }
    static const demo::JobUnit* previewHook(void* c, const demo::Target& target, demo::CommandId command,
                                            std::size_t& count) {
        const auto& f = self(c);
        const auto& original = f.authorizedTarget;
        if (command != f.admittedCommand || target.route.port != f.authorizedPort ||
            target.source.rom != f.authorizedRom || target.driver != original.driver ||
            target.source.binding.epoch != original.source.binding.epoch ||
            target.route.connection != original.route.connection ||
            target.route.configuration != original.route.configuration || target.route.master != original.route.master)
            return nullptr;
        count = f.privateCount;
        return f.privateSteps.data();
    }
    static Status configureHook(void* c, const demo::Target& target, demo::Settings settings) {
        auto& f = self(c);
        // Retire claims and owner generations before publishing a change.
        const auto port = target.route.port;
        if (f.replaceOnConfigure) ++f.wire(port).owner.connection;
        demo::Route current{};
        if (!f.route(port, current) || !demo::equalRoute(current, target.route) ||
            target.source.binding.epoch != f.buses[port].binding().epoch)
            return Status::Error(Err::StaleBinding, "Fixture target changed");
        if (f.retained(port)) return Status::Error(Err::Busy, "Retained job lease");
        if (settings.callbackUs) {
            auto proposed = f.ports[port];
            proposed.callbackUs = settings.callbackUs;
            TransportBounds bounds{};
            if (proposed.callbackUs > callbackMaxUs || !estimate(proposed, {}, bounds).ok())
                return Status::Error(Err::InvalidArgument, "Callback budget");
        }
        const auto firstDriver = port ? 2u : 0u;
        const auto end = port ? 3u : 2u;
        Config configurations[2]{};
        for (auto i = firstDriver; i < end; ++i) {
            configurations[i - firstDriver] = f.drivers[i].getSettings().config;
            const auto closed = f.drivers[i].end();
            if (!closed.ok()) return closed;
        }
        auto& owner = f.wire(port).owner;
        if (settings.callbackUs) f.ports[port].callbackUs = settings.callbackUs;
        ++owner.connection;
        ++owner.configuration;
        f.ports[port].line.configuration = owner.configuration;
        f.circuits[port].line = f.ports[port].line;
        f.setLine(port);
        auto result = f.buses[port].bind({f.ports[port], f.claims[port], 2, false, clientSelection});
        for (auto i = firstDriver; i < end && result.ok(); ++i) {
            auto config = configurations[i - firstDriver];
            if (!settings.callbackUs) config.offlineThreshold = settings.offlineThreshold;
            result = f.drivers[i].bind(f.buses[port], config);
        }
        return result;
    }
    static Status shutdownHook(void* c, const demo::Route& route) {
        auto& f = self(c);
        if (f.retained(route.port)) return Status::Error(Err::Busy, "Retained job lease");
        for (auto i = route.port ? 2u : 0u; i < (route.port ? 3u : 2u); ++i) {
            const auto status = f.drivers[i].end();
            if (!status.ok()) return status;
        }
        return f.buses[route.port].end();
    }
    static bool telemetryHook(void* c, demo::XferStats& result) {
        result = self(c).stats;
        return self(c).observed;
    }
    static bool heapHook(void* c, demo::HeapStats& heap) {
        heap = {"fixture", 1024, 900, 512};
        return self(c).heapAvailable;
    }
    static bool campaignHook(void* c) { return self(c).campaign; }
    static Status admitHook(void* c, const demo::JobSpec& spec, const TransportBounds& bounds, BorrowedLease& lease) {
        return self(c).reserve(spec, bounds, lease);
    }
    static Status currentHook(void* c, const demo::JobSpec& spec, std::size_t) {
        auto& f = self(c);
        const auto port = spec.source.binding.bus == &f.buses[0] ? 0u : 1u;
        const auto& owner = f.wire(port).owner;
        if (owner.connection != spec.source.connection || owner.configuration != spec.source.route.configuration)
            return Status::Error(Err::StaleBinding, "Fixture target changed");
        if (f.cancellation || owner.cancelled) return Status::Error(Err::Cancelled, "Fixture cancelled");
        return f.live && owner.authorized ? Status::Ok() :
            Status::Error(Err::Protected, "Fixture authority revoked");
    }
    static demo::JobRelease releaseHook(void* c, const BorrowedLease& lease) { return self(c).release(lease); }
    static std::uint32_t clockHook(void* c) { return self(c).time.caller; }

    Status reserve(const demo::JobSpec& spec, const TransportBounds& bounds, BorrowedLease& lease) {
        const auto n = spec.source.binding.bus == &buses[0] ? 0u : 1u;
        if (!live) return Status::Error(Err::Timeout, "Fixture reservation");
        const auto status = demo::acquireJobLease(ports[n], &keys[n], spec.source, spec.deadline, bounds.jobUs, lease);
        if (mismatchLease && status.ok()) ++lease.generation;
        return status;
    }

    demo::JobRelease release(const BorrowedLease& lease) {
        ++releaseCalls;
        const auto n = lease.key == &keys[0] ? 0u : 1u;
        const auto released = demo::releaseJobLease(ports[n], &keys[n], lease);
        if (!released.status.ok()) return released;
        // The borrowed driver call cannot see changes during the owner's
        // final callback. Do not certify a checksum across a replacement.
        const auto& owner = wire(n).owner;
        const auto after = ports[n].master(ports[n].context);
        if (owner.connection != lease.connection || owner.configuration != ports[n].line.configuration ||
            after.generation != lease.generation || after.lease || after.assist != Assist::Off)
            return {Status::Error(Err::StaleBinding, "Fixture changed at release")};
        if (owner.cancelled || cancellation) return {Status::Error(Err::Cancelled, "Fixture cancelled")};
        return {owner.authorized && live ? Status::Ok() : Status::Error(Err::Protected, "Fixture authority revoked")};
    }
};

} // namespace onewireeeprom::test
