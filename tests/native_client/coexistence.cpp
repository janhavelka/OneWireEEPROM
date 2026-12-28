// SPDX-License-Identifier: MIT
#include <AT21CS/AT21CS.h>
#include <EEPROM24Cxx/EEPROM24Cxx.h>
#include <OneWireEEPROM/OneWireEEPROM.h>

int main() {
    AT21CS::Driver singleWire;
    EEPROM24Cxx::EEPROM24Cxx i2c;
    onewireeeprom::Driver oneWire;
    const auto* part = onewireeeprom::compiledPart(0);
    // Use an out-of-line query from each archive. The inline 24Cxx
    // isInitialized() alone leaves the entire peer out of the link.
    return !singleWire.isInitialized() && !i2c.settingsSnapshot().bound &&
           !oneWire.isInitialized() && part && part->count ? 0 : 1;
}
