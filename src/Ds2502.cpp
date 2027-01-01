// SPDX-License-Identifier: MIT
#include "Ds2502.h"

#if defined(ONEWIRE_EEPROM_SELECTED_SOURCE) && !ONEWIRE_EEPROM_CONFIG_DS2502
#error "Apply onewireeeprom_definitions PUBLIC to the target owning the selected sources"
#endif

#if ONEWIRE_EEPROM_PROFILE_DS2502
namespace onewireeeprom {
// DS2502 Rev 3/15 pp. 5-6. All addresses are relative to status memory.
const EpromMap ds2502Map{{0, 1}, {}, {}, {1, 4}};
} // namespace onewireeeprom
#endif
