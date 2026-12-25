# OneWireEEPROM functional bug audit

2026-12-25 · [`main` at `812b680e48cb`](https://github.com/janhavelka/OneWireEEPROM/commit/812b680e48cb33b2dc1fe5f7e731e714d3615a60)

No hard functional bug was confirmed in the paths reviewed. No code change is recommended on this evidence.

## Scope and evidence

Implemented C++17 CRC-8 and CRC-16 helpers, ROM byte order and validation, public header contract, CMake targets, offline example, package consumer and registered foundation tests.

PASS with MinGW-W64 GCC 15.1.0 on Windows. An independent C++17 probe compared every possible seed and input byte with a normal-polynomial long-division reference, covering all 65,536 CRC-8 and 16,777,216 CRC-16 transitions without mismatch. Empty input and all-zero ROM acceptances match their explicit contracts. The offline example and package-client source built with strict warnings and ran successfully. Actual package creation, target builds and physical devices were outside the review.

A separate Debug build with CMake, Ninja and MinGW GCC 15.1 on Windows passed the registered crc_and_rom CTest case.

[`include/OneWireEEPROM/Crc.h:12-27`](https://github.com/janhavelka/OneWireEEPROM/blob/812b680e48cb33b2dc1fe5f7e731e714d3615a60/include/OneWireEEPROM/Crc.h#L12-L27) · [`src/Crc.cpp:6-36`](https://github.com/janhavelka/OneWireEEPROM/blob/812b680e48cb33b2dc1fe5f7e731e714d3615a60/src/Crc.cpp#L6-L36) · [`include/OneWireEEPROM/RomId.h:12-26`](https://github.com/janhavelka/OneWireEEPROM/blob/812b680e48cb33b2dc1fe5f7e731e714d3615a60/include/OneWireEEPROM/RomId.h#L12-L26) · [`src/RomId.cpp:7-9`](https://github.com/janhavelka/OneWireEEPROM/blob/812b680e48cb33b2dc1fe5f7e731e714d3615a60/src/RomId.cpp#L7-L9) · [`tests/test_crc_rom.cpp:19-61`](https://github.com/janhavelka/OneWireEEPROM/blob/812b680e48cb33b2dc1fe5f7e731e714d3615a60/tests/test_crc_rom.cpp#L19-L61) · [`tests/package_client/main.cpp:4-12`](https://github.com/janhavelka/OneWireEEPROM/blob/812b680e48cb33b2dc1fe5f7e731e714d3615a60/tests/package_client/main.cpp#L4-L12) · [`examples/host/rom_crc.cpp:5-13`](https://github.com/janhavelka/OneWireEEPROM/blob/812b680e48cb33b2dc1fe5f7e731e714d3615a60/examples/host/rom_crc.cpp#L5-L13) · [`CMakeLists.txt:3-29`](https://github.com/janhavelka/OneWireEEPROM/blob/812b680e48cb33b2dc1fe5f7e731e714d3615a60/CMakeLists.txt#L3-L29)
