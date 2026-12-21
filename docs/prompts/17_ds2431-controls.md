# 17 — Read DS2431 controls and evaluate protection

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **DS2431 and exact profiles**. Type: **software**.
Prerequisites: [16](16_ds2431-read.md).
Produces: `ds2431-controls`.
Consumes: `ds2431-read`.

## Objective and boundaries

Expose read-only control information and a conservative policy for admitting ordinary DS2431
writes. Keep irreversible changes in a separate path.

[Requirements](FULL_COVERAGE.md) · OWE-R003, OWE-R004, OWE-R008, OWE-R009, OWE-R012

## Source audit

Inspect the DS2431 register map, protection flowcharts and revision notes from stage 3.
Compare `docs/device-profile-contract.md` and `docs/device-protocol-reference.md`.

## Complete implementation work

- Use [`readEvidence`](REUSE.md#memory-and-profiles) for a dedicated
  0x0080–0x0087 control-row operation. Keep ordinary `read` bounded to
  data. Decode once into raw bytes, page controls, lock state, user or
  factory identification and uncertainty. Reuse this decoder for stage
  19 admission and stage 20 verification with fresh observations.
- Evaluate all pages touched before mutation. Reject protected, emulated EPROM and unresolved
  states for ordinary writes. Invalidate cached observations on replacement and reacquire
  relevant controls for each write.
- Keep reserved addresses outside operations. Never promote a control value to universal part
  identification.
- Decode the four protection bytes, copy-protection byte, factory field and conditional
  writability of both user bytes. Keep protection against changing page data distinct from
  authority to refresh the same bytes. An ordinary write remains denied on a protected page.
- Require [two independent full control-row reads](EVIDENCE.md#read-integrity-and-preservation)
  before admission. Treat an invalid factory pattern,
  differing reads or unknown lock provenance conservatively. Tie every admitted action to the
  same current binding and observed controls.

## Verification and exit criteria

Reject ambiguous 2Dh control access with no memory commands. Lose targeted
participation after the second matching read and return a refused admission. Confirm
that open controls and FFh data cannot establish D027 programming history.

Use independent fixtures with individually protected pages, a final register lock and both
documented factory-byte settings. Inject a single transient control bit error before
admission. A failed consistency check must refuse admission.

Check unlocked, protected, emulated, mixed-page and register-lock cases against literal
controls. Inject truncated reads, stale snapshots and unsupported revisions. Assert no
scratchpad or copy commands during inspection.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

[Document and review the integrated changes](COMMON.md#deliver-and-review).

## Checkpoint and report

List the delivered `ds2431-controls` artifacts in `docs/reports/prompt_17.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
