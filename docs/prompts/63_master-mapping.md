# 63 — Map the portable contract to real 1-Wire masters

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Original DS24B33 and public API**. Type: **software**.
Prerequisites: [6](6_transport-contract.md), [13](13_audit-bus.md), [25](25_cross-profile-faults.md).
Produces: `master-mapping`.
Consumes: `transport-contract`, `audit-bus`, `cross-profile-faults`.

## Objective and boundaries

Map every callback, power state and failure to real masters before the portable API is settled.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R002, OWE-R003, OWE-R006, OWE-R007, OWE-R008, OWE-R011, OWE-R012, OWE-R013

## Source audit

Read the [master sources and comparison cases](ENGINEERING.md#master-conformance),
[bridge contract](../architecture.md#shared-masters-and-power-states),
[stage 13 audit](13_audit-bus.md) and both stage 25 profiles. Inspect
each primary datasheet, SDK and component at the exact revision under
review. Record revision, pages or symbols and lines, and access gaps.

## Complete implementation work

- Publish a matrix with separate columns for GPIO bit-bang, RMT, raw UART,
  DS2482-100, DS2482-800, DS2484 and DS2480B. Generate the row inventory
  from the actual stage 6 descriptor and results. Cover bounds queries,
  clock and delay, leases, reset/presence and line faults, slots, optional
  blocks, triplet, speed, power, cancellation, recovery and teardown.
- Link each row to the [actual bus function](REUSE.md#portable-core)
  and the stage 13 conformance case. Reuse the stage 7 fake and 25 fault
  table to exercise the mapping. Preserve independent source expectations.
  Hand those case names to 31 and 32 for backend-specific reruns.
- For every pair identify the primitive or bounded composition, state
  transitions, dispatch and completion evidence, failure mapping, timing
  extrema, resource occupancy and source. Mark unsupported capabilities
  explicitly. Record where an independent observation or external circuit
  is necessary. Map upstream failure before and after acceptance, partial
  count, missing status, stuck busy, reset, late completion and cleanup loss.
- Trace master arbitration, channel readback, route loss, configuration
  invalidation and reinitialization. Distinguish APU, armed assist, possible
  trigger, active hold, disarm, autonomous release and uncertain power.
  Apply [D033](SILICON.md#copy-admission) and separately deny [D035](SILICON.md#add-only-programming)
  without a complete voltage-specific interface. A host stop command alone
  cannot bound release. Keep all unproved modes disabled.
- Recheck [56](56_hil-observation.md) against the matrix. Specify what
  the matching 36 or 37 review and 55 worksheet must supply. Leave
  actual links, measurement and private grants to their owning stages.

## Verification and exit criteria

Compare both baseline profiles against the two [conformance tests](ENGINEERING.md#master-conformance)
for every candidate, even read-only. Derive conditional extrema from
primary evidence. Reproduce rejected rows with native fixtures, including
a nominal timing pass with failing uncertainty, an SDK wait past deadline,
a stalled host and lost bridge state. Compare accelerated and slot search.

Check complete matrix coverage against stage 6. Fix contract gaps and
rerun affected reviews and traces. Any unresolved mandatory requirement
blocks settlement at 26. Optional omissions and limits that only hardware
needs, such as the [handoff limit](SILICON.md#copy-admission), require a
tested refusal and stay with their backend stage.
This mapping establishes no backend implementation or hardware result.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

[Document and review the integrated changes](COMMON.md#deliver-and-review).

## Checkpoint and report

List the delivered `master-mapping` artifacts in `docs/reports/prompt_63.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
