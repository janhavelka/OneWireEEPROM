# Examples

[host/rom_crc.cpp](https://github.com/janhavelka/OneWireEEPROM/blob/main/examples/host/rom_crc.cpp)
uses the implemented portable helpers on a
published offline ROM image. Build it using the README's CMake example option.

[common/Job.h](common/Job.h) exposes one bounded step for an owner with
an immutable plan, caller storage, an absolute deadline and a lease.
[common/Console.h](common/Console.h) adds protocol 1 and human help. Build
the checkout with `ONEWIRE_EEPROM_BUILD_TESTS=ON` for `console_host`.
Run `python scripts/check_console_replay.py build/console_host` from the
checkout, adjusting the executable path for the build directory and OS.
The host uses only simulated devices. It starts without maintenance
authority. The [console contract](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/prompts/CLI_CONTRACT.md)
defines the frame, capabilities and owner callbacks.

The [ESP-IDF shell](../docs/esp-idf.md) starts without wire pins or grants.
Override the board hook only for a reviewed application configuration.
The [Arduino build guide](../docs/arduino.md) uses the same console
with [basic](01_basic_bringup_cli/main.cpp) and
[multi-device](02_multi_device_cli/main.cpp) entry points.
Both require explicit board configuration for wire operations.
