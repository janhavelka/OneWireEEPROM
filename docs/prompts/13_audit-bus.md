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

- Apply the [capability ledger](ASSURANCE.md#capability-ledger) to reviewed
  paths and refusals. Keep evidence levels in reports. Verify one owner
  per resource and one cleanup per acquisition on the basic slot path
  and with optional capabilities enabled. Follow [the shared calls](REUSE.md#portable-core)
  from search and targeting to reset and branch choice. With one fault
  injected, compare remaining time, first error and release in both paths.
  Flag independent copies of deadline, generation or power state logic.

- Trace ownership from first callback through every error exit. Reconstruct one multidrop
  search and one powered transfer independently of the simulator. Check units, bounds, stale
  generations and cancellation.
- Review the C++17 boundary and sibling API deviations. Look for imported AT21CS address
  rules, I²C acknowledgements, unbounded waits, board assumptions and hidden state.
- Start the [master mapping](ENGINEERING.md#master-conformance) for
  [stage 63](63_master-mapping.md). Independently trace stage 6 callbacks,
  triplets, shared leases, reset scope and all power states. Check read
  waveforms against every participant's conditional limits including
  uncertainty. Trace synthetic lock, wait, abort and quiescence paths and
  buffer release against a single deadline. Leave pinned SDK sources to 63. Supply reusable conformance
  cases for 31–32 and independent reruns in 36–37. Mark unproved paths
  unavailable. No SDK link or board is required here.
- Reproduce defects, add failing cases before fixes and rerun affected suites. Keep electrical
  measurements open for hardware stages.

## Verification and exit criteria

Demonstrate negative tests for a lost responder, unexpected extra transfer, truncated power
hold and duplicate release. Require a clean native rerun and document any residual software
blockers.
Reproduce the read-low, write-one and reset refusals in the mapping, a one-tick wait
overrun, indefinite lock and late access to returned storage. Reject
an armed reset, peer channel switch and host-only power release.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

Run [two independent reviews concurrently](DELEGATION.md#audit-stages). Reproduce findings and retest fixes.

## Checkpoint and report

List the delivered `audit-bus` artifacts in `docs/reports/prompt_13.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
