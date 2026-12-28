// SPDX-License-Identifier: MIT
#include "OneWireEEPROM/Version.h"
#include "OneWireEEPROM/SourceRevision.h"

namespace onewireeeprom {

const char* version() noexcept { return VERSION; }
const char* sourceRevision() noexcept { return SOURCE_REVISION; }

} // namespace onewireeeprom
