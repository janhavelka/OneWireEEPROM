// SPDX-License-Identifier: MIT
// Firmware can include both example APIs in a single translation unit.
#include "Maintenance.h"
#include "Console.h"
#include "esp32/Owner.h"

#include <type_traits>

namespace onewireeeprom::example {
static_assert(!std::is_same_v<Request, maintenance::Request>);
static_assert(!std::is_same_v<Owner, maintenance::Owner>);
} // namespace onewireeeprom::example
