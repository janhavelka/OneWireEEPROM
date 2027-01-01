// SPDX-License-Identifier: MIT
#include "Ds24b33A.h"

#if defined(ONEWIRE_EEPROM_SELECTED_SOURCE) && !ONEWIRE_EEPROM_CONFIG_DS24B33A
#error "Apply onewireeeprom_definitions PUBLIC to the target owning the selected sources"
#endif

#if defined(ONEWIRE_EEPROM_PROFILE_DS24B33A) && ONEWIRE_EEPROM_PROFILE_DS24B33A
namespace onewireeeprom {
bool fitsDs24b33A(const LineEnvelope& e) noexcept {
    // Rev 6 pp. 2-4. The A variant permits shorter write-one lows,
    // but still needs 5 us for reads and 10 us before a long reset.
    return e.resetLow.maxNs <= (e.beforeResetNs >= 10000 ? 960000u : 640000u) &&
           e.writeZero.minNs >= 60000 && e.writeOne.minNs >= 1000;
}
} // namespace onewireeeprom
#endif
