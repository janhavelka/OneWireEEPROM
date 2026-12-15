# 32 — Build the PlatformIO and Arduino integration

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Firmware and consumers**. Type: **software**.
Prerequisites: [26](26_audit-core.md), [30](30_shared-console.md).
Produces: `arduino-backend`.
Consumes: `audit-core`, `shared-console`.

## Objective and boundaries

Deliver an independent PlatformIO path with the same public commands and results.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R006, OWE-R008, OWE-R011, OWE-R012

## Source audit

Audit the peer PlatformIO definitions, TMP1x2/scripts/pio.cmd and actual selected
Arduino-ESP32 transport source. Check whether an existing backend can be shared privately.

## Complete implementation work

- Provide examples/01_basic_bringup_cli and examples/02_multi_device_cli with board-supplied
  resources, shared CLI and explicit transport capability flags. Reuse an existing verified
  implementation when its pinned toolchain permits it. Record dependency versions and
  licensing.
- Map backend errors, contention, cleanup and tick conversions without rounding past the
  caller deadline. Refuse write capability on targets lacking the required uninterrupted
  programming transition.

## Verification and exit criteria

Link a stock supported ESP32-S3 development profile. Compare native and Arduino console
transcripts for the same fake errors. Test timeout conversion at zero, one tick, wrap and
maximum. Distinguish a linked binary from bus qualification.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_32.md` with the tested revision, source references,
delivered `arduino-backend` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
