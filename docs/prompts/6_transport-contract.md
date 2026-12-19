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
  Bind each line to a master identity, channel and configuration epoch.
  Arbitrate across lines. Distinguish bridge reset from wire reset and
  invalidate cached speed, APU, assist and routing across the master.
  Require confirmed disarm before any reset. Permit only the authorized
  final slot while armed and no slots or resets while active or uncertain.
- Keep the [D035 pulse interface](SILICON.md#add-only-programming) in
  test support for [simulation in 50](50_eprom-program.md). Ordinary
  drivers need no pulse data or handlers. Bind the voltage-specific
  capability to the physical path, profile, address, generation and
  reservation. Declare VPP range, current, temperature, rise/fall,
  pre-delay, pulse width, bounded autonomous shutoff, return to read
  voltage and verify delay with uncertainty. Separate arm, disarm,
  single trigger, observed return and verify-ready states. Report unsent,
  sent or possibly sent, duration bounds and release evidence separately.
  Exclude copy assist throughout. While armed permit only the reserved
  trigger or disarm. Block traffic and resets across the shared master
  until confirmed disarm without a trigger or verified safe return and
  elapsed verify delay after a possible pulse.
  Neither an ordinary copy callback nor a voltage argument can enable it.

## Verification and exit criteria

Exercise absent callbacks, illegal sizes, partial and excess counts, impossible phases,
deadline overflow, stopped time and a second callback with reduced budget. Prove a one-tick
shortfall prevents dispatch and a malformed completion after the final slot cannot release
power early. Give the owner ample total time but too small a blocking
window. Require refusal, then repeat with sufficient time for the same call.

Reject unsupported triplet results, competing channel selection and an
armed reset. Use synthetic descriptors for the [ordinary masters](ENGINEERING.md#master-conformance).
Refuse a pulse even on a copy-capable descriptor. Test failed disarm and
return reports separately. Leave the bridge model to 7 and pulse traces to 50.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

[Document and review the integrated changes](COMMON.md#deliver-and-review).

## Checkpoint and report

List the delivered `transport-contract` artifacts in `docs/reports/prompt_6.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
