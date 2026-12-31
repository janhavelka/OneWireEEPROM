// SPDX-License-Identifier: MIT
#include "Ds28e07.h"

#if defined(ONEWIRE_EEPROM_SELECTED_SOURCE) && !ONEWIRE_EEPROM_CONFIG_DS28E07
#error "Apply onewireeeprom_definitions PUBLIC to the target owning the selected sources"
#endif

#if defined(ONEWIRE_EEPROM_PROFILE_DS28E07) && ONEWIRE_EEPROM_PROFILE_DS28E07
namespace onewireeeprom {
// Rev 7 pp. 2-4, 17-19. Remaining standard limits follow the common
// intersection in fitsProfile, including read rise and presence windows.
bool fitsDs28e07(const LineEnvelope& e) noexcept {
    return e.resetLow.maxNs <= 640000 && e.writeZero.minNs >= 60000 && e.writeOne.minNs >= 1000;
}
} // namespace onewireeeprom
#endif
