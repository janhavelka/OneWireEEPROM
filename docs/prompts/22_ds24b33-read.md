# 22 — Read original DS24B33 memory independently

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Original DS24B33 and public API**. Type: **software**.
Prerequisites: [21](21_audit-ds2431.md).
Produces: `ds24b33-read`.
Consumes: `audit-ds2431`.

## Objective and boundaries

Implement the original DS24B33 read path and its 512-byte address space using the shared
synchronous driver. Keep variant-specific behavior explicit.

[Requirements](FULL_COVERAGE.md) · OWE-R003, OWE-R004, OWE-R008, OWE-R009, OWE-R011, OWE-R012

## Source audit

Review the original device columns in the stage 3 DS24B33 datasheet, its Read Memory flowchart
and the migration note linked by `docs/device-protocol-reference.md`.

## Complete implementation work

- Validate exact profile and startup conditions, frame both address bytes and handle crossings
  between 32-byte pages and across 0x00FF. Support the full ordinary range through 0x01FF.
- Invalidate any scratchpad and address evidence affected by a memory read. Reject DS2431
  control operations without bus traffic.
- Reuse the stage 16 range traversal, including a two-byte read at 31
  over two blocks under one borrowed lease and deadline. Share only
  identical protocol steps. Preserve DS2431 behavior and exclude
  unreviewed DS24B33A and DS2433 aliases.
- Reject out-of-range addresses before transmission. Model the silicon masking high address
  bits and the scratchpad reload from memory, including the next-page effect at a page
  boundary. Keep invalidated staging unusable.
- Apply the stage 11 targeted participation and generation rules and the [read integrity
  contract](EVIDENCE.md). Retain separate evidence for raw reads, preimages and verification.
  Require two independently addressed full-page reads for D026 preservation,
  skip and verification. Use full-range timing under [Q022](../open-questions.md#silicon-questions).

## Verification and exit criteria

Prove ambiguous 23h selection cannot emit Read Memory. Invalidate the
comparison on one changed neighbor, a missing second selection or a
generation change after the second response. Never use a staging echo
as one of the reads.

Under [OWE-D029](../consumer-integration.md#blank-state-and-bench-ownership)
report an erased byte only with an exact original-part citation, otherwise
unknown. [Rev 6 pp. 8, 12–13](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=12)
do not establish an erased value. Compare a complete 512-byte all-FF image
with a short transfer and idle-high data after target loss. Test counts,
participation, integrity and generations independently of that metadata.
Never claim a payload CRC for Read Memory. Return no logical blank verdict
or initialization authority.

Test a read of 0x0200 cannot alias address zero and an interrupted read cannot
leave a valid copy token.

Exercise literal reads at both endpoints, the high-byte transition, all pages, short
callbacks, stale selections and one byte beyond capacity. Check the simulator models read side
effects independently.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_22.md` with the tested revision, source references,
delivered `ds24b33-read` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
