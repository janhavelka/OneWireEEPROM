// SPDX-License-Identifier: MIT
#pragma once
#include "../../common/esp32/Owner.h"

namespace onewireeeprom::example {

// The UART outlives the single IDF bus. After it unbinds use only the
// system timer, including when platform cleanup needs owner attention.
template<std::uint32_t (*fallback)()>
std::uint32_t serviceClock(void* context) {
    return Owner::self(context).bus.binding().epoch ? Owner::clock(context) : fallback();
}

inline bool boundTelemetry(void* context, XferStats& stats) {
    return Owner::self(context).bus.binding().epoch && Owner::telemetry(context, stats);
}

template<std::uint32_t (*fallback)()>
Hooks consoleHooks(Owner& owner, bool (*heap)(void*, HeapStats&)) {
    auto hooks = owner.hooks(heap);
    // Refused observations also read the job clock to report elapsed time.
    if (hooks.job.now) hooks.job.now = serviceClock<fallback>;
    if (hooks.telemetry) hooks.telemetry = boundTelemetry;
    return hooks;
}

} // namespace onewireeeprom::example
