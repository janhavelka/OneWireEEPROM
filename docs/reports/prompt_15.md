# Prompt 15 — Bind synchronous device instances and track health

| Field | Value |
| --- | --- |
| Stage | 15 |
| Status | COMPLETE |
| Revision | b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f |
| Outputs | `driver-lifecycle` |
| Checks | PASS |

## Evidence

### Reopened and restored on 2026-12-31

The refreshed profiles and unlock behavior affect health. Session::track now
passes sourceLost() to recordHealth in src/Driver.cpp. A stale comparison
cannot reset failures. Threshold, claim replacement, borrowed recovery and
release failures still preserve owner boundaries.

Previous checkpoint 526cc25ca2d3f7717a848d3baf7096d27de19a32 used 14 at
526cc25.

At b4bd0e9 the lead's strict Windows GCC 15.2 Release suite passed 49/49
including `driver_health`, `driver_claims`, `driver_recovery`. See [shared
verification](prompt_6.md#shared-verification) for Debug and source
equivalence.

### History at 2026-12-26 (526cc25)

Reopened 2026-12-26 during the review of stages 13 and 14 at 2c74a01.
Prior acceptance at 37d4639 is retained below.
Recheck initialization and recovery under the revised session checks.
Revalidated at 526cc25 in the [integrated checks](prompt_14.md#integrated-recheck).
Passed `driver_claims`, `driver_health`, `driver_recovery`.

Reopened 2026-12-26 during the review of stages 11 and 12 at a201a2d.
Prior acceptance at 0a71cd1 is retained below.
Driver recovery uses the updated session and assist checks.
Revalidated at 37d4639 in the [integrated checks](prompt_12.md#integrated-recheck).
Passed `driver_claims`, `driver_health`, `driver_recovery`.

Reopened 2026-12-26 during the review of stages 9 and 10 at 7935aca.
Prior acceptance at be277f1 is retained below.
Driver health and recovery depend on targeted search and route admission.
Revalidated at 0a71cd1 in the [integrated checks](prompt_10.md#integrated-recheck).
Passed `driver_claims`, `driver_health`, `driver_recovery`.

Started on synchronized main at 63c0a8b. Inspected the [producer prompt](../prompts/14_exact-profiles.md),
[stage 14 report](prompt_14.md), Profile.cpp, Memory.cpp, test_profiles.cpp and
test_memory_access.cpp at 1e25bf0. Only closure documentation changed since
that revision. No alternative inputs.

### driver-lifecycle handoff

- [Config.h](../../include/OneWireEEPROM/Config.h) and
  [Driver.h](../../include/OneWireEEPROM/Driver.h) expose one stationary
  driver and value snapshots through the umbrella. [Driver.cpp](../../src/Driver.cpp)
  implements passive bind, end, estimateCheck and isCurrent, targeted
  initialize, begin, probe, recover and wire-silent access preflight.
  [Health rules](../architecture.md#driver-health) distinguish the claim,
  cached observation, initialization and transport counters.
- [driver_claims](../../tests/test_driver_claims.cpp) repeats stage 8
  conflicts with real drivers, including a full table, a cross-route
  move, stale teardown and a surviving peer. Both originals exercise
  availability and independent copies through disconnect, rebind and
  shutdown. The const native and [packaged clients](../../tests/package_client/main.cpp)
  require exactly `SettingsSnapshot (Driver::*)() const`.
- [driver_health](../../tests/test_driver_health.cpp) checks absent
  startup, a wrapping clock, saturating call counters, nested refusals,
  threshold edges, changed provenance, authority loss, unsafe master and
  stale generation. Failed probes leave cached health untouched. With
  unchanged generations, revoking authority blocks preflight without
  wire traffic. Recheck the target before readmission. A valid mismatch
  exercises accounting directly. No memory command is available yet.
- [driver_recovery](../../tests/test_driver_recovery.cpp) reconstructs
  the lease, one standard reset, F0h and 64 directions. Losing the target
  at bit two despite peer presence cannot restore Ready. A lost release
  and another failed release preserve the reservation with no reset or
  unlock. A subsequent recovery restores safe use. The original possible
  copy still costs one attempt and its full eight-byte extent is uncertain.
  Only the acquirer unlocks, including on the borrowed path.

### Shared implementation and peer comparison

[Session::claim, owns and release](../../src/Bus.cpp) still own the
slot transaction. [Bus.h](../../include/OneWireEEPROM/Bus.h) now defines
the receipt stored privately in Driver. [searchPlan and checkTarget](../../src/Search.cpp)
serve both Bus and Driver. Probe uses the standalone Bus check.
Initialization and recovery keep one Session through search, generation
checks and finish. `Session::track` uses the last bounded clock sample
and dispatch evidence in [Transport.cpp](../../src/Transport.cpp), then
calls `recordHealth` once. `begin` adds no accounting. An acquired
initialization takes 69 fake callbacks and recovery takes 70. A stale
borrowed generation takes none and leaves ownership intact.

[Memory.cpp](../../src/Memory.cpp) shares checkWindow, sameDeclaration
and sameSource with the driver. `checkAccess` also calls the existing
`checkGrant`. Configured assurance, current owner assurance and live
generations remain independent requirements. Reused the private
[Session.h](../../src/Session.h) guard. No earlier public contract,
backend capability or silicon limit changed.

Reviewed [the matrix](../peer-api.md), [architecture](../architecture.md)
and [source pins](../prompts/SOURCE_MAP.md) read-only. All sibling
worktrees were clean. Pins and local tips differed.

| Pinned source and local tip | Decision and check |
| --- | --- |
| AT21CS.h 7c940041, 5ba8ab7 | Adopt separate bind, initialize and begin. Use per-route ROMs and no address bits. Its passive getter is snapshot. Test claims, replacement and threshold accounting. |
| 24Cxx Types.h and EEPROM24Cxx.h 104dd7e3, d298f17 | Keep separate health and phase, saturated counts and value getSettings. Reject a zero threshold. Do not import aliases, I²C recovery or automatic detection. |
| MB85RC.h af1aba71, 3c8cad6 | Keep a passive copy without its output overload, wrapping totals or pointer state. Under D028 Offline blocks read and edit preflight, even with a responding peer. |
| TMP1x2.h 0d5b1ab0, 9cd8afe and TMP11x.h 922cc94d, 7dc4747 | Match the former's by-value getSettings. Omit getSettingsSnapshot and its noexcept variant under D032. |

Firmware schedules hot-plug checks. A connector hint alone triggers no
traffic. No sleep, wake, current-address or serial-identification command
was added. CLI and integration policy remain with stages 30 and 35.

### Integrated checks

Tested the stage 15 diff over 63c0a8b on Windows x64, Python 3.12.10,
GCC 15.1.0, CMake 4.0.1 and Ninja 1.12.1 under `build/p15`.
Repeated both native builds, the isolated client, documentation and
repository checks in fresh directories at clean synchronized be277f1.
Compared all 29 packed files byte for byte with that Git tree.
No SDK, hardware or independent interoperability evidence.

- PASS in Release and Debug with
  `cmake -G Ninja -S . -B <dir> -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=<config> -DCMAKE_CXX_EXTENSIONS=OFF`,
  [strict workflow flags](../../.github/workflows/ci.yml), no exceptions
  or RTTI and Debug `-fanalyzer`. Ran `cmake --build <dir> --parallel 3`,
  `python -B scripts/run_host_tests.py <dir> -C <config>` and the ROM
  example. Both configurations passed 25/25, including all 22 earlier suites.
- PASS with `python -B scripts/check_package.py <dir>/package` on
  PlatformIO 6.1.19. All 29 consumer files matched. Isolated Release client
  1/1 via `ctest --test-dir <dir>/packed -C Release --output-on-failure --no-tests=error`
  and packed example passed. PASS for `python -B scripts/check_doxygen.py`
  in a fresh input copy under Doxygen 1.13.2 with 11 headers, 614
  declarations, both links and nine negative fixtures.
- PASS for `python -B scripts/check_promptset.py --next`,
  `python -B scripts/check_repository.py`, `git diff --check` and
  `git diff --cached --check`. The updated
  `python -B scripts/test_check_promptset.py` passed registration
  including all three missing-suite negatives, export and source checks,
  and 269 prompt, evidence and resume cases.
- BLOCKED locally for ASan and UBSan. The MinGW link probe under
  `build/p15/sanitizer` lacks libasan and libubsan. No local WSL.
  Rerun the workflow sanitizer configuration on Linux with both runtimes.
  Remote CI NOT RUN under D052.

## Review

2026-12-31. Rechecked the full prompt against the revised inputs and the
cases above. The earlier evidence below remains specific to its original
revision.

### History at 2026-12-26 (526cc25)

Reread the [full prompt](../prompts/15_driver-lifecycle.md) against the
integrated diff over 63c0a8b. Two contributors owned separate claim and
recovery test files. Two fresh reviewers independently examined caller
health and authority, and active wire, power and lease paths.

| Reproduced issue | Fix and retest |
| --- | --- |
| BufferTooSmall from a dispatched triplet counted as a caller refusal | Track dispatch at the callback boundary. The failing second fault now reaches Offline. |
| A stale borrowed generation charged health despite zero dispatch | Use dispatch evidence instead of an opened session. Refuse zero connection and retain the prior cache on a rejected loan. |
| Changed same-ROM provenance inherited a previous observation | Clear generation and presence evidence on changed declarations. Preserve the fault streak and lockout. Repeating begin with an expired budget stays neutral. |
| A duplicate generation query overran a fully used estimate by one microsecond | Rely on finish's live checks under the lease. Verify query counts in ownerQueries. At one microsecond per owner query, measured simulated initialization at 3,450,000 of 3,450,000 µs and recovery at 3,500,000 of 3,500,000 µs. |
| Borrowed recovery could quarantine without an unlock result and retain Ready | Check borrowed unsafe state in Session::track. Cancellation, revocation and failure each leave Offline, one fault, no reset and no unlock. |
| Initial documentation inventory assigned Driver private members to Bus.h | Check the actual header and visibility. Rerun positive and negative fixtures. |

The caller review reran five strict suites and 286 additional simulated
fault and reconfiguration cases. The wire review reran nine strict suites
and 22,816 disposable cases across leases, slot and accelerated paths.
All 28 previously failing assertions in that matrix passed after repair.
Reproduced both time and quarantine failures separately and repeated the
same cases after fixes. No open software finding in this scope.

## Next action

Use the refreshed host handoff for stage 16. Hardware qualification remains
open.

### History at 2026-12-26 (526cc25)

[Stage 16](../prompts/16_ds2431-read.md) owns DS2431 ordinary reads.
Use checkAccess before opening, recheck the same source under the
reservation and bracket each acquisition with full-ROM evidence. Call
Session::track once after cleanup. Rerun the three driver suites,
including the unchanged-generation authority refusal. Leave programming,
target and hardware claims open.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"14": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"},
  "reopened": null,
  "evidence": [
    {"reference": "b4bd0e9 strict Release host 49/49 including driver_health, driver_claims, driver_recovery", "result": "PASS"},
    {"reference": "Pre-dispatch refusal on a quarantined loan charged again at 36df6c1", "result": "FAIL"},
    {"reference": "2026-12-26 integrated retest at 526cc25 including driver_claims driver_health driver_recovery", "result": "PASS"},
    {"reference": "2026-12-26 integrated retest at 37d4639 including driver_claims driver_health driver_recovery", "result": "PASS"},
    {"reference": "2026-12-26 integrated retest at 0a71cd1 including driver_claims driver_health driver_recovery", "result": "PASS"},
    {"reference": "Input verification at 63c0a8b", "result": "PASS"},
    {"reference": "Initial backend fault, stale evidence, deadline and quarantine regressions", "result": "FAIL"},
    {"reference": "Independent caller and active path retests after fixes", "result": "PASS"},
    {"reference": "Native, package, Git byte comparison, API and repository checks at be277f1", "result": "PASS"},
    {"reference": "Missing MinGW libasan and libubsan", "result": "BLOCKED"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
