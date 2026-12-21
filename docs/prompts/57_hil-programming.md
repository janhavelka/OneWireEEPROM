# 57 — Measure verified writes and safe recovery on scratch parts

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Hardware qualification**. Type: **physical**.
Prerequisites: [56](56_hil-observation.md).
One of: [36](36_audit-idf.md), [37](37_audit-arduino.md).
Produces: `hil-programming`.
Consumes: `hil-observation`.

## Objective and boundaries

Exercise maintenance writes on explicitly authorized replaceable hardware in an ordinary
scratch region.

[Requirements](FULL_COVERAGE.md) · OWE-R004, OWE-R005, OWE-R006, OWE-R007, OWE-R008, OWE-R011, OWE-R014

## Source audit

Read the exact observation report and confirm programming permission, scratch extent, cycle
budget, backup and power capability for each selected part.

## Complete implementation work

- Under [OWE-D030](../consumer-integration.md#blank-state-and-bench-ownership) qualify only this
  driver scratch operation, power path and fixture. No TEDS maintenance,
  SensorCore provisioning or consumer image writes. Reject a consumer
  grant or backup substituted for this campaign's own evidence.

- Keep any write soak separate from the [observation runner mode](ASSURANCE.md#read-only-soak).
  Reject it without an explicit soak grant, finite workload, stop limits
  and a per-unit cycle budget covering every possible attempt. Test
  these refusals offline. Ordinary scratch permission alone is insufficient.

- Require [bench admitted](ASSURANCE.md#capability-ledger) per programming
  row. Use the stage 33 runner for scratch commands, backups and per-unit
  accounting. Keep the firmware's independent checks. Match each operation
  in the transcript to its capture with the
  [stage 55 offline validator](ASSURANCE.md#capture-and-replay).
  In [`uses`](../reports/index.md#conditional-scope) pair the 56 read
  observation with the accepted programming route on the same backend,
  setup, profile and image. Record the matching review in `inputs`.
  A missing hardware power guarantee keeps programming disabled.

- Require the same standard-speed combination observed in 56 **and**
  an explicit programming verdict from its matching 36 or 37 audit.
  Check the [D023 ESP32-S3 open-drain master and switched 3.3 V board PFET](SILICON.md#programming-master),
  final-slot ownership, independent clock and autonomous release on the
  actual build. Reject an observation-only verdict, host-only shutoff,
  changed firmware or the other backend's audit in offline replay.
  Without this evidence remain read-only and block 57. Use the fast-mode
  limits below only through the separate stage 58 gate.

- Enforce [bench authorization](../verification.md#bench-authorization).
  Reserve cycles for all exposed units, uncertainty and restoration.
  Recheck expiry, revocation and replacement. Redact private identifiers.
  Report only the tested driver setup, with no consumer qualification.
- Before any mutation, expand each test vector's caller span to every physical unit it can
  program or leave uncertain under the exact profile, including programming units, recovery
  and restoration. Require that physical-risk span inside the authorized, backed-up scratch
  region and cycle budget, and reject a cross-boundary vector before mutation when this cannot
  be shown. Record caller span and physical-risk span separately in the authorization and
  capture evidence.
- Apply [D034](EVIDENCE.md) and [D026–D027](../device-profile-contract.md#first-two-profiles).
  Cover every eight-byte DS2431 row and every full 32-byte original DS24B33
  page touched, even for one caller byte. Reserve wear for each possible
  attempt including any separately permitted recovery and restoration.
  A reservation cannot authorize recovery. Exclude preparation and locks.
  Compare two independent reads per unit before editing, skipping and
  after each copy. Witness the alternating response before reset
  (DS2431 Rev 16 p. 12 and DS24B33 Rev 6 p. 10).
- Require the exact line and speed observed in 56, a reviewed programming
  backend and a passing nonprogramming load test. Apply [copy admission](SILICON.md#copy-admission)
  at all declared corners. Record the loaded voltage, aggregate current,
  last E/S trailing rising edge at the device, assist transition, end of
  guaranteed power and confirmed release on the same timeline.

For each speed under test let `[e_min, e_max]` bound the device edge
including measurement error. With a zero offset take both at the instant
the rise reaches the floor. With a switched assist check the release-to-floor
time against the [handoff limit](SILICON.md#copy-admission) and refuse the
row while that limit is open. Otherwise check it against the line envelope.
The table gives offset and duration.
Require continuous power from `e_min + offset` through
`e_max + offset + duration`, including across handoff. Demonstrate
source capacity for the stated target current **plus** all other loads.
Both parts specify a 2.8–5.25 V pull-up supply and a 0.3 kΩ minimum
normal pull-up resistance (respective p. 2). The 2.2 kΩ maximum assumes
one device at minimum recovery. Apply the [population-specific limits](SILICON.md#line-envelope)
and the tightest peer constraints.

| Part and source | Floor | Target load | Standard | Overdrive |
| --- | --- | --- | --- | --- |
| DS2431 A1 marking, Rev 16 pp. 2–4 notes 19–21 | 2.8 V | 0.8 mA | 5 µs + 12.5 ms | 0 µs + 12.5 ms |
| DS2431 A2 or later, Rev 16 pp. 2–4 notes 19–21 | 2.8 V | 0.8 mA | 5 µs + 10 ms | 0 µs + 10 ms |
| Original DS24B33, Rev 6 pp. 2–4 notes 18–19 | 2.8 V | 2 mA | 0 µs + 5 ms | 0 µs + 5 ms |

Use [the sourced limits](SILICON.md#programming-power) with adverse
measurement and timing errors. Check the earliest possible loss of
adequate power against the required end. Require the latest possible release to
meet the backend bound and precede the next slot with the required
recovery. Withhold an unreviewed speed, unresolved marking or variant.
No measured margin on one speed qualifies another.

- Decide before the first mutation which units need restoration. Check the
  separate restoration authority and cycles in the same preflight. Without
  them run no vector that needs restoring and record that part `BLOCKED`.
- Capture the original bytes and adjacent units within the observation grant.
  Test a bounded changed row, partial update,
  cross-unit change and unchanged update. Measure final slot, power hold, readback and bus
  release. Use stage 30's [`stepJob`](REUSE.md#clients-and-backends) to call
  [conditional `writeOnce`](27_memory-convenience.md). Pass the full
  backup unit as the expected image initially and the last verified unit
  thereafter. Restore and verify only with separate authority after
  unambiguous success. Compare with the last verified state before
  restoring the original bytes.
- Use simulation for intentional corruption or power loss unless a separate destructive test
  is explicitly authorized. Quarantine uncertain results for diagnosis. Avoid automatic replay
  or implicit restoration after uncertainty.
- Repeat the workload comparison during programming. Measure remote voltage and current
  throughout the final-slot handoff, powered interval and recovery. Confirm budget admission
  and no missed acquisition deadlines under the chosen contention. Track attempts per physical
  unit, including uncertain and restorative copies. Require fresh target proof before any
  restoration.

## Verification and exit criteria

Run the stage 33 host tests with the stage 7 fake transport. Replay the
stage 55 synthetic captures offline. Reject a one-byte grant, a cross-page
edit exceeding the last grant by one neighbor, insufficient reserve for
a second recovery copy, 2.8 V before subtracting nonzero error, a hold short by one tick,
an uncovered handoff and a late release. Reject a changed second read,
lost completion despite equal bytes and restoration after uncertainty.
Change a neighbor consistently in both final reads
before restore without changing the binding. Require no skip, staging,
copy or later dispatch and retain the backup.

Compare independent before, written and restored images and measured timing under stated
conditions. Reject any neighbor change, unexplained result or missing capture. Never treat a
successful write as a lifetime test. Check that a vector whose physical-risk span leaves the
scratch region or exceeds the remaining cycle budget is refused before mutation.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

Check the [private grant](../verification.md#bench-authorization) for this fixture and action first. Separate measurements from simulations.

## Checkpoint and report

List the delivered `hil-programming` artifacts in `docs/reports/prompt_57.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
