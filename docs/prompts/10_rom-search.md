# 10 — Enumerate multidrop ROMs with bounded search

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Bus and transport**. Type: **software**.
Prerequisites: [9](9_reset-slots.md).
Produces: `rom-search`.
Consumes: `reset-slots`.

## Objective and boundaries

Implement read-only Search ROM enumeration with caller-provided capacity, deterministic
progress and explicit evidence of incomplete discovery.

[Requirements](FULL_COVERAGE.md) · OWE-R002, OWE-R008, OWE-R009, OWE-R012

## Source audit

Review [ADI AN187](https://www.analog.com/en/resources/app-notes/1wire-search-algorithm.html)
version 1.1, the ROM search flowcharts from stage 3, `src/RomId.cpp`,
`include/OneWireEEPROM/Crc.h` and the all-zero example in `tests/README.md`.

## Complete implementation work

- Implement the AN187 search behavior: last discrepancy, last family discrepancy and the
  last-device flag, with one-based bit indexes in which a last discrepancy of zero means no
  pending branch. Another internal representation is acceptable if it passes the same
  boundary tests. Consume each bit and its complement before choosing the branch. Bound
  passes, elapsed time and storage. Handle vanished responders without looping. Family target
  and skip setup and hardware triplet acceleration are optional.
- When a triplet is offered, compare both samples and the actual direction
  against the [slot path](ENGINEERING.md#master-conformance). Test all four
  pairs and both preferences. At a discrepancy require the requested branch,
  otherwise require the forced branch or stop for no participants.
  On 11 stop the slot path after the two samples. Account for the
  [bridge's third slot](ENGINEERING.md#master-conformance) without
  crediting a branch or sending another bit. Inject busy status with
  plausible DIR and prove that it cannot establish completion.
  Reject stale or inconsistent status, timeout and channel change without
  advancing the cursor or replaying a possibly emitted branch.
- Distinguish normal Search ROM (F0h) from Conditional Search (ECh), which stage 47 needs for
  the DS28E04-100. Admit ECh only where a profile documents it. Never resume or report a
  conditional result as a complete inventory.
- Check ROM integrity and retain unknown families as observations. Repeated search output
  cannot prove physical uniqueness, because the wire cannot resolve physically identical ROMs.
  Never report discovery as proof that a ROM is unique.
- Return a valid count and completeness flag. Treat buffer exhaustion or a topology change as
  incomplete.
- Test each bit and complement pair. Distinguish a shared prefix, a discrepancy and no
  participants. Retain the raw ROM for diagnostics even when its ordinary CRC fails. Keep a
  profile-specific validation path for the DS28E04-100 exception in stage 47. Never make an
  invalid or unresolved observation selectable for mutation.
- Bind any resumable cursor to its bus, speed, generation, search command and any filter.
  Give an exact-fit result a complete flag only after the final branch is known. A scan is an
  observation over time, without an atomic topology guarantee.

## Verification and exit criteria

Include capacity zero, exact fit, a cursor resumed on another bus, a disappearing last branch
and unsolicited replacement between passes. Reject a stuck-low all-zero ROM even when its
mathematical CRC passes.

Test zero, one and several responders sharing long prefixes, a discrepancy near each end,
invalid CRC, all-zero data, duplicate output, disappearing devices and capacity one short.
Prove discovery emits no memory commands. Under [OWE-D029](../consumer-integration.md#blank-state-and-bench-ownership)
test an idle-high line, vanished responder and valid ROM. None supplies
erased-value evidence, a logical blank verdict or initialization authority.

Test the AN187 boundaries: discrepancies at bits 1 and 64, the zero last-discrepancy sentinel,
the last family discrepancy and the last-device flag after the final branch. Refuse a
conditional cursor resumed as a normal search. Simulate two identical ROMs with distinct
storage and check that discovery never claims the ROM is unique.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_10.md` with the tested revision, source references,
delivered `rom-search` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
