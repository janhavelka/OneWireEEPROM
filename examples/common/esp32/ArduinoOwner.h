// SPDX-License-Identifier: MIT
#pragma once
#include "Owner.h"

namespace onewireeeprom::example {

// Single caller, common timebase and session. Each line retains its own
// reservation key, claims, authority and generation, including after failure.
struct ArduinoOwner {
    Owner lines[2]{};
    unsigned count{};

    Status start(idf::Platform platform, bool multi) {
        const auto& a = lines[0].setup;
        const auto& b = lines[1].setup;
        if (count || (!multi && a.peer) ||
            (multi && (!a.peer || a.boot != b.boot || a.session != b.session)))
            return Status::Error(Err::InvalidArgument, "Shell topology");
        if (multi) {
            for (int first : {a.board.data, a.board.detect, a.board.bypass ? a.board.bypass->pin : -1})
                for (int second : {b.board.data, b.board.detect, b.board.bypass ? b.board.bypass->pin : -1})
                    if (first >= 0 && first == second)
                        return Status::Error(Err::InvalidArgument, "Shared GPIO");
        }
        auto status = lines[0].start(platform);
        if (!status.ok()) return status;
        if (multi) {
            status = lines[1].start(platform);
            if (!status.ok()) {
                const auto cleanup = Owner::stop(&lines[0], {});
                return cleanup.ok() ? status : cleanup;
            }
        }
        count = multi ? 2 : 1;
        return status;
    }

    static ArduinoOwner& self(void* c) { return *static_cast<ArduinoOwner*>(c); }
    static Owner* line(void* c, const Bus* bus) {
        auto& owner = self(c);
        for (unsigned i = 0; i < owner.count; ++i)
            if (bus == &owner.lines[i].bus) return &owner.lines[i];
        return nullptr;
    }
    static Status stale() { return Status::Error(Err::StaleBinding, "Foreign bus"); }
    static bool route(void* c, std::uint32_t id, Route& r) {
        auto& owner = self(c);
        if (id >= owner.count || !Owner::route(&owner.lines[id], 0, r)) return false;
        r.port = id;
        r.backend = 2;
        return true;
    }
    static bool target(void* c, std::uint32_t id, RomId rom, Target& t) {
        auto& owner = self(c);
        if (id >= owner.count || !Owner::target(&owner.lines[id], 0, rom, t)) return false;
        t.route.port = id;
        t.route.backend = 2;
        return true;
    }
    static Status observe(void* c, Request request, CommandId command, const Route& r,
                          const MemoryRequest* memory, MemoryGrant& grant) {
        auto* o = line(c, r.bus);
        return o ? Owner::observe(o, request, command, r, memory, grant) : stale();
    }
    static Status configure(void* c, const Target& target, Settings settings) {
        auto* o = line(c, target.route.bus);
        return o ? Owner::configure(o, target, settings) : stale();
    }
    static Status stop(void* c, const Route& r) {
        auto* o = line(c, r.bus);
        return o ? Owner::stop(o, r) : stale();
    }
    static Status current(void* c, const JobSpec& spec, std::size_t step) {
        auto* o = line(c, spec.source.binding.bus);
        return o ? Owner::current(o, spec, step) : stale();
    }
    static Status admit(void* c, const JobSpec& spec, const TransportBounds& bounds, BorrowedLease& lease) {
        auto* o = line(c, spec.source.binding.bus);
        return o ? Owner::admit(o, spec, bounds, lease) : stale();
    }
    static Status recoveryLease(void* c, BusRequest& request) {
        auto* o = line(c, request.binding.bus);
        return o ? Owner::recoveryLease(o, request) : stale();
    }
    static JobRelease release(void* c, const BorrowedLease& lease) {
        auto& owner = self(c);
        for (unsigned i = 0; i < owner.count; ++i)
            if (lease.key == &owner.lines[i].key) return Owner::release(&owner.lines[i], lease);
        return {stale(), true};
    }
    static std::uint32_t clock(void* c) { return Owner::clock(&self(c).lines[0]); }
    static bool telemetry(void* c, XferStats& sample) {
        // The owner supplies a session-wide snapshot through line zero.
        return Owner::telemetry(&self(c).lines[0], sample);
    }
    Hooks hooks(bool (*heap)(void*, HeapStats&)) {
        if (!count) {
            Hooks passive{};
            passive.heap = heap;
            return passive;
        }
        return {this, route, target, observe, nullptr, configure, stop, telemetry, heap,
                nullptr, {this, admit, current, release, clock}, nullptr, recoveryLease};
    }
};

// The basic shell passes nullptr for the second line.
bool configureArduino(Setup& first, Setup* second);

} // namespace onewireeeprom::example
