# 59 — Reconcile traces with advertised capabilities

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Independent review**. Type: **audit**.
Prerequisites: [56](56_hil-observation.md).
Produces: `audit-hardware`.
Consumes: `hil-observation`.

## Objective and boundaries

Check the read-only campaign and every later physical result available for this revision.

[Requirements](FULL_COVERAGE.md) · OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R011, OWE-R013

## Source audit

Reopen original captures, the stage 55 procedure and applicable results from 56–58. Review
instrument settings and the signed-off experiment scope.

## Complete implementation work

- Independently decode ROMs, commands, observed voltage and timing envelopes. Verify that
  fixture conditions and firmware identity match each claim. Check mutation counts and backup
  evidence for writes.
- Correct overclaims in device and example matrices. Record missing write, overdrive or
  optional-device evidence separately. Reopen this audit when new traces arrive.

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
