# 18 — Stage and verify complete DS2431 rows

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **DS2431 and exact profiles**. Type: **software**.
Prerequisites: [17](17_ds2431-controls.md).
Produces: `ds2431-scratchpad`.
Consumes: `ds2431-controls`.

## Objective and boundaries

Prepare an aligned eight-byte row and validate its scratchpad evidence in the active session.
Keep Copy Scratchpad unreachable in these staging tests.

[Requirements](FULL_COVERAGE.md) · OWE-R003, OWE-R004, OWE-R005, OWE-R007, OWE-R008, OWE-R009, OWE-R012

## Source audit

Consult the DS2431 Write Scratchpad and Read Scratchpad diagrams from stage 3, `src/Crc.cpp`
and `tests/README.md`.

## Complete implementation work

- Give staging no [OWE-D027](../device-profile-contract.md#first-two-profiles)
  preparation credit. Stage 20 owns the preparation record.
- Use [`nextUnit` and `readEvidence`](REUSE.md#memory-and-profiles) and
  the stage 17 decoder. Check the whole request and protection before
  staging. Keep the merge pure. Copy the checked row to bounded scratch
  and replace only the caller slice. Do not fetch it again in `stageUnit`.
- Give DS2431 `stageUnit` an aligned address and complete intended row.
  Check returned TA1, TA2, ending offset, partial and authorization flags,
  echoed data and applicable CRC-16. Reuse [`crc16`](../../include/OneWireEEPROM/Crc.h)
  across fragments. Derive coverage, inversion and order per command.
- Scope verified authorization data to this row, session and ROM. Discard it on faults and
  cancellation.
- Authorize the complete row and [corroborate it twice](EVIDENCE.md#read-integrity-and-preservation)
  under the same reservation before merging. Compare the
  verified staged bytes with the intended row, including untouched bytes. Reject a stale
  generation or disagreement before authorization.
- For the normal row require the full aligned transfer, expected low three ending bits, clear
  PF and AA and documented fixed bits. Check the Write Scratchpad CRC against the bytes sent
  and the Read Scratchpad CRC against its `AAh` command byte, the returned
  fields and bytes. Both are inverted CRC-16 with the low byte first.
  Withhold short or misaligned CRC framing under [Q018](../open-questions.md#silicon-questions).
  Do not insert memory or participation reads between staging and copy.

## Verification and exit criteria

Reject ambiguous identity without memory traffic. Reject caller-only
authority, a missing second preimage
and any short scratchpad fixture even with a plausible CRC. Show that
staging an FFh row creates no preparation credit.

Inject one damaged preimage read with an intact CRC on the later staged transfer. Prove that
this cannot silently program the damaged neighbor. Test cancellation or a generation change
between scratchpad verification and authorization.

Use independent literal traces for every starting offset, the final row and a page crossing.
Corrupt each authorization field, payload and CRC separately. Reject short frames and verify
preserved neighbours.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

[Document and review the integrated changes](COMMON.md#deliver-and-review).

## Checkpoint and report

List the delivered `ds2431-scratchpad` artifacts in `docs/reports/prompt_18.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
