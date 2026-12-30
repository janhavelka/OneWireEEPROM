// SPDX-License-Identifier: MIT
#include "ArduinoShell.h"
#include "ArduinoOwner.h"
#include "Uart.h"

namespace onewireeeprom::example {

__attribute__((weak)) bool configureArduino(Setup&, Setup*) { return false; }
namespace {
ArduinoOwner owner;
std::optional<Console> console;
}

void beginShell(bool multi) {
    auto& first = owner.lines[0].setup;
    const bool configured = configureArduino(first, multi ? &owner.lines[1].setup : nullptr);
    if (configured && !owner.start(idf::gpioPlatform(), multi).ok()) return;
    const auto boot = configured ? first.boot : static_cast<std::uint64_t>(esp_random()) + 1;
    const auto session = configured ? first.session : boot;
    const auto* name = multi ? "multi-" CONFIG_IDF_TARGET : "basic-" CONFIG_IDF_TARGET;
    console.emplace(BuildIdentity{version(), sourceRevision(), boot, session, name}, owner.hooks(heap));
    console->setRxObservable(true);
}

void pollShell() {
    if (!console) {
        vTaskDelay(sleepTicks(1000));
        return;
    }
    service(*console, [] {
        return owner.count ? ArduinoOwner::clock(&owner) : static_cast<std::uint32_t>(esp_timer_get_time());
    });
}
} // namespace onewireeeprom::example
