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
- Implement Match ROM with the entire ID in bus order. Define a bounded targeted presence
  check using search participation. A successful transmit alone gives no response evidence.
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

Test an unplugged target with a different responding ROM and an idle-high data phase. Exercise
a stale Resume after another selection and two responders producing a plausible wired-AND
value. Refuse shortcuts where support cannot be established.

Select alternating devices with matching families. Remove one while another still answers
reset. Exercise bad CRC, selection failure halfway through, an old generation and an attempted
broadcast write. Inspect every emitted bit. Simulate two identical ROMs with distinct storage:
selection evidence must not claim uniqueness, and mutation is refused without a declared
uniqueness assumption or controlled isolation.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_11.md` with the tested revision, source references,
delivered `rom-selection` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
