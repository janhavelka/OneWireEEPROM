# 32 — Build the PlatformIO and Arduino integration

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Firmware and consumers**. Type: **software**.
Prerequisites: [26](26_audit-core.md), [29](29_distribution.md), [30](30_shared-console.md).
Produces: `arduino-backend`.
Consumes: `audit-core`, `distribution`, `shared-console`.

## Objective and boundaries

Deliver an independent PlatformIO path with the same public commands and results.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R006, OWE-R008, OWE-R011, OWE-R012

## Source audit

Audit the peer PlatformIO definitions, TMP1x2/scripts/pio.cmd and actual selected
Arduino-ESP32 transport source. Check whether an existing backend can be shared privately.

## Complete implementation work

- Provide `examples/01_basic_bringup_cli` and `examples/02_multi_device_cli` using the shared
  console and board-supplied resources. Exercise two ROMs sharing a wire and two independent
  lines under one owner. Reuse an existing optional backend where compatible. Record
  dependencies, versions and licensing.
- Keep optional active-high or active-low connector detection independent from reset presence
  and targeted ROM verification. Cover disabled and faulty detection, reconnection and
  owner-controlled polling without an internal worker.
- Map errors, contention and cleanup to the stage 6 bounds. Check tick conversion at zero,
  sub-tick, wrap and maximum values. Include every sequential wait, critical section and
  mandatory hold. Refuse programming where the uninterrupted transition or hold cannot be
  guaranteed.

## Verification and exit criteria

Pack a dirty disposable copy with the managed PlatformIO installation. Compare every member to
the intended export list and build a separate client using only the unpacked package. Link
both examples for S3, then S2 where supported, with separate target results. Check the Windows
wrapper on Windows and report unavailable tools. Compare compiled console transcripts under
the same injected failures. Do not count a native build as an Arduino link.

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
