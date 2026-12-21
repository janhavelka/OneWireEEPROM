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

- Start with a working standard-speed descriptor for borrowed sessions,
  time, reset, presence and bit slots. Add exact-count blocks, speed
  changes and terminal programming power as optional capabilities.
  Define maximum transmit and receive sizes, time units, terminal buffer
  release, cancellation points and recovery. Use the stage 5 status and
  effect types. Check a callback's phase, count and effect in one place
  before forwarding the result. No callback may retain borrowed buffers,
  re-enter or retry secretly.
- Supply one passive, bounded and non-reentrant owner callback for the
  [owner state](../architecture.md#proposed-transport-boundary): connection
  and configuration generations, cancellation and authority. Let the core
  call it at every checkpoint, including during a hold. Later stages read
  live owner state only through it.
- Use [`remaining`](REUSE.md#portable-core) for acquisition, waits and
  cleanup against one finite deadline. Bound wrap, tick conversion,
  stalled clocks and checked sums. Implement passive bounds
  for [D046](../consumer-integration.md#bounded-operations) with synthetic
  profiles. Distinguish total job time, one complete blocking call and
  total and longest uninterrupted intervals per resource. Include current,
  voltage, activation, hold and cleanup. Reject unknown or insufficient
  guarantees for the requested operation.
- Accept success only for a valid phase, exact counts and consistent effect evidence. Reject
  invalid or contradictory outcomes. If programming could have started, preserve uncertainty
  and finish the powered interval even on a malformed result.
- Expose explicit optional capabilities for triplet, shared master, speed,
  active pull-up (APU), switched assist and autonomous release. Reject a
  missing callback or contradictory flag before dispatch. For triplet
  accept a preferred branch and return both samples and direction taken
  from the same completed command. Preserve bit-slot fallback only before
  dispatch. Never replay a partly executed triplet.
- Implement the [master and power states](../architecture.md#shared-masters-and-power-states).
  Keep that state in the backend context. One passive query returns the
  master identity, generation, route, speed and assist state. The core
  compares captured generations and owns no separate master object.
  Bind each line to a master identity, channel and configuration epoch.
  Arbitrate across lines. Distinguish bridge reset from wire reset and
  invalidate cached speed, APU, assist and routing across the master.
  Require confirmed disarm before any reset. Permit only the authorized
  final slot while armed and no slots or resets while active or uncertain.
- Keep EPROM pulses out of this contract. No descriptor flag, copy assist
  or voltage argument can request one. [Stage 50](50_eprom-program.md)
  defines the separate [D035](SILICON.md#add-only-programming) interface
  in test support.

## Verification and exit criteria

Exercise absent callbacks, illegal sizes, partial and excess counts, impossible phases,
deadline overflow, stopped time and a second callback with reduced budget. Prove a one-tick
shortfall prevents dispatch and a malformed completion after the final slot cannot release
power early. Give the owner ample total time but too small a blocking
window. Require refusal, then repeat with sufficient time for the same call.

Reject unsupported triplet results, competing channel selection and an
armed reset. Use synthetic descriptors for the [ordinary masters](ENGINEERING.md#master-conformance).
Show that a copy-capable descriptor cannot request a pulse. Test failed disarm
and release reports separately. Leave the bridge model to 7 and pulses to 50.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

[Document and review the integrated changes](COMMON.md#deliver-and-review).

## Checkpoint and report

List the delivered `transport-contract` artifacts in `docs/reports/prompt_6.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
