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

- Read documented bytes at 0x0080–0x0087 through a dedicated operation. Retain raw values
  alongside decoded page controls, lock state, user or factory identification and any
  uncertainty.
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
participation after the second matching read and refuse staging. Confirm
that open controls and FFh data cannot establish D027 programming history.

Use independent fixtures with individually protected pages, a final register lock and both
documented factory-byte settings. Inject a single transient control bit error before
admission. A failed consistency check must prevent staging.

Check unlocked, protected, emulated, mixed-page and register-lock cases against literal
controls. Inject truncated reads, stale snapshots and unsupported revisions. Assert no
scratchpad or copy commands during inspection.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_17.md` with the tested revision, source references,
delivered `ds2431-controls` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
