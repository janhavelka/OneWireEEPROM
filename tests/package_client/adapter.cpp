// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/OneWireEEPROM.h>
#include <string_view>

bool adapterMatches() {
    using namespace onewireeeprom;
    return ProfileSelection{}.matches() &&
           std::string_view(sourceRevision()) == SOURCE_REVISION &&
           std::string_view(version()) == VERSION;
}
