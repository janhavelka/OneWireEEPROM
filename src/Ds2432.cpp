// SPDX-License-Identifier: MIT
#include "Ds2432.h"

#if defined(ONEWIRE_EEPROM_SELECTED_SOURCE) && !ONEWIRE_EEPROM_CONFIG_DS2432
#error "Apply onewireeeprom_definitions PUBLIC to the target owning the selected sources"
#endif

#if defined(ONEWIRE_EEPROM_PROFILE_DS2432) && ONEWIRE_EEPROM_PROFILE_DS2432
namespace onewireeeprom {
bool fitsDs2432(const LineEnvelope& e) noexcept {
    // Abridged pp. 14-15, regular speed and notes 8-12. ROM only.
    return e.resetLow.maxNs < 960000 && e.resetHighNs >= 480000 &&
           e.slot.maxNs <= 120000 && e.writeZero.minNs >= 60000 && e.writeOne.minNs >= 1000;
}
} // namespace onewireeeprom
#endif
