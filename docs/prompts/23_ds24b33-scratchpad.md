# 23 — Verify DS24B33 scratchpad ranges and copy prerequisites

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Original DS24B33 and public API**. Type: **software**.
Prerequisites: [22](22_ds24b33-read.md).
Produces: `ds24b33-scratchpad`.
Consumes: `ds24b33-read`.

## Objective and boundaries

Construct DS24B33 scratchpad transactions according to the original device rules. Derive the
legal copy range separately from DS2431 row behavior.

[Requirements](FULL_COVERAGE.md) · OWE-R003, OWE-R004, OWE-R005, OWE-R007, OWE-R012

## Source audit

Read the stage 3 DS24B33 function flowcharts and `docs/device-protocol-reference.md` on read
side effects. Check `include/OneWireEEPROM/Crc.h`.

## Complete implementation work

- For original DS24B33 edits apply [OWE-D026](../device-profile-contract.md#first-two-profiles).
  Split at 32-byte boundaries. Authorize the entire affected page, obtain
  [two independent page reads](EVIDENCE.md#read-integrity-and-preservation)
  and merge caller bytes before staging the whole page at offset zero.
  Refuse insufficient scope before staging.
- Validate TA1, TA2, ending offset, status flags, returned payload and the exact CRC coverage
  and availability for each transfer length.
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
stale tails, altered high address bits and a fictitious read CRC. For an
ordinary one-byte edit verify full-page staging and neighbor preservation.
Reject both shorter fixtures as driver authorization, even with a valid
CRC. Assert no staging for ambiguous 23h, a disagreement on the second
preimage or a caller grant excluding any exposed neighbor.

Exercise every starting offset, one-byte edits, full pages, page crossings and the final
address. Inject stale staging, short packets, CRC faults and wrong authorization bytes. Prove
invalid evidence cannot reach copy.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_23.md` with the tested revision, source references,
delivered `ds24b33-scratchpad` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
