# 23 — Verify DS24B33 scratchpad ranges and copy prerequisites

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Original DS24B33 and public API**. Type: **software**.
Prerequisites: [22](22_ds24b33-read.md).
Produces: `ds24b33-scratchpad`.
Consumes: `ds24b33-read`.

## Objective and boundaries

Construct DS24B33 scratchpad transactions according to the original device rules. Derive the
legal copy range separately from DS2431 row behavior.

[Requirements](FULL_COVERAGE.md) · OWE-R003, OWE-R004, OWE-R005, OWE-R007, OWE-R008, OWE-R009, OWE-R012

## Source audit

Read the stage 3 DS24B33 function flowcharts and `docs/device-protocol-reference.md` on read
side effects. Check `include/OneWireEEPROM/Crc.h`.

## Complete implementation work

- For original DS24B33 edits apply [OWE-D026](../device-profile-contract.md#first-two-profiles).
  Split at 32-byte boundaries. Authorize the entire affected page, obtain
  [two independent page reads](EVIDENCE.md#read-integrity-and-preservation)
  and merge caller bytes before staging the whole page at offset zero.
  Refuse insufficient scope before staging.
- Reuse [the stage 18 merge](REUSE.md#memory-and-profiles) with `nextUnit`'s
  full page and slice. Use the existing `crc16` accumulator. Compare raw
  TA1, TA2 and echoed bytes with the same byte checks where identical.
  Keep ending offset, flag masks, CRC availability and coverage for each
  transfer length in the DS24B33 `stageUnit`. Rerun the DS2431 CRC cases.
- Invalidate staged evidence after an intervening Read Memory or loss of the reserved session.
  Keep authorization private to the verified operation.
- Check the returned address against the unmasked staging address. Require the exact ending
  offset, clear PF and AA and the documented fixed bit. Reject a masked or mismatched address.
- Require the Write Scratchpad CRC-16 through offset 31, then read back the
  address, flags and all staged bytes. Read Scratchpad has no trailing CRC.
  Authorize only the verified complete page. Distinguish the driver policy
  from the device's legal 1–32 byte copies within a page (Rev 6, pp. 9–10, 20).
  Use the mandatory scratchpad check without adding any memory or
  participation reads before the copy.

## Verification and exit criteria

Exercise protocol fixtures ending at offsets 30 and 31. Only the latter
offers a write CRC, including a one-byte transfer starting at 31. Reject
stale tails, altered high address bits and a fictitious read CRC. Prove by
exact slot count that Read Scratchpad ends after the data. For an
ordinary one-byte edit verify full-page staging and neighbor preservation.
Reject both shorter fixtures as driver authorization, even with a valid
CRC. Assert zero memory commands for ambiguous 23h, no staging for a
disagreement on the second preimage or a grant excluding any exposed
neighbor, and no copy in any staging test.

Exercise every starting offset, one-byte edits, full pages, page crossings and the final
address. Inject stale staging, short packets, CRC faults and wrong authorization bytes. Prove
invalid evidence cannot reach copy.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

[Document and review the integrated changes](COMMON.md#deliver-and-review).

## Checkpoint and report

List the delivered `ds24b33-scratchpad` artifacts in `docs/reports/prompt_23.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
