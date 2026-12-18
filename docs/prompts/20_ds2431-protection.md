# 20 — Isolate DS2431 permanent protection operations

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **DS2431 and exact profiles**. Type: **software**.
Prerequisites: [19](19_ds2431-program.md).
Produces: `ds2431-protection`.
Consumes: `ds2431-program`.

## Objective and boundaries

Provide explicit, separately authorized DS2431 protection operations in software. Exercise all
permanent transitions on simulated devices only.

[Requirements](FULL_COVERAGE.md) · OWE-R003, OWE-R004, OWE-R005, OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R012, OWE-R014

## Source audit

Trace the register programming restrictions from stage 3 and
`docs/device-profile-contract.md`. Compare the named irreversible methods in
`AT21CS11/include/AT21CS/AT21CS.h`.

## Complete implementation work

- Create `docs/irreversible-operations.md` for DS2431. Compare the
  [AT21CS11 guide](SOURCE_MAP.md#tooling-and-project-files). For each
  permanent operation cite primary revision and pages, exact target,
  affected bytes and permissions, preflight, separate grants, order,
  exposure, verification and ambiguous outcomes. Include D027 preparation
  versus activation, final copy lock, refusal tests and no replay.
  Keep examples simulation-only. Maintain this user guide and its tests
  with every later irreversible feature. Stage 60 verifies its export.

- Define separate typed requests for each substantiated permanent page or lock transition.
  Require explicit intent tied to the exact device, observed controls and intended effect.
  Firmware owns permission.
- Read current state, preserve unrelated bytes and respect documented fixed fields. Reject
  forbidden transitions, stale preconditions and unknown revisions before writing. Keep
  ordinary writes outside the control region.
- Verify resulting state with fresh reads. Report already-applied, indeterminate and verified
  outcomes distinctly. Block replay after uncertain programming.
- Follow [OWE-D027](../device-profile-contract.md#first-two-profiles).
  Keep activation disabled unless a separate owner-authorized operation
  programmed all four rows to FFh and recorded verified copies. Charge
  equal rows too. In the activation operation recheck the controls and
  obtain two fresh full-page FFh reads before staging the register row.
  Bind the four addresses and their completion and readback evidence to
  the target, generation and unchanged page. Authorize and report the
  preparation page separately from the activation register row and its
  [affected permissions](EVIDENCE.md#mutation-evidence-by-physical-unit).
  Require separate authority for the permanent change.
  Test a factory-looking all-FF page with no
  history, stale evidence, an interrupted row and a changed generation.
  Never erase silently. Once emulation is active, model the device AND
  behavior and reject requested 0-to-1 changes. Keep high-voltage EPROM
  programming separate.
- Handle permitted user bytes only through a dedicated register-row edit with an independently
  checked preimage. Preserve factory and frozen fields. Respect page write protection and
  separately gate any supported refresh. Require all intended user and protection settings to
  be finalized before the final copy lock.
- Reuse the stage 19 completion, generation and per-unit accounting rules. Never combine
  unrelated permanent changes or let a normal register edit trigger an additional lock.

## Verification and exit criteria

Reject swapped or repeated row records, an ordinary equal skip, reuse of
preparation permission for activation, a changed second page read and
ambiguous identity. Trace four simulated copies even on all-FFh input,
followed by no register change without the second grant.

Exercise one non-erased byte at the far end of the page, a user byte protected by the factory
setting, an irreversible transition blocked by the final lock and an ambiguous completion
after a simulated permanent change.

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
