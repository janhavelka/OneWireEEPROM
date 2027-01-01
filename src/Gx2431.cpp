// SPDX-License-Identifier: MIT
#include "Gx2431.h"

#if defined(ONEWIRE_EEPROM_SELECTED_SOURCE) && !ONEWIRE_EEPROM_CONFIG_GX2431
#error "Apply onewireeeprom_definitions PUBLIC to the target owning the selected sources"
#endif

#if defined(ONEWIRE_EEPROM_PROFILE_GX2431) && ONEWIRE_EEPROM_PROFILE_GX2431
namespace onewireeeprom {
bool fitsGx2431(const LineEnvelope& e) noexcept {
    // V7.3 pp. 16-18, 22-23. Keep the effective one low inside the
    // diagram's open interval and sample strictly before 15 us. The common
    // envelope already charges worst-case low, rise and recovery per slot.
    return e.speed == WireSpeed::Standard && e.resetLow.maxNs <= 640000 &&
           e.resetHighNs >= 480000 && e.slot.maxNs <= 120000 &&
           e.writeZero.minNs >= 60000 && e.writeOne.minNs > 1000 && e.writeOne.maxNs < 15000 &&
           e.readSample.maxNs < 15000;
}
} // namespace onewireeeprom
#endif
