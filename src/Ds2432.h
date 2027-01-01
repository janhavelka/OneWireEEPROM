// SPDX-License-Identifier: MIT
#pragma once
#include "OneWireEEPROM/Profile.h"

#if defined(ONEWIRE_EEPROM_PROFILE_DS2432) && ONEWIRE_EEPROM_PROFILE_DS2432
namespace onewireeeprom {
bool fitsDs2432(const LineEnvelope& envelope) noexcept;
// Maxim 219-0003 Rev 9/12 pp. 1-5 and ADI's family table cited
// in docs/device-support.md. Fig. 7 is absent. Geometry is descriptive
// only. No command, address map or copy requirement is available.
constexpr Profile ds2432 = [] {
    Profile p{ProfileId::Ds2432, Manufacturer::MaximIntegrated, 12, 0x33,
              128, 32, 8, 0, 8, true};
    p.commands.completion = 0;
    // IL is typical only (DC table p. 14). Require an owner bound.
    p.timing = fitsDs2432;
    p.minimumSlotNs = 65360; // p. 7, ceil(1e9 / 15300)
    p.multidropRecovery = MultidropRecovery::ExtendAlways; // p. 15 note 10, single device only
    p.requiresPopulation = true;
    p.sinkMa = 4; // VOL at 0.4 V in the DC table.
    return p;
}();
} // namespace onewireeeprom
#endif
