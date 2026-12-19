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

- Follow externally owned backend, Bus and Driver lifetime order. Keep live bus bindings
  non-copyable and non-movable. Validate descriptors without traffic. Distinguish a
  caller-held lease from one acquired by the library. Use one session
  path for both. Validate the borrowed scope and deadline without
  reacquiring the reservation or dispatching to the owner recursively.
- Separate the bus binding epoch from transient selection state and caller-supplied connection
  and configuration generations. A bus reset invalidates selection on that wire. A successful
  backend replacement or end invalidates old binding tokens. Preserve good bindings after
  invalid rebind attempts. Prevent a wrapped epoch from reviving stale handles.
- Reject reentry, active rebinds and unsafe teardown. Failed release must preserve enough
  state for explicit recovery and keep the affected bus unavailable until safe. Document
  reverse shutdown and how long the borrowed backend must remain live.
- Reserve the shared master before selecting a channel. Keep that lease
  through cleanup even between upstream transactions. Reject competing
  access and route changes. On bridge reset or lost configuration
  invalidate every attached selection, cursor, speed, APU and assist
  record. Compare captured generations to the shared master on use.
  Test both lines of the stage 7 bridge and verify the restored
  route and configuration before reuse. Preserve uncertain effects.

## Verification and exit criteria

Use two buses and two clients sharing one bus. Inject acquisition failure, nested access,
epoch exhaustion, a bus reset, stale selection and failed release. Assert one release per
acquired lease, no release of borrowed ownership, no stale handle reuse after rebind and no
cross-bus leakage. Under one borrowed lease select two ROMs in turn.
Allow an independent upstream transfer between commands while preventing
a channel change. Reject a wait that would need the held master.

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
