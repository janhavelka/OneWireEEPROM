# Prompt 25 — Exercise both profiles under bus and power faults

| Field | Value |
| --- | --- |
| Stage | 25 |
| Status | COMPLETE |
| Revision | b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f |
| Outputs | `cross-profile-faults` |
| Checks | PASS |

## Evidence

### Reopened and restored 2026-12-31

Stage 24 changed the simulated copy decision and shared health
accounting changed the fault results under review.
Rechecked the full prompt against the refreshed inputs. Prior checkpoint
`933e46c59bccb6f5a1ff9dd2d24860282f028e36` consumed 24 at cc05b7c.

Lead checks passed on b4bd0e9 (Windows GCC 15.2 strict Release, 49/49).
At 2f5a577, WSL GCC 13.3 Debug ASan and UBSan with
`-fno-sanitize-recover=all` passed 49/49 and `cross_profile --full`
(94,591 ordinary and 5,574 diagnostic cases, zero failures).
`scripts/check_doxygen.py` passed with 1.13.2, 15 headers, 837
declarations and negative controls. These results carry forward because
only Python bench tooling, its tests and guide and a CTest timeout
changed through b4bd0e9. All device results are simulated.

### Earlier evidence (2026-12-28, 933e46c)

2026-12-28. The assignment, sequence and `python -B scripts/check_promptset.py --next`
agreed on [stage 25](../prompts/25_cross-profile-faults.md). No alternative.
The [stage 24 report](prompt_24.md) records its original implementation
at `cc05b7c` and the independent review and fixes integrated in
`106a07b594b89328d08223db3a82881a0131f943`. Recomputed the six checkpoint
hashes and the 30-path digest at both commits. Both digests matched
the reported values. Inspected the shared writer, page recovery and
program tests, including the review repairs. Retain the earlier evidence
for unchanged scopes. Reran both profiles and the shared callers.

Implementation resumed the 19-path checkpoint `b3e2045` on main, one commit ahead of the
local tracking ref. No later changes, untracked work or report at entry.
Reviewed the full change from `106a07b`. Results cover the checkpoint
plus the working changes. The 27 changed paths outside the report,
progress and index have SHA-256
`2377e743ae5daaaa22a4144c4d7676055a5fbcf6bf765981fe1adbebd60b2c11`
using the [stage 24 method](prompt_24.md#local-verification).
The [independent review](#independent-review-of-933e46c) below covers
the resulting commit and the subsequent test repairs.

### Source and trace comparison

Verified the [stage 3 editions and SHA-256 values](../first-profile-evidence.md)
offline with PyMuPDF 1.27.2.2, including revision histories and 27 and
24 nonempty pages respectively. No live revision or errata check.

- [DS2431 19-4675 Rev 16, May 2021](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=8)
  [source:DS2431], pp. 2–4 notes 19–21, pp. 7–12 and 21–22.
  At 0027h the A2+ edit requires the 0020h row, eight data bytes,
  both staging CRCs and E/S 07h. Require the separate D027 four-row
  FFh history before authorizing a register-row change.
- [Original DS24B33 19-5759 Rev 6, September 2024](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=10)
  [source:DS24B33], pp. 2–4 notes 18–19, pp. 8–13 and 20–22.
  Apply D026 to the full 0020h–003Fh page. Check write CRC, E/S 1Fh,
  the echo without a trailing CRC and the master-sent authorization
  from pp. 10 and 22. Read Memory reloads staging. D036 narrows the
  interrupted-copy note on p. 10. The A variant is excluded.

Compared [verification levels](../verification.md), [owner admission](../consumer-integration.md#bounded-operations)
and [test provenance](../../tests/README.md#mixed-line-faults) with both
actual traces. The [literal vectors](../first-profile-evidence.md#ordinary-edit-at-0027)
give 49 49 and 6E 1E for the row and 9C 6F for the page. A changed
row uses six bracketed acquisitions including controls, a page four.
Both consume the completion byte before reset and verify all neighbors.
The simulator supplies observations only. A matching image cannot
establish what a real part retained through power loss.

### cross-profile-faults handoff

- [Profile.cpp](../../src/Profile.cpp) groups the [stage 14](prompt_14.md#exact-profiles-handoff)
  records by part. `compiledPart` and `resolveProfile` share addresses.
  `matchesSelection` checks ordered IDs and speed. [Memory.cpp](../../src/Memory.cpp)
  uses `supportsOperation` in `Driver::runRead`, `runWrite` and
  `recoverPage`. [The packed client](../../tests/package_client/main.cpp)
  checks the two parts, four stable IDs, default mode, every current
  operation, absent features, selection mismatches and copied records.
  Stage 26 should compare these queries against the linked routes.
- [CrossProfileCases.h](../../tests/support/CrossProfileCases.h) supplies
  `cross::Path`, `Case` and `cases`. [The native suite](../../tests/test_cross_profile.cpp)
  uses `Mixed`, `Capture::prefix` and `one` with the [stage 7](prompt_7.md#fixture-and-evidence)
  `FakeBus`. `Trace::observe` streams past the retained trace window.
  The table addresses each modifying callback from Acquire through
  Unlock on the accelerated raw read, corroborated read and one-byte
  edit paths. It also exercises Disarm after refusal and verifies the
  quarantine latch. Passive snapshots are outside dispatch order.
  Reuse this table for each reachable callback on each shortcut at
  27 and 28. No shortcut or optional profile is implemented here.
- [CMake](../../CMakeLists.txt), [the host runner](../../scripts/run_host_tests.py),
  its missing-suite regression and the checkout inventory register
  `cross_profile`. The [sanitizer job](../../.github/workflows/ci.yml)
  runs the same native tests and `cross_profile --full`. Updated the
  [reuse guide](../prompts/REUSE.md#tests-and-tools), API inventory,
  owner documentation and changelog. Consumer membership is unchanged.

## Review

### Independent review, 2026-12-31

Both D021 scopes examined fef1e23 through 39944ce and rechecked
2f5a577. Source and requirements accepted through b4bd0e9.
Implementation and consumer accepted at 2f5a577 for this scope.
The pending bench recheck does not affect this decision.

The source reviewer found the DS24B33 fake could hide an extra copy.
After 1e67389, Wire::slot in tests/support/FakeBus.cpp checks all
three live register bytes and bounds offsets with E[4:0]. Independent
retest counted two copies with renewed authorization and one after a
reload. ds24b33_program responder distinguishes stale and current E/S,
PF and page-end reloads. These are possible simulated copies. Production
still requires clean staging. The consumer reviewer passed native_faults
and both profiles subject to the full sanitizer run above.

tests/test_cross_profile.cpp rechecks one-byte row versus page exposure,
preimage and grant refusals, copy debits, two-attempt recovery and
cleanup via one, policies and reconcile. executor in both orders,
timing and bridgeConflict exercise window edges and isolation.
The registry and external client remain covered by core_client and
the separate sanitizer client runs (4/4 each).

### Earlier review (2026-12-28)

Implementation self-review covered the prompt and integrated diff in
source and caller passes.

- `one` checks TX and RX counts, accepted and verified bytes, actual
  frames, original detail, unit attempts, release, ownership and both
  images. Swept cancellation, wrap, malformed counts, disconnection
  and different valid serials within a family. Owner generation changes
  signal replacements. Invisible exchange remains outside the proof.
  Added failed and disputed disarm, cancellation at cutoff and a
  timestamp for simulated supply loss within the mandatory interval.
- `policies` denies ambiguous reads under D031, incomplete neighbor
  grants and implicit provisioning. [Protection continuity](../../tests/test_ds2431_protection.cpp)
  rejects a skipped preparation row and missing independent permission.
  Both [row](../../tests/test_ds2431_scratchpad.cpp) and
  [page](../../tests/test_ds24b33_scratchpad.cpp) lifetime tests invalidate
  staging after a targeted search.
- `crossingEdit` checks both full units before staging, including a
  one-byte storage deficit and a corrupt second read on unit two.
  Compare the first unit's verified credit against lost completion,
  timeout despite AAh, conflicting verification and a confirmed wrong
  neighbor on unit two. `reconcile` reads the other port, checks identity
  and corroborates the affected unit without changing the prior result.
  [secondPowerLoss](../../tests/test_ds24b33_recovery.cpp) preserves
  all three full-page exposures and charges, including the original
  uncertainty. No third recovery attempt after loss or restart.
- `executor` reverses port order. `timing` checks the [stage 6](prompt_6.md#delivered-paths)
  callback, hold and resource bounds at the window boundary and one
  microsecond on either side. The synthetic 50,000 µs Select wait
  consumes the full callback allowance. `Competition::run` rejects
  reentry and competing drivers during the hold. The peer reset fits
  inside that hold with disjoint upstream use. `bridgeConflict` checks
  contention and refuses old limits after configuration changes.
  At 2,500 µA available, 800 or 2,000 µA programming plus the remaining
  peer allowance passes. One extra µA fails before acquisition.
- Compared the [peer rows](../peer-api.md#source-key) read-only at A
  `7c94004`, E `104dd7e` and M `af1aba7`. Their checkouts had advanced
  and were clean. The scripted frames, static variants, failed-prefix
  reporting, no-replay cases and native sanitizers apply here with
  explicit 1-Wire effects. Optional builds and portable API settlement
  remain separate.

### Local verification

Windows x64, console Python 3.12.10, MinGW GCC 15.1.0, CMake and CTest
4.0.1. Logs in ignored `build/p25`. The interrupted `dbg` build left
an eight-byte simulator archive. Resuming it produced undefined
references. Configured fresh directories for the results below.

- PASS for focused Release CTest 17/17 and the full Release and
  Debug suites 37/37 each, both examples and both matrix sizes
  (2,619 and 11,895). Ran the following commands with `dir` under
  `build/p25`, `release` or `debug`, the matching configuration and
  the workflow CXX flags including Debug `-fanalyzer`.

~~~text
cmake -G "MinGW Makefiles" -S . -B <dir> -DCMAKE_CXX_COMPILER=g++ -DCMAKE_CXX_EXTENSIONS=OFF -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=<config> -DCMAKE_CXX_FLAGS="<flags>"
cmake --build <dir> --config <config> --parallel 3
ctest --test-dir build/p25/release -C Release -R "cross_profile|ds2431_|ds24b33_|memory_|fake_bus|transport_contract|driver_recovery|selection" --output-on-failure --no-tests=error
python -B scripts/run_host_tests.py <dir> -C <config>
<dir>/rom_crc_example.exe
<dir>/cross_profile.exe
<dir>/cross_profile.exe --full
~~~

- PASS for the Release negative control. Compiled the suite with
  `g++ -std=c++17 -O3 -DNDEBUG`, workflow warnings, the Release
  archives and a disposable header in `negative` changing 9Ch to 9Dh
  in the expected page CRC. The trace comparison rejected it, exit 1.
- BLOCKED for combined ASan and UBSan execution. The fresh `sanitizer`
  configuration with the workflow flags failed the link probe for
  missing libasan and libubsan. Compiled all 48 native translation
  units separately with `g++ -std=c++17 -g`, the sanitizer job flags
  including `-fno-sanitize-recover=all` and
  `-Iinclude -Isrc -Itests -Itests/support -c`. This exposed signed
  promotions in ROM shifts in the new paths, driver recovery and
  selection tests. Promoted the bytes to unsigned before shifting.
  PASS after repair. `nm -u` on the matrix object showed ASan and
  aborting UBSan instrumentation.
- PASS for the independent UBSan trap-mode build in `ubsan` using
  the Debug commands above with the Release warning flags plus
  `-fsanitize=undefined -fno-sanitize-recover=all -fsanitize-undefined-trap-on-error -fno-omit-frame-pointer`.
  Ran 37/37, the example and both sweeps. Trap mode does not cover
  ASan or UBSan checks that need runtime support.
- PASS for `python -B scripts/check_package.py build/p25/pack --offline`
  with PlatformIO 6.1.19. Built `build/p25/pack/client` in `build/p25/client`
  with the Release commands above, tests OFF and examples ON. PASS
  for `ctest --test-dir build/p25/client -C Release --output-on-failure --no-tests=error`
  (1/1) and `build/p25/client/OneWireEEPROM/rom_crc_example.exe`.
  Compared all 30 archived and extracted members and both client files
  byte for byte with this tree. `ar t` showed the same nine core objects
  in both Release archives. `nm -C --defined-only` on those archives
  and the packed client found the registry, read, write, activation
  and recovery entry points and no fake or test namespace symbols.
- PASS for `python -B build/p25/api/scripts/check_doxygen.py` in a
  fresh copy of the 30 consumer files, Doxyfile and five checker
  scripts. Verified all 36 inputs against this tree. Doxygen 1.13.2
  checked 11 headers, 746 declarations, three links and nine negatives.
- PASS for `python -B scripts/test_check_promptset.py` (269 cases plus
  CTest registration, checkout, package, production and source guards),
  `python -B scripts/check_repository.py` and
  `python -B scripts/check_promptset.py` with and without `--next`.
  The checkout has no registered local reference files. The two
  manufacturer digests above were checked separately. Checked whitespace
  with `git diff --check`, `git diff --cached --check`,
  `git diff --check 106a07b` and a separate check of this new report.
  At that checkpoint stage 25 remained the current candidate.

### Independent review of 933e46c

2026-12-28. Reviewed the software stage assigned by AgentCore. The
sequence, prerequisite report, handoff and initial `--next` agreed.
Checked all 30 paths from `106a07b`, including both commits. At entry
`main` was two commits ahead of the local tracking ref. HEAD matched
the checkpoint and the tree was clean. Found no unrelated edits or sensitive
additions. The reviewed 27-path digest after the changes to
[the suite](../../tests/test_cross_profile.cpp) and
[test notes](../../tests/README.md#mixed-line-faults) is
`a423b492fd28264f367558f8c9ddd844ec47aa93684d35266596f1fec6d9311d`
using the method above.

Recomputed all six stage 24 checkpoint hashes, both 30-path digests
and the incoming stage 25 digest. All matched. Traced the shared
writer from `Driver::runWrite` through `Session::writeRange`,
`stageAndCopy`, verification and cleanup. Checked the stage 24
reservation and readback repairs, stage 6 timing, stage 7 fixture and
stage 14 profile records against their current callers. The registry
and driver entries use the same static variants and operation checks.
Compared D026, D027 and D031 with the cited source notes and actual
row, page and protection traces. Matched both edition and digest
records to the unchanged stage 3 evidence. Independently recomputed
the three inverted CRC-16 vectors for 0027h. Retained the earlier PDF
checks. No new PDF or online revision verification in this review.

**Findings and repairs**

- The original expanded sweep passed. Adding a check that a peer job
  and the active master's upstream use fit the callback reproduced four
  failures in Release (`build/p25-review/before.log`). The test owner
  admitted five 50,000 µs callbacks based on observed runtime alone.
  `Competition::run` now reserves the active transfer's 4 µs, leaving
  49,996 µs for other work while retaining the entire power allowance.
  The slow peer gets zero traffic. `Mixed::reconfigure` rebinds the
  idle port with two-byte blocks and a 7,500 µs recovery bound.
  Both port orders show the actual reset inside the hold and separate
  upstream transfers. Scheduling stays in the test owner.
- `one` now checks the simulated disconnect or different serial as
  well as the generation signal, failed unit and backend detail.
  `crossingEdit` combines a timeout after AAh with a separate unlock
  failure. The first unit stays verified, the second uncertain, with
  primary detail −7, cleanup detail −17 and a quarantined master.
- `reconcile` now challenges both interrupted power and lost completion
  on both parts. A different same-family serial stops the fresh search
  at bit 55 before memory traffic. A corrupt neighbor in the second
  full reread yields zero valid prefix. The matching pair, conflict and
  replacement all preserve the original debit with no replay.

**Retest.** Reread the complete prompt and checked the integrated
changes. Used the local commands and versions above under ignored
`build/p25-review` with `release`, `debug`, `ubsan`, `pack`, `client`
and `api` directories.

- PASS for focused Release 17/17 and final Release, Debug with GCC
  analysis and UBSan trap mode 37/37 each. Each ran the ROM example
  and both sweeps (2,619 and 11,895 matrix cases plus the scenarios).
  Fixed a signed trace index flagged by the strict build. Reran the
  Release CRC mutation and confirmed it failed at the trace comparison.
- PASS for the [stage 24 independent sweeps](prompt_24.md#independent-review-of-cc05b7c)
  rebuilt against these Release archives with the producer's commands.
  Covered 23,808 spans, 7,608 callback faults, 1,024 completion and image
  cases, 5,072 recovery faults and 128 byte changes.
- The combined sanitizer link probe in `san` again lacked libasan
  and libubsan. Compiled all 48 native units and the package client
  with both sanitizers and abort on error. Checked the matrix object
  with `nm -u`. Combined execution remains unverified under D052.
- PASS for both the earlier and fresh archive, client and documentation
  input comparisons. Fresh offline pack 30/30, isolated client 1/1,
  packed example, both archive symbol checks and Doxygen inventory
  with nine negatives passed. No consumer file changed in review.
- PASS for 269 prompt regressions and host registration, checkout,
  package and source guards. Rechecked the completed ledger with
  and without `--next`, repository links and working, staged and
  cumulative whitespace from `106a07b`. Only stage 25 changed status.

## Next action

Carry the corrected fake and fault table into the master mapping, API and external client checks.
Remote jobs remain deferred under D052. Target qualification, physical
evidence and interoperability remain separate.

### Earlier handoff (2026-12-28)

AgentCore owns Git writes and synchronization of the reviewed diff.
Keep the registry and packed client for 26 and the case table for
27 and 28. Repeat the sanitizer job on a host with both GCC runtimes
when CI resumes. Under D052 the remote native,
native-debug, sanitizer, package and doxygen jobs are unverified.
Keep exact merge and release requirements. Online CLI and SPDX checks,
SDK builds, physical qualification, independent interoperability and
Q018, Q022 and Q023 remain open. No hardware access or later stage work.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"24": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"},
  "reopened": null,
  "evidence": [
    {"reference": "DS24B33 copy undercount in simulated current-register and reload cases at 39944ce", "result": "FAIL"},
    {"reference": "2f5a577 independent follow-ups and lead checks, responder and cross_profile --full under ASan plus UBSan, 94591 ordinary and 5574 diagnostic cases, zero failures", "result": "PASS"},
    {"reference": "b4bd0e9 source confirmation and Windows strict Release 49/49", "result": "PASS"},
    {"reference": "Reviewed stage 24 hashes and both 30-path digests, pinned DS2431 Rev 16 and DS24B33 Rev 6 vectors", "result": "PASS"},
    {"reference": "Interrupted Debug archive could not link, instrumented builds exposed signed ROM shifts", "result": "FAIL"},
    {"reference": "Fresh builds, Release 17 focused, Release and Debug 37 each, examples, both sweeps and Release mutation", "result": "PASS"},
    {"reference": "48 instrumented objects after unsigned shift corrections", "result": "PASS"},
    {"reference": "UBSan trap mode 37/37, example, reduced 2619 and expanded 11895", "result": "PASS"},
    {"reference": "Combined ASan and UBSan execution requires missing MinGW sanitizer runtimes", "result": "BLOCKED"},
    {"reference": "Offline archive 30 members, isolated client and packed example, API inventory and nine negatives", "result": "PASS"},
    {"reference": "269 prompt regressions, CTest registration, source, checkout, package, ledger and whitespace checks", "result": "PASS"},
    {"reference": "Independent review reproduced four peer admissions exceeding the enclosing callback allowance", "result": "FAIL"},
    {"reference": "Repaired peer admission, distinct cleanup details, replacement and reread cases, full Release, Debug and UBSan trap retests", "result": "PASS"},
    {"reference": "Reviewed stage 24 sweeps, Release CRC mutation, 49 instrumented objects, offline client and API checks", "result": "PASS"},
    {"reference": "Independent rerun of 269 prompt regressions, host and package guards, repository, completed ledger and whitespace", "result": "PASS"},
    {"reference": "D052 remote jobs, online CLI, SDK, physical and external evidence", "result": "NOT RUN"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
