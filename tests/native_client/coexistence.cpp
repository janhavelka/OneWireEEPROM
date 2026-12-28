// SPDX-License-Identifier: MIT
#include <AT21CS/AT21CS.h>
#include <EEPROM24Cxx/EEPROM24Cxx.h>
#include <OneWireEEPROM/OneWireEEPROM.h>

int main() {
    AT21CS::Driver singleWire;
    EEPROM24Cxx::EEPROM24Cxx i2c;
    onewireeeprom::Driver oneWire;
    const auto* part = onewireeeprom::compiledPart(0);
    return !singleWire.isInitialized() && !i2c.isInitialized() &&
           !oneWire.isInitialized() && part && part->count ? 0 : 1;
}
