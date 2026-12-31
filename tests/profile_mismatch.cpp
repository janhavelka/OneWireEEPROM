// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/OneWireEEPROM.h>

// This translation unit deliberately sees the opposite build option.
bool rejectsOpposite(onewireeeprom::Bus& bus, onewireeeprom::Driver& driver,
                     onewireeeprom::BusConfig b, onewireeeprom::Config c) {
    using namespace onewireeeprom;
    b.selection = c.selection = clientSelection;
    return !clientSelection.matches() && bus.bind(b).is(Err::UnsupportedProfile) &&
           driver.bind(bus, c).is(Err::UnsupportedProfile);
}
