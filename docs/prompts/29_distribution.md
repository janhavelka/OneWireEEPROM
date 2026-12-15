# 29 — Verify version and standalone package consumers

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Memory API and distribution**. Type: **software**.
Prerequisites: [26](26_audit-core.md).
Produces: `distribution`.
Consumes: `audit-core`.

## Objective and boundaries

Make a clean consumer able to select the driver with the same version across build systems.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R010, OWE-R011, OWE-R013

## Source audit

Inspect library.json, CMakeLists.txt, the existing CI workflow and sibling Version.h
generation in SOURCE_MAP.md.

## Complete implementation work

- Keep one version authority. Generate or check Version.h from it and validate CMake,
  PlatformIO and ESP-IDF component source parity. Add independent consumer builds, optional
  selection and a clean archive test.
- Pack a deliberately dirty disposable copy. Exclude local evidence, generated outputs and
  private files. Build directly from the unpacked artifact without falling back to an adjacent
  clone.

## Verification and exit criteria

Tamper with one version, temporarily omit a required file and add an untracked source in
disposable fixtures. Show the checks reject a mismatched release and no consumer compiles the
library twice.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_29.md` with the tested revision, source references,
delivered `distribution` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
