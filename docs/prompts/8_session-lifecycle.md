# 8 — Implement caller-owned bus sessions and teardown

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Bus and transport**. Type: **software**.
Prerequisites: [7](7_fake-bus.md).
Produces: `session-lifecycle`.
Consumes: `fake-bus`.

## Objective and boundaries

Make all devices on one physical line share a single reservation and programming hold while
independent lines stay isolated.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R006, OWE-R012

## Source audit

Compare `AT21CS11/include/AT21CS/Bus.h` and its README ownership section with
`docs/consumer-integration.md` and the stage 6 callback contract.

## Complete implementation work

- Follow the externally owned backend, Bus and Driver lifetime order. Make live bindings
  non-copyable. Validate the descriptor without bus traffic and distinguish a caller-held
  lease from one acquired by the library.
- Track binding generation, session ownership and cleanup state. Reject reentry, active
  rebinds and unsafe teardown. A failed release must leave enough state to recover explicitly.
- Document reverse shutdown, including when a borrowed backend must remain alive.

## Verification and exit criteria

Use two buses and two clients on one bus. Inject acquisition failure, nested access and failed
release. Assert exactly one release per acquired lease, no release of borrowed ownership and
no cross-bus state leakage.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_8.md` with the tested revision, source references,
delivered `session-lifecycle` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
