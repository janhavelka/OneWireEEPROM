// SPDX-License-Identifier: MIT
#pragma once

#include <OneWireEEPROM/Transport.h>

#include <algorithm>
#include <initializer_list>

namespace onewireeeprom::test {

// Host review of one backend path. Supply the actual worst sequential
// waits, including contention, abort, quiescence and return. A missing
// maximum denotes an unbounded wait. Round each queue entry separately.
struct WaitBound {
    std::optional<std::uint32_t> maximumUs;
    std::uint32_t tickUs{1};
    std::uint32_t count{1};
};

inline bool fitsCallback(const Dispatch& d, std::initializer_list<WaitBound> waits) {
    auto left = std::min(d.limitUs, d.remainingUs);
    if (!left || !waits.size()) return false;
    for (const auto& w : waits) {
        if (!w.maximumUs || !w.tickUs || !w.count) return false;
        const auto ticks = (std::uint64_t{*w.maximumUs} + w.tickUs - 1) / w.tickUs;
        const auto us = ticks * w.tickUs;
        if (us > left / w.count) return false;
        left -= static_cast<std::uint32_t>(us * w.count);
    }
    return true;
}

// Timestamps from a backend trace. Include the last attempted access
// even if it belongs to a late completion after the buffer was reissued.
// No pointer to caller storage is needed to replay such a violation.
struct Activity {
    std::uint64_t request{};
    std::uint32_t lastUseUs{};
    std::optional<std::uint32_t> stoppedUs;
};

struct ReturnTrace {
    std::uint64_t request{};
    std::uint32_t startUs{}, returnedUs{};
    Activity peripheral{}, dma{}, callback{};
};

inline bool quiescent(const Dispatch& d, const ReturnTrace& trace) {
    const auto elapsed = trace.returnedUs - trace.startUs;
    if (!trace.request || elapsed > d.limitUs || elapsed > d.remainingUs) return false;
    for (const auto& activity : {trace.peripheral, trace.dma, trace.callback}) {
        if (activity.request != trace.request || !activity.stoppedUs ||
            *activity.stoppedUs - trace.startUs > elapsed ||
            activity.lastUseUs - trace.startUs > *activity.stoppedUs - trace.startUs) return false;
    }
    return true;
}

} // namespace onewireeeprom::test
