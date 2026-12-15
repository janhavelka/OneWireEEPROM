# 19 — Program and verify DS2431 data across rows

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **DS2431 and exact profiles**. Type: **software**.
Prerequisites: [18](18_ds2431-scratchpad.md).
Produces: `ds2431-program`.
Consumes: `ds2431-scratchpad`.

## Objective and boundaries

Complete ordinary synchronous DS2431 programming, including partial progress reporting and
preservation of unaffected bytes.

[Requirements](FULL_COVERAGE.md) · OWE-R003, OWE-R004, OWE-R005, OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R012

## Source audit

Review the Copy Scratchpad diagram and silicon timing notes from stage 3,
`docs/architecture.md` and the verified stage 12 and 18 traces.

## Complete implementation work

- Preflight the whole request and each uninterrupted copy interval. Issue authorization using
  the freshly verified scratchpad fields. Preserve the lease and required power through
  completion for the selected revision.
- Check documented completion evidence and read back the full affected row. Count verified
  caller bytes separately from physical row bytes. Stop at the first uncertain unit and do not
  replay it.
- Expose the verified write operation and explain known unchanged, partial, mismatched and
  uncertain results.

## Verification and exit criteria

Inject faults before authorization, at the final slot, during hold and on readback. Test the
A1 timing distinction, a changed neighbour, cancellation between rows and a second-row
mismatch after a verified first row.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_19.md` with the tested revision, source references,
delivered `ds2431-program` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
