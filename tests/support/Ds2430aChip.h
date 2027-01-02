// SPDX-License-Identifier: MIT
#pragma once

#include "FakeBus.h"

#include <algorithm>
#include <cstdlib>

namespace onewireeeprom::test {

// ADI 19-5236 Rev 3/26 pp. 5-8, Fig. 6. Decode real slots, LSB first,
// independently of the driver's framing. A valid key models the possible
// effect even if the caller subsequently loses hold or release evidence.
struct Ds2430aChip {
    std::array<std::uint8_t, 32> eeprom{}, scratch{};
    std::array<std::uint8_t, 8> persistent{}, temporary{1, 2, 3, 4, 5, 6, 7, 8};
    std::uint8_t status{0xff};
    bool wrongKey{}, damage{}, readOnly{};
    unsigned opcode{}, argument{}, incoming{}, copies{}, locks{};
    std::array<unsigned, 16> commands{};
    std::size_t count{};

    void attach(Responder& device, RomId rom) {
        for (std::size_t i = 0; i < eeprom.size(); ++i) eeprom[i] = static_cast<std::uint8_t>(i);
        device = {rom, true};
        device.context = this;
        device.selectedSlot = [](void* context, unsigned i, bool bit) {
            return static_cast<Ds2430aChip*>(context)->slot(i, bit);
        };
    }

    bool slot(unsigned index, bool released) {
        const auto mask = 1u << (index % 8);
        if (index % 8 == 0) incoming = 0;
        if (released) incoming |= mask;
        if (index == 7) {
            opcode = incoming;
            if (readOnly && opcode != 0x66 && opcode != 0xc3 && opcode != 0xf0) std::abort();
            if (count < commands.size()) commands[count] = opcode;
            ++count;
            if (opcode == 0xf0) scratch = eeprom;
        }
        if (index == 15) {
            argument = incoming;
            if (opcode == 0x55 || opcode == 0x5a) {
                if (wrongKey) argument ^= 1u;
                if (argument == 0xa5 && opcode == 0x55) {
                    ++copies;
                    eeprom = scratch;
                    if (damage) eeprom[17] ^= 1;
                } else if (argument == 0xa5 && status == 0xff) {
                    ++locks;
                    status = 0xfc;
                    persistent = temporary;
                    if (damage) persistent[7] ^= 1;
                }
            }
        }
        if (index < 16) return true;
        const auto address = argument + index / 8 - 2;
        switch (opcode) {
        case 0x66: return argument != 0 || (status & mask) != 0;
        case 0xf0:
        case 0xaa: return (scratch[address % 32] & mask) != 0;
        case 0xc3: return ((status == 0xfc ? persistent : temporary)[address % 8] & mask) != 0;
        case 0x0f:
            if (index % 8 == 7) scratch[address % 32] = static_cast<std::uint8_t>(incoming);
            break;
        case 0x99:
            if (status == 0xff && index % 8 == 7)
                temporary[address % 8] = static_cast<std::uint8_t>(incoming);
            break;
        default: std::abort(); // No completion slots, TA or E/S after the key.
        }
        return true;
    }

    bool saw(std::initializer_list<unsigned> sequence) const {
        return count == sequence.size() && std::equal(sequence.begin(), sequence.end(), commands.begin());
    }
};

} // namespace onewireeeprom::test
