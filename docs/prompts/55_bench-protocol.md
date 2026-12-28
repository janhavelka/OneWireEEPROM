# 55 — Prepare the electrical qualification procedure

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Bench preparation**. Type: **software**.
Prerequisites: [33](33_bench-runner.md), [35](35_consumer-handoff.md).
Produces: `bench-protocol`.
Consumes: `bench-runner`, `consumer-handoff`.

## Objective and boundaries

Make qualification repeatable on a selected board, without selecting GPIOs or a fixture in the
core.

[Requirements](FULL_COVERAGE.md) · OWE-R003, OWE-R006, OWE-R008, OWE-R011, OWE-R013, OWE-R014

## Source audit

Inspect docs/verification.md, docs/first-profile-evidence.md, the runner and the
board-specific capability descriptions.

## Complete implementation work

- Under [OWE-D030](../consumer-integration.md#blank-state-and-bench-ownership) label the worksheet
  and replay inputs with the driver campaign, exact fixture, firmware
  and workload. Reject synthetic TEDS or SensorCore records substituted
  for driver evidence. Neither consumer's firmware or grant belongs here.

- Use the [stage 33 runner](33_bench-runner.md), its fake clock and
  synthetic samples to dry-run the [read-only soak](ASSURANCE.md#read-only-soak)
  offline. Freeze the fixture workload, duration,
  counts, exact thresholds and telemetry requirements in the worksheet.
  Test each threshold at and beyond its limit, missing telemetry, an
  incomplete run and a disguised write. Confirm no port opens.
- Adapt the 24Cxx [standalone flashing procedure](SOURCE_MAP.md#tooling-and-project-files)
  to the pinned SDK tools. Require an explicit port, target, image digest,
  reset policy and separate flashing grant. Test the plan, mismatched
  inputs, denial and tool failure with a fake executor only. No live
  installation in this stage or as part of observation.

- Add the [version 1 capture schema](ASSURANCE.md#capture-and-replay)
  and offline validator to the stage 33 replay path. Use its transcript
  parser to match each capture to a session, boot and operation. Keep
  raw instrument samples separate. Extend the [runner tests](REUSE.md#tests-and-tools)
  with synthetic fixtures for a valid round trip and independent failures
  for clipping, identity mismatch, missing channels or intervals, stale
  boots or operations and timing margins lost to uncertainty. Hand off
  the version, fixtures and validator command to [66](66_hil-rehearsal.md)
  for offline integration before the cases in [67](67_hil.md).

- Enforce [bench authorization](../verification.md#bench-authorization).
  Test the grant check offline before allowing a physical campaign.
  Recheck expiry, revocation and replacement. Redact private identifiers.
  Report only the tested driver setup, with no consumer qualification.
- Add a bench worksheet and a dry-run plan for reset/presence, read and write slots, voltage,
  peak load, final-slot transition, power hold and release. Separate logic timing from analog
  voltage/current evidence.
- Define fields for board revision, source and exact part, routing, pull-up, cable/load,
  supply, temperature and capture uncertainty. Record equipment limits, explicit stop
  criteria and per-unit wear budgets. Use labelled synthetic records for the dry run.
  Actual measurements and fixture approval belong to stages 56–58.
- Use every [stage 9 envelope field](SILICON.md#line-envelope) in each
  worksheet row. Identify master, channel, speed, population and counts,
  cable length and capacitance, topology and stubs, total load, pull-up
  source, rise and recovery. Record limits, units, uncertainty and actual
  evidence separately. AN148 network lengths are examples only.
  Reject a multidrop worksheet supported only by the single-device
  resistance and recovery values.
- Record [copy admission](SILICON.md#copy-admission) inputs and calculated
  margins per part and speed, including supply corners, source impedance,
  switch, loop and transient losses, aggregate load and bounded release.
  Plan a nonprogramming load test before any scratch trial. Include caller
  and physical-risk spans, repeated attempts and restoration reservations.
- Define the baseline workload, conversion windows, allowable timing and noise limits,
  electrical test points and capture method for each real board campaign. Include supply at
  the memory, rise and recovery time at the worst supported load and the longest claimed
  cable. Keep qualified operating conditions distinct from datasheet limits.

## Verification and exit criteria

Reject an inherited cable rating, unmeasured branch or peer, missing
recovery margin, a nominal pass that fails after uncertainty, and an
unqualified master or mode. Replay [stage 57 thresholds](57_hil-programming.md)
at and just beyond each limit. Keep electrical review separate from grants.

Replay synthetic measurements at each limit and reject missing units, stale sessions and
timestamps with inadequate resolution. Clearly label simulated evidence. The worksheet cannot
grant hardware access.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

[Document and review the integrated changes](COMMON.md#deliver-and-review).

## Checkpoint and report

List the delivered `bench-protocol` artifacts in `docs/reports/prompt_55.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
