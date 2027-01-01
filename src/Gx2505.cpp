// SPDX-License-Identifier: MIT
#include "Gx2505.h"

#if defined(ONEWIRE_EEPROM_SELECTED_SOURCE) && !ONEWIRE_EEPROM_CONFIG_GX2505
#error "Apply onewireeeprom_definitions PUBLIC to the target owning the selected sources"
#endif

#if ONEWIRE_EEPROM_PROFILE_GX2505
namespace onewireeeprom {
// V2.0 pp. 5-6. Only these AA status ranges exist.
const EpromMap gx2505Map{{0, 8}, {0x20, 8}, {0x40, 8}, {0x100, 64}};

bool fitsGx2505(const LineEnvelope& e) noexcept {
    // Figs. 9-10 pp. 19-20 use strict upper endpoints.
    return fitsEprom(e) && e.slot.maxNs < 120000 && e.writeOne.maxNs < 15000;
}
} // namespace onewireeeprom
#endif
