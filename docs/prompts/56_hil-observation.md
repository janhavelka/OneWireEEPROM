# 56 — Observe DS2431 and original DS24B33 without programming

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Hardware qualification**. Type: **physical**.
Prerequisites: [63](63_master-mapping.md), [55](55_bench-protocol.md), [66](66_hil-rehearsal.md).
One of: [36](36_audit-idf.md), [37](37_audit-arduino.md).
Produces: `hil-observation`.
Consumes: `master-mapping`, `bench-protocol`, `hil-rehearsal`.

## Objective and boundaries

Measure read access for each available exact part and backend combination
for independent review.

[Requirements](FULL_COVERAGE.md) · OWE-R002, OWE-R003, OWE-R008, OWE-R009, OWE-R011, OWE-R012, OWE-R014

## Source audit

Read the board worksheet, selected backend review from 36 or 37 and the original evidence for
each physical specimen. Require an identified fixture and a reviewed linked binary before
touching the bus.

## Run the frozen procedure

Use this case inside [67](67_hil.md). Run only the procedures and
replays rehearsed in [66](66_hil-rehearsal.md). Return missing support
to offline development and repeat rehearsal before a new measurement.

- Under [OWE-D030](../consumer-integration.md#blank-state-and-bench-ownership) bind observations
  to this driver image, topology and read workload. Report TEDS adapter
  captures and SensorCore acquisition tests as separate consumer work.
  Neither can replace missing driver observations.

- After admission and successful functional reads run the stage 33
  [read-only soak](ASSURANCE.md#read-only-soak) with the plan frozen
  in 55 under the current observation grant. Compare initial and final
  images and retain the scheduled samples, heap and console records,
  duration, stop reason and evaluated limits for 59. Report a missing or
  incomplete run explicitly. Withhold a passing observation for that
  setup until the complete soak passes. No write soak under observation authority.

- Use the [stage 33 observation path](REUSE.md#tests-and-tools) for
  functional reads and telemetry.
  Run the [stage 55 validator](ASSURANCE.md#capture-and-replay) offline
  against the session transcript and original captures. Use only validated
  evidence. Retain both privately for 59.
  For each measured row record its limits and [`uses`](../reports/index.md#conditional-scope)
  with one accepted standard-speed backend read row. List the matching
  review in `inputs`.

- Recheck the [63 mapping](63_master-mapping.md) and 55 worksheet
  against the exact stage 33 runner, linked image, profile, speed,
  channel and configuration. Require a passing read verdict for that
  combination from 36 for IDF or 37 for Arduino. Reject a different
  backend's completed audit, an unresolved wait or a waveform mismatch
  offline. Use baseline standard speed here. Route fast modes to 58.

- Enforce [bench authorization](../verification.md#bench-authorization).
  Verify that observation cannot trigger programming or restoration.
  Recheck expiry, revocation and replacement. Redact private identifiers.
  Report only the tested driver setup, with no consumer qualification.
- Confirm wiring and target scope, then capture boot, reset, presence, ROM search and ordinary
  reads. Compare repeated captures, page boundaries and known contents. Verify two devices
  sharing a port where available.
- Check the complete [stage 55 envelope](SILICON.md#line-envelope)
  before reset and capture participation bracketing each of
  [two independent reads](EVIDENCE.md#read-integrity-and-preservation)
  for known rows and pages. Correlate generations with every acquisition.
  Restrict unresolved identity to ROM inventory. Observation cannot
  confer programming capability.
- Measure real timing, power and recovery limits under the stated load. Stop on unexpected
  target changes. Avoid printing transducer contents or production identifiers in public
  evidence.
- Require actual build, fixture, exact backend review and identified participants. Measure
  idle and loaded acquisition deadline margin, latency, jitter, missed windows and sample
  disturbance against the predeclared baseline. Correlate overlap with wire occupancy, CPU
  masking and any upstream bridge traffic. Check removal and reattachment while a second ROM
  or port remains present. Preserve missing workload evidence as an explicit limitation.

## Verification and exit criteria

Check the stage 66 refusal results for changed topology, excessive
capacitance, insufficient recovery, ambiguous profiles, disagreeing reads
and an absent target with a responding peer. Never inject these conditions
on the bench.

Account for every command in the trace and prove there was no programming, lock or secret
access. Report each missing part or backend separately and retain its qualification gap.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

Check the [private grant](../verification.md#bench-authorization) for this fixture and action first. Separate measurements from simulations.

## Checkpoint and report

List the delivered `hil-observation` artifacts in `docs/reports/prompt_56.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
