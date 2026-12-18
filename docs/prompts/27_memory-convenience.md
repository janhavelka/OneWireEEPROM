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

- Provide `readByte`, `writeByte`, `read`, `write`, `verify` and `update` behavior under the
  reviewed names. Expose bounded single-unit access for owners with narrow time windows.
  Reject a multi-unit request to that path before I/O. Route all helper mutations through the
  same range, profile and protection checks.
- Compare before programming an update. Distinguish bytes already equal, bytes copied,
  physical attempts and verified progress. Preserve one absolute deadline, failing unit
  offset, compare result, write effect, readback mismatch and cleanup evidence through the
  convenience API.
- Apply [whole-unit authority and corroboration](EVIDENCE.md) before
  preserving or skipping. Reject ambiguous memory access and conflicting
  second reads. Verify a helper cannot enter or replace explicit DS2431
  preparation or DS24B33 interrupted-copy recovery.
- Keep fill, typed value conversion and checksums outside the command engine. Implement the
  supported subset explicitly with documented byte order, fixed widths, alignment and behavior
  on failed reads. Do not depend on structure padding or host byte order.

## Verification and exit criteria

Test first and last bytes, zero length, an oversized single-unit request, a protected
neighbor, overlap, unaligned values and loss after two verified units. Exercise changed and
unchanged DS2431 rows and DS24B33 pages in one update for each profile. Confirm no redundant
copy and identical detailed faults through shortcut and explicit routes.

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
