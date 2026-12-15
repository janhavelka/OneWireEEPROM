# 6 — Specify bounded 1-Wire callbacks and deadlines

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Bus and transport**. Type: **software**.
Prerequisites: [5](5_status-results.md).
Produces: `transport-contract`.
Consumes: `status-results`.

## Objective and boundaries

Build a framework-free, borrowed transport descriptor for one serialized owner. Leave physical
pins, scheduling and power hardware with the caller.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R006, OWE-R012

## Source audit

Read `docs/architecture.md`, `AT21CS11/include/AT21CS/Bus.h` and
`24Cxx/include/EEPROM24Cxx/Config.h`. Check the timed sequences from stage 3.

## Complete implementation work

- Specify borrowed session, reset and presence, bit slots, optional exact-count blocks, speed
  and terminal programming-power callbacks. Define maximum transmit and receive sizes, time
  units, terminal buffer release, cancellation points and recovery. No callback may retain
  borrowed buffers, re-enter or retry secretly.
- Carry a single finite deadline through acquisition, each wait and cleanup. Bound clock wrap,
  tick conversion, stalled clocks and checked sums. Admit an operation only when the owner can
  budget its worst case. Define how a caller queries bounds before I/O, initially against
  synthetic profiles.
- Report total time and longest non-preemptible intervals separately for the wire, CPU
  critical sections, powered hold and any upstream bridge bus. State current, voltage,
  activation, hold and cleanup requirements. Reject unknown or insufficient guarantees for
  operations that need them.
- Accept success only for a valid phase, exact counts and consistent effect evidence. Reject
  invalid or contradictory outcomes. If programming could have started, preserve uncertainty
  and finish the powered interval even on a malformed result.

## Verification and exit criteria

Exercise absent callbacks, illegal sizes, partial and excess counts, impossible phases,
deadline overflow, stopped time and a second callback with reduced budget. Prove a one-tick
shortfall prevents dispatch and a malformed completion after the final slot cannot release
power early.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_6.md` with the tested revision, source references,
delivered `transport-contract` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
