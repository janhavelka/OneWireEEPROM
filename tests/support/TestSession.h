// SPDX-License-Identifier: MIT
#pragma once

#include "Session.h"

namespace onewireeeprom {

// Only low-level conformance fixtures may bypass the ROM selection gate.
struct BusTest : Session {
    using Session::transferBlock;
    static void exhaust(Bus& bus) { bus.epoch_ = UINT64_MAX - 1; }
    static TransportCall& transport(Session& session) { return session.call; }
    static void syntheticHandoff(CopyCircuit& circuit, std::uint32_t us) { circuit.handoffUs_ = us; }
};

} // namespace onewireeeprom
