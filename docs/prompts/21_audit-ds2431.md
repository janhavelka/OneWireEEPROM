# 21 — Audit DS2431 data and protection boundaries

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Independent review**. Type: **audit**.
Prerequisites: [14](14_exact-profiles.md), [15](15_driver-lifecycle.md), [16](16_ds2431-read.md), [17](17_ds2431-controls.md), [18](18_ds2431-scratchpad.md), [19](19_ds2431-program.md), [20](20_ds2431-protection.md).
Produces: `audit-ds2431`.
Consumes: `exact-profiles`, `driver-lifecycle`, `ds2431-read`, `ds2431-controls`, `ds2431-scratchpad`, `ds2431-program`, `ds2431-protection`.

## Objective and boundaries

Independently verify stages 14–20 against the DS2431 source and the shared ownership contract.
Limit execution to native software.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R003, OWE-R004, OWE-R005, OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R012

## Source audit

Read the original stage 3 DS2431 tables, `docs/verification.md`,
`docs/device-profile-contract.md`, public headers and actual driver and simulator sources.

## Complete implementation work

- Challenge the [OWE-D027 preconditions](../device-profile-contract.md#first-two-profiles).
  A matching read without programming history, stale authority or a missing
  row must never reach the irreversible command.
- Reconstruct a partial edit straddling a page and a control change from first principles.
  Compare every address, field, CRC range, authorization and power interval with captured
  traces.
- Check all ordinary entry points for control-region escapes, stale identity and accidental
  permanent changes. Verify readback covers preserved bytes and reported counts match caller
  ranges.
- Review public naming, synchronous behavior and error detail against the sibling evidence.
  Repair confirmed issues with focused regressions.
- Reproduce the complete D027 page preparation, emulated one-way edits and final copy-lock
  ordering. Challenge the evidence for preserved bytes and the timing origin independently of
  the simulator. Check owner-visible counts for rejected, attempted and uncertain units.

## Verification and exit criteria

Trace four distinct, charged FFh copies, fresh paired whole-page reads
and independent register authority under D027. Reject an equal skip,
one disagreeing read, a changed binding and a partial-row grant. Audit
D031 with zero memory commands under ambiguity and check that no probe
interrupts staging. Use the [read and risk rules](EVIDENCE.md).

Distinguish a verified all-FF capture, a lost target with a responding peer and a
transient bad preimage. Under [D029](../consumer-integration.md#blank-state-and-bench-ownership)
the bytes alone establish neither blank state nor preparation history.
Verify loss of completion cannot be disguised by matching readback.

Run a boundary sweep over all valid offsets and sizes plus one-past-end cases. Show that each
tampered scratchpad field prevents copy and a post-copy timeout retains uncertainty. Rerun the
full native suite.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Use independent reviewers to check original evidence and integrated behavior. Reproduce
findings before fixing them. Rerun the affected stage checks and record unresolved claims
separately.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_21.md` with the tested revision, source references,
delivered `audit-ds2431` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
