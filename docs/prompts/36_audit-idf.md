# 36 — Review ESP-IDF callback timing and shutdown

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Independent review**. Type: **audit**.
Prerequisites: [31](31_idf-backend.md), [33](33_bench-runner.md).
Produces: `audit-idf`.
Consumes: `idf-backend`, `bench-runner`.

## Objective and boundaries

Establish what the ESP-IDF transport can guarantee before a bench session.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R006, OWE-R008, OWE-R011, OWE-R012

## Source audit

Trace the exact SDK and peripheral code behind reset, TX/RX completion, timing, power handoff,
timeout and teardown.

## Complete implementation work

- Review each reachable wait including resource acquisition, scheduling, recovery and buffer
  release. Confirm a powered unit cannot be preempted by end, cancellation or another device.
  Narrow advertised capabilities if any bound is missing.
- Replay synthetic target logs and compare the example startup with the host console. Check
  that the selected target actually includes the intended backend.

## Verification and exit criteria

Rebuild each selected target, test missing power support, and identify which claims still
require a scope or electrical measurement. Verify all disabled bus operations fail before
transfer.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Use independent reviewers to check original evidence and integrated behavior. Reproduce
findings before fixing them. Rerun the affected stage checks and record unresolved claims
separately.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_36.md` with the tested revision, source references,
delivered `audit-idf` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
