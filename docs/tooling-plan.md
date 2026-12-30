# Tooling and verification baseline

CRC and ROM helpers, results and transport callbacks ship today.
Extend the [existing tools](prompts/REUSE.md#tests-and-tools)
and the [Foundation checks](../.github/workflows/ci.yml) job that tests each path.
The [stage report](reports/prompt_2.md) records actual runs and missing evidence.

## Reproduce the host checks

Use a fresh build directory per configuration. CMake 3.16 suffices for
library consumers. Use CMake and CTest 3.21+ and Python 3.10+ for the
checkout checks (`python` on Windows). These commands use GCC and a
single-configuration generator.

~~~sh
python3 scripts/check_repository.py
python3 scripts/test_check_promptset.py
cmake -S . -B build -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS="-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -fno-exceptions -fno-rtti"
cmake --build build --config Release --parallel 2
python3 scripts/run_host_tests.py build -C Release
./build/rom_crc_example
python3 scripts/check_doxygen.py
~~~

| Current job | Path and acceptance check |
| --- | --- |
| native | [CMake](../CMakeLists.txt) builds Crc.cpp, RomId.cpp, Types.cpp, Transport.cpp and Bus.cpp into the C++17 static library. The alias `OneWireEEPROM::OneWireEEPROM` exposes include/. Require all [native suites](../tests/README.md) under NDEBUG. `crc_and_rom` checks fixed vectors, corruption and split seeds. `status_results` checks synchronous outcomes and counts. `transport_contract` checks callback evidence, deadlines, reservations and power. `fake_bus` checks wire traces and faults. `fake_client` exercises the standalone fixture. `session_lifecycle` checks claims, recovery and reservation ownership. `rom_crc_example` must succeed for the published ROM, family 0x02. |
| native-debug | Repeat with Debug, g++, the same flags plus `-fanalyzer` and `-C Debug`. A compiler finding or test error fails the job. |
| sanitizer | Separate Debug build with the common strict flags plus `-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer`. Run the same tests with `-C Debug`. |
| package | Run the [candidate procedure](distribution.md) with PlatformIO Core 6.1.19. [prepare_client](../scripts/check_package.py) verifies the Git inputs, dirty exports and both independent inventories. Build the [isolated client](../tests/package_client/CMakeLists.txt) and example before combining the relocated library with separate test support. Run version, composition and local Git fixtures. |
| package-windows | Compare both identity records with Linux for the same SHA. Run the wrapper and distribution regressions on Windows. |
| doxygen | Require the pinned version, zero generation warnings, the shipped header and declaration inventory, linked pages and all inventory and warning regressions. |

[run_suites](../scripts/run_host_tests.py) runs unfiltered CTest with
`--no-tests=error` and reads a new JUnit report. Empty, disabled, skipped,
missing baseline and failing tests are errors. Register additions with
`add_test` in the same build. [check_host_runner](../scripts/test_check_promptset.py)
exercises three registrations, then each failure separately. The package
project has its own CTest registration and requires no checkout scripts.

## Repository and API checks

- [check_repository.py](../scripts/check_repository.py) checks developer
  files separately from shipped bytes, local links, manifest version grammar,
  license, portable includes and direct uses of common platform clocks and
  blocking delays. check_production rejects deferred work markers
  in headers, sources and opt-in backends. This textual check cannot determine
  whether a plausible function body implements its contract.
- check_local_sources validates recorded SHA-256 syntax. An explicit
  `local_path` on a [source row](references/sources.json) requires a regular
  file under the ignored .reference-cache directory with a matching digest.
  Never commit a `local_path`, since a CI checkout has no cache.
  Use only permitted material and nonidentifying relative paths. No build
  retrieves references. Keep restricted originals and private inventories
  outside the public tree. URL and historical digest entries alone supply
  no local bytes. [check_offline_guards](../scripts/test_check_promptset.py)
  tests traversal, missing files, bad digests and stubs with synthetic data.
  check_exports tests lost user files, developer leaks and changed bytes.
- Run [check_doxygen.py](../scripts/check_doxygen.py) from a checkout
  with build/doxygen absent or empty. It creates that directory, checks
  `doxygen --version` and runs `doxygen Doxyfile` at the root. Inspect
  build/doxygen/html/index.html. Compare the XML with all installed
  headers, the namespace, functions, types, members and enum values.
  Extend the independent declaration list and [Doxyfile](../Doxyfile) inputs
  as APIs, suffixes and guides land. Keep the example and security links
  working. In a disposable header remove one member, enum value or parameter
  comment at a time and require its precise diagnostic and failed exit.
  Compile examples and review signatures separately.
- CI verifies the [Doxygen 1.13.2 release](https://github.com/doxygen/doxygen/releases/tag/Release_1_13_2)
  Linux archive before extraction against SHA-256
  `f2c0a349403bc5b5ade3f501301e32b49ea31b3182666954bc398452fbc0dd1c`
  from [TMP11x CI](https://github.com/janhavelka/TMP11x/blob/922cc94d9bb517f137aa8f408d4b7b57686f5c08/.github/workflows/ci.yml#L43-L49).
  The [GPL v2 tool](https://www.doxygen.nl/license.html) and generated
  output stay outside the MIT consumer archive.

## Peer choices and outstanding jobs

Use the [source key](peer-api.md#source-key) and [tool paths](prompts/SOURCE_MAP.md#tooling-and-project-files).
Keep the [CI ownership matrix](prompts/VERIFICATION.md#ci-ownership) authoritative.
Each producer adds the tests with its feature. These are future checks.

| Producer | Choice and next evidence |
| --- | --- |
| 3, 5–24, 27, 63 | Stage 3 verifies source editions and access gaps. Extend native tests for commands, fault traces and compile boundaries. Stage 6 checks timing ownership and 20 checks irreversible-operation warnings. |
| 25, 26, 28 | Run cross-profile faults under sanitizers, then the two-profile public client and strict external Release, analysis and sanitizer builds. Challenge allocation and logging in the portable core. |
| 29 | [library.json](../library.json) supplies the full version to [generate_version.py](../scripts/generate_version.py). The [distribution suite](../scripts/test_distribution.py) checks sync/check/set/bump, the generated headers, stale metadata and the compiled revision of isolated clients. Keep the candidate requirement in the [stage report](reports/prompt_29.md) separate from the fixtures. |
| 30, 34, 35 | The host and ESP-IDF shells share parsing, output, counters and diagnostics in examples/common. Test transcripts, malformed input, packaged identity and the external owner example. Keep pins, power switches, transports and scheduling in board-local configuration and startup. |
| 31, 32 | The IDF matrix checks the extracted component and example. Stage 32 owns the separate Arduino job. The PlatformIO wrapper checks the managed or user installation and propagates failures. |
| 33, 55 | No serial runner or capture schema yet. Test framing, timeout, soak, correlation, flash dry run and replay offline in runner CI. Use E/M runner precedents without granting hardware access. |
| 40–43, 45–53, 64–65 | Add enabled and disabled selection builds, applicable target variants and stage 49 redirection fuzz tests. |
| 38, 60–62 | Reconcile producer jobs at 38 and 61. At 60 recompile every documented example and check versions. Challenge release claims at 62 against exact jobs and archive fingerprints. |

## Separate target and physical evidence

The other CMake branch passes the same list to `idf_component_register`
with public include/ and C++17 on COMPONENT_LIB. PlatformIO selects src/
and include/. Apply the
[SDK pins and structural checks](prompts/VERIFICATION.md#backend-builds)
to extracted packages with exactly one core and the selected backend.

- [Stage 31](reports/prompt_31.md) uses ESP-IDF 6.0.1 and 6.1.1 on S3
  first, then S2 and P4. S31 requires 6.1.1. With the matching SDK
  environment active and a fresh [offline archive](distribution.md),
  run `python scripts/check_idf.py PACK OUT --sdk 6.1.1 --target esp32s3`.
  Pass `--candidate SHA` for the exact archive. Use fresh directories per
  target. Windows can pass `--generator "MinGW Makefiles"`. Inspect the
  default and PM repeat digests, maps, symbols, configurations and sizes
  in OUT. Compare the [recorded local builds](reports/idf-31.csv) by
  target, SDK and mode. Stage 36 independently repeats them.
- [Stage 32](reports/prompt_32.md) uses PlatformIO Core 6.1.19 and
  pioarduino 55.03.311 (bundled IDF 5.5.5) on esp32-s3-devkitc-1 and
  esp32-s2-saola-1. With both packages and tools provisioned, select
  the Core directory and use its console Python. Run
  `python scripts/check_arduino.py PACK OUT --board s3 --candidate SHA`
  on the verified archive. Repeat for `s2` with a fresh output directory.
  The [guide](arduino.md) describes the two local source layouts.
  Compare the [records](reports/arduino-32.csv), including the exact
  binary differences, in 37 before accepting any image.
- Stages 56–59 need separate private authorization, exact setups and
  measured timing and power evidence. Device selection, product admission
  and independent interoperability remain separate decisions.
- Main pushes, pull requests and manual dispatch run CI. Tag pushes
  have no automatic trigger here. For an authorized release follow
  [the release gates](../AGENTS.md#ci-and-local-verification), including
  a successful run on the pushed tag before publication.
