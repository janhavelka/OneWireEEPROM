// SPDX-License-Identifier: MIT
#include "../common/esp32/ArduinoShell.h"

void setup() { onewireeeprom::example::beginShell(false); }
void loop() { onewireeeprom::example::pollShell(); }
