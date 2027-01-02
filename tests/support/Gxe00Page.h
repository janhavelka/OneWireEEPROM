// SPDX-License-Identifier: MIT
#pragma once

#include "FakeBus.h"
#include "TestLine.h"

#include <cstdlib>

namespace onewireeeprom::test {

// GXE00 V2.0 pp. 7-8, 21. F0, one address byte, data LSB first.
// A second address byte, a wrap or a stray application command fails.
struct Gxe00Page {
    Wire& wire;
    unsigned header{}, frames{}, received{};
    bool corrupt{}, replace{};
    LinePart members[2]{{ProfileId::Gxe00, 1}, {ProfileId::Ds2431A2Plus, 1}};
    LinePopulation population{members, 2, 2800, 5250, -40, 85, 22, 1500, 0, 0, true, true, true};

    void attach(RomId rom, RomId peer) {
        wire.devices[0] = {rom, true};
        wire.devices[0].context = this;
        wire.devices[0].selectedSlot = slot;
        wire.devices[1] = {peer, true};
    }

    LineEnvelope line(const Transport& port) {
        auto result = searchLine(port);
        result.recoveryNs = result.beforeResetNs = 6000;
        result.population = &population;
        return result;
    }

    static bool slot(void* context, unsigned bit, bool high) {
        auto& self = *static_cast<Gxe00Page*>(context);
        if (!bit) self.header = self.received = 0;
        if (bit < 16) {
            if (high) self.header |= 1u << bit;
            if (bit == 15) {
                if ((self.header & 255) != 0xf0) std::abort();
                ++self.frames;
            }
            return high;
        }
        const auto address = (self.header >> 8) + (bit - 16) / 8;
        if (!high || address >= 32) std::abort();
        ++self.received;
        if (self.replace && bit == 23) ++self.wire.owner.connection;
        const bool flip = self.corrupt && self.frames == 2 && bit == 16;
        return bool((0xa0u + address) & (1u << (bit % 8))) != flip;
    }
};

} // namespace onewireeeprom::test
