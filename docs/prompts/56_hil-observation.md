# 56 — Observe DS2431 and original DS24B33 without programming

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Hardware qualification**. Type: **physical**.
Prerequisites: [63](63_master-mapping.md), [55](55_bench-protocol.md).
One of: [36](36_audit-idf.md), [37](37_audit-arduino.md).
Produces: `hil-observation`.
Consumes: `master-mapping`, `bench-protocol`.

## Objective and boundaries

Measure read access for each available exact part and backend combination
for independent review.

[Requirements](FULL_COVERAGE.md) · OWE-R002, OWE-R003, OWE-R008, OWE-R009, OWE-R011, OWE-R012, OWE-R014

## Source audit

Read the board worksheet, selected backend review from 36 or 37 and the original evidence for
each physical specimen. Require an identified fixture and a reviewed linked binary before
touching the bus.

## Complete implementation work

- Under [OWE-D030](../consumer-integration.md#blank-state-and-bench-ownership) bind observations
  to this driver image, topology and read workload. Report TEDS adapter
  captures and SensorCore acquisition tests as separate consumer work.
  Neither can replace missing driver observations.

- After admission and successful functional reads run the [read-only soak](ASSURANCE.md#read-only-soak)
  from 55 under the current observation grant. Compare initial and final
  images and retain the scheduled samples, heap and console records,
  duration, stop reason and evaluated limits for 59. Report a missing or
  incomplete run explicitly. Withhold a passing observation for that
  setup until the complete soak passes. No write soak under observation authority.

- Use validated [capture and replay](ASSURANCE.md#capture-and-replay) evidence.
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

Replay a changed topology, excessive capacitance, insufficient recovery,
an ambiguous profile and an absent target with a responding peer. Reject
stale qualification and disagreeing reads. Keep negative cases offline.

Account for every command in the trace and prove there was no programming, lock or secret
access. Report each missing part or backend separately and retain its qualification gap.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Confirm fixture, action, scope and prior authorization before touching hardware. Record tool,
board and firmware revisions. Keep simulated observations separate from measured evidence.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_56.md` with the tested revision, source references,
delivered `hil-observation` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
