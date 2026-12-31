// SPDX-License-Identifier: MIT
#pragma once

#include "FakeBus.h"

namespace onewireeeprom::test {

// Alter one snapshot for a caller that uses this route descriptor. Bus and
// Driver keep their own copy. The fake reservation itself never changes.
struct LiveView {
    enum class Change { Channel, Master, Lease, Delay };

    LiveView(Transport& port, FakeBus& bus, Time& clock, Change kind)
        : change(kind), time(clock), query(port.master), observer(bus.trace.observer), observe(bus.trace.observe) {
        active = this;
        port.master = snapshot;
        bus.trace.observer = this;
        bus.trace.observe = event;
    }
    LiveView(const LiveView&) = delete;
    LiveView& operator=(const LiveView&) = delete;

    std::optional<Op> after{}; // Alter the first snapshot after this callback.
    Change change;
    std::uint32_t delayUs{};
    bool armed{};
    std::size_t altered{}, unlocks{}, latches{};
    std::uint64_t spentUs{}; // Duration of the selected callback.

private:
    static MasterState snapshot(void* context) noexcept {
        auto& v = *active;
        auto state = v.query(context);
        if (!v.armed) return state;
        v.armed = false;
        ++v.altered;
        switch (v.change) {
        case Change::Channel: if (state.reserved) ++state.reserved->channel; break;
        case Change::Master: state.identity = nullptr; break;
        case Change::Lease: state.lease = active; break;
        case Change::Delay: v.time.advance(v.delayUs - static_cast<std::uint32_t>(v.spentUs)); break;
        }
        return state;
    }
    static void event(void* context, const Event& e) {
        auto& v = *static_cast<LiveView*>(context);
        if (v.observe) v.observe(v.observer, e);
        v.unlocks += e.op == Op::Unlock;
        v.latches += e.op == Op::Quarantine;
        if (e.op != v.after) return;
        v.armed = true;
        v.spentUs = e.end - e.start;
    }
    inline static LiveView* active{};
    Time& time;
    MasterQuery query;
    void* observer;
    void (*observe)(void*, const Event&);
};

} // namespace onewireeeprom::test
