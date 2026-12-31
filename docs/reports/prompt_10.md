# Prompt 10 — Enumerate multidrop ROMs with bounded search

| Field | Value |
| --- | --- |
| Stage | 10 |
| Status | COMPLETE |
| Revision | b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f |
| Outputs | `rom-search` |
| Checks | PASS |

## Evidence

### Reopened and restored on 2026-12-31

The reset and transfer handoff changed revision. enumeration, cursorScope,
topology and lowSamples cover discrepancy traversal, bounded continuation,
disappearing responders and all-zero rejection with no memory access.

Previous checkpoint 526cc25ca2d3f7717a848d3baf7096d27de19a32 used 9 at
526cc25.

At b4bd0e9 the lead's strict Windows GCC 15.2 Release suite passed 49/49
including `search`, `search_conformance`. See [shared
verification](prompt_6.md#shared-verification) for Debug and source
equivalence.

### History at 2026-12-26 (526cc25)

Reopened 2026-12-26 during the review of stages 13 and 14 at 2c74a01.
Prior acceptance at 37d4639 is retained below.
Search consumes the revised admission and cleanup logic.
Revalidated at 526cc25 in the [integrated checks](prompt_14.md#integrated-recheck).
Passed `search`, `search_conformance`.

Reopened 2026-12-26 during the review of stages 11 and 12 at a201a2d.
Prior acceptance at 0a71cd1 is retained below.
The fake now models memory traffic after the last Search ROM decision.
Revalidated at 37d4639 in the [integrated checks](prompt_12.md#integrated-recheck).
Passed `search`, `search_conformance`.

Reopened 2026-12-26 during the review of stages 9 and 10 at 7935aca.
Prior acceptance at ab4c3ab is retained below.
A resumed scan with all samples low could credit a phantom ROM.
Inconsistent cursor fields could also skip a pending branch.
Revalidated at 0a71cd1 in the [integrated checks](#integrated-recheck).
Passed `search`, `search_conformance`.

### Integrated recheck

The separate stage 16 changes landed at 7b7a050 and 7935aca.
Rechecked the scoped diff against 7935aca and repeated the affected
stage 9–16 checks on a clean export of 0a71cd1 on Windows. The stage 16
change to `requireSelection` is independent of the reviewed search edits.

- CMake 4.0.1, Ninja 1.12.1, GCC 15.1.0 and Python 3.12.10.
  Configured Release and Debug with tests and examples enabled,
  C++17 extensions off and the [workflow](../../.github/workflows/ci.yml)
  warnings as errors, no exceptions or RTTI. Added `-fanalyzer` for
  Debug. Ran `cmake --build <dir> --parallel 3`,
  `python -B scripts/run_host_tests.py <dir> -C <config>` and the ROM
  example. Both passed 28/28 and reported a valid family 02 CRC.
- `python -B scripts/check_package.py <fresh-dir>` with PlatformIO
  6.1.19 passed. Matched all 29 members byte for byte to Git at
  0a71cd1. Built the isolated Release client and example. CTest with
  `--output-on-failure --no-tests=error` passed 1/1 and the example
  passed. `python -B scripts/check_doxygen.py` with Doxygen 1.13.2
  passed 11 headers, 637 declarations, two links and nine negatives.
- Checkout verification passed `scripts/check_repository.py`,
  `scripts/check_promptset.py` with and without `--next`,
  `scripts/test_check_promptset.py` including Git, package, source and
  269 prompt cases, and staged and working Git whitespace checks.
- Local sanitizers BLOCKED by missing MinGW libasan and libubsan.
  Repeat the workflow sanitizer commands on Linux with both runtimes.
  Remote native, native-debug, sanitizer, package and doxygen jobs
  NOT RUN under D052. Host evidence only.

### Previous evidence

Reopened 2026-12-26 during [stage 13](prompt_13.md) at 577b30f.
Previous acceptance at 7b259db is retained below.
Inventory uses the shared callback checkpoints during every pass.
Revalidated on ab4c3ab in the [clean native and consumer runs](prompt_13.md#checks).
`search` and `search_conformance` passed. The two-pass trace, lost
responder and interrupted branch preserved the expected cursor rules.

Started on clean main at 69776ef on 2026-12-26, synchronized with
origin/main. Checked [stage 9](prompt_9.md) against 3c2147e. Only its
checkpoint documents changed. No alternative input.

Reviewed [AN187 v1.1](https://www.analog.com/en/resources/app-notes/1wire-search-algorithm.html)
[source:ADI-AN187], 16 May 2003 correction to F0h, Tables 1–3 and
First/Next. Checked Search ROM and Fig. 9a in the stage 3
[DS2431 Rev 16 pp. 13–14 and DS24B33 Rev 6 pp. 14, 16](../first-profile-evidence.md).
The [bridge contract](../prompts/ENGINEERING.md#master-conformance)
agrees with DS2482-100 Rev 11 pp. 8, 14 and 21 on the second sample,
the direction slot after 11 and completion polling.

The first checkpoint at 853e2ea adds [Bus::search and estimateSearch](../../include/OneWireEEPROM/Bus.h)
and [Session::searchPass](../../src/Search.cpp). Reused `resetLine`,
`transferBlock` and `TransportCall::triplet`. The [search vectors](../../tests/test_search.cpp)
cover the wire order, capacity, duplicate responders, CRC failures and
the 1 and 64 boundaries. [RomId.cpp](../../src/RomId.cpp) still uses
the existing [CRC](../../include/OneWireEEPROM/Crc.h) over seven bytes.
An all-zero path can pass that check and still fails discovery.

Initial local checks on Windows used GCC 15.1.0, CMake 4.0.1, Ninja
1.12.1 and Python 3.12.10. Strict Release and analysis Debug each
passed 11/11 and the example. PlatformIO 6.1.19 matched 22 members
and the packed client passed. Doxygen 1.13.2 checked seven public
headers and 350 declarations. Repository, promptset and 269 regression
cases passed. MinGW lacks libasan and libubsan. Remote CI deferred
under D052.

### Integrated rom-search handoff

The integration at 7b259db completes the stage 10 portions of R002, R008,
R009 and R012. See [ROM inventory](../architecture.md#rom-inventory).

- `searchPlan` bounds one page by caller capacity, command count and
  the stage 6 estimate. [Session](../../src/Session.h) opens once.
  `searchPass` sends only reset, F0h and bit choices. It uses
  [TransportCall::triplet](../../src/Transport.cpp) for the single
  decision on the pair, checked on the original
  [four pairs and both preferences](../../tests/test_transport.cpp).
  Software stops at 11. The bridge's third slot earns no progress.
- `SearchCursor` retains one path, its split positions and pending
  discrepancies. `checkCursor` and the session reject stale bindings,
  generations, speed, ECh and filters. Comparing the prefix through
  the pending branch catches vanished and unexpected forks. A change
  that preserves all observed pairs can go undetected.
- `RomObservation` keeps raw wire bytes and the `romIntegrity` result.
  `SearchResult` exposes page counts, transfer and cleanup status,
  `complete` across the traversal and explicit `canResume`.
  A rejected CRC persists across pages. Identical responders with
  different storage produce a single path. Under D029 an idle line,
  a missing participant and a valid ROM supply no erased-value,
  blank-state or initialization evidence.
- [FakeBus](../../tests/support/FakeBus.cpp) now models a stuck sample
  input, changed channel after dispatch, wrong DIR and backend storage
  failure. `searchLine` in [TestLine.h](../../tests/support/TestLine.h)
  accounts for eight synthetic positions. The `search` suite runs
  through [CMake](../../CMakeLists.txt) and the existing
  [host runner](../../scripts/run_host_tests.py). The manifest and
  independent archive list include src/Search.cpp. The
  [packed client](../../tests/package_client/main.cpp) calls both new APIs.

### Peer checks

The six [stage 10 rows](../peer-api.md#lifecycle-transport-and-identity)
retain their dispositions. Relevant source blobs at AT21CS11 7c94004,
MB85RC af1aba7 and 24Cxx 104dd7e match clean local 5ba8ab7, 3c8cad6
and d298f17. Checked AT21CS Transport.h ResetDiscoverFn, Config.h
expectedPart and AT21CS.cpp serial and CRC checks. The local CRC helper
always receives a real ROM. MB85RC DeviceIdRaw and variant selection
keep observation separate from configured identity. The 24Cxx CLI's
configured and observed summaries inform the distinct absence, partial
and fault cases. Host vectors passed. Targeting, profile admission
and configured comparisons remain with 11, 14–15 and 30/33.

### Local verification

Repeated verification at clean 7b259db under ignored
`build/p10/accepted` with the versions above, C++17,
`-DCMAKE_CXX_EXTENSIONS=OFF` and the [workflow](../../.github/workflows/ci.yml)
warning and runtime flags. Both host configurations disable exceptions
and RTTI.

- PASS for Ninja Release and Debug with tests and examples enabled
  and `-fanalyzer` on Debug. Ran `cmake --build <dir> --parallel 3`,
  `python -B scripts/run_host_tests.py <dir> -C <config>` and the
  ROM example. Each passed 11/11 and reported a valid family 02 CRC.
- PASS for `python -B scripts/check_package.py <fresh-dir>/package`.
  All 22 paths and bytes also matched the Git objects at 7b259db.
  Built the isolated client in Release
  with examples. CTest with `--output-on-failure --no-tests=error`
  passed 1/1 and the packed ROM example passed.
- PASS for `python -B scripts/check_doxygen.py` in a fresh input copy.
  Seven headers, 351 declarations, both links and nine negative cases.
  PASS for `python -B scripts/check_repository.py`,
  `python -B scripts/check_promptset.py --next`, working and staged
  Git whitespace checks and `python -B scripts/test_check_promptset.py`
  including host registration, package, source and 269 prompt cases.
- Local sanitizer configuration BLOCKED by missing MinGW libasan and
  libubsan. Repeat the workflow sanitizer commands on Linux with both
  runtimes. Remote native, native-debug, sanitizer, package and doxygen
  jobs NOT RUN under D052. Host evidence only.

## Review

2026-12-31. Rechecked the full prompt against the revised inputs and the
cases above. The earlier evidence below remains specific to its original
revision.

### History at 2026-12-26 (526cc25)

### Independent recheck on 2026-12-26

Compared the full [prompt](../prompts/10_rom-search.md), 69776ef through
1e92f89 and later integration through 52ece8d. Parallel reviewers
checked the primary sources, transport and search behavior. Rechecked
AN187 v1.1 Tables 1–3 [source:ADI-AN187] against the slot and triplet
decisions in [Search.cpp](../../src/Search.cpp) and Transport.cpp.

- With a fork at bit 1 and capacity one, forced both samples low after
  page one. Both paths resumed on fabricated data and counted
  `01 00 00 00 00 00 00 3D` on page 190 under one deadline.
  [lowSamples](../../tests/test_search.cpp) now verifies that page two
  stops with `LineFault`, one diagnostic, zero valid ROMs and no cursor
  advance or continuation. `checkSamples` also serves `checkTarget`.
- Moving the pending fork from bit 8 to bit 1 skipped a family. Clearing
  rejection after a bad CRC could falsely complete the scan. Both
  failed before repair. `lastZero` derives the pending ROM and family
  positions for traversal and `checkCursor`. `cursorScope` and
  `corruptFirst` verify rejection before traffic. Callers must still
  preserve the cursor unchanged.
- Fresh independent source and consumer reviewers checked the isolated
  repairs on 52ece8d (Search.cpp 1430a9b, test_search.cpp 3400535).
  Both passed 25/25 Release. The consumer ran 4,096 paged inventories
  across all block and triplet combinations and capacities 1–8.
  No remaining findings. A separate sweep on 0a71cd1 passed 128
  two-page cases covering each split position on both paths with
  one valid and one CRC-invalid ROM.

### Earlier review

Reread the [full prompt](../prompts/10_rom-search.md). Two independent
read-only reviewers checked 853e2ea and the additional fake and fault
tests concurrently. Rechecked the original callers through cleanup.

- Both reviews found a backend `BufferTooSmall` after a physical
  triplet could be mistaken for an ordinary page boundary. Reproduced
  the repeated pass on 853e2ea. Added `backendFull` and `canResume`.
  Only a successfully finished full page with a pending branch permits
  continuation. Preserved the original backend detail and phase.
- Protocol retest on Search.cpp blob 15f6342 matched an independent
  traversal and polynomial check over 12,260 runs, all split positions,
  39,880 observations and 256 pre-pair removals. Consumer retest on
  the packed code passed 512 backend capacity faults, 13,884 other
  second-pass injections, 16 topology changes, 24 closing faults and
  64 limit, deadline, wrap and pagination cases. Covered acquired and
  borrowed leases and all four block and triplet combinations.
- Self-review exposed a corrupted family byte becoming zero. Reproduced
  the lost CRC reason and premature stop in `zeroFamily` on both paths.
  Check CRC first. A CRC-valid zero family still stops as a line fault.
  Also bounded output storage in bytes and exercised borrowed pages
  across clock wrap with one deadline.
- Both independent retests passed on Search.cpp blob 0df1ffd and
  test_search.cpp blob 12d80a4. Protocol checks repeated the population
  runs and covered 2,040 corrupt family bytes, 2,048 CRC-valid zero
  families, 1,536 topology changes and 512 unchanged resumes. The
  packed consumer review reran 14,552 cases including nested calls,
  unsafe release and recovery, restored masters and borrowed pagination.
  No outstanding findings.

## Next action

Use the refreshed host handoff for stage 11. Hardware qualification remains
open.

### History at 2026-12-26 (526cc25)

Stage 47 owns Conditional Search and the DS28E04-100 exception.
The [audit](prompt_13.md) closes the host review only.

### Previous handoff at 7b259db

[Stage 11](../prompts/11_rom-selection.md) can extend `Session::searchPass`
to follow a supplied ROM with the same triplet decision and stop on
a forced mismatch. Keep targeted participation separate from the
inventory cursor and a fresh Match ROM. [Stage 47](../prompts/47_ds28e04-100.md)
owns the DS28E04-100 validation exception and Conditional Search.
No target build, physical qualification or interoperability result.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"9": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"},
  "reopened": null,
  "evidence": [
    {"reference": "b4bd0e9 strict Release host 49/49 including search, search_conformance", "result": "PASS"},
    {"reference": "2026-12-26 integrated retest at 526cc25 including search search_conformance", "result": "PASS"},
    {"reference": "2026-12-26 integrated retest at 37d4639 including search search_conformance", "result": "PASS"},
    {"reference": "Resumed low samples and damaged cursors before fixes", "result": "FAIL"},
    {"reference": "2026-12-26 integrated retest at 0a71cd1 including search search_conformance", "result": "PASS"},
    {"reference": "2026-12-26 stage 13 clean retest and independent checks at ab4c3ab", "result": "PASS"},
    {"reference": "Stage 9 implementation and tests at 3c2147e", "result": "PASS"},
    {"reference": "Initial strict Release, 11 host suites and ROM example", "result": "PASS"},
    {"reference": "PlatformIO, packed client and Doxygen", "result": "PASS"},
    {"reference": "Backend page ambiguity and corrupted family byte before fixes", "result": "FAIL"},
    {"reference": "Explicit continuation, raw CRC diagnostics and host regressions", "result": "PASS"},
    {"reference": "Independent retests and clean host and package checks at 7b259db", "result": "PASS"},
    {"reference": "MinGW sanitizer link requires libasan and libubsan", "result": "BLOCKED"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
