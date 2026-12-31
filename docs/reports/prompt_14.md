# Prompt 14 — Encode exact DS2431 and original DS24B33 profiles

| Field | Value |
| --- | --- |
| Stage | 14 |
| Status | COMPLETE |
| Revision | b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f |
| Outputs | `exact-profiles` |
| Checks | PASS |

## Evidence

### Reopened and restored on 2026-12-31

Rechecked planning after the bus audit. identity, controlsAndRows and pages
still distinguish ambiguous families, register limits, page exposure and
copy clocks. The unit and access cases reject mismatched grants and short
staging.

Previous checkpoint 526cc25ca2d3f7717a848d3baf7096d27de19a32 used 13 at
526cc25.

At b4bd0e9 the lead's strict Windows GCC 15.2 Release suite passed 49/49
including `profiles`, `units`, `memory_bounds`, `memory_access`,
`core_client`. See [shared verification](prompt_6.md#shared-verification)
for Debug and source equivalence.

### History at 2026-12-26 (526cc25)

Reopened 2026-12-26 during the review of stages 13 and 14 at 2c74a01.
Prior acceptance at 37d4639 is retained below.
The passive query omitted the primary region kind. Recheck power
limits and D027 preparation history against the shared result contract.
Revalidated at 526cc25 in the [integrated checks](#integrated-recheck).
Passed `profiles`, `units`, `memory_bounds`, `memory_access`.

### Integrated recheck

Rechecked stages 5–16 on a clean `git archive` of 526cc25 after
the 36df6c1, 0b135fe, c84198c and 526cc25 repairs. See the [bus audit](prompt_13.md#review)
and [profile review](#review). The original producer evidence below
is historical. No alternate inputs. Windows x64, GCC 15.1.0, CMake
4.0.1, Ninja 1.12.1 and Python 3.12.10 under `build/audit1314`.

- PASS for `cmake -G Ninja -S <source> -B <dir> -DCMAKE_BUILD_TYPE=<config> -DCMAKE_CXX_EXTENSIONS=OFF -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON`
  with [workflow flags](../../.github/workflows/ci.yml) in
  `CMAKE_CXX_FLAGS`, including Debug `-fanalyzer`.
  `cmake --build <dir> --parallel 3` and
  `python -B scripts/run_host_tests.py <dir> -C <config>` passed
  28/28 in Release and 28/28 in Debug. Both ROM examples passed.
- PASS for independent C++17 replays against the clean Release
  libraries. Checked 140,226 legal spans including empty requests,
  917,906 passive cost comparisons, 1,682,712 partition decisions and
  4860 raw or corroborated reads at the estimated limit. All 12,447,702
  simulated dispatches fit. Separate sweeps of 895,908 planning cases
  and 420,678 footprints agreed. These sweeps overlap.
- PASS for `python -B scripts/check_package.py <pack>` with
  PlatformIO 6.1.19. Independently matched all 29 members byte for
  byte with Git. Built `<pack>/client` alone in strict Release with
  examples on. `ctest --test-dir <client> -C Release --output-on-failure --no-tests=error`
  passed 1/1 and the packed ROM example passed. The packed status
  factory accepted static text, nullptr and zero and rejected 7
  in the message position with `g++ -std=c++17 -fsyntax-only`.
- PASS for `python -B scripts/check_doxygen.py` under Doxygen 1.13.2
  with 11 headers, 639 declarations, both links and nine negative
  fixtures. PASS for `python -B scripts/test_check_promptset.py`,
  including host registration, package, source and 269 prompt cases on
  the unchanged scripts and plan before the final two-file C++ fix.
  Repository, promptset, next-stage and working and staged whitespace
  checks passed.
- BLOCKED locally for the [sanitizer job](../../.github/workflows/ci.yml).
  MinGW could not link libasan or libubsan. Repeat on Linux with
  those runtimes. Remote CI NOT RUN under D052. No SDK, target,
  physical qualification or interoperability claims.

Reopened 2026-12-26 during the review of stages 11 and 12 at a201a2d.
Prior acceptance at 0a71cd1 is retained below.
Profile planning uses the revised copy bounds and worksheet.
Revalidated at 37d4639 in the [integrated checks](prompt_12.md#integrated-recheck).
Passed `profiles`, `units`, `memory_bounds`, `memory_access`.

Reopened 2026-12-26 during the review of stages 9 and 10 at 7935aca.
Prior acceptance at 1e25bf0 is retained below.
Profile and planning tests depend on the audited route and search costs.
Revalidated at 0a71cd1 in the [integrated checks](prompt_10.md#integrated-recheck).
Passed `profiles`, `units`, `memory_bounds`, `memory_access`.

Started on clean synchronized main at d8edb5b on 2026-12-26. Opened
[stage 13](prompt_13.md), its prompt, [master comparison](../master-conformance.md),
transport, search and conformance cases at ab4c3ab. Only checkpoint
documentation changed before this work. No alternative inputs.

Compared [stage 3](../first-profile-evidence.md), the [profile contract](../device-profile-contract.md)
and [collision list](../device-support.md) with ADI DS2431 Rev 16 and
DS24B33 Rev 6 [source:DS2431] [source:DS24B33]. Checkpoint 299c73f adds
[Profile.h](../../include/OneWireEEPROM/Profile.h) and
[Memory.h](../../include/OneWireEEPROM/Memory.h). No memory commands.

The first checkpoint covers resolveProfile, fitsProfile and scratchpadFrame
in [Profile.cpp](../../src/Profile.cpp). The frame check uses nextUnit and
checkRange in [Memory.cpp](../../src/Memory.cpp). The profiles and units
suites exercise 21,728 scratchpad candidates and 418,752 first slices.
The strict Release build ran all 20 suites and the example. Doxygen
1.13.2 checked nine headers. The isolated PlatformIO 6.1.19 client
passed. Prompt and repository checks passed. Remote CI deferred under D052.

### exact-profiles handoff

The [planning table](../device-profile-contract.md#passive-planning)
maps each property and command to its source. `resolveProfile` requires
a full consistent ROM and a nonzero owner provenance record. The
original DS2431 unknown-marking case has no programming requirement.
Both originals report unknown erased data. No chip I/O is advertised.

- [planMemory](../../src/Memory.cpp) owns the passive calculation for
  stages 16, 26, 27 and 30. Its `footprint` walks `nextUnit` without
  clipping neighbors. At byte 7 for two bytes, D yields rows 0 and 8
  with one byte in each. B yields page 0 with both bytes. A partition
  starting at 1 or ending mid-unit permits exact raw reads but cannot
  authorize the excluded neighbors.
- [memory_bounds](../../tests/test_memory_bounds.cpp) compares literal
  slot and accelerated costs. One D edit at 32 costs six acquisitions,
  one possible copy and 4053 ordinary slot-path callbacks. D027 at 32
  costs 18 acquisitions, four mandatory copies and 12834 callbacks.
  Activation separately exposes 0080h–0087h and the page permission.
  D036 budgets two calls, two results and the retained gap on the same
  page. Deny a gap one microsecond beyond the job horizon.
- [memory_access](../../tests/test_memory_access.cpp) performs real
  simulated inventory for both shared families. Refuse ambiguous data
  and control requests including 008Eh before any further callback.
  `checkGrant` compares the binding and both generations with the
  grant and the live owner before traffic and before each candidate
  trigger. `checkStorage` rejects overlap, short workspace, missing
  or misaligned records and wrapping sizes. `checkPreparation`
  requires ordered, confirmed FFh preparation with paired readbacks
  and unchanged content revision. A fresh activation check remains
  mandatory. The owner supplies accurate history and counters.

### Shared paths and limits

[Session::transport](../../src/Bus.cpp) validates the current Bus
epoch. [searchPlan](../../src/Search.cpp) supplies the search cost to
inventory, probes and planning. [estimateJob and checkOwner](../../src/Transport.cpp)
are shared with the single-slot transport. The original `estimate`
still prices at most one copy per call. The planner reserves multiple
intervals without changing dispatch. [AttemptKind::Preparation](../../include/OneWireEEPROM/Types.h)
extends [result accounting](../../src/Types.cpp) so ordinary edits
cannot serve as D027 evidence. No prior caller contract changed.
Retested `status_results`, `transport_contract`, `session_lifecycle`,
`search_conformance`, `target`, `selection`, `power` and the other original
suites. An acquired search releases once. A borrowed call retains the
reservation. The bit 2 interruption retains the same primary failure
through release. A rejected estimate acquires nothing.

Compared the 24Cxx Types.h at 104dd7e3 and MB85RC.h at af1aba71
with clean local tips d298f17 and 3c8cad6. Kept byte counts and
passive limits. No I²C address rules or FRAM assumptions. The TEDS
comparison used pinned b4ef8dcf only, excluding local modifications.
No consumer or SDK dependency was added.

### Integrated checks

Tested the diff over 299c73f and repeated the native builds, documentation,
package and repository checks in fresh directories at clean 1e25bf0.
Independently compared all 26 packed files byte for byte with that Git tree.
Used Windows x64, Python 3.12.10,
GCC 15.1.0, CMake 4.0.1 and Ninja 1.12.1. Kept local results under
`build/p14` until review. No target, bench or interoperability tests.

- PASS for `cmake -G Ninja -S . -B <dir>` with tests and examples on,
  C++17 without extensions, [workflow flags](../../.github/workflows/ci.yml)
  including no exceptions or RTTI and Debug `-fanalyzer`.
  `cmake --build <dir> --parallel 3` and
  `python -B scripts/run_host_tests.py <dir> -C <config>` passed
  22/22 in both configurations. Both ROM examples passed.
- PASS for `python -B scripts/check_package.py <dir>/package` and the
  isolated Release client using `ctest --test-dir <dir>/packed -C Release --output-on-failure --no-tests=error`.
  PlatformIO 6.1.19 checked all 26 members and bytes. Client 1/1 and packed
  example passed. PASS for `python -B scripts/check_doxygen.py` in a fresh
  input copy with nine headers, 560 declarations, both links and nine
  negative fixtures under Doxygen 1.13.2.
- PASS for `python -B scripts/check_promptset.py --next`,
  `python -B scripts/check_repository.py`, `git diff --check` and
  `git diff --cached --check`. On the integrated changes,
  `python -B scripts/test_check_promptset.py` passed the host registration,
  package, source and 269 prompt regression checks.
- BLOCKED locally for the workflow sanitizer configuration. MinGW
  lacks libasan and libubsan. Rerun the workflow commands on Linux
  with these runtimes. Remote CI NOT RUN under D052.

## Review

2026-12-31. Rechecked the full prompt against the revised inputs and the
cases above. The earlier evidence below remains specific to its original
revision.

### History at 2026-12-26 (526cc25)

### 2026-12-26 independent audit

The concurrent [bus reviewers](prompt_13.md#review) and an independent
geometry review compared the actual profile changes and clients at
2c74a01 with the [source tables](../first-profile-evidence.md) and the
[operation contract](../consumer-integration.md#bounded-operations).

- All three reproduced a D027 success with a failure index.
  `Transfer::status` and `ReadResult::recordChunk` now reject it.
  `checkPreparation` also rejects missing status text in transfer,
  cleanup or row evidence. A valid four-copy history still requires
  exactly 428 TX and 208 RX bytes.
- The source replay admitted 3000–3200 mV and 4250 mV against an
  independently bounded 3360–4200 mV circuit. `loaded` now requires
  overlap without rounding away a fractional gap. It enforces
  300000–2200000 mΩ for the ordinary pull-up even with a bypass.
  The 0b135fe recheck found a transient could count towards the
  guaranteed minimum. At c84198c the 4200 mV source with 10 mV
  overshoot rejects a 4201 mV minimum and still checks the peak
  against the participant ceiling.
  See [DS2431 Rev 16 pp. 2, 12](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=12)
  [source:DS2431] and [original DS24B33 Rev 6 pp. 2, 14](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=14)
  [source:DS24B33]. The owner still verifies the actual population.
- Appended `MemoryPlan::regionKind` to identify primary ranges and used
  it for grant and observation checks. The bounds suite and packed
  client cover ordinary and control regions, including refusal.
  Corrected the read support descriptions. No write operation was
  enabled. Ambiguity, provenance, authority, D026 staging, D027 scope,
  recovery, storage and boundary refusals still pass.

Reread the complete [stage prompt](../prompts/14_exact-profiles.md).
Independent silicon and consumer reviews examined 299c73f and the
integrated diff. Reproduced these issues in failing cases before fixes.

| Finding | Resolution and retest |
| --- | --- |
| Corroboration priced only the requested bytes | Share whole-unit traversal with edits. Check the partition and grant against the full read extent. Both crossing cases now reserve four acquisitions and reject short grants. |
| A closing search cannot open staging | Charge a fresh pass before every Write Scratchpad. Both transport paths include it, including every recovery attempt. |
| Generic success could accept implausible preparation totals | Require successful cleanup and exactly 428 TX and 208 RX in addition to four preparation attempts and FFh readbacks. Reject missing, short and excess evidence. |
| A copy count could be applied to the wrong unit | Check the ordinal against prior charges and verified skips without adding untrusted counts. Deny skips in preparation and recovery. Reject replay and preserve known risk on invalid job parameters. |

Both reviewers independently passed the revised paths. The source
review checked 420,678 geometry cases, 140,226 frame ranges, 139,584
edit spans, all four activation pages and 72 timing cases. The scope
review repeated the negative probes and checked the final skip-count
change. The review probes were disposable. No outstanding software
finding in this stage.

## Next action

Use the refreshed host handoff for stage 15. Hardware qualification remains
open.

### History at 2026-12-26 (526cc25)

Implementation synchronized with origin/main. [Stage 15](../prompts/15_driver-lifecycle.md)
owns live device binding. Stages 16–24 must use these plans and repeat
the refusals on actual operation routes. Retain the same deadline
and forward traversal through each physical attempt. Programming,
protection changes and interrupted-page recovery remain unavailable.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"13": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"},
  "reopened": null,
  "evidence": [
    {"reference": "b4bd0e9 strict Release host 49/49 including profiles, units, memory_bounds, memory_access, core_client", "result": "PASS"},
    {"reference": "Independent rechecks of power and ownership through 526cc25", "result": "PASS"},
    {"reference": "Missing region kind and malformed preparation accepted at 2c74a01", "result": "FAIL"},
    {"reference": "2026-12-26 integrated retest at 526cc25 including profiles units memory_bounds memory_access", "result": "PASS"},
    {"reference": "2026-12-26 integrated retest at 37d4639 including profiles units memory_bounds memory_access", "result": "PASS"},
    {"reference": "2026-12-26 integrated retest at 0a71cd1 including profiles units memory_bounds memory_access", "result": "PASS"},
    {"reference": "Stage 13 at ab4c3ab and geometry checkpoint 299c73f", "result": "PASS"},
    {"reference": "Initial corroboration, staging, preparation and trigger regressions", "result": "FAIL"},
    {"reference": "Independent source and scope reviews after repairs", "result": "PASS"},
    {"reference": "Strict Release, analysis Debug, package and API checks at 1e25bf0", "result": "PASS"},
    {"reference": "MinGW sanitizer configuration missing libasan and libubsan", "result": "BLOCKED"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
