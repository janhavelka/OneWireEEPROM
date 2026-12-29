// SPDX-License-Identifier: MIT
#ifdef ONEWIRE_TEST_ABSENT
int consumer();
#else
#include <OneWireEEPROM/OneWireEEPROM.h>
int consumer(int, char**);
#endif
#ifdef ONEWIRE_TEST_GPIO
#include <OneWireIdf.h>
#endif

extern "C" void app_main() {
#ifdef ONEWIRE_TEST_ABSENT
    consumer();
#else
    char revision[sizeof(onewireeeprom::SOURCE_REVISION)]{};
    for (unsigned i = 0; i < sizeof revision; ++i) revision[i] = onewireeeprom::SOURCE_REVISION[i];
    char* args[]{nullptr, revision};
    consumer(2, args);
#ifdef ONEWIRE_TEST_GPIO
    onewireeeprom::idf::Master master;
    master.begin({}, onewireeeprom::idf::gpioPlatform());
#endif
#endif
}
