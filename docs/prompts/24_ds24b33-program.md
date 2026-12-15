# 24 — Program and verify original DS24B33 pages

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Original DS24B33 and public API**. Type: **software**.
Prerequisites: [23](23_ds24b33-scratchpad.md).
Produces: `ds24b33-program`.
Consumes: `ds24b33-scratchpad`.

## Objective and boundaries

Implement original DS24B33 writes with shared status reporting and device-specific power,
timing and completion checks.

[Requirements](FULL_COVERAGE.md) · OWE-R003, OWE-R004, OWE-R005, OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R012

## Source audit

Review stage 3 original DS24B33 electrical limits, scratchpad copy flowchart and migration
notes with `docs/device-profile-contract.md` and the stage 12 backend guarantees.

## Complete implementation work

- Check the remaining deadline, activation timing and available programming supply for each
  copy. Use the exact returned authorization and never insert a memory read between verified
  staging and copy.
- Retain the reservation through the powered interval and completion check. Read back the
  affected range and verify preserved data. Carry progress across pages and stop on the first
  failure.
- Update public capability evidence for the original part only. Reject unsupported controls
  and revisions.

## Verification and exit criteria

Run literal traces for partial, aligned, cross-page and full-image writes. Inject unavailable
power, late switching, cancellation during hold and a second-page failure. Check no retry
occurs and the first verified page remains accounted for.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_24.md` with the tested revision, source references,
delivered `ds24b33-program` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
