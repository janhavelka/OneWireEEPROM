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

- Define session acquisition and release, reset with presence observation, bit slots, optional
  exact-count blocks, speed selection and a terminal programming-power operation. Document
  supported modes and callback context lifetime.
- Carry one finite time budget across callbacks. Define monotonic clock units, wrap limits,
  rounding, cancellation checkpoints and a stalled-clock escape. Reject unsupported timing and
  missing capabilities before dispatch.
- Specify terminal completion and buffer lifetimes. Forbid recursive use, hidden retries and
  queued use of borrowed buffers.

## Verification and exit criteria

Exercise null callbacks, impossible counts, unsupported speeds, clock wrap, expired budgets,
narrowing overflow and stalled time. Prove a reduced budget survives a second callback.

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
