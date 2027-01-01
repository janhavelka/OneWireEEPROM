// SPDX-License-Identifier: MIT
#include "Gxe00.h"

#if defined(ONEWIRE_EEPROM_SELECTED_SOURCE) && !ONEWIRE_EEPROM_CONFIG_GXE00
#error "Apply onewireeeprom_definitions PUBLIC to the target owning the selected sources"
#endif

#if ONEWIRE_EEPROM_PROFILE_GXE00
namespace onewireeeprom {
bool fitsGxe00(const LineEnvelope& e) noexcept {
    // V2.0 pp. 15-19, 22-23. The sheet subtracts the rise from the driven
    // maxima. Effective lows already include it, so the shared 15 us and
    // 120 us limits apply unchanged.
    return e.resetLow.maxNs <= 960000 && e.writeZero.minNs >= 60000 && e.writeOne.minNs >= 1000;
}
} // namespace onewireeeprom
#endif
