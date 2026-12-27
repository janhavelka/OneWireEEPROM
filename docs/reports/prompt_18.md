# Prompt 18 — Stage and verify complete DS2431 rows

| Field | Value |
| --- | --- |
| Stage | 18 |
| Status | PARTIAL |
| Revision | 42b3bab6ae7389c3a088a1ca9c3e0f02e7c84b50 |
| Outputs | `ds2431-scratchpad` |
| Checks | FAIL |

## Evidence

### Checkpoint review

Reopened 2026-12-27 at 42b3bab. An empty edit read controls without
control authority. An out-of-bounds ordinary history could pass staging.
No completed downstream consumers. Retest both refusals before closing.

### Initial implementation over d6ef6cd

Resumed the clean checkpoint on main, one commit ahead of local origin/main,
and tested it plus the working diff. No later commits or untracked work were
present at resume. The ignored `build/p18` and `build/p18-source` outputs
had no corresponding stage verdict and were superseded by fresh checks.
AgentCore owns Git writes and synchronization. No alternative input.

Rechecked [stage 17](prompt_17.md), including the correction in `8de5e9d`,
and its [stage 16 read producer](prompt_16.md). The control decoder, control
API and read-evidence path preserve their reviewed behavior. Rechecked the
[stage 3 traces](../first-profile-evidence.md), source register and
[primary-source record](prompt_3.md). The recorded DS2431 source is
19-4675 Rev 16, May 2021, 27 pages, SHA-256
`17faab651646bde679172e60068bcfe7b4471cda3bcb4e0f59b1bb5cb2141e98`.
The original PDF review remains applicable. A fresh binary comparison was
unavailable offline. Fig. 7a and pp. 8–12 and 19–21 establish full aligned
framing, TA/E/S and the two separate inverted CRC domains. Q018 stays open.
[ADI DS2431 data sheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=9) [source:DS2431]

### ds2431-scratchpad handoff

- [Memory.cpp](../../src/Memory.cpp) implements `Session::prepareOrdinary`
  using `planMemory`, `checkScope`, the stage 17 decoder and
  `checkOrdinary`. One control pair and two complete preimage acquisitions
  per touched row must pass under the same reservation before staging.
  `nextUnit` supplies whole physical units and the caller slices.
  `mergeRow` changes only each caller slice in the corroborated image.
  [Session.h](../../src/Session.h) supplies the caller-owned `PreparedRows`
  fixed storage and the short-lived `StagedRow`.
- `stageOrdinary` accepts a complete aligned row from that preflight.
  `stageUnit` uses targeted selection before Write Scratchpad and a
  same-ROM reset and Match for Read Scratchpad. Both CRCs use incremental
  `crc16` and inverted low-first wire bytes. Read Scratchpad requires
  exact TA, E/S 07h and all eight intended bytes, including neighbors.
  `takeStagedRow` checks the same row, live selection and session,
  generations, deadline and cancellation. The token is consumed once and
  invalidated by intervening traffic or faults. Copy remains unreachable.
- [ds2431_scratchpad](../../tests/test_ds2431_scratchpad.cpp) exercises all
  eight starting offsets, the final row, both rows of one crossing under
  one preflight, and an FFh staging case with no D027 preparation credit.
  It rejects ambiguous identity, slice-only authority, a missing second
  preimage, a damaged neighbor even with matching later CRCs, bad fields,
  bad payload and CRCs, truncated fragments and a plausible short frame.
  Cancellation, generation changes, traffic, wrong row, duplicate take
  and finish invalidate the staged evidence. [FakeBus](../../tests/support/FakeBus.cpp)
  supplies literal scratchpad replies. CMake, the host runner and checkout
  checker register the suite. No shipped path or public declaration was added.

### Local checks

Windows x64, MinGW GCC 15.1.0, CMake and CTest 4.0.1. Used Python 3.12.10
for repository and package checks and installed Python 3.11.5 for the host
wrapper, checker regressions and Doxygen after Python 3.12 encountered
WinError 5 creating the JUnit output.

- PASS in `build/p18-final/{Release,Debug}`. Configured with
  `cmake -G "MinGW Makefiles" -S . -B <dir> -DCMAKE_CXX_COMPILER=g++ -DCMAKE_CXX_EXTENSIONS=OFF -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=<config>`
  and the [workflow CMAKE_CXX_FLAGS](../../.github/workflows/ci.yml),
  including Debug `-fanalyzer`. `cmake --build <dir> --parallel 3`,
  `python -B scripts/run_host_tests.py <dir> -C <config>` and the ROM
  example passed for both configurations, 30/30 tests each.
- PASS for `python -B scripts/check_package.py build/p18-final/final-package --offline`
  with PlatformIO 6.1.19, 29 byte-matched members. Configured the extracted
  client alone in strict Release with examples, built it, ran
  `ctest --test-dir build/p18-final/packed -C Release --output-on-failure --no-tests=error`
  (1/1) and ran the packed ROM example. Online SPDX/CLI validation was
  outside the offline scope. Repeat without `--offline` when authorized.
- PASS for `python -B scripts/check_doxygen.py` in a fresh copy. Doxygen
  1.13.2 verified 11 headers, 660 declarations, both links and nine
  negative fixtures.
- PASS for `python -B scripts/check_promptset.py` with and without
  `--next`, `python -B scripts/test_check_promptset.py`,
  `python -B scripts/check_repository.py`, `git diff --check` and
  `git diff --cached --check`.
- BLOCKED locally for the workflow sanitizer configuration. The MinGW
  compiler probe cannot link `libasan` or `libubsan`. Repeat the
  workflow configuration on a host with both runtimes. Remote native,
  native-debug, sanitizer, package and doxygen were NOT RUN under D052.
  Exact merge and release requirements remain in force.

## Review

Two concurrent, independent read-only reviewers checked the original
assignment and actual artifacts at the checkpoint and after fixes. Final
SHA-256 prefixes for Memory.cpp, Session.h, the scratchpad suite and
CMakeLists.txt were `080d198e`, `d44d2627`, `6bded66d` and
`f11530b7`. Both rebuilt in separate strict Release directories,
ran CTest (30/30) and ran the ROM example. The lead reread the prompt
and tested the resulting diff.

- Source review independently reproduced the Write and Read CRCs for all
  12 literal vectors with polynomial long division, plus the deliberately
  plausible short-frame CRC and the damaged-neighbor CRCs. The checkpoint
  lacked those last two discriminating fixtures. Added them and verified
  refusal before the invalid sequence could proceed. Independent tests
  also passed full 128-byte preflight, replacement preflight invalidation
  and rejection of an undersized input.
- Consumer review reproduced staging the first row before corroboration
  of a later row. Moved all preimages ahead of the first staging command
  and added a later-row conflict regression. The first repair let a
  prepared token cross reuse of the same session storage. The final
  session-owned preflight epoch rejects that token, as reproduced by
  the reviewer. Independent checks passed 112 transport configurations
  and 462 cancellation, generation or owner-assurance interruptions.
- Both reviewers confirmed the private include issue introduced by the
  disturbance probe. Registering the suite through `add_bus_test`
  fixed it. The host runner positive fixture now expects 30 suites and
  the missing-scratchpad-suite fixture still requires its specific error.
  No independent finding remains open.

## Next action

Stage 19 owns the integrated copy, completion, equal skip and readback
path. It must keep the original deadline and reservation, consume the
verified row before any intervening wire traffic, and recheck trigger
authority. Rerun staging, control and ordinary read suites at integration.
Stage 20 owns the D027 history record. No hardware, SDK target or external
interoperability evidence was obtained. The working diff is left for AgentCore.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"17": "6e43aa6e519732b8e63dc176dae67b2622f88866"},
  "reopened": "2026-12-27",
  "evidence": [
    {"reference": "42b3bab empty edit and out-of-bounds control history probes", "result": "FAIL"},
    {"reference": "Checkpoint later-row preimage and intermediate recycled-session regressions", "result": "FAIL"},
    {"reference": "Corrected all-row preflight, session epoch and both independent retests", "result": "PASS"},
    {"reference": "Strict Release and Debug host suites 30/30 each and ROM examples", "result": "PASS"},
    {"reference": "Offline pack 29 members, standalone client 1/1 and packed ROM example", "result": "PASS"},
    {"reference": "Doxygen and repository, promptset, host registration and whitespace checks", "result": "PASS"},
    {"reference": "MinGW sanitizer compiler probe missing libasan and libubsan", "result": "BLOCKED"},
    {"reference": "D052 remote jobs, online packer validation and physical and external evidence", "result": "NOT RUN"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
