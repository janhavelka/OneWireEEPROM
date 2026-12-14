// SPDX-License-Identifier: MIT
#include "OneWireEEPROM/OneWireEEPROM.h"
#include <cstdio>

int main() {
    // Published AN27 example; this is a memory image, not a connected device.
    const onewireeeprom::RomId rom{{0x02, 0x1C, 0xB8, 0x01, 0x00, 0x00, 0x00, 0xA2}};
    std::printf("ROM CRC: %s; family byte: 0x%02X\n",
                onewireeeprom::romCrcValid(rom) ? "valid" : "invalid",
                static_cast<unsigned>(onewireeeprom::familyCode(rom)));
    std::puts("A valid CRC does not identify exact silicon or validate TEDS.");
    return onewireeeprom::romCrcValid(rom) ? 0 : 1;
}
