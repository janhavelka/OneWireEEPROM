// SPDX-License-Identifier: MIT
#include "OneWireEEPROM/RomId.h"
#include "OneWireEEPROM/Crc.h"

namespace onewireeeprom {

bool romCrcValid(const RomId& rom) noexcept {
    return crc8(rom.data(), rom.size() - 1) == rom.back();
}

} // namespace onewireeeprom
