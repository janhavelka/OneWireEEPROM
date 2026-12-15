# 31 — Implement a borrowed ESP-IDF transport and example

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Firmware and consumers**. Type: **software**.
Prerequisites: [26](26_audit-core.md), [29](29_distribution.md), [30](30_shared-console.md).
Produces: `idf-backend`.
Consumes: `audit-core`, `distribution`, `shared-console`.

## Objective and boundaries

Deliver the first target backend outside portable sources, using an application-selected
board.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R002, OWE-R006, OWE-R008, OWE-R011, OWE-R012

## Source audit

Check the actual pinned ESP-IDF driver and peripheral implementation, the profile timing
evidence, examples/README.md and docs/tooling-plan.md.

## Complete implementation work

- Implement an optional adapter outside the portable sources and a thin `examples/esp_idf`
  shell using the stage 30 engine. Support reset, presence, bidirectional slots, search,
  cancellation, bounded waits and line recovery. Keep the line idle after setup until
  requested. Board profiles own pins, electrical limits and pull-ups.
- Support an optional, caller-configured connector hint where fitted. Check both polarities
  and reject conflicting pins. Treat disabled, logical absence and callback failure as
  distinct. Supply explicit probing when no hint exists. Leave debouncing and any periodic
  checks in the example owner.
- Derive the stage 6 timing bounds from pinned SDK paths, including scheduler ticks, interrupt
  masking, upstream contention, timeout and terminal buffer cleanup. Prove the final-slot
  handoff and uninterrupted hold for each advertised programming capability. Disable
  programming wherever that guarantee is missing.

## Verification and exit criteria

Link the ESP32-S3 example and a separate application from the distributed component with one
provider. Check S2, P4 and S31 individually under supported pinned SDKs. Record unavailable
targets separately. Exercise missing power, failed detection and expired deadlines before
dispatch. A clean link cannot establish electrical timing or hardware qualification.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_31.md` with the tested revision, source references,
delivered `idf-backend` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
