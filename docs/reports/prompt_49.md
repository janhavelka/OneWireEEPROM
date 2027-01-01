# Prompt 49 — Read DS2502, DS2505 and DS2506 data and redirection maps

| Field | Value |
| --- | --- |
| Stage | 49 |
| Status | PARTIAL |
| Revision | ceb16093eb847d11614c7653e0aed5eb5815a4de |
| Outputs | `eprom-read` |
| Checks | BLOCKED |

## Evidence

2027-01-01. The revision and scope rows identify the inspected base
of this uncommitted Windows diff. [26](prompt_26.md) supplies
`audit-core` at b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f, confirmed
as an ancestor. No alternative. Later optional entries extend its
`compiledPart`, `resolveProfile`, `clientSelection` and both bind checks.
See the [consumer guide](../optional-profiles.md#optional-add-only-memory).
All device observations are simulated.

### Source audit and handoff

Rechecked the ADI public editions below. The [source inventory](../references/sources.json)
records previously captured hashes. Web inspection verified editions,
maps, command flowcharts and CRC diagrams without a new local PDF
digest. The initial text viewer omitted figures. Direct ADI PDF
screenshots supplied the diagrams for the author review.

- [DS2502 Rev 3/15](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2502.pdf)
  [source:DS2502] pp. 4-11, 21-22, Figs. 5-6 and note 13.
  09h, four pages. AA reads all eight status bytes including the
  factory zero. C3, AA and F0 first check a true CRC-8 over opcode,
  TA1 and TA2. The independent data CRC ends the page, status or
  memory respectively. Communication at 2.5 V cannot justify data
  below 2.8 V.
- [DS2505 071107](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2505.pdf)
  [source:DS2505] pp. 4-12, 21-24, Figs. 4-5, 12 and note 2.
  0Bh, 64 pages. Require exact provenance and 3.0-6.0 V pending
  independent validation of TA2 and CRC inputs below 3.0 V.
  The redirection locks at 020-027h govern links at 100-13Fh.
- [DS2506 062100](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2506.pdf)
  [source:DS2506] pp. 4-12, 22-25, Figs. 4-5 and 12.
  0Fh, 256 pages. 020-03Fh governs 100-1FFh. Require 2.8-6.0 V.
  Both larger parts invert CRC-16, low byte first. First AA includes
  command, address and eight status bytes. A5 binds the redirect to
  the header, then starts over for 32 data bytes. F0 includes the
  header in its end CRC. All three profiles are standard speed only.

D031, D033, D034 and D037 apply. The private `src/Ds2502.h`,
`src/Ds2505.h`, `src/Ds2506.h` and corresponding sources register
profiles and independent status ranges. Stage 50 can reuse the immutable
`Profile::eprom` map in `include/OneWireEEPROM/Eprom.h`. No programming,
switched power or synthetic pulse implementation is included. D035
requires separate authorization and pulse evidence. The two larger
parts lack a substantiated cumulative programming limit.

The joined profiles require an explicit `LinePopulation`. Only EPROM
builds include `MemoryRequest::hopLimit`. The disabled `readTmex`
refusal is inline. In `src/Memory.cpp`, `planMemory` checks the operating window and uses
`epromFootprint` and `epromCommands` from `src/EpromRead.h`.
`Driver::read` and `Driver::readTmex` share `runRead`, `readRange`,
`Session::readEvidence`, `acquireRead`, `readFrame`, `readBytes`,
`receiveCrc` and terminal cleanup. Status has its own address space.
Every partial F0 pair compares the requested bytes under one lease.
`readTmexPage` checks status and data at each visit. `followTmex`
checks physical range and detects cycles in the caller's trace.
The byte-count prefix advances only after a checked terminal page.
Firmware must keep the actual grants, generations and storage stable.

### Verification

`tests/test_eprom.cpp` uses `tests/support/EpromFixture.h` and
`FakeBus::wires` with the responder's `selectedSlot`. `admission`
checks opposing clients and voltage floors. `physical` covers first
and last frames, literal CRCs, sparse holes and raw self-links.
`faults`, `traversal` and `refusal` cover unplug, conflicting reads,
continuation CRCs, protection, maximum chains and storage. The trace
observer checks all callbacks for power activity. `redirection_fuzz`
uses seed 250249h, graphs of 1-16 pages, at most 16 visits per valid
request, 64 cases per enabled part and a 30 s CTest limit. The sanitizer
job runs the same executable with `--full`, 1024 cases per part and
a 90 s limit. Malformed bounds include oversized limits and short scratch.

Windows, GCC 15.2.0, CMake 4.2.1, Ninja and Python 3.13.12.
The lead can reproduce each selection with the following commands
from the repository root. Replace B and OPTIONS using the table,
and pass each optional ID in order as `--profile=ID` for replay.
The installed client expects the quoted full selection string.

~~~text
cmake -G Ninja -S . -B B -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release "-DCMAKE_CXX_FLAGS=-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -fno-exceptions -fno-rtti" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON OPTIONS
cmake --build B --parallel 3
python scripts/run_host_tests.py B
python scripts/check_console_replay.py B/console_host.exe IDS
& (Resolve-Path B/rom_crc_example.exe).Path
cmake --install B --prefix B/prefix
cmake -G Ninja -S tests/package_client -B B/client -DCMAKE_BUILD_TYPE=Release -DONEWIRE_TEST_PROVIDER=installed -DCMAKE_PREFIX_PATH=ABSOLUTE_PREFIX -DONEWIRE_TEST_EXPECTED_SELECTION=SELECTION
cmake --build B/client --parallel 3
ctest --test-dir B/client --output-on-failure --no-tests=error
~~~

Use `-DONEWIRE_EEPROM_PROFILE_NAME=ON` for each listed name. The
combined build also uses `-DONEWIRE_EEPROM_OVERDRIVE=ON` for checkout
traces only. The table records the original stage build. For a replay
on the joined tree use the [source table](../distribution.md) in ID order,
with ID 6 before 8 and 9. Prefix every ID list with `standard:1,2,3,4`.

| B | Options | Additional IDs | Host results |
| --- | --- | --- | --- |
| build/default | None | None | 55/55 |
| build/DS2502 | DS2502 | 19 | 56/56 |
| build/DS2505 | DS2505 | 20 | 56/56 |
| build/DS2506 | DS2506 | 21 | 56/56 |
| build/all | All twelve and trace | 8,9,6,10,11,12,16,17,18,19,20,21 | 60/60 |

All five clean builds, replays, ROM examples and installed client tests
passed. The default example ran separately by resolved Windows path
after a relative launch failed in the local test helper.
`build/dev/eprom.exe --full` passed on the three-option strict Release
build without sanitizers. The default archive contained the ten original
objects and the unsupported resolver entry, without EPROM maps or wire
implementations. The installed consumer uses working-copy identity.
`scripts/check_package.py` inventory and text functions passed.
The independent `scripts/test_distribution.py` tables matched 28 CMake
script selections (native and simulated component discovery) plus six
invalid or conflicting definition rejections. `check_exports` and
`check_host_runner` from `scripts/test_check_promptset.py` passed on
disposable fixtures.
This exercises host registration and inventory only.

`git diff --check` passed. `python scripts/check_repository.py` and
`python scripts/check_promptset.py` report REPORT_UNEXPECTED for 49
while progress and index integration remain reserved for the lead.
Both passed on a disposable working copy with the proposed rows.

## Review

Reread the complete stage prompt and traced success and failure through
the shared cleanup. A fresh read-only reviewer checked the uncommitted
implementation, ADI text, tests and build registration. The reviewer
found that a failed first visit could give `recordChunk` a zero receive
budget and lose the failed range. If an earlier chain had consumed the
limit this also masked BufferTooSmall. Budget the first visit before the
loop and increment on each valid link. The reviewer confirmed the repair.
Added first-visit and cross-page exhaustion regressions plus explicit
partial F0 header, terminal F0 CRC and AA header failures. The focused
Release tests passed 2/2 after the repair. No further blocking findings.

## Next action

The lead owns Git, progress and index integration, acceptance and
retesting on the merged revision. Hand off to 50, 54 and 64 after
acceptance. Remote CI deferred under D052. WSL sanitizers, PlatformIO,
ESP-IDF, Doxygen and hardware NOT RUN. No qualification or independent
interoperability claim.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"26": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"},
  "reopened": null,
  "evidence": [
    {"reference": "Windows strict Release focused EPROM and redirection tests on the working diff", "result": "PASS"},
    {"reference": "Five Windows Release host suites, replay, examples and installed clients on the working diff", "result": "PASS"},
    {"reference": "Repository and promptset checks on the reserved tracking rows", "result": "FAIL"},
    {"reference": "Repository and promptset checks with both proposed rows on a disposable copy", "result": "PASS"},
    {"reference": "Shared index and progress rows reserved for lead integration", "result": "BLOCKED"}
  ],
  "scope": {
    "49:ds2502.rev315/read": "ceb16093eb847d11614c7653e0aed5eb5815a4de",
    "49:ds2505.071107/read": "ceb16093eb847d11614c7653e0aed5eb5815a4de",
    "49:ds2506.062100/read": "ceb16093eb847d11614c7653e0aed5eb5815a4de"
  },
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
