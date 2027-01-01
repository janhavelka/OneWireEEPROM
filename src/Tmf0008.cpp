// SPDX-License-Identifier: MIT
#include "Tmf.h"

#if defined(ONEWIRE_EEPROM_SELECTED_SOURCE) && !ONEWIRE_EEPROM_CONFIG_TMF0008
#error "Apply onewireeeprom_definitions PUBLIC to the target owning the selected sources"
#endif

#if defined(ONEWIRE_EEPROM_PROFILE_TMF0008) && ONEWIRE_EEPROM_PROFILE_TMF0008
namespace onewireeeprom {
// TI SLVSIV3, Tables 6-1 and 6-2. Eight controls, six user bytes, two locks, factory lock and ID.
TmfMap mapTmf0008() noexcept {
    return {128, {0x03c0, 8}, 0x03ce};
}
} // namespace onewireeeprom
#endif
