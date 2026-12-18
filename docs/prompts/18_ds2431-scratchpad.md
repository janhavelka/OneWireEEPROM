# 18 — Stage and verify complete DS2431 rows

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **DS2431 and exact profiles**. Type: **software**.
Prerequisites: [17](17_ds2431-controls.md).
Produces: `ds2431-scratchpad`.
Consumes: `ds2431-controls`.

## Objective and boundaries

Prepare an aligned eight-byte row and validate its scratchpad evidence in the active session.
Keep Copy Scratchpad unreachable in these staging tests.

[Requirements](FULL_COVERAGE.md) · OWE-R003, OWE-R004, OWE-R005, OWE-R007, OWE-R008, OWE-R012

## Source audit

Consult the DS2431 Write Scratchpad and Read Scratchpad diagrams from stage 3, `src/Crc.cpp`
and `tests/README.md`.

## Complete implementation work

- Track evidence for each explicitly programmed preconditioning row under
  [OWE-D027](../device-profile-contract.md#first-two-profiles). Scratchpad
  verification alone cannot prove that a page was programmed.
- Read and merge untouched bytes when the caller edits only part of a row. Check the entire
  request and protection state before staging. Keep scratch storage bounded.
- Send the aligned address and complete row. Check returned TA1, TA2, ending offset, partial
  and authorization flags, echoed data and applicable CRC-16 bytes. Derive covered bytes,
  inversion and order separately per command.
- Scope verified authorization data to this row, session and ROM. Discard it on faults and
  cancellation.
- Authorize the complete row and [corroborate it twice](EVIDENCE.md#read-integrity-and-preservation)
  under the same reservation before merging. Compare the
  verified staged bytes with the intended row, including untouched bytes. Reject a stale
  generation or disagreement before authorization.
- For the normal row require the full aligned transfer, expected low three ending bits, clear
  PF and AA and documented fixed bits. Check the Write Scratchpad CRC against the bytes sent
  and the Read Scratchpad CRC against the returned fields and bytes.
  Withhold short or misaligned CRC framing under [Q018](../open-questions.md#silicon-questions).
  Do not insert memory or participation reads between staging and copy.

## Verification and exit criteria

Reject ambiguous identity, caller-only authority, a missing second preimage
and any short scratchpad fixture even with a plausible CRC. Show that
staging an FFh row creates no preparation credit.

Inject one damaged preimage read with an intact CRC on the later staged transfer. Prove that
this cannot silently program the damaged neighbor. Test cancellation or a generation change
between scratchpad verification and authorization.

Use independent literal traces for every starting offset, the final row and a page crossing.
Corrupt each authorization field, payload and CRC separately. Reject short frames and verify
preserved neighbours.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_18.md` with the tested revision, source references,
delivered `ds2431-scratchpad` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
