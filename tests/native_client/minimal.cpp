// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/OneWireEEPROM.h>

int main() {
    using namespace onewireeeprom;
    constexpr auto selection = clientSelection;
    const RomId rom{0x2d, 1, 2, 3, 4, 5, 6, 0x57};
    Bus bus;
    Driver driver;
    return selection.matches() && romCrcValid(rom) &&
           !bus.checkTarget({}, rom).status().ok() &&
           !driver.read({}, {}, {}, {}).status().ok() ? 0 : 1;
}
