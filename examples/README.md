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

ESP-IDF and PlatformIO/Arduino hardware examples are planned after the transport
and initial chip profiles exist. Each example must own its bus, pins, power
capabilities and exact dependency versions. Example wiring is never a default
inside the portable library.
