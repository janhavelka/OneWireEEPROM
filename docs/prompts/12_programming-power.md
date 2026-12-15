# 12 — Protect the programming interval through cancellation

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Bus and transport**. Type: **software**.
Prerequisites: [11](11_rom-selection.md).
Produces: `programming-power`.
Consumes: `rom-selection`.

## Objective and boundaries

Implement the bus-level power primitive with synthetic timing requests before attaching it to
chip-specific copy commands.

[Requirements](FULL_COVERAGE.md) · OWE-R006, OWE-R007, OWE-R012

## Source audit

Review `docs/architecture.md` and `docs/device-profile-contract.md` against stage 3 timing,
current and final-slot diagrams. Inspect shared holds in `AT21CS11/include/AT21CS/Bus.h`.

## Complete implementation work

- Validate available power, activation latency, guaranteed hold time and remaining budget
  before authorizing a final slot. Require the backend to perform the timed handoff without a
  scheduling gap.
- Keep exclusive access for the entire required interval. Defer cancellation during the hold.
  Report uncertain programming separately from inability to confirm power release.
- Prevent resets, transfers and teardown on an unsafe line until explicit recovery confirms a
  safe state.

## Verification and exit criteria

Test just-short and exact budgets, missing capability, late activation, interrupted power,
cancellation on either side of authorization, a competing reset and failed release. Assert
timestamps and ownership from the simulator log.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_12.md` with the tested revision, source references,
delivered `programming-power` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
