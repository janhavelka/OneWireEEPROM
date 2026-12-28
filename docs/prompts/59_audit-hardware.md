# 59 — Reconcile traces with advertised capabilities

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Independent review**. Type: **audit**.
Prerequisites: [55](55_bench-protocol.md), [66](66_hil-rehearsal.md).
One of: [56](56_hil-observation.md), [57](57_hil-programming.md), [58](58_hil-extended.md).
Produces: `audit-hardware`.
Consumes: `bench-protocol`, `hil-rehearsal`.

## Objective and boundaries

Review every completed physical campaign among 56, 57 and 58 for this revision and list the campaigns that are absent.

[Requirements](FULL_COVERAGE.md) · OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R011, OWE-R013, OWE-R014

## Source audit

Reopen original captures, the stage 55 procedure and applicable results from 56–58. Review
instrument settings and the signed-off experiment scope.

## Run the frozen procedure

Use this case inside [67](67_hil.md). Run only the procedures and
replays rehearsed in [66](66_hil-rehearsal.md). Return missing support
to offline development and repeat rehearsal before a new measurement.

- Audit [OWE-D030](../consumer-integration.md#blank-state-and-bench-ownership) across every
  campaign. Reject swapped driver and consumer traces or grants in offline
  review. Keep TEDS and each product's evidence separate by owner,
  revision, fixture and workload. Remove any adapter interoperability
  or product qualification claim inferred from a driver measurement.

- Independently replay each [soak](ASSURANCE.md#read-only-soak) against
  the frozen worksheet. Recompute duration, workload, integrity, heap
  margins and console losses from original records. Reject a shortened
  run or relaxed threshold. Withhold acceptance for an observation with
  missing or failed soak evidence. If 56 is absent, record the gap. Check separate
  authority and per-unit budgets for any programming soak in 57 or 58.
  Reject a programming row if its matching observation from 56 or the
  local read row in 58 fails independent review.

- Copy all completed campaign rows and their producer revisions into
  [scope](../reports/index.md#conditional-scope). Put only rows with
  passing captures and margins in `accepted`. Require the matching
  read row there before accepting a programming row.

- For each available campaign rerun [stage 33 replay](REUSE.md#tests-and-tools) and the
  [stage 55 validator](ASSURANCE.md#capture-and-replay) offline at the
  recorded revisions. Independently decode ROMs, commands, observed
  voltage and timing envelopes from the originals. Compare the results
  with the tools' output. Verify that fixture conditions and firmware
  identity match each claim. Check mutation counts and backup evidence
  for writes.
- Correct overclaims in device and example matrices. Record missing write, overdrive or
  optional-device evidence separately. Reopen this audit when new traces arrive.
- Review at least one completed campaign from 56–58. Include every available campaign whether
  the first two parts or another profile supplied the initial evidence. Verify load
  measurements, deadline margins, disturbance and limitations on operations and environmental
  scope.

## Verification and exit criteria

Replay separate copies with a swapped part, stale boot and clipped timing
capture. Each must invalidate the affected claim. Unmeasured hardware
remains unqualified.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

Run [two independent reviews concurrently](DELEGATION.md#audit-stages). Reproduce findings and retest fixes.

## Checkpoint and report

List the delivered `audit-hardware` artifacts in `docs/reports/prompt_59.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
