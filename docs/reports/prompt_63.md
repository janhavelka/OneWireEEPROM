# Prompt 63 — Map the portable contract to real 1-Wire masters

| Field | Value |
| --- | --- |
| Stage | 63 |
| Status | BLOCKED |
| Revision | cf9f21f26416dbba8b85e41f7204fe740dc015fd |
| Outputs | `master-mapping` |
| Checks | BLOCKED |

## Evidence

### Independent verification of cf9f21f

2026-12-28. Reviewed `8671d92` and `cf9f21f` from `b3db81e`, all ten
changed paths and the working repairs below. No later changes, dirty
files or untracked work at entry. Found no unrelated or sensitive
additions. Local main was two commits ahead of origin/main. AgentCore
owns synchronization and Git writes. Stage 63 is the assigned software
stage with no alternative. The [progress row](../prompts/PROGRESS.md)
stays BLOCKED and `--next` reports no candidate. The eleven changed
paths from `b3db81e` outside this report, index and progress have SHA-256
`c02ed852725a7afe04807d0a7448cae536de617d44c2f20b7c3d70d534ba9e77`
using the [stage 24 method](prompt_24.md#local-verification).

- Rechecked [6](prompt_6.md) and [13](prompt_13.md) at `526cc25`.
  The descriptor, results, `Search.cpp`, search replay, transport tests
  and `MasterConformance.h` still match. Reviewed the subsequent private
  transport changes listed below. Recomputed both 30-path digests for
  [24](prompt_24.md) from `4945f2b` to `cc05b7c` and `106a07b`
  (both include the `3c7efe3` repair), and both 27-path digests for
  [25](prompt_25.md) at `933e46c` and `b3db81e`. All matched.
  The stage 25 path table is unchanged. The new fake fault is opt-in.
- PyMuPDF 1.27.2.2 matched both original digests and checked 27 and 24
  nonempty pages. Rechecked DS2431 Rev 16 and original DS24B33 Rev 6
  pp. 2–4 for standard reset, presence, slot, sampling and copy limits,
  DS28E04-100 Rev 12/11 p. 3 for the voltage-dependent reset, and
  archived AN187 v1.1 Tables 1–3 for search. Rechecked the exact IDF
  Git objects, 13 original locators per revision and the additional
  [wait sites and Arduino configuration](../master-mapping.md#sdk-source-and-access-record).
  Local SDK, component and document caches did not supply the seven
  listed primary inputs. No network lookup or live amendment check.
- [`check_master_mapping`](../../scripts/check_repository.py) regenerates
  38 descriptor fields and 68 fields across nine records. Checked all
  28 rows, their core line links and 31 distinct case or suite names.
  [Checker tests](../../scripts/test_check_promptset.py) remove a cell,
  duplicate a field and add unmapped reply and transfer fields.
  Rechecked the [backend handoff](../master-mapping.md#reruns-and-observation-handoff)
  against 36, 37, 55 and 56. No consumer, package client, Doxygen input,
  workflow or public API changed. Retain the earlier evidence for these scopes.

### Independent local checks

Windows x64, console Python 3.12.10, MinGW GCC 15.1.0, CMake and CTest
4.0.1. All paths below are under ignored `build/p63-audit`. Verified the
prior `p63-cxx17` and `p63-resume` summaries separately.

| Check on cf9f21f plus working changes | Result |
| --- | --- |
| Fresh configure and build | PASS. Repeated the command below with `build/p63-audit` and `-DCMAKE_CXX_FLAGS="-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -fno-exceptions -fno-rtti"`. Confirmed C++17, O3 and NDEBUG in `flags.make`. Built with `cmake --build build/p63-audit --config Release --parallel 3`. |
| Release CTest | PASS. The seven earlier focused suites passed at entry. After repairs 9/9 including `worksheet` and `timing` in `focus.log`. `python -B scripts/run_host_tests.py build/p63-audit -C Release` passed 37/37 in `native.log`. |
| `cross_profile.exe --full` and `rom_crc_example.exe` | PASS. 11,895 table cases plus controls and six bridge loss/recovery paths. See `full.log`. Offline example passed. |
| Independent `edges.cpp` linked to `libOneWireEEPROM.a` with the same Release flags and `-Iinclude -Itests/support` | PASS. For both originals swept samples 6000–15001 ns against four release maxima, three rises and three guards. The independent interval from release plus rise plus guard through 15000 minus guard matched all 132,666 admissions and 515,478 refusals in `edges.log`. |
| `python -B scripts/test_check_promptset.py` | PASS. 269 prompt cases plus repository, package and host registration checks in `metadata.log`. |
| `python -B scripts/check_repository.py`, `python -B scripts/check_promptset.py` with and without `--next`, working, staged and cumulative `git diff --check` | PASS. No later prompt selected. |
| Remote native, native-debug, sanitizer, package and doxygen | NOT RUN under D052. Merge and release gates unchanged. No target build, physical access, qualification or interoperability claim. |

### Earlier checkpoint evidence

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
The focused and full reruns passed.

### Independent review and repairs

2026-12-28. Reread [63](../prompts/63_master-mapping.md) and the integrated
change. Reviewed the sources and timing separately from the simulator,
ownership and consumer paths. This is the fresh AgentCore review of a
software stage. The following findings are resolved locally.

- [`candidateEdges`](../../tests/test_master_conformance.cpp) used
  [`accepts`](../../tests/support/LineTiming.h) directly. Only
  `deriveEnvelope` applied the early read guard. Reproduced acceptance
  of a 9851 ns low with a sample at 11400 ns, 1000 ns rise and 550 ns
  margin on both originals in `before.log`. Moved that check into
  `accepts` so both paths apply the same bound. The existing derived
  envelope still requires it for every participant. Added independent
  GPIO, UART, DS2484 and DS2480B endpoints and `sdkWaits` for repeated
  waits and overrun. Both focused suites passed in `repair.log` and
  `bounds.log`.
- `BridgeReset` after a successful select did not exercise a missing
  readback. [`FakeBus::transfer`](../../tests/support/FakeBus.cpp)
  now models `LostChannelReadback` before returning a verified channel.
  [`bridgeStateLoss`](../../tests/test_cross_profile.cpp) uses
  `cross::Path`, checks that timeout wins over invalidation and follows
  all three failures through sibling refusal, retained-key recovery,
  fresh readback, reset and unlock. The first test expected stale binding
  for the failed driver. `Session::track` marks it offline, so
  `Driver::checkBinding` correctly returns Protected. The second driver
  retains a stale generation. Both refuse without traffic.
- Compared slot and accelerated search, disputed release and stalled
  host traces against the stage 13 cases and stage 25 failures. No
  change to previously reviewed driver behavior. The missing master
  inputs prevent an affirmative source verdict. All candidate hardware
  modes remain unadmitted.

## Next action

Resume with offline copies of the [registered sources](../references/sources.json)
ADI AN126 (30 May 2002), ADI UART (10 September 2002), Espressif
`onewire_bus` 1.1.2 at `6b172553fdd4021ac79210fece111dc1b7e75b29`,
DS2482-100 Rev 11, DS2482-800 Rev 6, DS2484 Rev 3 and DS2480B
April 2015. Inspect the cited pages and lines, reconcile the conditional
values and commands, and repeat affected fixtures and review. Keep
stage 26 settlement gated. Target and physical evidence remain open
with their owning stages.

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
    {"reference": "docs/master-mapping.md, 38 descriptor fields in 28 rows and 68 related fields", "result": "PASS"},
    {"reference": "build/p63-audit/native.log and full.log, strict C++17 Release 37/37 and 11895 full sweep cases", "result": "PASS"},
    {"reference": "Local timing and bridge retests of cf9f21f plus repairs, build/p63-audit/edges.log and focus.log", "result": "PASS"},
    {"reference": "Repository, promptset and 269 metadata regression checks", "result": "PASS"},
    {"reference": "Seven unavailable offline master source copies listed in Next action", "result": "BLOCKED"},
    {"reference": "Remote CI under D052 and backend-specific target and physical checks", "result": "NOT RUN"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
