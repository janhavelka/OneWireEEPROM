# 27 — Provide familiar byte and block memory helpers

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Memory API and distribution**. Type: **software**.
Prerequisites: [26](26_audit-core.md).
Produces: `memory-convenience`.
Consumes: `audit-core`.

## Objective and boundaries

Expose the useful 24Cxx and MB85RC convenience operations through the same verified transfer
path.

[Requirements](FULL_COVERAGE.md) · OWE-R004, OWE-R005, OWE-R006, OWE-R007, OWE-R008, OWE-R012

## Source audit

Compare 24Cxx BlockingMemory.h and MemoryHelpers.h, MB85RC.h and docs/peer-api.md with the
accepted synchronous driver.

## Complete implementation work

- Deliver readByte, writeByte, read, write, verify and update semantics under the reviewed
  names. Support bounded compare-before-program for unchanged data. Use one operation deadline
  and retain detailed failure results.
- Keep fill, typed value conversion and checksums outside the command engine. Implement the
  supported subset explicitly with byte order, fixed widths and alignment documented. Route
  every mutation through the ordinary region and protection checks.

## Verification and exit criteria

Prove no unnecessary copy on an unchanged row and identical failure reporting through helpers
and explicit transfers. Test end-of-region, a protected neighbor, zero length, memory
aliasing, unaligned values and loss after two verified units.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_27.md` with the tested revision, source references,
delivered `memory-convenience` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
