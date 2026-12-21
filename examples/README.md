# Examples

[host/rom_crc.cpp](https://github.com/janhavelka/OneWireEEPROM/blob/main/examples/host/rom_crc.cpp)
uses the implemented portable helpers on a
published offline ROM image. Build it using the README's CMake example option.

ESP-IDF and PlatformIO/Arduino hardware examples are planned after the transport
and initial chip profiles exist. Each example must own its bus, pins, power
capabilities and exact dependency versions. Example wiring is never a default
inside the portable library.
