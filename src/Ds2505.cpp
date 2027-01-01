// SPDX-License-Identifier: MIT
#include "Ds2505.h"

#if defined(ONEWIRE_EEPROM_SELECTED_SOURCE) && !ONEWIRE_EEPROM_CONFIG_DS2505
#error "Apply onewireeeprom_definitions PUBLIC to the target owning the selected sources"
#endif

#if ONEWIRE_EEPROM_PROFILE_DS2505
namespace onewireeeprom {
// DS2505 071107 pp. 5-6. All addresses are relative to status memory.
const EpromMap ds2505Map{{0, 8}, {0x20, 8}, {0x40, 8}, {0x100, 64}};
} // namespace onewireeeprom
#endif
