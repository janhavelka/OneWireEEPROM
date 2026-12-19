# 36 — Review ESP-IDF callback timing and shutdown

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Independent review**. Type: **audit**.
Prerequisites: [31](31_idf-backend.md), [33](33_bench-runner.md).
Produces: `audit-idf`.
Consumes: `idf-backend`, `bench-runner`.

## Objective and boundaries

Establish what the ESP-IDF transport can guarantee before a bench session.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R006, OWE-R008, OWE-R011, OWE-R012, OWE-R014

## Source audit

Trace the exact SDK and peripheral code behind reset, TX/RX completion, timing, power handoff,
timeout and teardown.

## Complete implementation work

- Replay stage 33 inputs offline through the ESP-IDF shell with controlled
  I/O. Compare its transcripts and [diagnostics](CLI_CONTRACT.md#diagnostic-commands)
  with the native engine. Check the shell calls [`findCommand` and
  `emitResult`](REUSE.md#clients-and-backends) through the same engine.
  Verify heap units, loss reporting and refusal of
  an incomplete soak record. Rebuild the packed integration guide's client.

- Copy every completed stage 31 row and its producer revision into the
  [review scope](../reports/index.md#conditional-scope). List only passing
  rows in `accepted`. A read verdict cannot admit programming.

- Rebuild the [pinned IDF matrix](VERIFICATION.md#backend-builds)
  including default and PM-enabled clients. Independently break and rerun
  the [structural checks](VERIFICATION.md#structural-ci). Verify local
  component registration, dependency pins and offline builds. Check the
  direct, shared and omitted source and link maps from 31. Repeat
  the [63 mapping tests](ENGINEERING.md#master-conformance) for this image.
- Record separate read and programming verdicts for each profile, mode
  and build. For the D023 candidate verify the actual board PFET control,
  final slot, independent hold clock and autonomous release under stall.
  Inject lost power confirmation and peer access. Missing proof permits
  at most a bounded read verdict and blocks programming trials in 57–58.

- Review every reachable wait from acquisition to callback completion and buffer release.
  Recompute the maximum sequential delays, scheduling margins, masked interrupt intervals and
  upstream occupancy. Compare the result with exposed bounds, including shortest and longest
  supported tick conversions. Recheck the stage 31 conformance gate: lock acquisition and
  every internal SDK wait are bounded, the peripheral is quiescent after a timeout, and no
  timeout or cancellation is reported while hardware can still access caller storage.
- Confirm no end, cancellation, disconnect, late interrupt or peer operation can preempt an
  admitted powered hold or touch an expired buffer. Verify disabled and faulty connector
  inputs cannot establish chip identity. Narrow advertised capabilities where bounds are
  missing.
- Check each ESP32 timing hazard against the pinned SDK and configuration: code and data
  placement while the flash cache is disabled, interrupt and ISR cache-safety options under the
  pinned SDK's names, RMT symbol refill latency where RMT is used, CPU frequency changes under
  power management and flash activity on any other CPU core. Inspect the build objects wherever
  placement is relied on. Accept an equivalent proven bound in place of IRAM placement or a
  power-management lock. Leave loaded timing to measurement.
- Recompute the backend's actual reset and slot waveform bounds and intersect them with every
  admitted profile's conditional limits, including for read-only use. Confirm incompatible
  combinations are rejected before traffic.
- Rebuild the example and independent ESP-IDF consumer from the stage 29 distribution
  inherited through stage 31. Inspect the final source selection and map for the intended
  backend and exactly one core. Trace any shared ESP32 helpers through
  the linked image and independently verify their bounds on each SDK revision.

## Verification and exit criteria

Compare the compiled package identity in the ESP-IDF shell with the
runner's expected version and full SHA. Reject a same-version revision
swap before dispatch using the [stage 29 generator](29_distribution.md)
on this stage's own inputs. Verify the actual firmware build separately.

Recheck each supported target separately and record unbuilt combinations. Inject missing
power, short deadlines and failed shutdown. Verify disabled operations fail before transfer,
late completions cannot revive invalid state and electrical limits still require measured
evidence.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

Run [two independent reviews concurrently](DELEGATION.md#audit-stages). Reproduce findings and retest fixes.

## Checkpoint and report

List the delivered `audit-idf` artifacts in `docs/reports/prompt_36.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
