# 10 — Enumerate multidrop ROMs with bounded search

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Bus and transport**. Type: **software**.
Prerequisites: [9](9_reset-slots.md).
Produces: `rom-search`.
Consumes: `reset-slots`.

## Objective and boundaries

Implement read-only Search ROM enumeration with caller-provided capacity, deterministic
progress and explicit evidence of incomplete discovery.

[Requirements](FULL_COVERAGE.md) · OWE-R002, OWE-R008, OWE-R009, OWE-R012

## Source audit

Review the ROM search flowcharts from stage 3, `src/RomId.cpp`, `include/OneWireEEPROM/Crc.h`
and the all-zero example in `tests/README.md`.

## Complete implementation work

- Track the last discrepancy and branch direction per search. Consume each bit and its
  complement before choosing the branch. Bound passes, elapsed time and storage. Handle
  vanished responders without looping.
- Check ROM integrity and retain unknown families as observations. Distinguish a repeated
  search result from physically identical ROMs that the wire cannot resolve.
- Return a valid count and completeness flag. Treat buffer exhaustion or a topology change as
  incomplete.

## Verification and exit criteria

Test zero, one and several responders sharing long prefixes, a discrepancy near each end,
invalid CRC, all-zero data, duplicate output, disappearing devices and capacity one short.
Prove discovery emits no memory commands.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_10.md` with the tested revision, source references,
delivered `rom-search` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
