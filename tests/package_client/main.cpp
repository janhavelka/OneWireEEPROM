// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/OneWireEEPROM.h>

int main() {
    const onewireeeprom::RomId rom{{0x02, 0x1C, 0xB8, 0x01, 0x00, 0x00, 0x00, 0xA2}};
    if (!onewireeeprom::romCrcValid(rom) || onewireeeprom::familyCode(rom) != 0x02) {
        return 1;
    }
    return onewireeeprom::crc8(rom.data(), rom.size() - 1) == rom.back() ? 0 : 1;
}
