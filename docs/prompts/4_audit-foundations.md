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

- Trace two independent examples, a read-only client and a maintenance owner, against
  [the reuse guide](REUSE.md). Check each shared step against stage 3,
  including where the profiles must diverge. Identify the owner of each
  state, failure and release. Remove duplicate layers that change no behavior.
  Recompute one scratchpad sequence per part without a generated table.
- Correct uncertain claims and missing requirements in the plan. Preserve the differences
  between family code, explicit profile and observed device.

## Verification and exit criteria

Rerun the baseline and compare coverage of each OWE requirement with the intended producer.
Require a specific evidence route for every remaining protocol assumption.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

Run [two independent reviews concurrently](DELEGATION.md#audit-stages). Reproduce findings and retest fixes.

## Checkpoint and report

List the delivered `audit-foundations` artifacts in `docs/reports/prompt_4.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
