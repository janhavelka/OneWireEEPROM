// SPDX-License-Identifier: MIT
#include "Owner.h"

#include "../../common/esp32/Uart.h"

namespace onewireeeprom::example {
__attribute__((weak)) bool configureBoard(Setup&) { return false; }
namespace {
Owner owner;

void run() {
    // The distributed image has no selected pins or wire authority.
    const bool configured = configureBoard(owner.setup);
    if (configured && !owner.start(idf::gpioPlatform()).ok()) return;
    const auto boot = configured ? owner.setup.boot : static_cast<std::uint64_t>(esp_random()) + 1;
    const auto session = configured ? owner.setup.session : boot;
    static Console console({version(), sourceRevision(), boot, session, "idf-" CONFIG_IDF_TARGET},
                           owner.hooks(heap));
    console.setRxObservable(true);
    const auto now = [configured] {
        return configured ? Owner::clock(&owner) : static_cast<std::uint32_t>(esp_timer_get_time());
    };
    for (;;) service(console, now);
}
} // namespace
} // namespace onewireeeprom::example

extern "C" void app_main() { onewireeeprom::example::run(); }
