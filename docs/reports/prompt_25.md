# Prompt 25 — Exercise both profiles under bus and power faults

| Field | Value |
| --- | --- |
| Stage | 25 |
| Status | PARTIAL |
| Revision | b3e2045076e5afb6b441c8003c38282a97ea9fd2 |
| Outputs | `cross-profile-faults` |
| Checks | PASS |

## Evidence

2026-12-28. The assignment, sequence and `python -B scripts/check_promptset.py --next`
agreed on [stage 25](../prompts/25_cross-profile-faults.md). No alternative.
The [stage 24 report](prompt_24.md) records its original implementation
at `cc05b7c` and the independent review and fixes integrated in
`106a07b594b89328d08223db3a82881a0131f943`. Recomputed the six checkpoint
hashes and the 30-path digest at both commits. Both digests matched
the reported values. Inspected the shared writer, page recovery and
program tests, including the review repairs. Retain the earlier evidence
for unchanged scopes. Reran both profiles and the shared callers.

Resumed the 19-path checkpoint above on main, one commit ahead of the
local tracking ref. No later changes, untracked work or report at entry.
Reviewed the full change from `106a07b`. Results cover the checkpoint
plus the working changes. The 27 changed paths outside the report,
progress and index have SHA-256
`2377e743ae5daaaa22a4144c4d7676055a5fbcf6bf765981fe1adbebd60b2c11`
using the [stage 24 method](prompt_24.md#local-verification).
Checks above refer to available local checks. The independent review
and combined sanitizer execution remain open.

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

Reread the prompt and integrated diff in source and caller passes.
This is implementation self-review. The fresh AgentCore review is pending.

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
  Stage 25 remains the current candidate.

## Next action

AgentCore owns Git writes and the fresh review of the entire diff from
`106a07b`. Keep stage 25 partial through review. Repeat the sanitizer
job on a host with both GCC runtimes. Under D052 the remote native,
native-debug, sanitizer, package and doxygen jobs are unverified.
Keep exact merge and release requirements. Online CLI and SPDX checks,
SDK builds, physical qualification, independent interoperability and
Q018, Q022 and Q023 remain open. No hardware access or later stage work.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"24": "cc05b7c42bec02d122765456953b87a32fb63251"},
  "reopened": null,
  "evidence": [
    {"reference": "Reviewed stage 24 hashes and both 30-path digests, pinned DS2431 Rev 16 and DS24B33 Rev 6 vectors", "result": "PASS"},
    {"reference": "Interrupted Debug archive could not link, instrumented builds exposed signed ROM shifts", "result": "FAIL"},
    {"reference": "Fresh builds, Release 17 focused, Release and Debug 37 each, examples, both sweeps and Release mutation", "result": "PASS"},
    {"reference": "48 instrumented objects after unsigned shift corrections", "result": "PASS"},
    {"reference": "UBSan trap mode 37/37, example, reduced 2619 and expanded 11895", "result": "PASS"},
    {"reference": "Combined ASan and UBSan execution requires missing MinGW sanitizer runtimes", "result": "BLOCKED"},
    {"reference": "Offline archive 30 members, isolated client and packed example, API inventory and nine negatives", "result": "PASS"},
    {"reference": "269 prompt regressions, CTest registration, source, checkout, package, ledger and whitespace checks", "result": "PASS"},
    {"reference": "Fresh AgentCore review, D052 remote jobs, online CLI, SDK, physical and external evidence", "result": "NOT RUN"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
