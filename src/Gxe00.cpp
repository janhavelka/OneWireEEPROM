// SPDX-License-Identifier: MIT
#include "Gxe00.h"

#if defined(ONEWIRE_EEPROM_SELECTED_SOURCE) && !ONEWIRE_EEPROM_CONFIG_GXE00
#error "Apply onewireeeprom_definitions PUBLIC to the target owning the selected sources"
#endif

#if ONEWIRE_EEPROM_PROFILE_GXE00
namespace onewireeeprom {
bool fitsGxe00(const LineEnvelope& e) noexcept {
    // V2.0 pp. 15-19, 22-23. Reserve the rise to VTH in both write
    // windows. LineEnvelope already checks read initiation plus rise.
    const std::uint64_t rise = e.riseNs;
    return e.resetLow.maxNs <= 960000 && e.writeZero.minNs >= 60000 &&
           e.writeZero.maxNs + rise <= 120000 && e.writeOne.minNs >= 1000 &&
           e.writeOne.maxNs + rise <= 15000;
}
} // namespace onewireeeprom
#endif
