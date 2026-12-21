# 15 — Bind synchronous device instances and track health

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **DS2431 and exact profiles**. Type: **software**.
Prerequisites: [14](14_exact-profiles.md).
Produces: `driver-lifecycle`.
Consumes: `exact-profiles`.

## Objective and boundaries

Implement device lifetime against an externally owned Bus. Separate configured identity,
observed presence, initialization and transport health.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R002, OWE-R007, OWE-R008, OWE-R009, OWE-R012, OWE-R014

## Source audit

Read `AT21CS11/include/AT21CS/AT21CS.h`, `24Cxx/include/EEPROM24Cxx/Types.h`,
`MB85RC/include/MB85RC/MB85RC.h` and `docs/architecture.md`.

## Complete implementation work

- Apply [OWE-D028 and D032](CONVENTIONS.md#ownership-and-hot-plug-behavior).
  Test OFFLINE refusal with zero wire activity, neutral probes on absence
  and fault, and explicit recovery after confirmed power release. Invalidate
  selections across the wire, verify the target and generations before READY
  and preserve uncertain writes across recovery.
- Verify [D032](CONVENTIONS.md#status-and-settings) with a const client
  and an exact member type check for `SettingsSnapshot getSettings() const`
  by value. Compare the peer getters. Check availability and generations
  before bind and after initialization, disconnect, rebind and end.
  Retain an old snapshot across changes. Require no aliasing, I/O,
  timestamp, counter or health changes from the getter.
- Implement bus-silent `bind`, explicit `initialize`, read-only `probe`,
  `recover` and `end`. Compose `begin` from `bind` and `initialize`.
  Define `Config` here with ROM, exact profile, DS2431 marking, uniqueness
  assurance and health thresholds. `recover` starts with stage 8 bus recovery.
  Use the [stage 8 session and stage 11 `checkTarget`](REUSE.md#portable-core)
  for active checks. Centralize passive epoch and generation comparison
  so diagnostics can use it without touching the wire. Reject invalid
  configuration changes without disturbing the current binding. Retain the
  configured ROM and profile through temporary absence. Recheck the binding epoch and targeted
  presence before restoring trust.
- Update health once at the tracked operation's exit. A composed call
  must not count the same fault twice. Expose cached settings, last
  status, last error, timestamps or explicit unavailability, and
  health counters. Define UNINIT, READY, DEGRADED and OFFLINE transitions separately from
  protocol phases. State failure thresholds, reset rules, saturation or wrap behavior and
  whether each counter tracks calls or physical transfers.
- Keep probes, validation errors and caller refusals neutral to tracked transport health.
  Distinguish absence, a valid read with mismatched data and an actual transport fault.
  Passive health alone cannot suppress an explicit recovery or permit an unsafe write.
- Document synchronous limits, non-reentrancy and externally scheduled use. Firmware owns
  reconnection and retry policy. A bus-wide presence indication never proves a specific ROM.
  Recovery cannot replay an earlier mutation.

## Verification and exit criteria

Test invalid rebind, absent startup, probe neutrality, threshold edges, counter overflow,
disconnect, replacement, return of the original ROM, failed recovery and reverse shutdown.
Ensure getters generate no traffic and a reset clears selection without forgetting the
configured ROM.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

[Document and review the integrated changes](COMMON.md#deliver-and-review).

## Checkpoint and report

List the delivered `driver-lifecycle` artifacts in `docs/reports/prompt_15.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
