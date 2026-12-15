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

- Implement Match ROM with the entire ID in bus order. Define a bounded targeted presence
  check using search participation. A successful transmit alone gives no response evidence.
- Bind selection evidence to the session, current bus generation and observed device. Drop it
  on reset, replacement, failed selection or lost ownership.
- Keep broadcast selection out of memory mutation paths. Document the single-drop precondition
  for any Read ROM helper and reject unproven shortcuts.

## Verification and exit criteria

Select alternating devices with matching families. Remove one while another still answers
reset. Exercise bad CRC, selection failure halfway through, an old generation and an attempted
broadcast write. Inspect every emitted bit.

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
