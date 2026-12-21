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

- Build the stage 26 client externally with CMake and public include paths
  only. Link `OneWireEEPROM::OneWireEEPROM`. Extend the [registered tests](REUSE.md#tests-and-tools)
  with the stage 25 case table at each reachable callback in diagnostics
  and every public ordinary memory route. Assert zero traffic for passive
  operations. Link the stage 7 fixture separately from the production
  target. Replace one device on a shared bus while preserving a second,
  then interleave an independent bus.
- Compile every public header in isolation and together. Link a minimal application against
  the portable target alone. Where reviewed sibling checkouts exist, also build a separate
  coexistence client with AT21CS11 and an I²C memory peer to catch macro, include and symbol
  collisions. Use a disposable directory with copied sources. Never build in or change a
  sibling checkout. Do not fetch them during normal builds.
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

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

[Document and review the integrated changes](COMMON.md#deliver-and-review).

## Checkpoint and report

List the delivered `native-qualification` artifacts in `docs/reports/prompt_28.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
