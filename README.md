# OneWireEEPROM

Portable C++17 access to Dallas/Maxim-compatible 1-Wire nonvolatile memories.
EEPROM is the primary target; explicit FRAM, authenticated-memory and legacy
EPROM profiles are part of the extension plan.

**Status: development foundation.** Implemented code currently provides CRC-8,
CRC-16 and ROM-ID helpers. Memory discovery, chip reads/writes and platform
transports are planned. TEDS codecs belong to the separate
[TEDS](https://github.com/janhavelka/TEDS) library. No chip driver or physical board is qualified yet.

## Implementation plan

[Start or resume](docs/prompts/START_HERE.md) · [Ordered prompts](docs/prompts/README.md) · [Progress](docs/prompts/PROGRESS.md) · [Requirement coverage](docs/prompts/FULL_COVERAGE.md)

Start with the [six pre-prompts](docs/prompts/pre/README.md) and check
[package progress](docs/prompts/pre/PROGRESS.md). After P1–P6, run
`python3 scripts/check_promptset.py --next` to find the next numbered stage.

## Direction

- Start with **DS2431 and original DS24B33**, then add the broader
  [device catalogue](docs/device-support.md) through exact, independently tested profiles.
- Keep command framing, memory geometry, scratchpad verification and protection
  behavior inside the library. Keep hardware, scheduling and policy with the caller.
- Use borrowed buffers and bounded operations, without a hidden task, global bus,
  heap requirement or mandatory SDK dependency.
- Keep TEDS formats in the independently versioned [TEDS library](https://github.com/janhavelka/TEDS). An optional storage
  adapter connects it to OneWireEEPROM; offline TEDS processing needs no physical bus.
- Select long-retention parts in product profiles. Broad driver support does not
  make every supported chip suitable for every product.

The initial hardware qualification target is original DS2431/original DS24B33 at
3.3 V and industrial temperature. Their datasheets specify minimum 200,000 writes
at +25°C, 50,000 at +85°C and 40-year retention at +85°C. These are separate
temperature-qualified specifications, not a promise of 200,000 writes throughout
the range. See the [selection and sources](docs/device-support.md).

## Start here

1. [Decisions](docs/decisions.md) and [requirements](docs/requirements.md)
2. [Architecture and transport design](docs/architecture.md)
3. [Device coverage](docs/device-support.md), [chip documents and protocols](docs/device-protocol-reference.md), and [exact profile contract](docs/device-profile-contract.md)
4. [GX2431D compatibility](docs/gx2431-compatibility.md)
5. [TEDS memory budgets](docs/teds-memory-budget.md), [library scope](docs/teds-scope.md), and [standards catalogue](docs/teds-standards-catalog.md)
6. [Standards and conformance](docs/standards-and-conformance.md)
7. [Firmware integration](docs/consumer-integration.md)
8. [Implementation roadmap](docs/roadmap.md), [open questions](docs/open-questions.md) and [verification](docs/verification.md)
9. [Sources and distribution policy](docs/references/README.md)

## Build the implemented foundation

~~~sh
cmake -S . -B build -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON
cmake --build build
ctest --test-dir build --output-on-failure
python3 scripts/check_repository.py
git diff --check
~~~

The host example validates a published ROM image. It does not access hardware.
Tests cover published CRC-8 values, CRC-16 vectors, incremental calculation and
single-bit corruption. See [test provenance](tests/README.md).

CMake also provides core-only ESP-IDF component registration. PlatformIO metadata
selects the same portable source. These packaging paths do not establish an
ESP-IDF or Arduino target-build result; see the verification record.

## Repository layout

| Path | Role |
| --- | --- |
| `include/OneWireEEPROM/` | Public portable headers; current CRC and ROM helpers |
| `src/` | Portable implementation |
| `tests/` | Native executable tests and test-source notes |
| `examples/host/` | Executable offline example |
| `docs/` | Requirements, decisions, contracts, coverage and roadmap |
| `scripts/` | Repository checks |
| `.github/workflows/` | Native build, tests and documentation checks |

Future platform examples and device implementations are added when there is real
code to build. Proposed interfaces in documentation are not a stable API.

## License

[MIT](LICENSE), matching the existing THYMOS portable chip-library convention.
Referenced standards, datasheets, trademarks and third-party material retain their
owners' rights. This repository contains original code and design notes, not copies
of licensed normative standards. 1-Wire is an Analog Devices/Maxim trademark.
