# 28 — Exercise public API and fault handling from an external client

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Memory API and distribution**. Type: **software**.
Prerequisites: [26](26_audit-core.md), [27](27_memory-convenience.md).
Produces: `native-qualification`.
Consumes: `audit-core`, `memory-convenience`.

## Objective and boundaries

Make host verification reproducible outside the library source tree.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R002, OWE-R004, OWE-R005, OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R012, OWE-R014

## Source audit

Check tests/README.md, the native workflow, docs/verification.md and the first-profile
evidence report.

## Complete implementation work

- Exercise the external client in strict Release with conversion and
  sign-conversion warnings as errors, Debug with GCC `-fanalyzer` and
  the nonrecovering ASan and UBSan job. Include failure cases in each.

- Build an external CMake client with public include paths only. Add table-driven diagnostic
  and mutation cases for every public ordinary-memory route. Use the stage 7 fixture
  separately from the production target. On a shared bus replace one device while preserving a
  second, then interleave an independent bus.
- Compile every public header in isolation and together. Link a minimal application against
  the portable target alone. Where reviewed sibling checkouts exist, also build a separate
  coexistence client with AT21CS11 and an I²C memory peer to catch macro, include and symbol
  collisions. Do not fetch them during normal builds.
- Run strict C++17 without exceptions or RTTI and separate sanitizer configurations. Document
  the selected profiles, static RAM per bus and device, stack estimates or
  measured maximum, toolchain and limits. Compare D046 workspace estimates
  for reads and edits with real use. A small read needs no whole-device
  image. Test safe reuse across two ports. Verify the core introduces no
  allocator, scheduler, CLI, SDK or test-runner dependency.

## Verification and exit criteria

Show a corrupted reference byte breaks a test, a short transfer cannot publish an invalid
prefix, the first failure survives cleanup, borrowed memory never escapes and the bus remains
exclusive through a powered copy. Register every case in Release as well as Debug. Missing
sibling or target tools cannot replace the independent native client.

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
