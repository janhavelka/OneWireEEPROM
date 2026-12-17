# P4 — Repair plan gates, CI ownership and checkers

Apply the [pre-promptset rules](README.md). Requires: [P2](P2_silicon-electrical.md),
[P3](P3_transport-backends.md).
Resolves: OWE-A063, A064, A067, A069, A070, A074, A126, A127, A128, A129, A131
and A132.

## Why

The checkers validate structure, not evidence. They accept a started stage
whose prerequisites never started, a COMPLETE template-only report, an invented
revision, an unrecorded alternative, a public header missing from the package
and framework headers in the portable core. Regression tests accept a
rejection for the wrong reason. Audits of optional work and firmware backends
are not tied to the claims they cover, the archive tested at 34 can predate
the API it exercises, and CI coverage has no stage-by-stage owner.

## Read first

[COMMON](../COMMON.md), [VERIFICATION](../VERIFICATION.md), the
[report format](../../reports/index.md), [SEQUENCE.json](../SEQUENCE.json),
stages 2, 13, 26–39, 44, 54–62, the three scripts in `scripts/`, the CI
workflow and the stages P3 added.

## Work

Preserve the [OWE-D025](../../decisions.md#p1-engineering-decisions)
split introduced by P3. Check all developer inputs in the checkout
independently of the consumer archive. Test missing required files in
each inventory and leakage of developer files into the archive.

1. **Capability states (A067).** Define per capability: code path bounded,
   target linked, bench admitted (with the P1 authorization record), measured
   and qualified. Stage 31 sets at most "target linked" for programming;
   stage 57 needs "bench admitted"; no flag bypasses a missing power guarantee.
2. **Conditional audit coverage (A063, A127).** Keep local completion with a
   partial product verdict. Record in each audit report the set of reviewed
   extensions, campaigns and backends with their revisions, and validate it.
   Every advertised firmware backend in 61 and 62 needs its matching 36 or 37
   review. Define how 44 handles a retired extension without treating CLOSED
   as COMPLETE.
3. **Archive identity (A126).** Make 29 deliver a reproducible packaging
   procedure. Stages 34, 35, 61 and 62 regenerate and verify the archive from
   their own candidate and record member and content identity.
4. **Capture and replay interface (A128).** Assign stage 55 a versioned
   capture format that correlates a runner session and operation with an
   electrical capture: firmware and fixture identity, units, resolution,
   uncertainty and completeness. Test clipped, mismatched, missing and stale
   captures synthetically.
5. **CI ownership (A064).** Give each producing stage the CI job for what it
   adds (sanitizer and debug builds at 25 and 28, consumers and archive at 29,
   runner at 33, SDK builds at 31 and 32), with 38 and 61 reconciling the
   matrix. Add `-Wsign-conversion` and a sanitizer job. A canceled or pending
   run never counts. Do not change workflow triggers.
6. **Promptset checker (A069, A129).** Add structured report fields for the
   selected alternative and evidence, detect template-only reports, validate
   commit objects where Git is available, check COVERAGE ranges and stage
   references outside dependencies, and keep reopening rules consistent with
   COMMON. Give each error a stable identifier and assert it in every negative
   regression fixture; build fixtures that break one invariant only.
7. **Repository checker (A070, A131, A132).** Require every public header and
   production source in the package inventory, extend the framework-include
   check to `.c`, `.hpp` and known SDK paths with reviewed exceptions, reject
   duplicate keys in `library.json`, check that exclusions do not remove a
   required member, and require a nonempty source register whose referenced
   IDs exist.
8. **Assurance additions (A074).** Add bounded fuzz regressions for the CLI,
   runner and redirection parsers, a selected static analyzer, per-target size
   records and a release-candidate metadata step that changes neither tags nor
   publication.

## Verify and exit

- New regression fixtures fail for the intended reason and pass after the
  change. Promptset, regression and repository checks pass.
- The sequence, index, handoffs, progress, coverage and package list agree.
