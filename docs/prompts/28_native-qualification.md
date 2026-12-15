# 28 — Exercise public API and fault handling from an external client

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Memory API and distribution**. Type: **software**.
Prerequisites: [26](26_audit-core.md), [27](27_memory-convenience.md).
Produces: `native-qualification`.
Consumes: `audit-core`, `memory-convenience`.

## Objective and boundaries

Make host verification reproducible outside the library source tree.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R002, OWE-R004, OWE-R005, OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R012

## Source audit

Check tests/README.md, the native workflow, docs/verification.md and the first-profile
evidence report.

## Complete implementation work

- Add an independent CMake consumer and table-driven fault campaigns for all public memory
  routes. Drive two devices on a shared fake backend, replace one generation, and interleave a
  second bus.
- Compile public headers individually and together with representative sibling consumers when
  available. Run strict C++17 and sanitizer configurations separately. Establish RAM and stack
  measurement baselines for a selected subset.

## Verification and exit criteria

Prove that a corrupted reference byte breaks a test, errors keep the first failing phase,
borrowed memory never escapes and no new operation enters a powered copy. Keep reproducible
seeds and minimize failures.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_28.md` with the tested revision, source references,
delivered `native-qualification` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
