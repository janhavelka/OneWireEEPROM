# 37 — Review Arduino adapter parity and resource lifetimes

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Independent review**. Type: **audit**.
Prerequisites: [32](32_arduino-backend.md), [33](33_bench-runner.md).
Produces: `audit-arduino`.
Consumes: `arduino-backend`, `bench-runner`.

## Objective and boundaries

Verify an Arduino consumer can inspect a sensor without implicit writes.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R006, OWE-R007, OWE-R008, OWE-R011, OWE-R012, OWE-R014

## Source audit

Inspect the actual PlatformIO package versions, backend configuration and the final example
startup path.

## Complete implementation work

- Check [diagnostics](CLI_CONTRACT.md#diagnostic-commands) in both Arduino
  shells, including heap units, observable loss and refusal of incomplete
  telemetry for soak qualification.

- Copy every completed stage 32 row and its producer revision into the
  [review scope](../reports/index.md#conditional-scope). List only passing
  rows in `accepted`. A read verdict cannot admit programming.

- Independently break and repeat the [structural checks](VERIFICATION.md#structural-ci)
  for both pinned boards and the bundled SDK. Check offline opt-in
  registration and rerun [master conformance](ENGINEERING.md#master-conformance).
  Record read and programming verdicts per profile, speed and image.
  Require the D023 board PFET, timed final slot and autonomous release
  under stall for the first programming trials. Reject a host-only stop
  or uncertain release. Without proof issue at most a read-only verdict.

- Check locks, waits, operation bounds, command framing and result preservation against the
  portable driver. Inspect setup and teardown for implicit discovery, unexpected output
  enable, blocked callbacks and stale context. Confirm resets and reconnects invalidate stale
  selections without silently selecting another ROM.
- Compare both single-device and multi-device shells with the compiled native CLI. Verify the
  same diagnostics, error and maintenance semantics for shared-wire and dual-wire examples.
  Inspect framework versions and any differences from the ESP-IDF path where available.
- Check each ESP32 timing hazard against the Arduino-ESP32 core's pinned ESP-IDF
  configuration: code and data placement while the flash cache is disabled, interrupt and ISR
  cache-safety options under that SDK's names, RMT symbol refill latency where RMT is used,
  CPU frequency changes under power management and flash activity on any other CPU core.
  Inspect the build objects wherever placement is relied on. Accept an equivalent proven bound
  in place of IRAM placement or a power-management lock. Leave loaded timing to measurement.
- Repack from a disposable checkout, inspect the archive and rebuild the isolated consumer
  with no source-tree fallback. Verify exactly one core per image and no dependency on test
  fixtures, adjacent libraries or the other firmware shell.

## Verification and exit criteria

Compare the compiled package identity in the Arduino shell with the
runner's expected version and full SHA. Reject a same-version revision
swap before dispatch using the [stage 29 generator](29_distribution.md)
on this stage's own inputs. Verify the actual firmware build separately.

Relink the selected examples from a clean directory and retain separate results by board.
Reproduce a line fault, wrong ROM and timeout through a controllable backend. Confirm
malformed commands and replayed requests do not program memory, and disabled power capability
fails before any programming attempt.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Use independent reviewers to check original evidence and integrated behavior. Reproduce
findings before fixing them. Rerun the affected stage checks and record unresolved claims
separately.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_37.md` with the tested revision, source references,
delivered `audit-arduino` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
