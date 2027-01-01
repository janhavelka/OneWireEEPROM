# Prompt 55 — Prepare the electrical qualification procedure

| Field | Value |
| --- | --- |
| Stage | 55 |
| Status | COMPLETE |
| Revision | ab221eea5a40080a7cb396c786ad1683eeaff411 |
| Outputs | `bench-protocol` |
| Checks | PASS |

## Evidence

2027-01-01. The revision above identifies the inspected base. Results
cover the uncommitted tooling, test and documentation changes.

### Board and capture recheck

The seven regressions failed on the base before the changes.
[The procedure](../bench-protocol.md) limits the checks to reviewed
bounds and the physical plausibility of the reported intervals.

| Finding | Change and regression |
| --- | --- |
| 1 | `test_slot_recovery_range` accepts 13–68 µs in 75 µs slots. [evaluate](../../scripts/hil_capture.py) compares the longest effective low to the minimum recovery and still rejects 100 µs recovery. |
| 2 | [check_loading](../../scripts/hil_worksheet.py) checks maximum capacitance for design and minimum capacitance for measurement. `test_capacitance_corners` covers 480–580 pF. |
| 3 | `test_programming_rise` accepts the 200 ns final edge alongside ordinary 900 ns rises when programming assist starts at 100 ns. The counter range must still accommodate an ordinary rise. |
| 4 | `population` keeps the target ROM’s group limit. The same test rejects a 900 ns final edge under a 500 ns target limit even with 1000 ns peers. |
| 5 | `test_curve_channels` exercises both ends of the high and rise intervals including instrument error. `test_assisted_loading` checks that the instrument can resolve the curve. |
| 6 | `test_measured_low` uses the measured low’s upper bound in the passive equation. A physical minimum must be reachable within the reading’s uncertainty. Reviewed electrical and equipment limits still apply to the entire interval. |
| 7 | `test_reset_gap` checks operation, step and host budgets. `test_capture_reset_gap` checks the last nanosecond on each side of the powered slot. Each reset after the first adds the measured idle beyond a full preceding slot. |

### Electrical review corrections

The [procedure](../bench-protocol.md) and [capture checks](../../scripts/hil_capture.py)
now count the final presence rise once. The single reset high is 307 ±1 µs.
At the lower bound this covers 60 + 240 + 1 + 5 µs. Mixed stays at
481 ±1 µs. The C++ fixture already budgets the extra rise separately.
[LineWorksheet.h](../../tests/support/LineWorksheet.h) supplies the
1 µs rise and 5 µs recovery. [TestLine.h](../../tests/support/TestLine.h)
uses 305 µs nominal with no error. [Transport.cpp](../../src/Transport.cpp)
and [FakeBus.cpp](../../tests/support/FakeBus.cpp) add the 1 µs after
presence for a total of 306 µs. No C++ change was needed.

- [Runner.check_timing](../../scripts/hil_campaign.py) binds reset and
  slot counts and device bounds to each operation and each step.
  `evaluate` checks the measured minima against the host interval and
  device budgets. A copy replaces one slot with the measured zero and
  edge-to-next-slot interval. The prefix must fit before the device edge,
  including the minimum zero. See `test_capture_measured_budget`,
  `test_capture_copy_budget` and `test_capture_final_zero`.
- `test_capture_recovery` compares both idle guarantees after error and
  rise, including slot fit. `test_capture_presence_pairs` uses aligned bins.
  `test_power_limits` includes the delayed floor on a continuous supply.
- [Owner tests](../../scripts/test_hil_worksheet.py) distinguish low driver
  current from source capacity and apply the smallest source ceiling.
  `test_driver_current` covers 3337 µA for the row and 17500 µA for
  page/shared at zero low. `test_review_ceilings`, `test_passive_loading`
  and `test_assisted_loading` cover review order and the two rise models.
- `test_scope_mapping`, `test_scope_edges` and `test_scope_period` check
  instrument response, timing resolution, unique inputs and bin length.
  `test_capture_gates` confines loaded voltage and current to the floor
  through first loss. The owner chooses 1–256 bins per channel within
  the file size bound. Synthetic captures use two.

### Earlier corrections

The earlier review led to changes in the [electrical procedure](../bench-protocol.md)
which assigns current limits to startup, programming and dummy load.
The synthetic switched ceiling of 2504 µA follows from the required
2500 µA and two adverse 2 µA errors. It supplies no owner rating.
[OwnerWorksheet](../../scripts/test_hil_worksheet.py) covers the original
B ordering and revision, measured pre-reset recovery, loaded rise and
both sides of the powered slot. The two corrected fake waveforms reserve
the completed traffic before and after the final low release using
`edit_counts` and `wire_intervals`. See `test_copy_traffic`, `test_reset_recovery`,
`test_ordering`, `test_phase_current` and `test_final_rise`.

The new `test_aggregate_traffic` also rejects impossible reset and
slot totals on ordinary reads. A 400 µs slot cannot fit the
captured 704 bytes in a two-second receipt, even before search triplets.

The [integrated corrections](prompt_66.md) apply the same clock decision,
original-file comparison, image check and private error handling to the
existing runner. Real equipment, owner approvals, private records and
lead acceptance remain outstanding.

### Original delivery

2027-01-01. Original diff against `29f8e871056f9d26fce00f6be134f8395459fd38`. Inputs [33](prompt_33.md)
and [35](prompt_35.md) at `2c77ef9917e35a75dc36f2195a11adfbd123790b`.
Rechecked the current runner including later timeout and mixed probe
handling, the [ownership boundary](../consumer-integration.md#blank-state-and-bench-ownership)
and [bench rules](../verification.md#bench-authorization). Reviewed the
[IDF](prompt_36.md) and [Arduino](prompt_37.md) read verdicts, both
withholding programming. No waveform or hardware permission follows.

- [Procedure and 66 handoff](../bench-protocol.md) and
  [runner guide](../bench-runner.md) cover OWE-R003, R006, R008,
  R011, R013 and R014. Compared ADI DS2431 Rev 16 and DS24B33 Rev 6
  electrical tables and programming notes against [the source record](../first-profile-evidence.md#electrical-boundaries),
  [stage 9](../../tests/support/LineWorksheet.h) and
  [copy limits](../../tests/test_copy_limits.cpp). Public text comparison
  only. No download or binary equivalence claim.
- [hil.py](../../scripts/hil.py) supplies `--worksheet` to
  [execute](../../scripts/hil_campaign.py). Runner.exchange retains
  the interval and identity from `campaign_terminal`, including manual
  steps. [hil_capture.py](../../scripts/hil_capture.py) checks raw and
  metadata pairs with `captures` and `evaluate`. Runner source hashing
  in [hil_io.py](../../scripts/hil_io.py) covers both new modules.
  Regenerate journals. The checkout checker requires the new files.
- [hil_bench.py](../../scripts/hil_bench.py) reuses `fixture` and
  `validate_plan` for `worksheet`, tests grants in `GrantCheck.require`
  and separates `flash_plan` and `rehearse_flash` from observation.
  Adapted [peer E](../peer-api.md) standalone flash, soak and accounting
  rows at 104dd7e3 from the recorded comparison. No external checkout
  or flashing tool execution. [Runner tests](../../scripts/test_hil.py) include
  `test_capture_round_trip`, `test_program_capture`, `test_power_limits`,
  `test_stage55_grant_rechecks` and `test_flash_and_grants` in the
  existing runner job. Only synthetic driver evidence.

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

The [integrated package replay](prompt_66.md) checked 74 synthetic
captures. WSL, PlatformIO, ESP-IDF and Doxygen remain NOT RUN here.
Remote CI is deferred under D052. No hardware was used.

## Review

The lead's recheck closed the preceding electrical findings. Local
copies of the new simulated board probes exercised 160 combinations
of two board labels, population, length and resistance. All 128 rows
within the reviewed resistance interval passed. The other 32 reached
2223 Ω after tolerance and error, above the 2200 Ω maximum. The
480 and 580 pF corners both passed. The 2417 ±43 ns rise was below
the 2532.132 ns minimum from the measured low and failed. The 2792 ns
control passed. These are simulated checks, with no board qualification.

### Previous electrical and campaign review

The electrical regressions first reproduced the original defects.
Rerunning the timing probes with the revised gate spans refused the
888 ns early edge and accepted the exact completion boundary. The
powered operation needed at least 342384682 ns against 339153000 ns.
A read step needed 91346604 ns against 91129000 ns. Both cases stopped
and both incomplete replays were refused.

A fresh reviewer recalculated the fixtures by hand. At the
measured lower bounds the row prefix and suffix take 233732195 and
90602580 ns. The page needs 198387335 and 118357428 ns. The reviewer
also found that the probe changes the passive time constant and that
the calculated limit must reach the instrument and raw samples.
With 989 Ω, 180 pF and a 1 MΩ input the optimistic time is 325.462 ns,
so a 325 ns declaration fails. With 5600 Ω input the attainable high
is 2804.674 mV and the time is 956.659 ns. `test_probe_rise`,
`test_probe_high` and `test_probe_minimum` first exposed these gaps.
The numbers are simulated feasibility examples. No equipment rating
or acceptance follows.

### Earlier joint review

The integrated review covered electrical and timing limits, simulated
recordings, the clock decision and preservation of original evidence.
The 400 µs and 5000 µs slot examples both failed execution and replay
after the aggregate duration check. The reviewer rechecked expiry
during file reads and edits to the pending journal. Neither allowed
a simulated write. Physical measurements remain outstanding.

### Original review

Reread [55](../prompts/55_bench-protocol.md) against the integrated
working tree. A fresh independent reviewer reproduced stale restoration
authority during scratch dispatch, voltage outside the calculated
circuit bounds and a final edge too early to fit the low slot.
Recheck observation and planned restoration on each affected dispatch
and resume. Intersect the measured samples and dummy load with the
reviewed circuit and require space for the final and following slots.
The reviewer confirmed the refusals. Added explicit instrument model
labels and documented the difference from ConsoleFake. Nine focused
cases passed including the new grant and power boundaries. Independent
lead acceptance remains open.

### Acceptance, 2027-01-01

A fresh Codex review found 16 faults in the worksheet and the capture
checks. All were confirmed, corrected and covered by tests. Its last pass
accepted the procedure and the tools at `4ce0c25`, before the join.

The [lead checks](prompt_40.md#acceptance) ran on the joined commit
`ab221ee`. Earlier notes above about missing tracker rows and checks
left to the lead describe the state before that commit.

## Next action

Hand the procedure to [66](prompt_66.md) and 67. All physical rows,
owner ratings and the zero-offset handoff maximum (Q023) stay open.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {
    "33": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "35": "2c77ef9917e35a75dc36f2195a11adfbd123790b"
  },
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
