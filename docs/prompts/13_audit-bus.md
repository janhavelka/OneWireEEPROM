# 13 — Audit transport, discovery and power handling

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Independent review**. Type: **audit**.
Prerequisites: [5](5_status-results.md), [6](6_transport-contract.md), [7](7_fake-bus.md), [8](8_session-lifecycle.md), [9](9_reset-slots.md), [10](10_rom-search.md), [11](11_rom-selection.md), [12](12_programming-power.md).
Produces: `audit-bus`.
Consumes: `status-results`, `transport-contract`, `fake-bus`, `session-lifecycle`, `reset-slots`, `rom-search`, `rom-selection`, `programming-power`.

## Objective and boundaries

Independently review stages 5–12 using native evidence. Check each physical callback against
the guarantees required by both target parts.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R002, OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R012

## Source audit

Reread `docs/requirements.md`, `docs/architecture.md`, stage 3 sources, `tests/README.md` and
the actual transport, search and reservation code.

## Complete implementation work

- Trace ownership from first callback through every error exit. Reconstruct one multidrop
  search and one powered transfer independently of the simulator. Check units, bounds, stale
  generations and cancellation.
- Review the C++17 boundary and sibling API deviations. Look for imported AT21CS address
  rules, I²C acknowledgements, unbounded waits, board assumptions and hidden state.
- Reproduce defects, add failing cases before fixes and rerun affected suites. Keep electrical
  measurements open for hardware stages.

## Verification and exit criteria

Demonstrate negative tests for a lost responder, unexpected extra transfer, truncated power
hold and duplicate release. Require a clean native rerun and document any residual software
blockers.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Use independent reviewers to check original evidence and integrated behavior. Reproduce
findings before fixing them. Rerun the affected stage checks and record unresolved claims
separately.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_13.md` with the tested revision, source references,
delivered `audit-bus` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
