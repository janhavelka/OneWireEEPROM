// SPDX-License-Identifier: MIT
#include "Tmf.h"

#if defined(ONEWIRE_EEPROM_SELECTED_SOURCE) && !ONEWIRE_EEPROM_CONFIG_TMF0064
#error "Apply onewireeeprom_definitions PUBLIC to the target owning the selected sources"
#endif

#if defined(ONEWIRE_EEPROM_PROFILE_TMF0064) && ONEWIRE_EEPROM_PROFILE_TMF0064
namespace onewireeeprom {
// TI SLVSJQ6A, Tables 6-1 and 6-2. 32 controls. Block 31 ends after five pages at 1F9Fh.
TmfMap mapTmf0064() noexcept {
    return {256, {0x1fa0, 32}, 0x1fc0};
}
} // namespace onewireeeprom
#endif
