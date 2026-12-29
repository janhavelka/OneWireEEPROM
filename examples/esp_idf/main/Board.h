// SPDX-License-Identifier: MIT
#pragma once

#include <OneWireIdf.h>
#include "Console.h"

namespace onewireeeprom::example {
struct Setup {
    idf::Board board{};
    Config target{};
    // Explicit, per-request observation policy (including discovery/recovery).
    Status (*allow)(void*, Request, CommandId, const Route&, const MemoryRequest*, MemoryGrant&){};
    bool (*telemetry)(void*, XferStats&){};
    std::uint64_t boot{}, session{};
};

// Override with a board implementation. Configure open-drain input/output
// released high before returning. Reserve the console UART exclusively.
bool configureBoard(Setup&);
} // namespace onewireeeprom::example
