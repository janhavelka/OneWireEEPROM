# 44 — Audit conventional EEPROM extensions against the original profiles

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Independent review**. Type: **audit**.
Prerequisites: [26](26_audit-core.md).
Resolved: [40](40_ds2430a.md), [41](41_family-23-eeprom.md), [42](42_ds28e07.md), [43](43_ds28ec20.md).
Produces: `audit-conventional`.
Consumes: `audit-core`, `profile-selection`.

## Objective and boundaries

Independently verify that code sharing has preserved each device’s command semantics and left
the first two profiles intact.

[Requirements](FULL_COVERAGE.md) · OWE-R003, OWE-R004, OWE-R005, OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R011

## Source audit

Reread prompts 40–43 and docs/device-profile-contract.md. Compare the exact primary diagrams
and tables with the generated command traces, including original DS2431 and DS24B33.

## Complete implementation work

- Start after all four extension dispositions are resolved. Record all
  four revisions in `inputs`. Include only completed producers in
  [scope](../reports/index.md#conditional-scope) and only passing rows
  in `accepted`. Verify every retirement against its owner decision.
  If all four are retired, verify the baseline and leave both sets empty.

- Review profile selection, region boundaries and protection in one pass. In a separate pass
  examine power, cancellation, verification and read side effects.
- Swap same-family fixtures and perturb one authorization field at a time. Fix confirmed
  defects in code and fixtures. Retain all unresolved silicon and physical evidence in
  docs/device-support.md.
- Check [EVIDENCE.md](EVIDENCE.md) against each mutation path. Audit DS2430A volatile versus
  locked register reporting, revision-specific power-up and hold times, protection boundaries
  and fresh authorization after a read side effect.

## Verification and exit criteria

Audit [copy admission](SILICON.md#copy-admission) and paired reads or
complete addressed CRCs for each profile. Reject a typical-only bound,
missing peer load, ambiguous read, inadequate neighbor authority and a
skip based on one unprotected response. Reconcile planned, attempted and
uncertain units against the wire traces.

Reproduce one transient preservation error and one generation change after possible copy for
each distinct programming mechanism. Verify stale credentials cannot trigger an irreversible
action.

Rerun all affected native profiles and the baseline suite. Demonstrate that an abbreviated
power hold, cross-region write or stale scratchpad fails its corresponding test.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Use independent reviewers to check original evidence and integrated behavior. Reproduce
findings before fixing them. Rerun the affected stage checks and record unresolved claims
separately.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_44.md` with the tested revision, source references,
delivered `audit-conventional` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
