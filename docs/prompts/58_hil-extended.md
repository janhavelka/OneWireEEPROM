# 58 — Qualify additional profiles independently

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Hardware qualification**. Type: **physical**.
Prerequisites: [54](54_audit-extensions.md), [55](55_bench-protocol.md), [66](66_hil-rehearsal.md).
One of: [36](36_audit-idf.md), [37](37_audit-arduino.md).
Produces: `hil-extended`.
Consumes: `audit-extensions`, `bench-protocol`, `hil-rehearsal`.

## Objective and boundaries

Measure each optional part or mode for independent review of the exact profile
and backend under test.

[Requirements](FULL_COVERAGE.md) · OWE-R003, OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R011, OWE-R013, OWE-R014

## Source audit

Require the implemented profile or mode, its source, tests and review from 40–54, plus an applicable
backend review. Inspect the specific board and permitted experiment.

## Run the frozen procedure

Use this case inside [67](67_hil.md). Run only the procedures and
replays rehearsed in [66](66_hil-rehearsal.md). Return missing support
to offline development and repeat rehearsal before a new measurement.

- Under [OWE-D030](../consumer-integration.md#blank-state-and-bench-ownership) keep a separate
  driver record per extension and setup. Do not import qualification
  from TEDS, SensorCore or another profile, or extend these measurements
  to a consumer's reader, topology or workload.

- Apply the [soak limits](ASSURANCE.md#read-only-soak) independently
  to the selected setup. Require a separate write-soak grant, bounded
  plan and per-unit cycle budget as in [57](57_hil-programming.md).
  Reject reuse of observation or ordinary scratch permission offline.
  Apply 57's restoration preflight before any scratch operation.

- Use [bench admission and capture replay](ASSURANCE.md) for each reviewed extension.
  Use the [stage 33 runner](REUSE.md#tests-and-tools) with negotiated commands from the applicable
  integrations below. Replay their refusal fixtures offline. Validate this
  setup's transcript and captures with the stage 55 validator.
  Record [`uses`](../reports/index.md#conditional-scope) per measured row
  with its accepted backend and required integrations. Include 64 for
  optional profiles, 65 for overdrive and both for optional overdrive.
  For each programming row record a separate local read row with the
  same setup, profile, speed and backend. Match every review in `inputs`.

- Require a completed integration and an independent 54 **pass for that
  integration**. Match each optional profile to its completed producer
  and [64](64_profile-integration.md) row. Every overdrive trial also
  needs completed 45 and [65](65_overdrive-integration.md) evidence.
  Baseline overdrive needs no optional profile. A review of portable
  code alone leaves 58 blocked. Require 54 to accept the exact operation
  and profile revision, with the setup and speed of any 65 row. Require the
  applicable 36 or 37 verdict to accept the exact setup, profile, speed,
  operation and image. For writes require a programming verdict
  naming the assist, autonomous release proof, reviewed local read evidence
  and a passing nonprogramming load test for this setup. No prior baseline
  campaign is required. Reject substitution of another alternative,
  standard-speed evidence for overdrive or a read-only audit for writes.
  Test all three offline. No physical EPROM pulses here.

- Enforce [bench authorization](../verification.md#bench-authorization).
  Keep extended profiles and every irreversible operation separately scoped.
  Recheck expiry, revocation and replacement. Redact private identifiers.
  Report only the tested driver setup, with no consumer qualification.
- Create one qualification row per exact part, bus mode and environment. Begin
  with passive identification, boundaries and disallowed-command checks. Test supported normal
  storage only within the bench grant.
- Use the [line envelope and per-part power table](SILICON.md#copy-admission)
  at the exact speed. Substitute that part's current, voltage, timing
  origin and hold in the stage 57 measurement procedure. Refuse a
  switched-assist programming row while its [handoff limit](SILICON.md#copy-admission)
  is open. Require
  [profile-specific corroboration and whole-unit grants](EVIDENCE.md)
  including recovery and restoration. For ordinary maintenance repeat
  the [expected-unit and restore checks](57_hil-programming.md) with
  the selected profile's evidence. Refuse an unsupported conditional
  edit. Keep unresolved source gates closed.
- For unsupported power, authentication or irreversible functions, verify safe refusal using
  host simulation. Never exercise irreversible operations as part of routine qualification.
- Use only the exact profile reviewed in 54 and backend reviewed in 36 or 37. Reapply the
  workload and electrical acceptance criteria written in prompts 55–57 to the selected
  configuration independently. Before a separately permitted scratch
  operation require an independent check of the matching local read
  measurements and soak. Keep that read row in this report under the
  same setup, profile, speed and image. Stage 59 owns final qualification
  of both rows. Keep device-specific limits and write permissions distinct.

## Verification and exit criteria

Check the [66](66_hil-rehearsal.md) extension refusal results for the
tested candidate. No EPROM path may reuse a copy-power qualification.
An unresolved prerequisite leaves that operation unqualified.

Compare measured traces with profile-specific literal vectors. Record unsupported
configurations and uncertainty per part. A single compatible sample cannot qualify a
manufacturer family.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

Check the [private grant](../verification.md#bench-authorization) for this fixture and action first. Separate measurements from simulations.

## Checkpoint and report

List the delivered `hil-extended` artifacts in `docs/reports/prompt_58.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
