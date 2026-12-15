# 62 — Audit release readiness and remaining work

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Independent review**. Type: **audit**.
Prerequisites: [39](39_baseline-review.md), [54](54_audit-extensions.md), [61](61_ci-final.md).
Produces: `final-independent-audit`.
Consumes: `baseline-review`, `audit-extensions`, `ci-final`.

## Objective and boundaries

Close the engineering review for the actual subset and state what remains unqualified.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R002, OWE-R003, OWE-R004, OWE-R005, OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R010, OWE-R011, OWE-R012, OWE-R013

## Source audit

Re-read every active prompt, OWE decision and requirement, including optional and blocked
rows. Trace every claimed device to its own evidence.

## Complete implementation work

- Independently inspect transport cleanup, profile selection, mutation outcomes, public
  conventions, adapter boundaries and package claims. Repair confirmed issues, then repeat
  applicable earlier checks including stage 61 for changed inputs.
- Produce a per-operation verdict and list remaining gates with exact resumption inputs.
  Preserve this promptset and all progress. Do not tag, publish or edit consuming products.

## Verification and exit criteria

Require an independently reproduced baseline, exact CI results and no unexplained
discrepancies. A review may finish with a partial product verdict. Reopen on any newly
completed scope.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Use independent reviewers to check original evidence and integrated behavior. Reproduce
findings before fixing them. Rerun the affected stage checks and record unresolved claims
separately.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_62.md` with the tested revision, source references,
delivered `final-independent-audit` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
