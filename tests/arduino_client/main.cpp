// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/OneWireEEPROM.h>
#ifdef ONEWIRE_TEST_GPIO
#include <OneWireIdf.h>
#endif

const char* volatile revision;
const char* volatile packageVersion;
void setup() {
    revision = onewireeeprom::sourceRevision();
    packageVersion = onewireeeprom::version();
#ifdef ONEWIRE_TEST_GPIO
    onewireeeprom::idf::Master master;
    master.begin({}, onewireeeprom::idf::gpioPlatform()); // No configured pins.
#endif
}
void loop() {}
