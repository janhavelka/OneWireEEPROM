# 20 — Isolate DS2431 permanent protection operations

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **DS2431 and exact profiles**. Type: **software**.
Prerequisites: [19](19_ds2431-program.md).
Produces: `ds2431-protection`.
Consumes: `ds2431-program`.

## Objective and boundaries

Provide explicit, separately authorized DS2431 protection operations in software. Exercise all
permanent transitions on simulated devices only.

[Requirements](FULL_COVERAGE.md) · OWE-R003, OWE-R004, OWE-R005, OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R012

## Source audit

Trace the register programming restrictions from stage 3 and
`docs/device-profile-contract.md`. Compare the named irreversible methods in
`AT21CS11/include/AT21CS/AT21CS.h`.

## Complete implementation work

- Define separate typed requests for each substantiated permanent page or lock transition.
  Require explicit intent tied to the exact device, observed controls and intended effect.
  Firmware owns permission.
- Read current state, preserve unrelated bytes and respect documented fixed fields. Reject
  forbidden transitions, stale preconditions and unknown revisions before writing. Keep
  ordinary writes outside the control region.
- Verify resulting state with fresh reads. Report already-applied, indeterminate and verified
  outcomes distinctly. Block replay after uncertain programming.

## Verification and exit criteria

Simulate every supported transition, conflicting locks, incorrect identity, missing intent,
stale controls, power loss and ambiguous verification. Assert startup, discovery, ordinary
writes and recovery can never trigger these transitions.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_20.md` with the tested revision, source references,
delivered `ds2431-protection` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
