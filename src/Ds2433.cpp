// SPDX-License-Identifier: MIT
#include "Ds2433.h"

#if defined(ONEWIRE_EEPROM_SELECTED_SOURCE) && !ONEWIRE_EEPROM_CONFIG_DS2433
#error "Apply onewireeeprom_definitions PUBLIC to the target owning the selected sources"
#endif

#if defined(ONEWIRE_EEPROM_PROFILE_DS2433) && ONEWIRE_EEPROM_PROFILE_DS2433
namespace onewireeeprom {
bool fitsDs2433(const LineEnvelope& e) noexcept {
    // 10/10 pp. 17-21. Keep the common slower slot and recovery minima.
    // Effective reset low includes rise. Stay below the interrupt limit.
    // Fig. 11 on p. 18 excludes the upper ends of the slot and write one.
    return e.resetLow.maxNs < 960000 && e.resetHighNs >= 480000 && e.slot.maxNs < 120000 &&
           e.writeZero.minNs >= 60000 && e.writeOne.minNs >= 1000 && e.writeOne.maxNs < 15000;
}
} // namespace onewireeeprom
#endif
