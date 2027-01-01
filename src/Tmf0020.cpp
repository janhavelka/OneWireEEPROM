// SPDX-License-Identifier: MIT
#include "Tmf.h"

#if defined(ONEWIRE_EEPROM_SELECTED_SOURCE) && !ONEWIRE_EEPROM_CONFIG_TMF0020
#error "Apply onewireeeprom_definitions PUBLIC to the target owning the selected sources"
#endif

#if defined(ONEWIRE_EEPROM_PROFILE_TMF0020) && ONEWIRE_EEPROM_PROFILE_TMF0020
namespace onewireeeprom {
// TI SLVSJQ4, Tables 6-1 and 6-2. Ten controls. Exclude 0A00h-1F9Fh and reserved 1FAAh-1FBFh.
TmfMap mapTmf0020() noexcept {
    return {256, {0x1fa0, 10}, 0x1fc0};
}
} // namespace onewireeeprom
#endif
