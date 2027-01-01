// SPDX-License-Identifier: MIT
#include "Ds2506.h"

#if defined(ONEWIRE_EEPROM_SELECTED_SOURCE) && !ONEWIRE_EEPROM_CONFIG_DS2506
#error "Apply onewireeeprom_definitions PUBLIC to the target owning the selected sources"
#endif

#if ONEWIRE_EEPROM_PROFILE_DS2506
namespace onewireeeprom {
// DS2506 062100 pp. 5-6. All addresses are relative to status memory.
const EpromMap ds2506Map{{0, 32}, {0x20, 32}, {0x40, 32}, {0x100, 256}};
} // namespace onewireeeprom
#endif
