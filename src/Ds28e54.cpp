// SPDX-License-Identifier: MIT
#include "Ds28e54.h"

#if defined(ONEWIRE_EEPROM_SELECTED_SOURCE) && !ONEWIRE_EEPROM_CONFIG_DS28E54
#error "Apply onewireeeprom_definitions PUBLIC to the target owning the selected sources"
#endif

#if defined(ONEWIRE_EEPROM_PROFILE_DS28E54) && ONEWIRE_EEPROM_PROFILE_DS28E54
namespace onewireeeprom {
bool fitsDs28e54(const LineEnvelope& e) noexcept {
    // Rev 2 pp. 3-5, 11-13. fitsProfile checks the remaining limits.
    return e.resetLow.maxNs <= 640000 && e.writeZero.minNs >= 60000 && e.writeOne.minNs >= 1000;
}
} // namespace onewireeeprom
#endif
