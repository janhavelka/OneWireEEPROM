# 59 — Reconcile traces with advertised capabilities

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Independent review**. Type: **audit**.
Prerequisites: [55](55_bench-protocol.md).
One of: [56](56_hil-observation.md), [57](57_hil-programming.md), [58](58_hil-extended.md).
Produces: `audit-hardware`.
Consumes: `bench-protocol`.

## Objective and boundaries

Review every completed physical campaign among 56, 57 and 58 for this revision and list the campaigns that are absent.

[Requirements](FULL_COVERAGE.md) · OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R011, OWE-R013, OWE-R014

## Source audit

Reopen original captures, the stage 55 procedure and applicable results from 56–58. Review
instrument settings and the signed-off experiment scope.

## Complete implementation work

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

- Independently decode ROMs, commands, observed voltage and timing envelopes. Verify that
  fixture conditions and firmware identity match each claim. Check mutation counts and backup
  evidence for writes.
- Correct overclaims in device and example matrices. Record missing write, overdrive or
  optional-device evidence separately. Reopen this audit when new traces arrive.
- Review at least one completed campaign from 56–58. Include every available campaign whether
  the first two parts or another profile supplied the initial evidence. Verify load
  measurements, deadline margins, disturbance and limitations on operations and environmental
  scope.

## Verification and exit criteria

Replay the runner with a swapped part, stale boot and clipped timing capture. Each must
invalidate the affected claim. Unmeasured hardware remains unqualified.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Use independent reviewers to check original evidence and integrated behavior. Reproduce
findings before fixing them. Rerun the affected stage checks and record unresolved claims
separately.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_59.md` with the tested revision, source references,
delivered `audit-hardware` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
