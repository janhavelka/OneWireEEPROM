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

- Trace each delivered profile from the stage 26 registry through the
  [shared memory code](REUSE.md#memory-and-profiles). Check region bounds,
  `nextUnit` and protection against independent one-byte edit cases.
  In a separate pass examine power, cancellation, verification and read
  side effects. Trace the exact trigger and completion rule for each part.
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

Reuse the named stage 25 faults in `tests/support` with independently
derived expectations. For each distinct programming mechanism reproduce
a transient preservation error and a generation change after a possible
copy. Verify stale credentials cannot trigger an irreversible action.

Rerun all affected native profiles and the baseline suite. Demonstrate that an abbreviated
power hold, cross-region write or stale scratchpad fails its corresponding test.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

Run [two independent reviews concurrently](DELEGATION.md#audit-stages). Reproduce findings and retest fixes.

## Checkpoint and report

List the delivered `audit-conventional` artifacts in `docs/reports/prompt_44.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
