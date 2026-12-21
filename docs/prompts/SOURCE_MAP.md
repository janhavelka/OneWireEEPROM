# Source map

These are immutable comparison snapshots for the initial plan. Inspect the
current upstream revision read-only before adopting a pattern. Record differences.
No sibling code or runtime dependency is imported through this map.

For stages 6 and 8 also inspect the [24Cxx configuration](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/include/EEPROM24Cxx/Config.h)
and [AT21CS11 object ownership](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/README.md#object-ownership).

| Repository | Specific files | Use and limits |
| --- | --- | --- |
| [AT21CS11](https://github.com/janhavelka/AT21CS11/tree/7c940041a16d85d68128a1c33f4e931a13fc22d5) | [AT21CS.h](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/include/AT21CS/AT21CS.h), [Bus.h](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/include/AT21CS/Bus.h), [Transport.h](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/include/AT21CS/Transport.h), [Status.h](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/include/AT21CS/Status.h), [CommandContract.h](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/examples/common/CommandContract.h), [BringupCli.h](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/examples/common/BringupCli.h) | Borrowed bus, passive binding, generation, phase diagnostics and bounded command surface. The AT21CS single-wire protocol is distinct from Dallas 1-Wire. |
| [24Cxx](https://github.com/janhavelka/24Cxx/tree/104dd7e3cd680a298f1118130307446060bab8ff) | [EEPROM24Cxx.h](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/include/EEPROM24Cxx/EEPROM24Cxx.h), [Types.h](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/include/EEPROM24Cxx/Types.h), [BlockingMemory.h](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/include/EEPROM24Cxx/BlockingMemory.h), [MemoryHelpers.h](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/include/EEPROM24Cxx/MemoryHelpers.h), [integration.md](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/docs/integration.md), [Eeprom24CxxCli.cpp](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/examples/common/Eeprom24CxxCli.cpp), [ConsoleOutput.h](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/examples/common/ConsoleOutput.h) | Byte and block operations, partial progress, uncertain write results and a blocking facade. Keep I²C addressing, ACK polling, pages and cooperative scheduling local to that driver. |
| [MB85RC](https://github.com/janhavelka/MB85RC/tree/af1aba71d72eb39742d0beac8a0cc5ed73a462d9) | [MB85RC.h](https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/include/MB85RC/MB85RC.h), [Config.h](https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/include/MB85RC/Config.h), [Status.h](https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/include/MB85RC/Status.h), [TypedMemory.h](https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/examples/common/TypedMemory.h), [CliStyle.h](https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/examples/common/CliStyle.h) | Typed memory helpers, settings, diagnostics and explicit transfer results. FRAM write behavior cannot stand in for EEPROM programming. |
| [TMP1x2](https://github.com/janhavelka/TMP1x2/tree/0d5b1ab0858db48cb7ce5210097498e2b95461ca) | [Status.h](https://github.com/janhavelka/TMP1x2/blob/0d5b1ab0858db48cb7ce5210097498e2b95461ca/include/TMP1x2/Status.h), [BoardConfig.h](https://github.com/janhavelka/TMP1x2/blob/0d5b1ab0858db48cb7ce5210097498e2b95461ca/examples/common/BoardConfig.h), [pio.cmd](https://github.com/janhavelka/TMP1x2/blob/0d5b1ab0858db48cb7ce5210097498e2b95461ca/scripts/pio.cmd) | Board-local configuration, typed status and managed Windows PlatformIO entry. |
| [TMP11x](https://github.com/janhavelka/TMP11x/tree/922cc94d9bb517f137aa8f408d4b7b57686f5c08) | [SEQUENCE.json](https://github.com/janhavelka/TMP11x/blob/922cc94d9bb517f137aa8f408d4b7b57686f5c08/docs/prompts/SEQUENCE.json), [COMMON.md](https://github.com/janhavelka/TMP11x/blob/922cc94d9bb517f137aa8f408d4b7b57686f5c08/docs/prompts/COMMON.md), [check_promptset.py](https://github.com/janhavelka/TMP11x/blob/922cc94d9bb517f137aa8f408d4b7b57686f5c08/scripts/check_promptset.py), [Version.h](https://github.com/janhavelka/TMP11x/blob/922cc94d9bb517f137aa8f408d4b7b57686f5c08/include/TMP11x/Version.h), [pio.cmd](https://github.com/janhavelka/TMP11x/blob/922cc94d9bb517f137aa8f408d4b7b57686f5c08/scripts/pio.cmd) | Version 2 prompt format, audit checkpoints, handoffs, verification and version conventions. Its `pio.cmd` honours `PLATFORMIO_CORE_DIR`; the TMP1x2 wrapper does not. |
| [TEDS](https://github.com/janhavelka/TEDS/tree/2779d8ee62ebaf9fee71341602e74aa1eab4cbd9) | [reader-api.md](https://github.com/janhavelka/TEDS/blob/2779d8ee62ebaf9fee71341602e74aa1eab4cbd9/docs/reader-api.md), [architecture.md](https://github.com/janhavelka/TEDS/blob/2779d8ee62ebaf9fee71341602e74aa1eab4cbd9/docs/architecture.md), [consumer-integration.md](https://github.com/janhavelka/TEDS/blob/2779d8ee62ebaf9fee71341602e74aa1eab4cbd9/docs/consumer-integration.md), [decisions.md](https://github.com/janhavelka/TEDS/blob/2779d8ee62ebaf9fee71341602e74aa1eab4cbd9/docs/decisions.md) | Optional adapter owner. Preserve offline decoding and chip-independent image mapping. Stage 35 must serve TEDS-D037 and D054–D057. Apply D058 over D038 for interrupted writes, durable pending state and fresh reconciliation authority. |

The [local foundation](https://github.com/janhavelka/OneWireEEPROM/tree/033b45dd6d2607fa70d157b352c6d26ad50d9b41) supplies
the starting API. Review [decisions](../decisions.md), [references](../references/README.md)
and [consumer boundaries](../consumer-integration.md). Check [evidence](EVIDENCE.md)
before making new claims. A peer can establish naming and usage conventions.
Use the applicable primary document for protocol and format semantics.

## Consumer comparison

Keep the initial TEDS comparison above. Use the published documentation
pin below for the current handoff. Separate existing reader behavior from
future adapter requirements.

| Driver stages | TEDS inputs |
| --- | --- |
| 5 and 14–27 | [Reader contract](https://github.com/janhavelka/TEDS/blob/b4ef8dcf364088f1d353530f66a6d3352cd159ad/docs/reader-api.md), [ReadSource.h](https://github.com/janhavelka/TEDS/blob/b4ef8dcf364088f1d353530f66a6d3352cd159ad/include/TEDS/ReadSource.h), [chunk loop](https://github.com/janhavelka/TEDS/blob/b4ef8dcf364088f1d353530f66a6d3352cd159ad/src/ReadSource.cpp), [regions](https://github.com/janhavelka/TEDS/blob/b4ef8dcf364088f1d353530f66a6d3352cd159ad/docs/prompts/39_storage-contract.md) and [maintenance planning](https://github.com/janhavelka/TEDS/blob/b4ef8dcf364088f1d353530f66a6d3352cd159ad/docs/prompts/41_maintenance-plan.md) |
| 29–35 | [Read adapter](https://github.com/janhavelka/TEDS/blob/b4ef8dcf364088f1d353530f66a6d3352cd159ad/docs/prompts/40_onewire-read.md), [write and recovery](https://github.com/janhavelka/TEDS/blob/b4ef8dcf364088f1d353530f66a6d3352cd159ad/docs/prompts/42_onewire-write.md), [packaging](https://github.com/janhavelka/TEDS/blob/b4ef8dcf364088f1d353530f66a6d3352cd159ad/docs/prompts/56_consumer-packaging.md) and [extension constraints](https://github.com/janhavelka/TEDS/blob/b4ef8dcf364088f1d353530f66a6d3352cd159ad/docs/prompts/69_extension-recovery.md) |
| 35, 40 and 64 | [Class 1 window](https://github.com/janhavelka/TEDS/blob/b4ef8dcf364088f1d353530f66a6d3352cd159ad/docs/prompts/64_hil-class-one.md), [multiple nodes](https://github.com/janhavelka/TEDS/blob/b4ef8dcf364088f1d353530f66a6d3352cd159ad/docs/prompts/68_multi-node-adapter.md) and [application register](https://github.com/janhavelka/TEDS/blob/b4ef8dcf364088f1d353530f66a6d3352cd159ad/docs/prompts/72_legacy-register-adapter.md) |

Recheck these firmware comparisons read-only where accessible. Record
changes and unavailable inputs.

| Consumer | Comparison revision | Evidence to recheck |
| --- | --- | --- |
| SensorCore | `fe49b5712cd54b35702f81accabfed713b06831d` | SensorCore stage 27 readiness, port ownership and provisioning in SensorCore prompts 143–145 |
| FieldCore | `cd9b2a1fde089e57d477456182f148b3e0254db6` | Source manifest and optional composition |
| MachineCore | `0ecb0a1190928a21d8aa2ccb4005727d645eb6c2` | Local and remote ownership |

These are comparison snapshots only. After publication of a new TEDS
revision, review its reciprocal links and [refresh the pins together](../references/README.md).
Keep the [provisioning questions](../consumer-integration.md#sensorcore)
with the consumer owners.

## ESP32 comparison

At the AT21CS11 pin above, compare the [descriptor](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/include/AT21CS/platform/esp32/Esp32Transport.h)
and [implementation](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/src/platform/esp32/Esp32Transport.cpp)
for borrowed resources, cycle guards and power-management lock lifetime.
Compare its [CI jobs](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/.github/workflows/ci.yml)
and [section checker](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/tools/check_esp32_iram_sections.py)
for default and PM builds, symbol presence, object sections, undefined
references and final ELF inspection. Use the [backend checks](VERIFICATION.md#backend-builds)
for our targets. Derive our own symbols, sections and bounds. Do not copy
the peer's bit order, ACK, timing or default source layout.

## Tooling and project files

Inspect these files at the same pins as the API table. Use the actual
declarations for [D032](CONVENTIONS.md#status-and-settings) and compare
the three memory libraries' root inventories for stage 1. Stage 2 checks
the docs and CI choices, 29 compares source selection and version tools,
31–32 compare firmware and 33 compares HIL safeguards. The IRAM check
already linked above applies only where placement is relied on. The
AT21CS11 pin has no `tools/hil_runner.py`. Use the other two runners.

For the template comparison, [24Cxx provenance](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/docs/provenance.md)
identifies the [historical TMP1x2 scaffold](https://github.com/janhavelka/TMP1x2/tree/a3e567456160079124843aea5ad3ae4738474b6c)
for its build, version tool and terminal styling. Compare that tree separately
from the later TMP1x2 API pin above. Check the [24Cxx comparison](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/docs/library-comparison.md)
against the actual commands and collectors. Its older peer revisions do
not replace these pins.

**AT21CS11**

- [tools/check_no_production_placeholders.py](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/tools/check_no_production_placeholders.py), [examples/esp_idf/basic/main/GenerateBuildIdentity.cmake](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/examples/esp_idf/basic/main/GenerateBuildIdentity.cmake)
- [Doxyfile](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/Doxyfile), [.github/workflows/ci.yml](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/.github/workflows/ci.yml), [idf_component.yml](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/idf_component.yml)
- [CMakeLists.txt](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/CMakeLists.txt), [library.json](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/library.json), [platformio.ini](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/platformio.ini)
- [scripts/generate_version.py](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/scripts/generate_version.py), [include/AT21CS/Version.h](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/include/AT21CS/Version.h), [examples/01_basic_bringup_cli/main.cpp](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/examples/01_basic_bringup_cli/main.cpp)
- [examples/02_multi_device_cli/main.cpp](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/examples/02_multi_device_cli/main.cpp), [examples/esp_idf/basic/main/main.cpp](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/examples/esp_idf/basic/main/main.cpp), [tools/check_package.py](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/tools/check_package.py)
- [tools/check_esp32_iram_sections.py](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/tools/check_esp32_iram_sections.py), [tools/check_core_timing_guard.py](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/tools/check_core_timing_guard.py), [tools/check_docs.py](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/tools/check_docs.py)
- [tools/check_idf_example_contract.py](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/tools/check_idf_example_contract.py), [tools/check_cli_contract.py](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/tools/check_cli_contract.py), [test/COVERAGE_MATRIX.md](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/test/COVERAGE_MATRIX.md)
- [SECURITY.md](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/SECURITY.md), [docs/ESP_IDF.md](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/docs/ESP_IDF.md), [docs/IRREVERSIBLE_OPERATIONS.md](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/docs/IRREVERSIBLE_OPERATIONS.md)

**24Cxx**

- [tools/check_reference_archive.py](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/tools/check_reference_archive.py), [examples/esp_idf/basic/version_metadata.py](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/examples/esp_idf/basic/version_metadata.py), [platformio-pins.ini](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/platformio-pins.ini)
- [tools/hil_bench.py](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/tools/hil_bench.py), [tools/hil_flash.py](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/tools/hil_flash.py), [tools/test_hil_runner.py](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/tools/test_hil_runner.py)
- [Doxyfile](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/Doxyfile), [.github/workflows/ci.yml](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/.github/workflows/ci.yml), [idf_component.yml](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/idf_component.yml)
- [CMakeLists.txt](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/CMakeLists.txt), [library.json](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/library.json), [platformio.ini](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/platformio.ini)
- [scripts/generate_version.py](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/scripts/generate_version.py), [include/EEPROM24Cxx/Status.h](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/include/EEPROM24Cxx/Status.h), [include/EEPROM24Cxx/Version.h](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/include/EEPROM24Cxx/Version.h)
- [examples/01_basic_bringup_cli/main.cpp](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/examples/01_basic_bringup_cli/main.cpp), [examples/esp_idf/basic/main/main.cpp](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/examples/esp_idf/basic/main/main.cpp), [examples/common/TransportDiagnostics.h](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/examples/common/TransportDiagnostics.h)
- [tools/check_package_contents.py](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/tools/check_package_contents.py), [tools/check_contracts.py](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/tools/check_contracts.py), [tools/hil_runner.py](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/tools/hil_runner.py)
- [tools/hil_guards.py](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/tools/hil_guards.py), [tools/hil_identity.py](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/tools/hil_identity.py), [tools/hil_artifacts.py](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/tools/hil_artifacts.py)
- [tools/test_cli_transcript.py](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/tools/test_cli_transcript.py), [docs/field-helpers.md](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/docs/field-helpers.md), [docs/hardware-validation.md](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/docs/hardware-validation.md)

**MB85RC**

- [tools/test_hil_health_snapshot.py](https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/tools/test_hil_health_snapshot.py), [docs/DEVICE_REFERENCE.md](https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/docs/DEVICE_REFERENCE.md)
- [tools/check_cli_contract.py](https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/tools/check_cli_contract.py), [tools/check_core_timing_guard.py](https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/tools/check_core_timing_guard.py), [tools/check_idf_example_contract.py](https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/tools/check_idf_example_contract.py)
- [Doxyfile](https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/Doxyfile), [.github/workflows/ci.yml](https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/.github/workflows/ci.yml), [idf_component.yml](https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/idf_component.yml)
- [CMakeLists.txt](https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/CMakeLists.txt), [library.json](https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/library.json), [platformio.ini](https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/platformio.ini)
- [scripts/generate_version.py](https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/scripts/generate_version.py), [include/MB85RC/Version.h](https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/include/MB85RC/Version.h), [examples/01_basic_bringup_cli/main.cpp](https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/examples/01_basic_bringup_cli/main.cpp)
- [examples/espidf_basic/main/main.cpp](https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/examples/espidf_basic/main/main.cpp), [examples/common/DiagnosticCore.h](https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/examples/common/DiagnosticCore.h), [tools/check_package_contents.py](https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/tools/check_package_contents.py)
- [tools/check_metadata_consistency.py](https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/tools/check_metadata_consistency.py), [tools/hil_runner.py](https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/tools/hil_runner.py), [tools/test_hil_runner.py](https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/tools/test_hil_runner.py)
- [SECURITY.md](https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/SECURITY.md), [docs/IDF_PORT.md](https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/docs/IDF_PORT.md), [docs/RELEASE_CHECKLIST.md](https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/docs/RELEASE_CHECKLIST.md)

**TMP1x2**

- [include/TMP1x2/TMP1x2.h](https://github.com/janhavelka/TMP1x2/blob/0d5b1ab0858db48cb7ce5210097498e2b95461ca/include/TMP1x2/TMP1x2.h)

**TMP11x**

- [include/TMP11x/Status.h](https://github.com/janhavelka/TMP11x/blob/922cc94d9bb517f137aa8f408d4b7b57686f5c08/include/TMP11x/Status.h), [include/TMP11x/TMP11x.h](https://github.com/janhavelka/TMP11x/blob/922cc94d9bb517f137aa8f408d4b7b57686f5c08/include/TMP11x/TMP11x.h)
