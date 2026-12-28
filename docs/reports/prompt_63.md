# Prompt 63 — Map the portable contract to real 1-Wire masters

| Field | Value |
| --- | --- |
| Stage | 63 |
| Status | BLOCKED |
| Revision | b3db81e38470d67f23b2bb41fe069368ac8495b5 |
| Outputs | `master-mapping` |
| Checks | BLOCKED |

## Evidence

2026-12-28. The assignment and initial `--next` agreed on
[63](../prompts/63_master-mapping.md). At entry `main`, HEAD and the
local upstream tracking ref all named the clean base above. No alternative.
The results below cover the base plus the working diff. AgentCore owns
synchronization and Git writes.

- [6](prompt_6.md) supplies `Transport`, `Dispatch`, `Reply` and
  `estimate`. A comparison with its reviewed revision found no public
  descriptor or result changes. The later private changes in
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
  with the first-column field names. Every one of the 27 matrix rows
  has nine nonempty cells. The three extra rows cover result evidence,
  cancellation and teardown. Checked `TransportBounds`, `TransportPlan`,
  both clocks, `Transfer` and `CopyState` against the corresponding
  core paths and stage 13 cases.
- [Source and SDK evidence](../master-mapping.md#sdk-source-and-access-record)
  gives exact revisions and symbols for IDF 6.0.1, 6.1.1 and the IDF 5.5.5
  reference blobs, plus the installed Arduino 3.3.11 sources. PyMuPDF
  1.27.2.2 matched both original ADI PDF digests and checked their
  revision histories, electrical tables, timing diagrams and copy notes.
  The local AN187 copy contained the search and discrepancy tables.
  No live edition or amendment check. Seven direct master source
  rechecks are blocked. The mapping retains the stage 13 evidence and
  identifies every missing primary edition.
- [The native fixtures](../../tests/README.md#master-conformance) extend
  the registered suites. `candidateEdges` uses independent extrema for
  both original participant windows, including RMT read and command
  distinctions from `waveforms`, a nominal UART read sample with an
  uncertainty refusal, DS2482 late sampling, DS2484 tolerance and
  DS2480B slot and recovery. `bridgeStateLoss` injects reset after an
  accepted read using the stage 25 frame and stage 7 FakeBus, then checks
  physical count, rejected caller data, retained key and invalidated
  sibling state. Existing `waitBounds`, `queuedReads`, `returnedStorage`,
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
4.0.1. Ninja stalled during compiler detection. Used a fresh MinGW
Makefiles tree to complete verification.

| Check | Result |
| --- | --- |
| Configure and build `build/p63-cxx17` | PASS. `cmake -S . -B build/p63-cxx17 -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER=g++ -DCMAKE_CXX_STANDARD=17 -DCMAKE_CXX_EXTENSIONS=OFF -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release` with the native [workflow flags](../../.github/workflows/ci.yml) and `cmake --build build/p63-cxx17 --config Release --parallel 3`. |
| `python -B scripts/run_host_tests.py build/p63-cxx17 -C Release` | PASS. 37/37, logged in `build/p63-cxx17/native.log`. |
| `build/p63-cxx17/cross_profile.exe --full` and `rom_crc_example.exe` | PASS. 11,895 fault table cases, plus suite controls and the two `bridgeStateLoss` cases. Offline ROM example passed. |
| `python -B scripts/test_check_promptset.py` | PASS. 269 prompt cases plus repository, package and host registration checker regressions. |
| `python -B scripts/check_repository.py`, `python -B scripts/check_promptset.py`, `python -B scripts/check_promptset.py --next`, `git diff --check` and `git diff --cached --check` | PASS. Development CI deferral preserved. |
| Pinned master sources | BLOCKED. See the [source record](../master-mapping.md#sdk-source-and-access-record). |
| Backend links, physical evidence, remote CI | NOT RUN. Links and qualification belong to the owning stages. D052 leaves remote results unverified. Consumer archive and API documentation inputs are unchanged by this stage. |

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
to the public transport. No mandatory independent parallel audit
applies to this software stage. AgentCore fresh review is pending.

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
    {"reference": "docs/master-mapping.md, 38 descriptor fields in 27 matrix rows", "result": "PASS"},
    {"reference": "build/p63-cxx17/native.log, strict C++17 Release 37/37 and 11895 full sweep cases", "result": "PASS"},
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
