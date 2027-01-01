# Prompt 66 — Implement and rehearse the complete HIL campaign offline

| Field | Value |
| --- | --- |
| Stage | 66 |
| Status | COMPLETE |
| Revision | ab221eea5a40080a7cb396c786ad1683eeaff411 |
| Outputs | `hil-rehearsal` |
| Checks | PASS |

## Evidence

2027-01-01. The revision above identifies the inspected base. Results
cover the uncommitted tooling, test and documentation changes.

### Rehearsal after the board recheck

The seven [electrical corrections](prompt_55.md) use the existing
worksheet, capture and replay path. The simulation with 1 ms preceding
each powered reset needs at least 353759649 ns against a device budget
of 339153000 ns. The write row stopped as inconclusive and replay
refused the incomplete evidence. The 200 ns programming edge with
900 ns ordinary rises passed both recording and replay. The 500 ns
target limit refused a 900 ns edge. No campaign or driver API changed.

### Campaign review corrections

All six checks identified by the lead have independent regression coverage
in [CaseTests](../../scripts/test_hil_cases.py). The existing checks remain.

| Check | Regression |
| --- | --- |
| B1. Reopen read evidence immediately after review | `test_permissions_and_originals` detects a second endpoint after a read or terminal edit. |
| B2. Reserve recovery wear | `test_full_risk` expects seven and four reserved cycles for the two page units. |
| B3. Require the active attended session | `test_closed_entry` tries an inactive session and checks refusal before opening. |
| B4. Check checkpoint order | `test_write_soak` reverses the steps and updates the inventory and summary digests. |
| B5. Check delivered coverage | `test_write_soak` presents a replay missing one unit's debit. |
| B6. Refuse pending work and short soaks | `test_write_soak` separately injects a pending copy and four of five samples. |

[Conversion validation](../../scripts/hil_acquisition.py) now checks whether
the tolerances allow any loaded measurement. The quiet window, positive
wire interval and adverse errors must fit before the latency deadline.
[Selection](../../scripts/hil_matrix.py) checks the earliest feasible finish
against the operation timeout. A measured start cannot precede submission
after error. See `test_conversion_feasibility`, `test_conversion_timeout`
and `test_conversion_trigger`. [Stage 55](prompt_55.md) covers the updated
owner fields, capture intervals and measured traffic budgets. Repin before
rehearsing. Older digests and capture intervals belong to the earlier run.

### Earlier corrections

The preceding correction addressed the original joint review.

| Findings | Change and regression |
| --- | --- |
| 1–4, 13 | `Admission` binds one attended transport. `GrantCheck.decide` checks the whole owner snapshot at one time after image and evidence I/O. `failure` restricts dispositions. [CaseTests](../../scripts/test_hil_cases.py) cover direct access, callback stops, permission changes, edits, partial open, close failure and retained pending debits. |
| 5–6 | `test_persistent_session` uses one compiled console per pair with continuous diagnostics and replay. `wear` aggregates attempts and recovery across corners before access. `test_corner_budget` and `test_adapter_cleanup_and_restart` cover owner reconciliation. |
| 7–8, 14, 18 | [Evidence](../../scripts/hil_io.py) records original digests and fresh scopes. Case 59 reconstructs the exact stored inventory, including dispositions and exclusions. `test_original_inventory`, `test_cli_privacy` and `test_attended_entry` cover replacement, simulation labels and private output. Offline success is consistent-unverified. Digests do not authenticate a recorder. |
| 9, 15–17 | [ReviewTests](../../scripts/test_hil_reviews.py) cover D050, backend and channel identity, case 57 planned and delivered vectors, ordered conversions and preflight schedules. `Native.open` launches a verified private copy for the pinned rehearsal. |
| 10–12, E3, E5 | [Stage 55](prompt_55.md) documents copy traffic, recovery, original ordering, current and rise gates. |

### Original delivery

2027-01-01. Original diff against `81068408bcf9b1065c15e5634377c6b3e89383f0`. The
lead assigned this parallel rehearsal against [55](prompt_55.md) as
delivered in the base. Its recorded input revision below is still
pending acceptance. [33](prompt_33.md) records
`2c77ef9917e35a75dc36f2195a11adfbd123790b`. Reviewed current runner,
console harness, [36](prompt_36.md), [37](prompt_37.md), the
[grant contract](../verification.md#bench-authorization) and
[57 electrical limits](../prompts/57_hil-programming.md) from
[ADI DS2431 Rev 16 and DS24B33 Rev 6](../prompts/SILICON.md#programming-power).
Reused the recorded source assessment and synthetic vectors.
The correction adds no physical evidence or new device rating.

The [operator guide](../hil-rehearsal.md) gives exact commands, open
owner fields, pinned inputs and the run directory format.
[hil.py](../../scripts/hil.py) calls `pin` and `run` in
[hil_matrix.py](../../scripts/hil_matrix.py) and
[hil_cases.py](../../scripts/hil_cases.py). All original protocol bytes
still go through [Runner.exchange](../../scripts/hil_campaign.py)
and `campaign_terminal`. No second console or driver implementation.
[hil_io.py](../../scripts/hil_io.py) hashes the expanded runner.
Regenerate private records after changes.

| Scope | Implementation and regression |
| --- | --- |
| 56, R003/R008/R009/R011 | `validate_owner` in [hil_worksheet.py](../../scripts/hil_worksheet.py), `timing_limits`, `Runner.soak` and [Measurements](../../scripts/hil_acquisition.py) bind the full inventory, device, timing, load, conversions and soak. [OwnerWorksheet](../../scripts/test_hil_worksheet.py), test_conversions and test_second_acquisition_and_absence cover refusal. |
| 57, R004/R005/R006/R007 | `scratch` through existing `validate_plan`, `Runner.program`, compiled conditional owner and synced Journal. [GrantCheck and power_limits](../../scripts/hil_bench.py), `load_test` and `capture_one` check entry and dispatch. [CaseTests](../../scripts/test_hil_cases.py) cover full risk, separate write soak, interruption, unsafe release and neighbor drift. [Campaign](../../scripts/test_hil.py) covers exact power boundaries, grant loss, reboot and completion loss. |
| 58, R003/R005/R013 | [admission](../../scripts/hil_reviews.py) joins accepted rows and package ledgers. [ReviewTests](../../scripts/test_hil_reviews.py) check both alternatives, missing integrations, current, integrity and prohibited actions. test_local_read_gate requires a matching observation selection. Synthetic optional scope is excluded before dispatch. |
| 59, R006/R011/R012/R014 | `audit` calls `reconcile` through the same replay and [capture validator](../../scripts/hil_capture.py). test_complete_matrix rejects altered or incomplete originals and terminals. test_attended_entry injects closed fakes and a synthetic review provider. Peer tooling parity follows [33](prompt_33.md) and [55](prompt_55.md). |

### Verification of the corrected working tree

Windows, Python 3.13.12, GCC 15.2.0, CMake/CTest 4.2.1 and Ninja 1.13.2.
Default Release build with tests and examples enabled, optional profiles
and overdrive disabled. Builds used at most three parallel jobs.

| Command | Result |
| --- | --- |
| `python scripts/run_host_tests.py build/host -C Release` | PASS 53/53 |
| `python scripts/test_hil.py build/host/console_host.exe` | PASS 128/128 |
| `python scripts/test_hil.py build/host/console_host.exe --fuzz` | PASS 2/2 |
| `python scripts/check_console_replay.py build/host/console_host.exe` | PASS |
| `python scripts/check_repository.py` and `python scripts/check_promptset.py` | FAIL at `REPORT_UNEXPECTED 55` |
| `git diff --check` | PASS |

The lead owns the missing index and progress rows for 55 and 66. Both
checkers encounter 55 first. The proposed rows and exact local commands
are in ignored `build/audit/record.md`. The two report formats were checked
separately against the proposed rows. Stage 55 still needs acceptance
before the lead can validate 66's prerequisite.

The isolated client used the selected consumer bytes from the base
revision and the separate source header. The working runner pinned and
launched a private copy of that packed console. Both native package
clients passed. Pinning, rehearsal and audit passed with seven results.
The two 56 rows each had three samples and eleven captures. Each 57 row
had 26 captures and debits of four and two on the exposed units. Both
58 rows were excluded. Case 59 matched 250 original files. The audit
reported synthetic, consistent-unverified and no live pass.

~~~powershell
python build/audit/isolate-f.py
cmake -S build/fisolated/client -B build/fpacked -G Ninja -DCMAKE_BUILD_TYPE=Release "-DONEWIRE_TEST_EXPECTED_REVISION=$(git rev-parse HEAD)" "-DONEWIRE_TEST_SUPPORT_PATH=$PWD/build/fisolated/TestSupport" "-DONEWIRE_TEST_CONSOLE_PATH=$PWD/build/fisolated/harness"
cmake --build build/fpacked --parallel 3 --config Release
ctest --test-dir build/fpacked -C Release --output-on-failure --no-tests=error
python scripts/hil.py --pin build/audit/f-pin.json --console build/fpacked/packed_console.exe --source $(git rev-parse HEAD) --program
python scripts/hil.py --rehearse build/audit/f-pin.json --console build/fpacked/packed_console.exe --program --evidence build/audit/f-run
python scripts/hil.py --audit build/audit/f-pin.json --evidence build/audit/f-run
~~~

## Review

The lead confirmed that the earlier campaign tests caught the deliberate
changes. This recheck exercised the shared electrical path with synthetic
equipment, a native console and a newly pinned isolated client. Both
ordinary reads and writes retained their expected campaign coverage.

### Previous electrical and campaign review

Four focused controls passed. In disposable copies, removing each of
the six checks made its focused regression fail. The two parts of B6
were removed independently for seven detected changes in total. The
new schedule tests failed before the corresponding changes. The
independent arithmetic review and its follow-up regressions are
recorded in [55](prompt_55.md). Lead acceptance is still open.

### Earlier joint review

A fresh independent review reran the original probes and variants for
the changed session and refusals. It found an expiry window during
digest checks and a missing check of the pending journal. The runner now
verifies the synced prefix and samples the clock after all file I/O. The same probes then stopped before sending on delayed I/O,
timeout and substituted originals. The valid control sent seven
conditional commands. The reviewer also demonstrated an impossible
ordinary read. `Runner.command` now links unpowered transfers to measured
slot and reset counts. `test_aggregate_traffic` covers the rejection.
Both independent variants (400 µs and 5000 µs slots) failed on
execution and offline replay when repeated locally after the change.
No owner equipment was used.

### Original review

Reread [66](../prompts/66_hil-rehearsal.md). Stage 55 generated a
dummy load before grant checks and deferred capture evaluation until
after all operations. Move approval ahead of instrumentation and check
each operation before resolution or further dispatch. A single DS2431
also inherited the 960 µs original DS24B33 exception after a long idle.
Require the correct population in `timing_limits`. See
test_capture_before_next_dispatch and test_single_ds2431_reset.

A fresh independent reviewer reproduced placeholder conversion references,
uncertain wire overlap, calibration expiry during operator acknowledgement,
unbounded changes relative to load review and mismatched SDK configuration.
Rechecked owner labels, adverse overlap and calibration after pauses,
independent capacitance, release and current bounds, SDK and sdkconfig
against indexed images. The 9 review and 5 worksheet tests and 3
focused attended and conversion tests passed. In three disposable copies
`python build/audit/mutate.py` removed the exclusion handler, duplicate
refusal and deviation threshold separately. test_complete_matrix,
test_local_read_gate and test_conversions each failed as intended.
See ignored build/audit/mutations-final.log.

### Acceptance, 2027-01-01

The lead read the campaign code and planted 20 faults in copies. Some
passed at first. After added tests every one is noticed. The joined
campaign ran again in all three profile selections.

The [lead checks](prompt_40.md#acceptance) ran on the joined commit
`ab221ee`. Earlier notes above about missing tracker rows and checks
left to the lead describe the state before that commit.

## Next action

67 repeats the pinning on the final packaged images before any bench
access. No owner fixture, cutoff evidence or private grant is supplied.
No hardware, interoperability or release claim follows.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"55": "ab221eea5a40080a7cb396c786ad1683eeaff411"},
  "reopened": null,
  "evidence": [
    {"reference": "Corrected working diff, default Windows Release suite 53 of 53", "result": "PASS"},
    {"reference": "Standalone 128 bench tests, two fuzz tests and native console replay", "result": "PASS"},
    {"reference": "Isolated native package clients and synthetic rehearsal with 74 captures", "result": "PASS"},
    {"reference": "2027-01-01 lead acceptance of the joined commit ab221ee, host and Doxygen checks, sanitizer, package and ESP32-S3 checks of the same library at 0900480", "result": "PASS"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
