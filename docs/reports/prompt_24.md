# Prompt 24 — Program and verify original DS24B33 pages

| Field | Value |
| --- | --- |
| Stage | 24 |
| Status | COMPLETE |
| Revision | b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f |
| Outputs | `ds24b33-program` |
| Checks | PASS |

## Evidence

### Reopened and restored on 2026-12-31

The fake could hide a repeated copy. responder and dispatch now expose
possible extra attempts. unlockHealth checks stale evidence.
completionEvidence, freshSecondCopy and secondPowerLoss preserve the
completion gate, independent recovery authority and two-attempt ceiling.

Previous checkpoint cc05b7c42bec02d122765456953b87a32fb63251 used 23 at
d689829.

At b4bd0e9 the lead's strict Windows GCC 15.2 Release suite passed 49/49
including `ds24b33_program`, `ds24b33_recovery`. See [shared
verification](prompt_6.md#shared-verification) for Debug and source
equivalence.

### History at 2026-12-27 (cc05b7c)

2026-12-27. The assignment, sequence and initial `--next` agreed on
[stage 24](../prompts/24_ds24b33-program.md). Implementation started
from `4945f2bdb301612418faaa48d21954743237b0f0`. After the interrupted
`80e2c17` checkpoint, `3c7efe30da2fec6914f6a11610dbd1c8423e74bb`
restored the program and recovery test sources, forward declarations
and 36-test runner control. The implementation checks below cover that
repair plus the changes recorded in `cc05b7c`.
No alternative input. The [independent review](#independent-review-of-cc05b7c)
covers the checkpoint and the final working changes.

Recomputed the five [stage 23](prompt_23.md) hashes at `d689829` and
the six reviewed hashes at `4945f2b`, including the omitted-byte fix.
All matched, as did the four repaired [stage 22](prompt_22.md) hashes
at `3085b32`. Checked [stage 12](prompt_12.md) against current
`finishPoweredSlot`, `poweredBit` and the power tests. Later changes
add multi-unit budgets, live conditions and cancellation handling.
Traced the [stage 19](prompt_19.md) writer through DS2431 provisioning,
the [stage 21 audit](prompt_21.md) and shared staging. Retain the prior
reviews for unchanged scopes. Reran both profiles and the shared callers.

### Source review

Offline PyMuPDF 1.27.2.2 verified all 24 pages and the [stage 3](../first-profile-evidence.md)
digest of [ADI 19-5759 Rev 6, September 2024](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=10)
[source:DS24B33]. The revision history on p. 24 distinguishes the A
variant. For the original, pp. 2–4 and notes 18–19 require the 2.8 V
floor at up to 2 mA for 5 ms from the last E/S trailing rise. The
simulated continuous supply includes peer load, rise and safe return.
Keep switched zero-offset copies withheld under D051 and Q023.

Checked pp. 9–13, Fig. 7b, the write CRC and p. 22 traces against
[D026 and D036](../device-profile-contract.md#first-two-profiles).
Follow p. 10 and the p. 22 example for master transmission of TA1,
TA2 and E/S despite Fig. 7b's Rx label. The [ADI migration note](https://www.analog.com/en/resources/design-notes/transitioning-from-the-ds2433-to-the-ds24b33-4kb-1wirereg-eeprom.html)
[source:ADI-B33-MIGRATION] matches the stage 22 archived HTML digest
from 2026-01-24. Programming Current and Good Practice support the
loaded floor and whole-page preservation. The two-attempt ceiling
and refusal on lost alternation are narrower project rules. No live
errata lookup or new electrical qualification.

### ds24b33-program handoff

- [Driver.h](../../include/OneWireEEPROM/Driver.h) and
  [Memory.cpp](../../src/Memory.cpp) add four-argument `Driver::write`
  for original DS24B33. [Profile.cpp](../../src/Profile.cpp) enables
  that exact record. `runWrite` and `Session::writeRange` preflight all
  exposed pages and retain paired preimages. `readPreimage` checks
  any expected whole unit before `writeUnit` merges or skips it.
  The existing five-argument call still requires DS2431 history.
- [Session.h](../../src/Session.h) and `stageAndCopy` replace the old
  row-only copy helper. Each `stageUnit` overload supplies its own
  verified authorization. After reselection, send 55h, TA and the
  returned E/S once via the shared powered tail. `recordAttempt` keeps
  the exposure even on lost status. Require safe release and AAh before
  reset, then `verifyUnit` with two fresh full images. F0 retires staging.
  `summarizeWrite` separates verified caller bytes, skips and physical
  charges, including on failure after an equal page.
- [Memory.h](../../include/OneWireEEPROM/Memory.h) adds
  `InterruptedPage`, `RecoveryPermit`, `PageRecovery` and
  `MemoryPlan::recoveryBytes`. [Driver::recoverPage](../../src/Memory.cpp)
  admits two calls under one borrowed lease and deadline. Each call
  can stage the immutable intended page and charge one copy. Only a
  first confirmed paired mismatch surviving `finishPage` exposes the
  32 bytes for a possible second call. The owner persists outcomes and
  reservations outside the call and maintains the durable high-water
  count and live continuity counter. No automatic replay, repair of
  the original result or protection against a dishonest owner record.
- [FakeBus.cpp](../../tests/support/FakeBus.cpp) models Copy, spent or
  reloaded staging, repeated completion and injected stored bytes.
  [Test provenance](../../tests/README.md#original-ds24b33-writes)
  covers the shared fixture and literal expectations. CMake, the
  host runner and checkout inventory register both suites. Updated
  the [reuse guide](../prompts/REUSE.md#memory-and-profiles), capability
  docs, [owner instructions](../../README.md#writing-original-ds24b33-pages),
  API inventory, package client and changelog. The handoff objective
  and 30-member consumer inventory are unchanged.

## Review

2026-12-31. Rechecked the full prompt against the revised inputs and the
cases above. The earlier evidence below remains specific to its original
revision.

### History at 2026-12-27 (cc05b7c)

The implementation self-review covered the complete prompt and integrated
changes in separate source and caller passes.

- [ds24b33_program](../../tests/test_ds24b33_program.cpp) checks
  ambiguous variants and unsupported controls without memory traffic,
  neighbor grants, stale expected images, unchanged and mixed pages,
  literal partial, aligned, crossing and 512-byte copies. The same
  34h 12h edit at offset 7 costs one page versus two DS2431 rows.
  Checked acquired and borrowed leases through E/S 1Fh, arm expiry,
  lost replies, cancellation, generation changes, failed release and
  second-page loss. Verified exact completion slots, 55h rejection,
  unread verification pairs, later matching reads, count and status
  conflicts, adjacent corruption and all-FF target loss.
- [ds24b33_recovery](../../tests/test_ds24b33_recovery.cpp) starts
  with an interrupted simulated copy. Checked equal data, missing
  authority, budget, backup, acknowledgements and continuity, fresh
  staging after mismatch, lost completion with both images queued,
  changed bytes, interrupted recovery, exhausted restarts and no
  nested or third attempt.
- Reproduced acceptance after live interruption evidence changed or
  the first mismatch record disappeared. `checkInterrupted` now
  compares the stationary record with the captured history and
  `firstMismatch` checks the prior slot. The constructor requires an
  lvalue. Included the owner counter in the storage bound. Retested
  refusals with zero additional traffic and the reservation retained.
- The new A5h omission cases failed on both profiles. An untouched
  first read byte could equal its fixed initializer. `readEvidence`
  now primes the first destination against a supplied reference and
  the second against the first. Both cases pass. The backend must
  still provide fresh complete frames. This guard cannot detect all
  repeated corruption or invisible replacements.
- Corrected two simulator expectations during fault testing. Zero
  floor delay is valid on continuous power, so `UnexpectedFloor`
  omits the required evidence there. Loss of disarm confirmation
  with uncertain assist disputes the refusal and costs one possible
  copy. Retested the shared power and DS2431 paths.

### Local verification

Windows x64, console Python 3.12.10, MinGW GCC 15.1.0, CMake and CTest
4.0.1. Logs and offline fixtures under ignored `build/p24`. SHA-256
prefixes for Memory.cpp, Session.h, Memory.h, FakeBus.cpp, program and
recovery tests are `88c7c1acde3e`, `e6ef079ee2d2`, `2813d36e1490`,
`9ad37198108d`, `02a076cc8a82` and `217e990786c7`.
The 30 paths changed from `4945f2b` outside this report, index and
progress have SHA-256 `ab7521f5200f72ceaf6f6957617ae6bb694cc164aa5b53240059419daff6787f`.
Hash sorted UTF-8 repository-relative paths with forward slashes,
each followed by one NUL and the raw SHA-256 of its working bytes.

- PASS for focused Release CTest, including the final three programming
  and recovery suites. PASS for 36/36 each in Release and Debug and
  both `rom_crc_example.exe` runs. Used `rel` and `dbg` below
  `build/p24` with `cmake -G "MinGW Makefiles" -S . -B <dir> -DCMAKE_CXX_COMPILER=g++ -DCMAKE_CXX_EXTENSIONS=OFF -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=<config>`
  and the [workflow CXX flags](../../.github/workflows/ci.yml),
  including Debug `-fanalyzer`. Ran `cmake --build <dir> --config <config> --parallel 3`
  and `python -B scripts/run_host_tests.py <dir> -C <config>`. Checked
  failing Release counters before fixing both regressions. The initial
  Ninja configure stalled in compiler detection. Used clean Makefile
  builds for all results.
- PASS for the extra local `sweep.cpp` linked against the Release
  archives with `g++ -std=c++17 -O3 -DNDEBUG`, workflow warnings,
  `-Iinclude -Isrc -Itests -Itests/support -Lbuild/p24/rel -lfake_bus_support -lOneWireEEPROM`.
  Exercised all 23,808 nonempty spans touching one or two consecutive
  pages across clock wrap and 7,608 callback faults for owner replacement,
  revocation and lost assurance on a two-page edit under both leases.
- PASS for `python -B scripts/check_package.py build/p24/final-pack --offline`
  with PlatformIO 6.1.19. Built the extracted client alone in
  `build/p24/final-client` with the Release flags above, tests OFF,
  examples ON and parallel 2. PASS for `ctest --test-dir build/p24/final-client -C Release --output-on-failure --no-tests=error`
  (1/1) and the packed ROM example. PASS for
  `python -B build/p24/final-api/scripts/check_doxygen.py` on 36
  byte-matched inputs. Doxygen 1.13.2 verified 11 headers, 739
  declarations, three links and nine negative cases. Rechecked all
  extracted bytes and both client files against the working tree.
- PASS for `python -B scripts/test_check_promptset.py` (269 prompt
  cases plus host registration, package and source checks),
  `python -B scripts/check_repository.py`, `python -B scripts/check_promptset.py`
  with and without `--next`, `git diff --check`, `git diff --cached --check`,
  `git diff 4945f2b --check` and separate new-report whitespace checks.
  The partial row keeps the current candidate at 24.
- BLOCKED for the workflow sanitizer configuration. The MinGW link
  probe failed for missing libasan and libubsan. Repeat with both GCC
  runtimes available. Online CLI and SPDX validation remain unverified
  under the offline assignment.

### Independent review of cc05b7c

2026-12-28. The assignment and `--next` agreed on software stage 24.
Reviewed all 33 paths from `4945f2b`, including `80e2c17`, the target
repair at `3c7efe3` and the checkpoint above. At entry main was one
commit ahead of local origin/main with no later, dirty, untracked,
unrelated or sensitive additions. Rechecked the stage 12, 19 and 23
producer paths, stage 21 review and stage 22 read evidence. Recomputed
the four hashes at `3085b32`, five at `d689829`, six at `4945f2b`, six
at `cc05b7c` and the checkpoint's 30-path digest. All matched.
Rechecked both cached ADI digests and the cited programming limits,
flow, revision history and migration guidance offline.

**Findings and repairs.** The three checkpoint programming and recovery
suites passed. Added cases failed in Release before repair
(`build/p24-review/before.log`).

- Two `PageRecovery` objects created before reservation could each
  spend the same debit. Both a repeated ID and a new ID dispatched
  again after success. `Driver::recoverPage` now consumes the first
  debit on the shared `InterruptedPage`, including on a lost
  acknowledgement. Its private flag makes this new type non-aggregate.
  Default construct it and populate the owner fields. The owner still
  maintains a single authoritative record and durable reservation count.
  `reservations`, `freshSecondCopy` and `interruptedRecovery` check
  duplicate sequences, fresh restart records without the live flag,
  exhausted budgets and rejection of nested attempts.
- `checkInterrupted` accepted impossible Copy causes, including a stale
  preimage and an invalid error code. `firstMismatch` accepted a changed
  verification detail. Both now check the status evidence produced by
  the writer. `admission` and `brokenContinuity` require zero traffic.
- With authority revoked during either attempt's second readback,
  `finishPage` replaced the unit's Protected error with StaleBinding.
  `invalidateReadback` now shares the ordinary writer's rule. Invalidate
  only a conclusive result on source loss. `lostEvidence` checks the
  cause, uncertainty and copy charge on both attempts.

Reread the full prompt and integrated diff after repair. Traced both
profiles through selection, staging, power, completion, verification
and cleanup. Added a zero-length edit at 512 and a last-byte partition
edit checking both fresh Match and F0 E0 01 frames after AAh.
The [handoff](../prompts/HANDOFFS.md) and consumer list still match.
The final 30-path digest using the method above is
`3b84925d8d73a2d2a0720f22a19b4f7263c3ba135bea4bb60be1ea9774a2189b`.

**Retest.** Repeated the local commands above with the same tools and
workflow flags under ignored `build/p24-review` using `Release`, `Debug`,
`pack`, `client` and `api` as subdirectories.

- PASS for focused Release CTest 8/8, Release and Debug with GCC
  analysis 36/36 each and both ROM examples. Rebuilt `build/p24/sweep.cpp`
  against the reviewed Release archives. All 23,808 spans and 7,608
  callback faults passed.
- PASS for a separate `extra.cpp` built with the same standalone flags.
  Using the recovery fixture on both attempts, checked all 256 completion
  bytes with matching and wrong images (1,024 cases), four kinds of
  continuity loss at every callback (5,072 cases) and drift at each
  byte in the expected or simulated page (128 cases).
- PASS for offline packaging, extracted client 1/1, packed example,
  Doxygen inventory and nine negatives. Independently compared the
  30 archived and extracted files, both client files and 36 documentation
  inputs against `cc05b7c` for the previous run and the working files
  for this run. The MinGW sanitizer link probe still lacks both runtimes.
- PASS for 269 prompt regressions, host registration, inventory, source
  and package checks. Rechecked the completed ledger with and without
  `--next`, repository links and working, staged and cumulative whitespace
  from `4945f2b`. Only stage 24 changed status.

## Next action

Use the refreshed host handoff for stage 25. Hardware qualification remains
open.

### History at 2026-12-27 (cc05b7c)

AgentCore owns Git writes and synchronization of the reviewed diff.
Retain these tests for the cross-profile integration review. Under D052
remote native, native-debug, sanitizer, package and doxygen remain
unverified. Keep merge and release requirements. Online CLI and SPDX
validation, SDK, physical and independent interoperability evidence
and Q018, Q022 and Q023 remain open. No hardware or later stage work.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"23": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"},
  "reopened": null,
  "evidence": [
    {"reference": "b4bd0e9 strict Release host 49/49 including ds24b33_program, ds24b33_recovery", "result": "PASS"},
    {"reference": "Reviewed stage 23 inputs and repaired hashes, original Rev 6 and archived migration note", "result": "PASS"},
    {"reference": "Stale interruption evidence permitted continuation and first A5h omission could verify both profiles", "result": "FAIL"},
    {"reference": "Repaired live history and first record checks, omission guards and focused Release retest", "result": "PASS"},
    {"reference": "Release and Debug 36/36 each, examples, 23808 spans and 7608 callback faults", "result": "PASS"},
    {"reference": "Offline pack 30 members, isolated client 1/1, packed example and Doxygen inventory and negatives", "result": "PASS"},
    {"reference": "269 prompt regressions, runner, inventory, source, ledger and whitespace checks", "result": "PASS"},
    {"reference": "Checkpoint allowed duplicate recovery debits and inconsistent history and replaced the unit revocation cause", "result": "FAIL"},
    {"reference": "Independent review and repairs, focused 8/8, Release and Debug 36/36, span and recovery sweeps", "result": "PASS"},
    {"reference": "Reviewed offline package, isolated client, examples, API inventory and negative cases", "result": "PASS"},
    {"reference": "Independent rerun of 269 prompt checks, host and package guards, repository, completed ledger and whitespace", "result": "PASS"},
    {"reference": "Local MinGW sanitizer configuration missing libasan and libubsan", "result": "BLOCKED"},
    {"reference": "D052 remote jobs, online CLI, SDK, physical and external evidence", "result": "NOT RUN"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
