# 1 — Compare memory APIs and single-wire ownership

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Ecosystem and evidence**. Type: **software**.
Prerequisites: None.
Produces: `ecosystem-core-audit`.
Consumes: None.

## Objective and boundaries

Choose the smallest familiar API that preserves the current portable foundation.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R006, OWE-R007, OWE-R009, OWE-R010, OWE-R012

## Source audit

Inspect the actual AT21CS11, 24Cxx and MB85RC paths in SOURCE_MAP.md, then compare
docs/architecture.md and include/OneWireEEPROM at the checked-out revision.

## Complete implementation work

- Produce docs/peer-api.md with an operation-by-operation adopt, adapt or omit table for
  initialization, discovery, geometry, byte and block access, verification, errors and
  recovery.
- Trace one read and a failed multi-unit write per peer. Record which methods perform traffic,
  the lifetime of borrowed storage and what reset invalidates. Check the existing CRC and ROM
  helpers as public compatibility inputs.
- Resolve the synchronous driver versus optional owner jobs explicitly. Keep the three peers
  read-only.

## Verification and exit criteria

Record each inspected SHA and header symbol. Walk through two ROMs sharing one bus, two
independent buses and a timeout after Copy Scratchpad. Identify exactly where AT21CS and I²C
semantics cease to apply.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_1.md` with the tested revision, source references,
delivered `ecosystem-core-audit` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
