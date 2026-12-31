# Prompt 11 — Select a specific ROM and reject stale bindings

| Field | Value |
| --- | --- |
| Stage | 11 |
| Status | COMPLETE |
| Revision | b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f |
| Outputs | `rom-selection` |
| Checks | PASS |

## Evidence

### Reopened and restored on 2026-12-31

Rechecked targeting against the refreshed search path. discrepancies and
missing compare directed search with inventory. failedMatch, duplicates and
staleContinuation keep partial selection, aliasing and stale resume from
authorizing memory traffic.

Previous checkpoint 526cc25ca2d3f7717a848d3baf7096d27de19a32 used 10 at
526cc25.

At b4bd0e9 the lead's strict Windows GCC 15.2 Release suite passed 49/49
including `target`, `selection`. See [shared
verification](prompt_6.md#shared-verification) for Debug and source
equivalence.

### History at 2026-12-26 (526cc25)

Reopened 2026-12-26 during the review of stages 13 and 14 at 2c74a01.
Prior acceptance at 37d4639 is retained below.
Target checks use the same session and first-error handling.
Revalidated at 526cc25 in the [integrated checks](prompt_14.md#integrated-recheck).
Passed `target`, `selection`, `fake_bus`.

Reopened 2026-12-26 during the review of stages 11 and 12 at a201a2d.
Prior acceptance at 0a71cd1 is retained below.
The fake could hide a missing Match ROM after a targeted search.
Revalidated at 37d4639 in the [integrated checks](prompt_12.md#integrated-recheck).
Passed `target`, `selection`, `fake_bus`.

Reopened 2026-12-26 during the review of stages 9 and 10 at 7935aca.
Prior acceptance at ab4c3ab is retained below.
Target participation shares the revised sample check with inventory.
Revalidated at 0a71cd1 in the [integrated checks](prompt_10.md#integrated-recheck).
Passed `target`, `selection`.

Reopened 2026-12-26 during [stage 13](prompt_13.md) at 577b30f.
Previous acceptance at d22c847 is retained below.
Target checks and selection use the same release path.
Revalidated on ab4c3ab in the [clean native and consumer runs](prompt_13.md#checks).
`target` and `selection` passed. Targeting kept the same interruption
cost and first error as inventory. Match and owner checks still apply.

Started on synchronized main at 1e92f89 on 2026-12-26. Inspected
[stage 10](prompt_10.md) at 7b259db and its search implementation,
callers and regression tests. Only checkpoint documents changed before
this stage. No alternative input.

Reviewed [RomId](../../include/OneWireEEPROM/RomId.h), the
[profile contract](../device-profile-contract.md#standard-rom-command-policy),
[consumer contract](../consumer-integration.md), [stage 3 traces and
document identities](../first-profile-evidence.md) and
[AN187 v1.1 VERIFY and Table 4](https://www.analog.com/en/resources/app-notes/1wire-search-algorithm.html)
[source:ADI-AN187]. Checked DS2431 Rev 16 pp. 13–16 [source:DS2431]
and original DS24B33 Rev 6 pp. 14–18 [source:DS24B33], including both
Fig. 9a–b flowcharts. Use standard F0h and full 55h. Reject 33h, CCh
and A5h for both. Read ROM requires controlled single drop. The RC flag
can change on competing selections.

### rom-selection handoff

The implementation at d22c847 covers the stage 11 portions of
R002, R008, R009 and R012. See [selection](../architecture.md#target-participation-and-selection).

- [Bus::checkTarget](../../include/OneWireEEPROM/Bus.h) uses one
  `estimateSearch` pass. [Session::checkTarget](../../src/Search.cpp)
  supplies its ROM to `searchPass` without using an inventory cursor.
  [TransportCall::searchBit](../../src/Transport.cpp) shares both triplet
  paths with inventory and `triplet`. On forced mismatch software stops
  before writing. A bridge may already have sent the third slot.
  [inventory and discrepancies](../../tests/test_target.cpp) compare
  enumeration and targeted branches, including CRC bit 64.
- [Session](../../src/Session.h) consumes in-session participation
  in `selectRom`, using [resetLine and transferBlock](../../src/Bus.cpp).
  Both F0h and 55h use `sendRomFrame` so a failed ROM write reports
  the Select phase while preserving the original backend detail.
  Every reset attempt invalidates the wire's selections. A successful
  Match alone yields no usable `Selection`. `transferSelected` requires
  current evidence and [OwnerState::exclusiveRom](../../include/OneWireEEPROM/Transport.h)
  through cleanup. `confirmTarget` ends a bracketed acquisition.
  `reselectRom` carries a live same-ROM observation only into the next
  reset and Match of a reserved sequence.
- [FakeBus](../../tests/support/FakeBus.cpp) filters Match bit by bit.
  [plausibleCollision](../../tests/test_fake_bus.cpp) produces a third
  CRC-valid ROM by wired AND. [selection](../../tests/test_selection.cpp)
  checks alternating same-family ROMs under a borrowed lease, partial
  frames, failed reset with two claims and an independent wire, stale
  Resume, blocked broadcasts, withdrawal, identical ROMs with distinct
  storage and idle-high data after removal. The host runner requires
  both new suites. The [packed client](../../tests/package_client/main.cpp)
  calls the probe. No change to the 22-file consumer export list.

### Peer comparison

All nine stage 11 [matrix](../peer-api.md) rows retain their adapt
disposition. Relevant sources and tests at the clean local revisions
match the pins. Read only, with no sibling builds or synchronization.

- AT21CS11 7c94004 to 5ba8ab7. `ResetDiscoverFn`,
  `Bus::_resetAndDiscover` and lifecycle, health_state and multi_device
  tests inform `sharedReset`. Keep AT21CS product ID and serial CRC
  distinctions when checking a full ROM. A family gives no exact part.
- 24Cxx 104dd7e to d298f17 and MB85RC af1aba7 to 3c8cad6.
  Adapt Config and Status counts, NACK distinctions and untracked
  probes to `failedMatch`, `missing` and `faults`. Dallas slots have no
  address ACK. MB85RC raw identity and decoding remain separate.
  The 24Cxx CLI `Platform::probeAddress` and detection tests inform
  explicit target checks without rebinding. Stages 15 and 30 own
  health and CLI integration.

### Checks

On the working diff, Ninja Release with GCC 15.1.0, CMake 4.0.1,
Python 3.12.10 and strict workflow flags passed 13/13 via
`python -B scripts/run_host_tests.py build/p11/first/release -C Release`
and the ROM example. Repeated verification on clean d22c847 in fresh
subdirectories of `build/p11/accepted`.

- PASS for CMake with Ninja 1.12.1, C++17 without extensions, tests
  and examples enabled and the [workflow](../../.github/workflows/ci.yml)
  warnings as errors, exceptions and RTTI disabled. Release and Debug
  with `-fanalyzer` on Debug each passed 13/13. Used
  `cmake --build <dir> --parallel 3`,
  `python -B scripts/run_host_tests.py <dir> -C <config>` and the
  ROM example. Both examples reported a valid family 02 CRC.
- PASS for `python -B scripts/check_package.py <dir>/package` with
  PlatformIO 6.1.19. Independently compared the 22 extracted paths
  and bytes against Git at d22c847. Built the isolated client in
  Release. CTest with `--output-on-failure --no-tests=error` passed
  1/1 and the packed ROM example passed.
- PASS for `python -B scripts/check_doxygen.py` in a fresh input
  copy. Doxygen 1.13.2 checked seven public headers, 353 declarations,
  both links and nine negative cases. PASS for
  `python -B scripts/check_repository.py`,
  `python -B scripts/check_promptset.py --next`, working and staged
  Git whitespace checks and `python -B scripts/test_check_promptset.py`
  including host registration, package, sources and 269 prompt cases.
- Local sanitizer configuration BLOCKED by missing MinGW libasan and
  libubsan. Repeat the workflow sanitizer commands on Linux with both
  runtimes. Remote native, native-debug, sanitizer, package and doxygen
  jobs NOT RUN under D052.

## Review

2026-12-31. Rechecked the full prompt against the revised inputs and the
cases above. The earlier evidence below remains specific to its original
revision.

### History at 2026-12-26 (526cc25)

### Independent recheck on 2026-12-26

Reread the [full prompt](../prompts/11_rom-selection.md) and reviewed
1e92f89 through c3253ea, including d22c847, against a201a2d and the
integrated changes at 37d4639. Checked Fig. 9a in DS2431 Rev 16 p. 14
[source:DS2431] and original DS24B33 Rev 6 p. 16 [source:DS24B33].

The selection review found a gap in the fake. A successful Search ROM
can leave a responder ready for a memory command. Feeding F0 00 00
directly after search read FF and counted no frame despite an attached
image. [Wire::slot](../../tests/support/FakeBus.cpp) now exposes that
traffic. [afterSearch](../../tests/test_fake_bus.cpp) observes one frame
and 5A. The driver still requires a separate reset and full Match ROM,
fresh target evidence and owner assurance. No production selection
change was needed.

Parallel source and consumer rechecks covered both search implementations,
block and slot traffic, alternating devices, reset failures, stale tokens,
duplicate ROMs and missing exclusivity. The independent enumeration
passed 1,024 inventories, 16,384 targeted searches and 4,096 each of
bracketed and denied reads. Consumer tests passed 384 selection cases.
The initial reviewers' 876 reselection and 1,590 authorization cases
also passed against 37d4639. See the [power review](prompt_12.md#review)
for the shared session changes.

### Earlier review

Reread the [full prompt](../prompts/11_rom-selection.md). Independent
protocol and consumer reviewers inspected the integrated code and tests
on 1e92f89. The original software and accelerated probes accepted all
00 pairs because the requested directions reproduced a valid CRC.
Reproduced both failures and rejected that inconclusive pass as a line
fault. Retested both paths. Corrected the borrowed fixture's start time
and command allowance for three passes. Reproduced the consumer review's
missing same-ROM continuation and assurance loss at unlock in
`reservedOperation` and `closingFaults`. Both passed after adding
guarded reselection and retaining the owner check through cleanup.

The protocol reviewer also found that failed F0h writes inherited
the transport's generic Stage phase. Reproduced on inventory and
target probes with slots and blocks in `commandFailure`. Shared the
ROM frame sender and reran the original inventory caller. No prior
traversal claims or tests changed. Independent retest of Search.cpp
78c146d and Session.h 1cf4489 passed 504 command faults with the
original counts, index, detail and cleanup.

Both independent reviewers retested the final implementation blobs
in d22c847, including Transport.cpp 2f43015, test_target.cpp 5fec1bc
and test_selection.cpp 77cddc4. No outstanding findings.

- Protocol review compared a separate polynomial and prefix model
  with 60,224 probes, 28,576 inventory paths and 28,576 bracketed
  transfers. Rechecked 21,256 reserved reselections, 12,448 faults
  during reselection and 21,160 closing faults.
- Consumer review tested the packed code through 421,212 injected
  failures across acquired and borrowed leases, block and slot
  limits and clock wrap. Covered 288 F0 phase checks, 288 reservation
  conflicts, reentry attempts across 18,800 callbacks and alternating
  guarded targets in successive sessions under 12 borrowed leases.

## Next action

Use the refreshed host handoff for stage 12. Hardware qualification remains
open.

### History at 2026-12-26 (526cc25)

Stages 14–16 must retain exact-profile and owner admission.
The [audit](prompt_13.md) closes the host review only.

### Previous handoff at d22c847

[Stage 12](../prompts/12_programming-power.md) owns the powered last
slot and cleanup in the reserved session. Retest selection invalidation
and owner changes around the hold. Stages 14–16 must admit the exact
profile, binding and operation, then bracket each acquisition. Stage 18
must preserve scratchpad sequencing through same-ROM reselection.
Search cannot detect every transient disconnect or prove physical
uniqueness. No chip I/O, embedded build, hardware qualification or
interoperability claim.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"10": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"},
  "reopened": null,
  "evidence": [
    {"reference": "b4bd0e9 strict Release host 49/49 including target, selection", "result": "PASS"},
    {"reference": "2026-12-26 integrated retest at 526cc25 including target selection fake_bus", "result": "PASS"},
    {"reference": "Unobserved memory traffic following Search ROM before fake correction", "result": "FAIL"},
    {"reference": "2026-12-26 integrated retest at 37d4639 including target selection fake_bus", "result": "PASS"},
    {"reference": "2026-12-26 integrated retest at 0a71cd1 including target selection", "result": "PASS"},
    {"reference": "2026-12-26 stage 13 clean retest and independent checks at ab4c3ab", "result": "PASS"},
    {"reference": "Stage 10 implementation and tests at 7b259db", "result": "PASS"},
    {"reference": "Low samples, reserved continuation and unlock withdrawal before fixes", "result": "FAIL"},
    {"reference": "Strict Release, 13 host suites and ROM example after fixes", "result": "PASS"},
    {"reference": "F0 command phase on Search.cpp 05a8097", "result": "FAIL"},
    {"reference": "Inventory and target phase regression on 78c146d", "result": "PASS"},
    {"reference": "Independent protocol and consumer retests on the d22c847 implementation", "result": "PASS"},
    {"reference": "Clean Release, analysis Debug, package and documentation at d22c847", "result": "PASS"},
    {"reference": "MinGW sanitizer link requires libasan and libubsan", "result": "BLOCKED"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
