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
  Prove that the page stayed unchanged in between by exclusive ownership
  throughout or an owner content revision for that page. Any possible
  mutation invalidates the preparation, including one by another driver.
  Test a factory-looking all-FF page with no
  history, stale evidence, an interrupted row and a changed generation.
  Never erase silently. Once emulation is active, model the device AND
  behavior. Provide a separately authorized data edit for that page which
  accepts only 1-to-0 changes. Ordinary writes never reach it. Keep
  high-voltage EPROM programming separate.
- Handle permitted user bytes only through a dedicated register-row edit with an independently
  checked preimage. Preserve factory and frozen fields. Respect page write protection and
  separately gate any supported refresh. Require all intended user and protection settings to
  be finalized before the final copy lock.
- Reuse [`readEvidence` and `recordAttempt`](REUSE.md#memory-and-profiles),
  17's decoder and 19's completion and generation checks. Share verified
  staging and power steps only where the frames agree. Never call the
  ordinary equal-skip path for required preparation. Never combine
  permanent changes or let a register edit trigger an additional lock.

## Verification and exit criteria

Reject swapped or repeated row records, an ordinary equal skip, reuse of
preparation permission for activation, a changed second page read and
ambiguous identity. Modify a prepared page and restore it to FFh. Reject
its activation. Trace four simulated copies even on all-FFh input,
followed by no register change without the second grant.

Exercise one non-erased byte at the far end of the page, a user byte protected by the factory
setting, an irreversible transition blocked by the final lock and an ambiguous completion
after a simulated permanent change.

Simulate every supported transition, conflicting locks, incorrect identity, missing intent,
stale controls, power loss and ambiguous verification. Assert startup, discovery, ordinary
writes and recovery can never trigger these transitions.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

[Document and review the integrated changes](COMMON.md#deliver-and-review).

## Checkpoint and report

List the delivered `ds2431-protection` artifacts in `docs/reports/prompt_20.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
