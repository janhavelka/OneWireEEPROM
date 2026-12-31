// SPDX-License-Identifier: MIT
#pragma once
#include "../../common/esp32/Owner.h"

namespace onewireeeprom::example {

// The UART outlives the single IDF bus. After it unbinds use only the
// system timer, including when platform cleanup needs owner attention.
inline std::uint32_t serviceClock(Owner& owner, std::uint32_t (*fallback)()) {
    return owner.bus.binding().epoch ? Owner::clock(&owner) : fallback();
}

inline bool boundTelemetry(void* context, XferStats& stats) {
    return Owner::self(context).bus.binding().epoch && Owner::telemetry(context, stats);
}

inline Hooks consoleHooks(Owner& owner, bool (*heap)(void*, HeapStats&)) {
    auto hooks = owner.hooks(heap);
    if (hooks.telemetry) hooks.telemetry = boundTelemetry;
    return hooks;
}

} // namespace onewireeeprom::example
