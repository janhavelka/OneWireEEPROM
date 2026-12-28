# Prompt 63 — Map the portable contract to real 1-Wire masters

| Field | Value |
| --- | --- |
| Stage | 63 |
| Status | BLOCKED |
| Revision | 8671d9265dc3c4c1b187b86c1a2fd0b89552247d |
| Outputs | `master-mapping` |
| Checks | BLOCKED |

## Evidence

2026-12-28. Resumed [63](../prompts/63_master-mapping.md) at `8671d92`,
one commit ahead of the local tracking ref at `b3db81e`. Inspected the
checkpoint's nine changed paths and found no later, dirty or untracked
changes at entry. `--next` reported no candidate because 63 is blocked.
The sequence and reviewed stage 24 and 25 records confirm the current
assignment. Results below cover `8671d92` plus the working diff. No
alternative. AgentCore owns synchronization and Git writes.

- [6](prompt_6.md) supplies `Transport`, `Dispatch`, `Reply` and
  `estimate`. A comparison with its reviewed revision found no public
  descriptor or result changes. The later private changes in
  [Transport.h](../../include/OneWireEEPROM/Transport.h),
  [Transport.cpp](../../src/Transport.cpp) and [Bus.cpp](../../src/Bus.cpp)
  add live authorization, multiple copy budgets, per-call ticket checks
  and completion through cancellation. Checked these paths through
  `Session::openSession`, `TransportCall::poweredBit`, `finish` and the
  DS2431 and original DS24B33 callers.
- [13](prompt_13.md) supplies [master conformance](../master-conformance.md),
  [search replay](../../tests/test_search_conformance.cpp) and the bridge
  source comparisons. The slot/accelerator expectations were unchanged.
  [25](prompt_25.md) supplies `cross::Path`, `cross::cases` and streaming
  FakeBus events. Recomputed all 27 reviewed stage 25 blob digests as
  an aggregate at `b3db81e` and all 30 reviewed stage 24 blobs at
  `106a07b`, matching the reports' recorded aggregates. Stage 24's
  recorded review covers its full diff from `4945f2b` including
  `3c7efe30da2fec6914f6a11610dbd1c8423e74bb`. The current run reran
  both profiles, preserving the earlier scope and qualification gaps.
- [The matrix](../master-mapping.md#callback-matrix) covers GPIO, RMT,
  UART, DS2482-100, DS2482-800, DS2484 and DS2480B. Extracted all 38
  fields directly from `struct Transport` and compared them in order
  with the first-column field names. All 28 matrix rows have nine
  nonempty cells. The four extra rows cover passive estimation, result
  evidence, cancellation and teardown. Checked `TransportBounds`, `TransportPlan`,
  both clocks, `Transfer` and `CopyState` against the corresponding
  core paths and stage 13 cases.
- [Source and SDK evidence](../master-mapping.md#sdk-source-and-access-record)
  gives exact revisions and symbols for IDF 6.0.1, 6.1.1 and the IDF 5.5.5
  reference blobs, plus the installed Arduino 3.3.11 sources. Rechecked
  the three SDK SHAs and 13 cited locators per SDK against Git blobs and
  the Arduino version header and cited HAL paths. PyMuPDF 1.27.2.2
  reopened both original ADI PDFs, matched their SHA-256 values, revisions
  and page counts, and checked that the cited pages were readable.
  The checkpoint and stage 13 record inspection of AN187 v1.1. The
  resume check retained that evidence and reran the unchanged search
  replay. Edition and amendment updates remain unverified offline.
  Seven exact master source copies remain unavailable locally.
- [The native fixtures](../../tests/README.md#master-conformance) extend
  the registered suites. `candidateEdges` uses independent extrema for
  both original participant windows, including RMT read and command
  distinctions from `waveforms`, a nominal UART read sample with an
  uncertainty refusal, DS2482 presence and late sampling, DS2484 tolerance
  and DS2480B slot and recovery. `bridgeStateLoss` injects reset after
  channel selection and after an accepted read on both profiles using the
  stage 25 frame and stage 7 FakeBus. It checks physical count, rejected
  caller data, retained key and refusal of a sibling binding. Existing
  `waitBounds`, `queuedReads`, `returnedStorage`,
  `lostHost`, `handoff`, `rawPulse` and `search_conformance` cover
  deadline overruns, stop evidence, independent cutoff, power refusal and
  the three-slot versus software search differences.
- [The backend and observation handoff](../master-mapping.md#reruns-and-observation-handoff)
  assigns the case names to 31 and 32. Rechecked 56 against its exact
  36 or 37 standard-speed read row and the 55 worksheet. The read-only
  build, timing bounds, actual captures, source identity and private
  grants remain with the specified stages.

### Local verification

Windows x64, console Python 3.12.10, MinGW GCC 15.1.0, CMake and CTest
4.0.1. Verified the checkpoint's saved build and test summaries under
`build/p63-cxx17`, then rebuilt in `build/p63-resume` with MinGW
Makefiles and verified the generated `-std=c++17 -O3 -DNDEBUG` flags.

| Check | Result |
| --- | --- |
| Configure and build `build/p63-resume` | PASS. `cmake -S . -B build/p63-resume -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER=g++ -DCMAKE_CXX_STANDARD=17 -DCMAKE_CXX_STANDARD_REQUIRED=ON -DCMAKE_CXX_EXTENSIONS=OFF -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release` with the native [workflow flags](../../.github/workflows/ci.yml) and `cmake --build build/p63-resume --config Release --parallel 3`. |
| Focused Release CTest | PASS. 7/7 for `master_conformance`, `search_conformance`, `transport_contract`, `fake_bus`, `power_timer`, `copy_limits` and `cross_profile`. |
| `python -B scripts/run_host_tests.py build/p63-resume -C Release` | PASS. 37/37 in `build/p63-resume/native.log`. |
| `build/p63-resume/cross_profile.exe --full` and `rom_crc_example.exe` | PASS. 11,895 fault table cases plus suite controls and four `bridgeStateLoss` cases. Offline ROM example passed. |
| `python -B scripts/test_check_promptset.py` | PASS. 269 prompt cases plus repository, package and host registration checker regressions. |
| `python -B scripts/check_repository.py`, `python -B scripts/check_promptset.py`, `python -B scripts/check_promptset.py --next`, `git diff --check` and `git diff --cached --check` | PASS. Development CI deferral preserved. |
| Pinned master sources | BLOCKED. See the [source record](../master-mapping.md#sdk-source-and-access-record). |
| Backend links, physical evidence, remote CI | NOT RUN. Links and qualification belong to the owning stages. D052 leaves remote results unverified. Consumer archive and API documentation inputs match the reviewed base. |

## Review

Reread the prompt and working diff. Reviewed source/access and
callback/lifetime coverage separately. Compared each optional capability
with the matching descriptor flag and ordinary slot fallback. The
UART echo walkthrough found a valid presence pulse between the ideal
post-release sample centres, so reset needs an independent observation.
Checked invalidation after acceptance, fresh triplet completion,
partial counts, safe release, borrowed reservations and cancellation
using the actual core paths and reruns. D033, D051 and D035 refusals use
the current evidence and power fields. The mapping required no changes
to the public transport. The first sibling binding test failed during
descriptor admission because the fixture still used the default 5 µs
cap with a full line envelope. The corrected test uses the mixed-line
cap and checks successful passive estimation before requiring Busy.
The failed run is retained in `build/p63-resume/before-fixture-fix.log`.
The focused and full reruns passed. This software stage requires the
AgentCore fresh review, which is pending.

## Next action

Provide offline copies of ADI AN126, ADI UART, the pinned Espressif
component, DS2482-100 Rev 11, DS2482-800 Rev 6, DS2484 Rev 3 and
DS2480B April 2015. Verify the cited pages and line ranges directly,
resolve the conditional portions and rerun affected native fixtures.
Then obtain AgentCore fresh review. Stage 26 settlement stays gated
here. Backend-specific target and physical evidence remain open.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {
    "6": "526cc25ca2d3f7717a848d3baf7096d27de19a32",
    "13": "526cc25ca2d3f7717a848d3baf7096d27de19a32",
    "25": "933e46c59bccb6f5a1ff9dd2d24860282f028e36"
  },
  "reopened": null,
  "evidence": [
    {"reference": "docs/master-mapping.md, 38 descriptor fields in 28 matrix rows", "result": "PASS"},
    {"reference": "build/p63-resume/native.log and full.log, strict C++17 Release 37/37 and 11895 full sweep cases", "result": "PASS"},
    {"reference": "Repository, promptset and 269 metadata regression checks", "result": "PASS"},
    {"reference": "Seven unavailable offline master source copies listed in Next action", "result": "BLOCKED"},
    {"reference": "AgentCore fresh review and deferred remote CI", "result": "NOT RUN"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
