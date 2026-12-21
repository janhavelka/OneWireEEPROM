// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/OneWireEEPROM.h>

int main() {
    const onewireeeprom::RomId rom{{0x02, 0x1C, 0xB8, 0x01, 0x00, 0x00, 0x00, 0xA2}};
    if (!onewireeeprom::romCrcValid(rom) || onewireeeprom::familyCode(rom) != 0x02) {
        return 1;
    }
    const std::uint8_t digits[]{'1', '2', '3', '4', '5', '6', '7', '8', '9'};
    return onewireeeprom::crc8(rom.data(), rom.size() - 1) == rom.back() &&
           onewireeeprom::crc16(digits, sizeof(digits)) == 0xBB3D ? 0 : 1;
}
