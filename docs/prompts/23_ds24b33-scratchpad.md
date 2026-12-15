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

- Split at 32-byte scratchpad boundaries. Establish valid starting offsets and copy extent
  from the source. Preserve bytes outside each requested range and perform any required memory
  reads before staging.
- Validate TA1, TA2, ending offset, status flags, returned payload and the exact CRC coverage
  and availability for each transfer length.
- Invalidate staged evidence after an intervening Read Memory or loss of the reserved session.
  Keep authorization private to the verified operation.
- For a partial edit, obtain a trustworthy preimage of the entire affected page before
  staging. Check the returned address against the unmasked request. Require the exact ending
  offset, clear PF and AA and the documented fixed bit. Reject a masked or mismatched address.
- Only consume Write Scratchpad CRC-16 when the transfer reaches offset 31. Read Scratchpad
  returns no trailing CRC on this device. Read through the scratchpad end, verifying the
  staged range without assuming values for the unstaged tail. Copy only the requested start
  through the verified ending offset.

## Verification and exit criteria

Exercise writes ending at offsets 30 and 31, a stale unstaged tail, an altered high address
byte, a wrong ending offset and a valid one-byte copy at offset 31. Fail a trace that clocks a
fictitious read CRC.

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
