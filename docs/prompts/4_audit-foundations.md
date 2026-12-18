# 4 — Audit peer alignment and first-profile evidence

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Independent review**. Type: **audit**.
Prerequisites: [1](1_ecosystem-core-audit.md), [2](2_tooling-peer-audit.md), [3](3_first-profile-evidence.md).
Produces: `audit-foundations`.
Consumes: `ecosystem-core-audit`, `tooling-peer-audit`, `first-profile-evidence`, `sibling-parity`.

## Objective and boundaries

Check the initial engineering plan before any public API commitment.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R003, OWE-R006, OWE-R007, OWE-R009, OWE-R012, OWE-R013, OWE-R014

## Source audit

Reopen the original peer declarations, vendor evidence and the existing OWE decisions. Trace
every proposed departure from CONVENTIONS.md.

## Complete implementation work

- Reconcile `docs/peer-api.md` with all three pins and the [minimum inventory](PARITY.md).
  Challenge omissions, template deviations and missing acceptance cases.

- Check sharing, ownership and result semantics against two independent caller examples.
  Recompute one scratchpad sequence per part without using a generated table.
- Correct uncertain claims and missing requirements in the plan. Preserve the differences
  between family code, explicit profile and observed device.

## Verification and exit criteria

Rerun the baseline and compare coverage of each OWE requirement with the intended producer.
Require a specific evidence route for every remaining protocol assumption.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Use independent reviewers to check original evidence and integrated behavior. Reproduce
findings before fixing them. Rerun the affected stage checks and record unresolved claims
separately.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_4.md` with the tested revision, source references,
delivered `audit-foundations` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
