# 11 — Select a specific ROM and reject stale bindings

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Bus and transport**. Type: **software**.
Prerequisites: [10](10_rom-search.md).
Produces: `rom-selection`.
Consumes: `rom-search`.

## Objective and boundaries

Select one intended device on a shared wire without trusting a family byte, a cached search or
a bus-wide presence pulse.

[Requirements](FULL_COVERAGE.md) · OWE-R002, OWE-R008, OWE-R009, OWE-R012

## Source audit

Inspect `docs/device-profile-contract.md`, `docs/consumer-integration.md`,
`include/OneWireEEPROM/RomId.h` and both source ROM command flowcharts.

## Complete implementation work

- Apply [OWE-D028](CONVENTIONS.md#ownership-and-hot-plug-behavior). A reset
  attempt invalidates transient selections for every device on that wire.
  Exercise a failed reset with two bound devices and an unaffected second wire.
- Use [`checkTarget`](REUSE.md#portable-core) for a bounded stage 10
  search following the supplied ROM at every discrepancy. Reject a
  forced bit that differs. Never advance an inventory cursor. Keep
  `selectRom` separate. Call `resetLine` and send Match ROM with the
  complete `RomId` through `transferBlock`. A successful transmit alone
  gives no response evidence.
- Bind selection evidence to the session, current bus generation and observed device. Drop it
  on reset, replacement, failed selection or lost ownership.
- Keep broadcast selection out of memory mutation paths. Document the single-drop precondition
  for any Read ROM helper and reject unproven shortcuts.
- Define support or explicit rejection for Read ROM, Skip ROM and Resume per profile. Default
  to full Match ROM selection. Do not equate search count with a controlled single-drop
  topology. If implementing Resume, track the hardware resume flag separately from the active
  command and invalidate software trust after competing traffic, faults, generation or speed
  changes.
- Provide a bounded way to corroborate participation of the target ROM and check the owner
  generation on both sides of a transfer. Keep normal reset and reselection within a reserved
  operation possible. Reject stale, missing or inconclusive evidence for verification or
  mutation.
- Full Match ROM, search verification and a valid CRC cannot exclude physically identical
  ROMs. Where duplicates cannot be excluded, admit mutation only under an owner-declared
  uniqueness assumption or controlled isolation of the target, recorded with the binding.
  Refuse mutation while uniqueness is unresolved.

## Verification and exit criteria

Compare the targeted pass with enumeration on the same responders. Test
an unplugged target with a different responding ROM and an idle-high data phase. Exercise
a stale Resume after another selection and two responders producing a plausible wired-AND
value. Refuse shortcuts where support cannot be established.

Under one borrowed lease select two ROMs in turn.
Select alternating devices with matching families. Remove one while another still answers
reset. Exercise bad CRC, selection failure halfway through, an old generation and an attempted
broadcast write. Inspect every emitted bit. Simulate two identical ROMs with distinct storage:
selection evidence must not claim uniqueness, and mutation is refused without a declared
uniqueness assumption or controlled isolation.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

[Document and review the integrated changes](COMMON.md#deliver-and-review).

## Checkpoint and report

List the delivered `rom-selection` artifacts in `docs/reports/prompt_11.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
