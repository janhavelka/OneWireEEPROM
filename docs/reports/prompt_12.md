# Prompt 12 — Protect the programming interval through cancellation

| Field | Value |
| --- | --- |
| Stage | 12 |
| Status | COMPLETE |
| Revision | b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f |
| Outputs | `programming-power` |
| Checks | PASS |

## Evidence

### Reopened and restored on 2026-12-31

Selection and simulated copy responses changed inputs. handoff and
authorizationBudget bound final-slot dispatch. lostHost, expired and
releaseFailures cover independent cutoff, unused arms and quarantine after
lost confirmation.

Previous checkpoint 526cc25ca2d3f7717a848d3baf7096d27de19a32 used 11 at
526cc25.

At b4bd0e9 the lead's strict Windows GCC 15.2 Release suite passed 49/49
including `copy_limits`, `power_timer`, `power`. See [shared
verification](prompt_6.md#shared-verification) for Debug and source
equivalence.

### History at 2026-12-26 (526cc25)

Reopened 2026-12-26 during the review of stages 13 and 14 at 2c74a01.
Prior acceptance at 37d4639 is retained below.
Recheck copy admission at the voltage and resistance boundaries.
Revalidated at 526cc25 in the [integrated checks](prompt_14.md#integrated-recheck).
Passed `copy_limits`, `power_timer`, `power`, `transport_contract`.

Reopened 2026-12-26 during the review of stages 11 and 12 at a201a2d.
Prior acceptance at 0a71cd1 is retained below.
A short deadline could admit authorization. Contradictory trigger
or route evidence could allow reuse without recovery.
Revalidated at 37d4639 in the [integrated checks](#integrated-recheck).
Passed `copy_limits`, `power_timer`, `power`, `transport_contract`.

### Integrated recheck

Verified a clean Git export of 37d4639 on Windows using the
[workflow](../../.github/workflows/ci.yml) flags. Remote CI is
deferred under D052. These are native host results only.

- CMake 4.0.1, Ninja 1.12.1, GCC 15.1.0, Python 3.12.10.
  Configured strict C++17 Release and Debug with tests and examples,
  extensions off, warnings as errors, no exceptions or RTTI and
  `-fanalyzer` for Debug. Ran `cmake --build <dir> --parallel 2`
  (3 for Debug), `python -B scripts/run_host_tests.py <dir> -C <config>`
  and the ROM example. Both passed 28/28 and reported a valid ROM CRC.
- `python -B scripts/check_package.py <fresh-dir>` with PlatformIO
  6.1.19 passed. All 29 unique archive members matched Git byte for
  byte. Built the isolated strict Release client and example. CTest
  with `--output-on-failure --no-tests=error` passed 1/1 and the
  example passed. `python -B scripts/check_doxygen.py` with Doxygen
  1.13.2 passed 11 headers, 638 declarations, two links and nine negatives.
- Checkout checks passed `scripts/check_repository.py`,
  `scripts/check_promptset.py` with and without `--next`,
  `scripts/test_check_promptset.py` including host, Git, package,
  source and 269 prompt cases, and staged and working whitespace checks.
- Local sanitizers BLOCKED by missing MinGW libasan and libubsan.
  Repeat the workflow sanitizer job on Linux with both runtimes.
  Remote native, native-debug, sanitizer, package and doxygen jobs
  NOT RUN. No hardware qualification or overdrive enablement.

### Previous evidence

Reopened 2026-12-26 during the review of stages 9 and 10 at 7935aca.
Prior acceptance at ab4c3ab is retained below.
Power tests use the revised line worksheet and target check.
Revalidated at 0a71cd1 in the [integrated checks](prompt_10.md#integrated-recheck).
Passed `copy_limits`, `power_timer`, `power`.

Reopened 2026-12-26 during [stage 13](prompt_13.md) at 577b30f.
Previous acceptance at 1c53077 is retained below.
Raw copy admission allowed a requested speed different from the supply.
Revalidated on ab4c3ab in the [clean native and consumer runs](prompt_13.md#checks).
`copy_limits`, `power_timer`, `power` and `transport_contract` passed.
A speed mismatch now stops even raw calls before acquisition.
Unexpected power during ordinary traffic requires recovery.

Started on synchronized main at c3253ea on 2026-12-26. Inspected
[stage 11](prompt_11.md) at d22c847, including selection, guarded
transfers, reselection, tests and lease cleanup. Only the checkpoint
documents changed before this stage. No alternative input.

Checked the [architecture](../architecture.md#programming-admission)
and [profile contract](../device-profile-contract.md#transport-and-programming-power)
against [stage 3](../first-profile-evidence.md#final-slot-and-power)
and the [stage 57 limits](../prompts/57_hil-programming.md).
The [DS2431 Rev 16](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=4)
pp. 2–4 notes 19–21, p. 12 and Fig. 11 p. 18 [source:DS2431]
give 0.8 mA, A1 12.5 ms or A2 and later 10 ms after the 5 µs
standard or zero overdrive offset. The [original DS24B33 Rev 6](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=4)
pp. 2–4 notes 18–19, p. 10 and Fig. 11 p. 19 [source:DS24B33]
give 2 mA and 5 ms at zero offset. Used [AN4255, 17 Jun 2008](https://www.analog.com/en/resources/technical-articles/how-to-power-the-extended-features-of-1wire-devices.html)
[source:ADI-AN4255], Available Power and Low-Impedance Bypass, with
the additional [D033 and D051 gates](../prompts/SILICON.md#copy-admission).

### programming-power handoff

Implementation 1c53077 covers the stage 12 portions of R006,
R007 and R012. All values in the fixtures are synthetic. D023 names
an ESP32-S3 open-drain master and a separately switched board PFET at
nominal 3.3 V. No build or qualification of that setup is claimed.

- [CopyCircuit, CopyRequirement and CopySupply](../../include/OneWireEEPROM/Transport.h)
  bind a circuit to the stage 9 line and live owner ID.
  [loaded and interval](../../src/Transport.cpp) check aggregate current,
  resistive headroom, both voltage limits, speed, earliest start, latest
  end, timer error, tick rounding and recovery. `estimate` also reserves
  unused arm lifetime and four callback allowances. Ordinary power
  cannot supply an EPROM pulse. Only the host fixture can supply a
  synthetic switched zero-offset limit.
- [Session::finishPoweredSlot](../../src/Bus.cpp) consumes the selected
  operation's E/S byte. Seven `writeBit` calls precede the sole backend
  final slot. [TransportCall::poweredBit](../../src/Transport.cpp)
  rechecks the admitted requirement and the original budget. A fresh
  arm ID ties dispatch and cleanup together. `cleanup` disarms or
  drains through interruption, checks the independent evidence and
  quarantines the master if necessary. Only explicit `Bus::recover`
  can return a quarantined master to service.
- [PoweredSlot](../../src/Session.h) separates sent-byte credit,
  possible dispatch and release status. Feed `effect` to
  `UnitResult::recordAttempt` on the same unit even after lost status.
  Inspect both `release` and `finishSession`. The timer supplies no
  profile completion or readback evidence.
- [copy_limits](../../tests/test_copy_limits.cpp) checks six speed
  and marking rows, both supply modes, actual and missing capabilities,
  overflow, stale IDs, exact budgets and one-tick misses. The 3.3 V,
  300 Ω, 2 mA example yields 2.7 V. The switched fixture accepts its
  3 µs synthetic handoff and refuses 4 µs or a missing limit.
- [power_timer](../../tests/test_power_timer.cpp) drives
  [FakeBus](../../tests/support/FakeBus.cpp) through expiry, host loss,
  stalled clocks, wrap and delayed callbacks. Check the autonomous
  cutoff, safe return and exclusion on both channels. The release
  fault cases corrupt returned evidence independently of the timer.
- [power](../../tests/test_power.cpp) traces 07h and 1Fh through
  acquired and borrowed sessions. Check cancellation before dispatch
  and at cutoff, missing final reply, expiry races, bridge reset, lost
  release, owner change, deadline exhaustion and retained lease recovery.
  `account` combines the observed result with synthetic stage 5 unit
  records. A lost final reply earns no E/S byte, charges one attempt
  and leaves the full unit uncertain. A proven refusal costs zero.

### Peer comparison

All six [matrix](../peer-api.md) dispositions remain unchanged.
Compared pinned sources and tests with the clean local tips read-only.
Only guidance and documentation differed.

- AT21CS11 7c940041 to 5ba8ab7c. Reviewed Bus.h, Transport.h,
  `Bus::_executeWrite`, `_completeWriteHighHold`, test_bus and
  test_eeprom_writes. Adapt split frame and hold results and the
  shared barrier in `releaseFailures` and `blocked`.
- 24Cxx 104dd7e3 to d298f177. Checked Config, CommandTable,
  `settleWrite`, `waitUntilReady`, timingAndAckPolling and
  cancellationDeadlineAndRollover. Keep the pending barrier, use
  exact timing and omit ACK polling. No traffic during a hold.
- MB85RC af1aba71 to 3c8cad61. Checked Config, `_advanceWakeState`
  and test_basic wrap cases. Adapt clock checks in `lostHost`.
  Elapsed caller time alone cannot establish release.

### Checks

Ran the integrated diff under `build/p12/review` and repeated in fresh
directories under `build/p12/accepted` on clean 1c53077. Used Python
3.12.10, CMake 4.0.1, Ninja 1.12.1 and GCC 15.1.0 on Windows.

- PASS for Release and Debug with C++17, extensions off, the
  [workflow](../../.github/workflows/ci.yml) warning flags, exceptions
  and RTTI disabled and `-fanalyzer` on Debug. Used
  `cmake -G Ninja -S . -B <dir>` with tests and examples enabled,
  `cmake --build <dir> --parallel 3` and
  `python -B scripts/run_host_tests.py <dir> -C <config>`.
  Each ran 16/16 suites. Both ROM examples reported a valid family 02 CRC.
- PASS for `python -B scripts/check_package.py <dir>/package` with
  PlatformIO 6.1.19. Independently compared all 22 extracted paths and
  bytes against 1c53077. Built the isolated client in Release and ran
  `ctest --test-dir <dir>/packed -C Release --output-on-failure --no-tests=error`
  with 1/1 passing. The packed ROM example passed.
- PASS for `python -B scripts/check_doxygen.py` in a fresh input copy.
  Doxygen 1.13.2 verified seven headers, 387 declarations, both links
  and nine negative cases. PASS for `python -B scripts/check_repository.py`,
  `python -B scripts/check_promptset.py --next`, `git diff --check`,
  `git diff --cached --check` and `python -B scripts/test_check_promptset.py`
  covering test registration, package, sources and 269 prompt cases.
- Local sanitizer configuration BLOCKED by missing MinGW libasan and
  libubsan. Repeat the workflow sanitizer commands on Linux with those
  runtimes. Remote native, native-debug, sanitizer, package and doxygen
  jobs NOT RUN under D052.

## Review

2026-12-31. Rechecked the full prompt against the revised inputs and the
cases above. The earlier evidence below remains specific to its original
revision.

### History at 2026-12-26 (526cc25)

### Independent recheck on 2026-12-26

Reviewed the [full prompt](../prompts/12_programming-power.md) and
c3253ea through 577b30f, including 1c53077, against a201a2d. Parallel
reviews covered selection, electrical timing and the consumer's lease,
deadline and accounting paths. Compared the shared hold in AT21CS11
Bus.h at 7c940041 with clean 5ba8ab7c. Reproduced the following gaps.

- With one tick missing after selection, the session could send the
  authorization byte. [finishPoweredSlot](../../src/Bus.cpp) now uses
  the existing slot reservation for every remaining bit.
  [authorizationBudget](../../tests/test_power.cpp) checks both leases
  and zero authorization traffic on refusal.
- A raw call without a circuit could dispatch after a two-second stall
  and ignore stale completion evidence. [interval and poweredBit](../../src/Transport.cpp)
  now require the same bounded circuit, ticket, active supply and safe
  return checks for all copy plans. The longer of line recovery and
  `CopyCircuit::settleUs` applies. [copy_limits](../../tests/test_copy_limits.cpp)
  also checks raw pulse rejection with an otherwise valid circuit.
- A wrong channel during trigger or completion, or one uncertain master
  snapshot, could be erased by a later Off report. Drain the timer,
  retain possible exposure and quarantine through explicit recovery.
  See `lostPowerRoute` and [lostPowerState](../../tests/test_transport.cpp).
- [copyLine](../../tests/support/TestLine.h) now sums peer, charging
  and board currents in 64 bits and rejects overflow. The fake enforces
  arm expiry and uses a 6 µs synthetic overdrive zero with 2 µs recovery.

Two fresh reviewers found that an Unsent reply contradicted by Active
could still clear quarantine after only 1 µs. Both reproduced the
problem on Transport.cpp d751855. `disputedSlot` now requires the
same elapsed time for every possible trigger. The source review also
caught the simulator counting the rise twice. The final low trace
starts at the receiver falling threshold and ends at master release.
For a 62 µs effective low with a 1 µs rise, 60 µs fails and 61 µs
passes. See DS2431 Rev 16 p. 3 note 17 [source:DS2431] and DS24B33
Rev 6 p. 4 note 16 [source:DS24B33]. Rechecked the write-one callback
limit and the 120 µs effective upper bound.

Both independent retests passed on the integrated diff over a201a2d
(Bus.cpp 796c016, Transport.cpp be3acca, FakeBus.cpp a04a3ad).
Replayed the probes against the clean 37d4639 build. The source sweep
passed 2,112 electrical cases, 3,110,400 timing combinations and 280
waveforms. The consumer sweep passed 11,616 cases including 8,448
clock checks and the [selection tests](prompt_11.md#review). The
separate 12,960 combined faults passed. No open software findings.

### Earlier review

Reread the [full prompt](../prompts/12_programming-power.md). Independent
electrical and consumer reviewers inspected the integrated files on
c3253ea. Reproduced the following findings before applying corrections.

- A zero switched floor, a caller tick shorter than the final low and
  floor evidence on disarm could grant excess trust. Reject contradictory
  evidence, drain disputed triggers and require recovery after a bad
  clock. Preserve a whole E/S byte for a valid final count even with
  a backend error. Retested in `dispatch`, `beforeTrigger` and
  `releaseFailures`. Use a shared stage 9 worksheet in `copyLine`.
  Rounded single-device reset high to 306 µs for 5001 ns recovery.
- `rawPulse` reproduced admission of a high-voltage request on the
  raw callback path. Enforce ordinary voltage bounds before either
  admission path. Retested on both paths.
- A stalled trigger clock could hide the backend's failed release.
  Reproduced with detail −7 and preserved the two failures separately.
  A 10 s unused arm could outlive a short admitted job. Charge the
  complete lifetime in both resource windows and the dispatch budget.
  Retested both leases in `refusals` and `releaseFailures`.
- A short final slot also masked a stale completion, a late activation,
  a late release or an impossible switched floor. Reproduced all four
  under both leases. Validate release before applying the fallback
  timeout. The independent power reviewer rechecked all 64 combined
  fault cases on the corrected code. No open review findings.

Follow-up review of the timing and lease fixes on `Transport.cpp`
9182537 included 93,600 budget calculations, 512 timer expiry trials,
1,120 short admissions and 11,520 callback combinations. A separate
288-case consumer matrix checked exact and one-tick-short budgets on
both channels under both leases and supply modes. It included a frozen
clock combined with lost release. The final diagnostic retest used
`Transport.cpp` 4e76946 and `test_power.cpp` 3abab17 as shipped in
1c53077. All passed. These extra probes were local to the reviews.

## Next action

Use the refreshed host handoff for stage 13. Hardware qualification remains
open.

### History at 2026-12-26 (526cc25)

Stages 19 and 24 must verify scratchpad authorization and completion.
The [audit](prompt_13.md) closes the host review only.

### Previous handoff at 1c53077

[Stage 13](../prompts/13_audit-bus.md) independently audits stages 5–12.
Recheck the shared master, dispatch, recovery and unit accounting.
[Stage 14](../prompts/14_exact-profiles.md) supplies exact profile
limits. [Stage 19](../prompts/19_ds2431-program.md) and
[stage 24](../prompts/24_ds24b33-program.md) must bind the powered
slot to a validated scratchpad and check completion and readback.
Overdrive and switched zero-offset handoffs have only synthetic
evidence. No chip I/O, target build, hardware or interoperability
claim. Implementation synchronized with origin/main.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"11": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"},
  "reopened": null,
  "evidence": [
    {"reference": "b4bd0e9 strict Release host 49/49 including copy_limits, power_timer, power", "result": "PASS"},
    {"reference": "Disjoint voltage ranges and excessive pull-up with bypass at 2c74a01, overshoot at 0b135fe", "result": "FAIL"},
    {"reference": "2026-12-26 integrated retest at 526cc25 including copy_limits power_timer power transport_contract", "result": "PASS"},
    {"reference": "Short authorization budget, disputed slot and master evidence loss before repair", "result": "FAIL"},
    {"reference": "2026-12-26 integrated retest at 37d4639 including copy_limits power_timer power transport_contract", "result": "PASS"},
    {"reference": "2026-12-26 integrated retest at 0a71cd1 including copy_limits power_timer power", "result": "PASS"},
    {"reference": "2026-12-26 stage 13 clean retest and independent checks at ab4c3ab", "result": "PASS"},
    {"reference": "Stage 11 implementation and tests at d22c847", "result": "PASS"},
    {"reference": "Initial power evidence, raw pulse and combined timing fault regressions", "result": "FAIL"},
    {"reference": "Strict Release and analysis Debug, 16 host suites after fixes", "result": "PASS"},
    {"reference": "Independent power, lease and combined fault retests including 4e76946", "result": "PASS"},
    {"reference": "Clean host, package, documentation and repository checks at 1c53077", "result": "PASS"},
    {"reference": "MinGW sanitizer link requires libasan and libubsan", "result": "BLOCKED"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
