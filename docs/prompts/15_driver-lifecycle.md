# 15 — Bind synchronous device instances and track health

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **DS2431 and exact profiles**. Type: **software**.
Prerequisites: [14](14_exact-profiles.md).
Produces: `driver-lifecycle`.
Consumes: `exact-profiles`.

## Objective and boundaries

Implement device lifetime against an externally owned Bus. Separate configured identity,
observed presence, initialization and transport health.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R002, OWE-R007, OWE-R008, OWE-R009, OWE-R012

## Source audit

Read `AT21CS11/include/AT21CS/AT21CS.h`, `24Cxx/include/EEPROM24Cxx/Types.h`,
`MB85RC/include/MB85RC/MB85RC.h` and `docs/architecture.md`.

## Complete implementation work

- Implement bus-silent bind, explicit initialize, combined begin, read-only probe, recover and
  end. Keep the configured ROM and profile through temporary absence. Recheck generation and
  targeted presence before restoring trust.
- Expose cached snapshot, last status and last error. Define passive UNINIT, READY, DEGRADED
  and OFFLINE transitions separately from operation phases. Count actual tracked transport
  attempts only.
- Document synchronous callback limits, non-reentrancy and externally scheduled use. Never
  replay a previous write during recovery.

## Verification and exit criteria

Test invalid configuration, absent startup, probe neutrality, transient fault, disconnect,
replacement, return of the original ROM, failed recovery and reverse shutdown. Ensure getters
generate no traffic.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_15.md` with the tested revision, source references,
delivered `driver-lifecycle` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
