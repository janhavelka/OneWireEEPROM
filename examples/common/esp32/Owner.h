// SPDX-License-Identifier: MIT
#pragma once
#include "Board.h"

namespace onewireeeprom::example {

struct Owner {
    Setup setup{};
    idf::Master master{};
    Transport port{};
    Bus bus{};
    ClaimSlot slots[2]{};
    Driver driver{}, peer{};
    RomId leasedRom{};
    char key{};

    Status start(idf::Platform platform) {
        if (!setup.boot || !setup.session || !setup.allow)
            return Status::Error(Err::InvalidArgument, "Missing owner");
        auto status = master.begin(setup.board, platform);
        if (!status.ok()) return status;
        port = master.transport();
        status = bus.bind({port, slots, 2, false, setup.target.selection});
        if (status.ok()) status = driver.bind(bus, setup.target);
        if (status.ok() && setup.peer) {
            status = peer.bind(bus, *setup.peer);
            if (!status.ok()) driver.end();
        }
        if (!status.ok()) {
            if (bus.binding().epoch) bus.end();
            const auto closed = master.end();
            if (!closed.ok()) return closed;
        }
        return status;
    }

    static Owner& self(void* c) { return *static_cast<Owner*>(c); }
    static std::uint32_t clock(void* c) {
        const auto& b = self(c).setup.board;
        return b.clock(b.context);
    }
    static bool route(void* c, std::uint32_t portId, Route& route) {
        auto& o = self(c);
        if (portId || !o.bus.binding().epoch) return false;
        const auto live = o.port.owner(o.port.ownerContext);
        const auto state = o.port.master(o.port.context);
        if (!live.connection || live.configuration != o.port.line.configuration ||
            live.envelopeId != o.port.envelope->id || !state.generation) return false;
        // Only ordinary and control reads in this shell.
        route = {&o.bus, 0, 1, WireSpeed::Standard, live.connection, live.configuration, state.generation, 7,
                 {}, o.port.callbackUs, o.master.transport().callbackUs};
        return o.master.connector(route.connector).ok();
    }
    static bool target(void* c, std::uint32_t portId, RomId rom, Target& target) {
        auto& o = self(c);
        const bool second = o.setup.peer && o.setup.peer->rom == rom;
        const auto& config = second ? *o.setup.peer : o.setup.target;
        const auto* profile = resolveProfile(config.identity, rom);
        if (config.rom != rom || !profile || !route(c, portId, target.route)) return false;
        target.driver = second ? &o.peer : &o.driver;
        target.source = {o.bus.binding(), o.port.line, target.route.connection, rom,
                         config.identity, config.window};
        target.ordinary = {RegionKind::Ordinary, {0, profile->capacity}};
        return true;
    }
    static Status observe(void* c, Request request, CommandId command, const Route& r,
                          const MemoryRequest* memory, MemoryGrant& grant) {
        auto& o = self(c);
        return o.setup.allow(o.setup.board.context, request, command, r, memory, grant);
    }
    static Status configure(void* c, const Target& target, Settings settings) {
        auto& o = self(c);
        if (!settings.callbackUs || target.route.bus != &o.bus ||
            settings.callbackUs > o.master.transport().callbackUs)
            return Status::Error(Err::Protected, "Callback budget only");
        if (settings.callbackUs < idf::Master::resetBudgetUs)
            return Status::Error(Err::InvalidArgument, "Insufficient reset budget");
        // Never apply a request staged for an earlier connection to its
        // replacement. Sample the owner last, directly before the rebind.
        const auto state = o.port.master(o.port.context);
        const auto live = o.port.owner(o.port.ownerContext);
        if (target.source.binding.epoch != o.bus.binding().epoch || target.route.callbackUs != o.port.callbackUs ||
            state.generation != target.route.master || live.connection != target.route.connection ||
            live.configuration != target.route.configuration || live.envelopeId != target.source.window.envelopeId)
            return Status::Error(Err::StaleBinding, "Connection changed");
        auto proposed = o.port;
        proposed.callbackUs = settings.callbackUs;
        // Bus::bind validates the complete timing envelope and idle state
        // before retiring both claims. Keep the hardware descriptor intact.
        auto status = o.bus.bind({proposed, o.slots, 2, false, o.setup.target.selection});
        if (!status.ok()) return status;
        o.port = proposed;
        status = o.driver.bind(o.bus, o.setup.target);
        if (status.ok() && o.setup.peer) status = o.peer.bind(o.bus, *o.setup.peer);
        return status;
    }
    static Status stop(void* c, const Route&) {
        auto& o = self(c);
        // Keep the driver bound for an explicit recovery on the same key.
        if (!o.port.master) return Status::Error(Err::StaleBinding, "Inactive master");
        const auto state = o.port.master(o.port.context);
        if (state.lease || state.assist != Assist::Off)
            return Status::Error(Err::Busy, "Recovery required before shutdown");
        auto status = o.setup.peer ? o.peer.end() : Status::Ok();
        if (status.ok()) status = o.driver.end();
        if (status.ok()) status = o.bus.end();
        if (status.ok()) status = o.master.end();
        return status;
    }
    static Status current(void* c, const JobSpec& spec, std::size_t) {
        auto& o = self(c);
        auto* selected = o.setup.peer && o.setup.peer->rom == spec.source.rom ? &o.peer : &o.driver;
        const auto owner = o.port.owner(o.port.ownerContext);
        if (owner.cancelled) return Status::Error(Err::Cancelled, "Cancelled");
        if (!owner.authorized) return Status::Error(Err::Protected, "Authority retired");
        if (owner.connection != spec.source.connection || owner.configuration != spec.source.route.configuration ||
            owner.envelopeId != spec.source.window.envelopeId || owner.exclusiveRom != spec.source.rom ||
            spec.driver != selected || !selected->isCurrent(spec.source, spec.generation))
            return Status::Error(Err::StaleBinding, "Observation binding changed");
        return Status::Ok();
    }
    static Status admit(void* c, const JobSpec& spec, const TransportBounds& bounds, BorrowedLease& lease) {
        auto& o = self(c);
        // This shell admits observation jobs only. Mixed maintenance,
        // including a probe step under its lease, stays with the host.
        for (std::size_t i = 0; i < spec.count; ++i)
            if (spec.units[i].action != UnitAction::Corroborate && spec.units[i].action != UnitAction::Verify)
                return Status::Error(Err::Protected, "Observation jobs only");
        const auto status = current(c, spec, 0);
        if (!status.ok()) return status;
        // Keep the ROM of a retained key. Otherwise record this one first,
        // so recovery does not depend on what a failed acquisition reports.
        if (o.port.master(o.port.context).lease != &o.key) o.leasedRom = spec.source.rom;
        return acquireJobLease(o.port, &o.key, spec.source, spec.deadline, bounds.jobUs, lease);
    }
    static Status recoveryLease(void* c, BusRequest& request) {
        auto& o = self(c);
        const auto state = o.port.master(o.port.context);
        // The driver handles its own retained reservation. Never adopt a
        // different owner's key. Only a failed job can leave ours here.
        if (state.lease != &o.key) return Status::Ok();
        const auto left = remaining(request.deadline, clock(c));
        if (left < request.limits.jobUs || left - request.limits.jobUs < o.port.callbackUs)
            return Status::Error(Err::Timeout, "Recovery release reservation");
        request.lease = BorrowedLease{&o.key, request.binding, request.connection,
                                      state.generation, request.deadline};
        return Status::Ok();
    }
    static JobRelease release(void* c, const BorrowedLease& lease) {
        auto& o = self(c);
        const auto released = releaseJobLease(o.port, &o.key, lease);
        if (!released.status.ok()) return released;
        Target t{};
        if (!target(c, 0, o.leasedRom, t) || lease.binding.bus != &o.bus ||
            lease.binding.epoch != t.source.binding.epoch || lease.connection != t.source.connection)
            return {Status::Error(Err::StaleBinding, "Owner binding retired")};
        JobSpec spec{};
        spec.driver = t.driver;
        spec.source = t.source;
        spec.generation = lease.generation;
        return {current(c, spec, 0)};
    }
    static bool telemetry(void* c, XferStats& sample) {
        auto& setup = self(c).setup;
        return setup.telemetry && setup.telemetry(setup.board.context, sample);
    }
    Hooks hooks(bool (*heap)(void*, HeapStats&)) {
        if (!bus.binding().epoch) {
            Hooks passive{};
            passive.heap = heap;
            return passive;
        }
        return {this, route, target, observe, nullptr, configure, stop, telemetry, heap,
                nullptr, {this, admit, current, release, clock}, nullptr, recoveryLease};
    }
};

} // namespace onewireeeprom::example
