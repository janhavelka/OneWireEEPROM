# 31 — Implement a borrowed ESP-IDF transport and example

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Firmware and consumers**. Type: **software**.
Prerequisites: [26](26_audit-core.md), [30](30_shared-console.md).
Produces: `idf-backend`.
Consumes: `audit-core`, `shared-console`.

## Objective and boundaries

Deliver the first target backend outside portable sources, using an application-selected
board.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R002, OWE-R006, OWE-R008, OWE-R011, OWE-R012

## Source audit

Check the actual pinned ESP-IDF driver and peripheral implementation, the profile timing
evidence, examples/README.md and docs/tooling-plan.md.

## Complete implementation work

- Implement a separate adapter and thin examples/esp_idf shell using the same bring-up engine
  as the Arduino example. Cover reset, presence, bidirectional slots, search, cancellation,
  finite waits and line recovery. Make pin, pull-up and electrical capabilities
  caller-supplied. Keep the bus idle after setup until requested.
- Prove callback completion, buffer lifetime and atomic last-slot to power handoff for each
  advertised capability. Disable programming where the backend cannot guarantee the
  transition. Record target-specific resource contention and timing assumptions.

## Verification and exit criteria

Link an ESP32-S3 example and compile supported P4/S31 configurations with exact SDK versions.
Test unsupported capability and expired deadline before traffic. Keep analyzer and current
measurements for the physical stages.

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
