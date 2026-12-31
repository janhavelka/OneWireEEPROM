# Prompt 7 — Build a deterministic native bus simulator

| Field | Value |
| --- | --- |
| Stage | 7 |
| Status | COMPLETE |
| Revision | b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f |
| Outputs | `fake-bus` |
| Checks | PASS |

## Evidence

### Reopened and restored on 2026-12-31

The descriptor guard and changed responders required both fake clients
again. In tests/support/FakeBus.cpp, Wire retains partial scratchpad state
and models possible repeated copies. The standalone client and mutations
still detect traffic and release errors. Bridge faults and shortedHold
exercise exclusion and independent timing.

Previous checkpoint 526cc25ca2d3f7717a848d3baf7096d27de19a32 used 6 at
526cc25.

At b4bd0e9 the lead's strict Windows GCC 15.2 Release suite passed 49/49
including `fake_bus`, `fake_client`. See [shared
verification](prompt_6.md#shared-verification) for Debug and source
equivalence.

### History at 2026-12-26 (526cc25)

Reopened 2026-12-26 during the review of stages 13 and 14 at 2c74a01.
Prior acceptance at 37d4639 is retained below.
Replay explicit unlock errors independently of owner state.
Revalidated at 526cc25 in the [integrated checks](prompt_14.md#integrated-recheck).
Passed `fake_bus`, `fake_client`.

Reopened 2026-12-26 during the review of stages 11 and 12 at a201a2d.
Prior acceptance at ab4c3ab is retained below.
The fake missed memory frames after Search ROM and could arm without
a lifetime. Its final slot confused the effective low with time to release.
Revalidated at 37d4639 in the [integrated checks](prompt_12.md#integrated-recheck).
Passed `fake_bus`, `fake_client`.

Reopened 2026-12-26 during [stage 13](prompt_13.md) at 577b30f.
Previous acceptance at 9833fb7 is retained below.
The simulator supplies the shared assist snapshots to stage 6.
Revalidated on ab4c3ab in the [clean native and consumer runs](prompt_13.md#checks).
`fake_bus` and `fake_client` passed with the repaired checkpoints.
The scripted search and power tests agreed without simulator replies.

### 2026-12-26 · Acceptance over 9833fb7

Clean main, two commits ahead of local origin/main. Inspected both
commits since `c4678cd` and found no later, unrelated or untracked work.
Recomputed the input and checkpoint fingerprints below. Both matched.
The tested working changes cover tests/support/FakeBus.cpp,
tests/test_fake_bus.cpp and tests/README.md. The same 12 paths since
`c4678cd` now have combined SHA-256
`8b8117351c65817d0cdaa75e7c703b0ba9f2f85c09002c9cf05c03cb737c2306`.

Repeated the Windows checks below under `build/p7-audit-lead` with
the same versions and flags. No public, package or CI inputs changed
since the checkpoint.

- PASS for strict C++17 Release and Debug with analysis, five suites
  each, both examples, standalone client and core archive inventory.
  Used MinGW Makefiles and Python 3.11.5 for the host runner after a
  reviewer hit a Ninja configuration stall and a temporary directory
  access error. Verified the earlier native and packed CTest logs.
- Matched the earlier PlatformIO CLI archive to all 18 current inputs
  with `verify_archive`, including both fingerprints, and compared the
  client sources. Rebuilt the isolated client from the rechecked archive
  under `packed`. PASS 1/1 and family 02. Retained the original CLI pass.
- Verified the earlier Doxygen inputs and XML. Repeated
  `python -B scripts/check_doxygen.py` on a fresh copy. The initial copy
  lacked test_check_promptset.py. Including all checker scripts gave
  PASS for six headers, 259 declarations, both links and nine negatives.
- PASS for `python -B scripts/test_check_promptset.py` with Python 3.11.5.
  Host execution, checkout, package, production and source checks and
  269 prompt cases passed. Repeated the repository, promptset, next
  candidate and three whitespace commands below with no errors.
- Local sanitizer runtimes remain unavailable. Remote native,
  native-debug, sanitizer, package and doxygen remain NOT RUN and
  unverified under D052. Merge and release gates are unchanged.

Automatic approval rejected removal of the three ignored
`build/p7-audit-*` directories. They remain outside Git and the archive.

### 2026-12-26 · Inputs and checkpoint

The initial work started on clean main at `c4678cd`. No alternative input.
Rechecked [stage 6](prompt_6.md) from `93f1d90` through its final
integrated changes. Recomputed its 21-file digest at `c4678cd` and matched
`756ed775b0729401662df9e9285164317bbfc894d690e656b6c1fd19aff15d5f`.
Reviewed Transport.h, Transport.cpp and test_transport.cpp including
`Reply::index`, software slot budgeting and `poweredBit` timing.
These three files remain unchanged. The shared build and test inventories
extend the original suites. The stage 6 evidence stands.

Resumed the PARTIAL report on `999dd26`, one commit ahead of local
origin/main. Reviewed all 15 checkpoint paths. No later changes or
untracked work. The initial report recorded no stage 7 test results.
Tested the working changes to FakeBus.h, FakeBus.cpp, test_fake_bus.cpp
and tests/README.md over that checkpoint. The full 12 paths since
`c4678cd`, excluding this report, index and progress, have SHA-256
`2f2e3046fce75e62d07985471259ea6ae1f66cc41dd90ba77baf80508760d6ce`
by the [stage 3 procedure](prompt_3.md#review).

### Fixture and evidence

- [FakeBus.h](../../tests/support/FakeBus.h) and
  [FakeBus.cpp](../../tests/support/FakeBus.cpp) implement the borrowed
  descriptor through `FakeBus::port`. Each `Wire::slot` combines independent
  responder outputs. `FakeBus::invoke` records each dispatch, including
  faults, unit, mode, occupancy, actual transfer and reported result.
  Owner changes are observed through `Transport::owner`. Both lines share
  one master. Separate masters can share `Time` and `Upstream`.
- [test_fake_bus.cpp](../../tests/test_fake_bus.cpp) exercises
  `TransportCall` and direct callbacks. `responders`, `readCollision`
  and `wireOrder` cover duplicate ROMs, simultaneous lows, removal and
  literal least-significant-bit-first streams. `mutations` checks
  `Trace::compare` and `Trace::bit` for Match, Bit, MissingRelease,
  Truncated, ExtraCall and Gap under NDEBUG.
- `bridgeFaults`, `transferFaults` and `resetScopes` check selector
  readback, register freshness before busy clears, stuck busy, counts,
  owner faults and line versus master invalidation. `exclusion` rejects
  host-only power and armed reset. A sibling stays blocked at the final
  edge while another master finishes at edge + 7. The external cutoff
  expires at edge + 10,005 with caller time stopped. `refusedSlot` and
  `holds` distinguish unsent from possible attempts, lost confirmation,
  retained ownership and recovery.
- [fake_client.cpp](../../tests/fake_client.cpp) reads the published
  ROM on channel 1. CMake registers both clients only with tests enabled.
  The checkout checker, host runner and regression fixtures require them.
  `ar t` showed only Crc, RomId, Types and Transport in the core.

Checked the [fault matrix and vectors](../../tests/README.md), original
[CRC test](../../tests/test_crc_rom.cpp), [CMake targets](../../CMakeLists.txt)
and [chip test plan](../verification.md#chip-test-plan). Compared presence
and transport failure coverage with AT21CS11 test/COVERAGE_MATRIX.md at
`7c94004`, unchanged at clean local `5ba8ab7`. Checked the manufacturer
sources linked in the test notes against the [register](../references/sources.json).
AN27 Table 1 supplies the ROM, AN187 v1.1 Tables 1–2 the search responses,
DS2431 Rev 16 p. 13 the ROM commands and DS2482-800 Rev 6 pp. 6–10 and
12–15 the selector, reset and triplet behavior. The [power row](../first-profile-evidence.md#final-slot-and-power)
uses synthetic timing. No memory arrays, physical timing or actual I²C
framing are modeled. Checked editions and pages online. A fresh PDF
hash comparison was unavailable because local DNS failed and the
download retry was denied. The DS2431 register digest remains the
prior evidence. DS2482-800 is a URL-only reference.

### Windows checks

GCC 15.1.0, GNU Make 4.4.1, CMake/CTest 4.0.1. Python 3.12.10 for the
repository and queue, 3.11.5 in a venv for temporary directory users.
Outputs under `build/p7-final`. Used the [workflow](../../.github/workflows/ci.yml)
warning flags including no exceptions or RTTI and Debug `-fanalyzer`.

- PASS for both modes with the [stage 6 commands](prompt_6.md#local-checks)
  using `build/p7-final/MODE`, MinGW Makefiles, extensions off,
  `-DCMAKE_CXX_STANDARD=17 -DCMAKE_CXX_STANDARD_REQUIRED=ON`.
  `python -B scripts/run_host_tests.py build/p7-final/MODE -C MODE`
  checked CTest execution of crc_and_rom, status_results, transport_contract,
  fake_bus and fake_client, 5/5 in each. Both ROM examples returned 02.
  The independent build below also passed with the Release warning flags.

~~~sh
g++ -std=c++17 -DNDEBUG -O2 $FLAGS -Iinclude -Itests/support tests/fake_client.cpp tests/support/FakeBus.cpp build/p7-final/Release/libOneWireEEPROM.a -o build/p7-final/standalone.exe
./build/p7-final/standalone.exe
~~~

- PASS `python -B scripts/check_package.py build/p7-final/package`
  with installed PlatformIO 6.1.19 on PYTHONPATH and fresh local
  PLATFORMIO_CORE_DIR. Full CLI, 18 matching members. Members SHA-256
  `395c1068d22947c5f6344eb9ceb99f43a8f374df5d083f1be0328ffc0b8fd416`,
  contents `e18b8655b15e0a1ae53731f12d141eb1e94ae44b38cf839f8daee7f455d97454`.
  Used the [isolated procedure](../prompts/VERIFICATION.md#plan-documentation-and-package-inventory)
  from package/client into client with the same strict Release settings
  and examples enabled. CTest packed_client 1/1 and packed ROM example 02.
- PASS `python -B scripts/check_doxygen.py` with Doxygen 1.13.2 on
  a fresh byte-checked docs copy of the consumer inputs, Doxyfile and
  scripts. Six headers, 259 declarations, both links and nine negative
  cases. Rechecked the archive bytes, fingerprints and documentation
  inputs against the final tree after repairs.
- PASS `python -B scripts/test_check_promptset.py` with Python 3.11.5.
  Host control and ten negative cases, checkout, package, production,
  source checks and 269 prompt regressions. One initial Git object
  lookup failed transiently. Verified the parent with `git cat-file`
  and repeated the full suite. Windows denied Python 3.12 access to
  its temporary host directory. The 3.11 run used unchanged tests.
- PASS `python scripts/check_repository.py`, `python scripts/check_promptset.py`,
  `python scripts/check_promptset.py --next`, `git diff --check`,
  `git diff --cached --check` and `git diff --check c4678cd`.
- Local sanitizer configuration BLOCKED. MinGW lacks libasan and
  libubsan. Repeat the workflow sanitizer Debug build on Linux with
  both runtimes. Remote native, native-debug, sanitizer, package and
  doxygen jobs NOT RUN and unverified under D052. Merge and release
  requirements remain in effect.

Automatic approval failed for local cleanup. Ignored build/p7-final,
build-p7-consumer, build-p7-bridge and the Python 3.12 temporary fixture
remain outside the package and Git.

## Review

2026-12-31. Rechecked the full prompt against the revised inputs and the
cases above. The earlier evidence below remains specific to its original
revision.

### History at 2026-12-26 (526cc25)

### 2026-12-26 · Recheck of 9833fb7

Reopened stage 7 after reproducing two independent Release findings.
The fixture accepted mismatched callback phases and credited a full
hold with a shorted wire. No started consumer depends on this stage.
Reread the prompt and integrated changes. Two concurrent reviewers
checked the full stage independently and retested the repairs.

- Consumer review covered registration, clients, responders, traces
  and callback evidence. Reset in Select changed wire state. Arm and
  Final in Read triggered power. `phaseFor` and `FakeBus::execute` now
  check the [phase table](../architecture.md#proposed-transport-boundary)
  before traffic. `wrongPhase` failed before repair and passes now.
  The independent Release probe passed 18 valid calls and 162 mismatches
  across 17 callback types.
- Bridge review checked the cited manufacturer pages, triplets, reset,
  shared resources and power. Complete credited 10,005 ticks and allowed
  unlock after a short. The first repair missed a transient short seen
  during a wrong-phase Complete. Reproduced both failures. The reserved
  owner now latches uncertainty before phase and budget checks.
  `FakeBus::transfer` withholds hold credit and refuses recovery while
  shorted. `shortedHold` and the independent channel 1 wrap probe passed.
  The timer drains through cutoff. Only callback observations are modeled.
- Reproduced an existing [transport](../../src/Transport.cpp) limitation
  for lifecycle integration. Configure at Final 3 plus LostRelease at
  Complete 4 retains the original reservation. With the same key,
  `TransportCall::open` rejects the old configuration as StaleBinding
  and the new one as Busy without recovery traffic. Both channels stay
  blocked. Stage 7 preserves those identity checks. Stage 8 should
  distinguish this case from recovery with unchanged ownership before
  relying on automatic reuse.

### 2026-12-26 · Earlier review of 999dd26 and repairs

Reread the [full prompt](../prompts/7_fake-bus.md) and reviewed the
integrated diff. Two independent concurrent read-only reviewers checked
`999dd26` against `c4678cd` and retested the four changed paths.

- Both reproduced successful callbacks exceeding `Dispatch::limitUs`.
  Unlock took 1 tick with a zero cap, Disarm 2 with 1 and Complete
  10,007 with 10,006. `FakeBus::execute` now enforces the cap, including
  remaining hold time, even when mandatory cleanup ignores expired
  `remainingUs`. A refusal preserves the lease and running timer.
- The bridge reviewer also found that a wrapped 64-bit cutoff could
  appear to expire immediately. `FakeBus::powered` measures unsigned
  elapsed time from the final edge. Reproduced both findings in Release
  before repair. `cleanupBounds` passes the short and exact limits with
  zero job budget across wrap.
- Independent Release retests passed. Bridge review covered 16 triplet,
  160 cutoff, 6 collision and 80 power-fault cases. Consumer review
  covered both clients, 8,832 block, 24 owner-change, 198 timing and
  8 collision cases. No material findings remain.
- Rebuilt the earlier disposable probes. An old adjacent copy of
  FakeBus.h caused a layout mismatch in the conflict probe after the
  event fields changed. Discarded that result. Rebuilding the probe
  source against the current header and library passed all 256 duplicate
  and conflict cases. Also passed 9 split budgets, 8 triplets, 8 stale
  results, 60 power combinations and both 64-bit search paths.

## Next action

Use the refreshed host handoff for stage 8. Hardware qualification remains
open.

### History at 2026-12-26 (526cc25)

Stage 25 extends the simulator with cross-profile fault cases.
The [audit](prompt_13.md) closes the host review only.

### Previous handoff at 9833fb7

[Stage 8](../prompts/8_session-lifecycle.md) integrates caller-owned
sessions. Reuse `FakeBus::port` and rerun all five suites. Stages 9–12
own slot, search and power integration. Later exact profiles extend the
responders. Stage 29 packages test support separately. Evidence is
host-only. No target, bench or interoperability claim. AgentCore owns
all Git writes and synchronization.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"6": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"},
  "reopened": null,
  "evidence": [
    {"reference": "b4bd0e9 strict Release host 49/49 including fake_bus, fake_client", "result": "PASS"},
    {"reference": "2026-12-26 integrated retest at 526cc25 including fake_bus fake_client", "result": "PASS"},
    {"reference": "Post-search frames, armed lifetime and final low trace before repair", "result": "FAIL"},
    {"reference": "2026-12-26 integrated retest at 37d4639 including fake_bus fake_client", "result": "PASS"},
    {"reference": "2026-12-26 stage 13 clean retest and independent checks at ab4c3ab", "result": "PASS"},
    {"reference": "Phase mismatch and shorted hold probes at 9833fb7", "result": "FAIL"},
    {"reference": "wrongPhase, shortedHold and independent Release retests on the repaired diff", "result": "PASS"},
    {"reference": "Stage 6 final digest and descriptor inputs", "result": "PASS"},
    {"reference": "Cleanup cap and cutoff wrap probes at 999dd26", "result": "FAIL"},
    {"reference": "cleanupBounds, readCollision and both independent retests", "result": "PASS"},
    {"reference": "Strict Release and analysis Debug five suites each, standalone client and ROM examples", "result": "PASS"},
    {"reference": "PlatformIO CLI, packed_client and Doxygen inventory and regressions", "result": "PASS"},
    {"reference": "Host registration, 269 prompt cases, repository and whitespace checks", "result": "PASS"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
