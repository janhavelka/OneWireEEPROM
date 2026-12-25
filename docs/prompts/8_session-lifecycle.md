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
  caller-held lease from one acquired by the library. Use [`openSession`
  and `finishSession`](REUSE.md#portable-core) for both. Capture the
  binding epoch, deadline and ownership once. Check borrowed scope with
  stage 6's remaining budget. Never reacquire or queue to the same owner.
  Route all exits after acquisition through the same cleanup path.
  Define `BusConfig` and the borrowed lease here. Reuse the stage 6 deadline.
- Separate the bus binding epoch from transient selection state and caller-supplied connection
  and configuration generations. A bus reset invalidates selection on that wire. A successful
  backend replacement or end invalidates old binding tokens. Preserve good bindings after
  invalid rebind attempts. Prevent a wrapped epoch from reviving stale handles.
- Under [D053](../decisions.md#foundation-audit) keep bounded claims in
  caller storage on the single Bus for a physical route. Reserve a ROM
  for one driver, independent of profile or speed. Validate a move before
  relinquishing the old claim. Only the current claim's owner can free
  it within the matching bus epoch. Prevent stale release even if the
  same owner reuses the slot. A reset clears selection but preserves claims. Refuse
  teardown with live claims. On safe bus replacement invalidate old
  claims with the old epoch. Use synthetic owners here and real bindings at 15.
- Unlock an acquired lease once, and only after a confirmed safe state.
  Never unlock a borrowed one. If power release is unconfirmed, block
  the master. The acquirer retains its lease. Begin explicit recovery
  under that retained lease, or open a normal session if none is held.
  Confirm safe release through the backend before any reset.
  Standalone Bus recovery resets the wire and finishes. In
  [driver recovery](15_driver-lifecycle.md) the reset belongs to the
  targeted search in the same session. Only the outer call finishes.
  Stage 9 supplies `resetLine` and checks the admitted envelope.
- Reject reentry, active rebinds and unsafe teardown. Document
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
cross-bus leakage. Under one borrowed lease run two simulated client operations in turn.
Recover once from a failed release and reject a second unlock.
Test duplicate and exhausted claims, a failed move to an occupied ROM,
the same ROM on another route and stale teardown after slot reuse.
Have the same owner release and reclaim the same ROM without rebinding
the Bus. Show that the old release cannot be retained or that replaying
it leaves the new claim intact. A competing bind must still fail.
Assert no traffic and no loss of a valid claim on refusal.
Allow an independent upstream transfer between commands while preventing
a channel change. Reject a wait that would need the held master.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

[Document and review the integrated changes](COMMON.md#deliver-and-review).

## Checkpoint and report

List the delivered `session-lifecycle` artifacts in `docs/reports/prompt_8.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
