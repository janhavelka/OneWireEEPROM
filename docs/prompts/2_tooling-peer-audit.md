# 2 — Map build and test conventions to this package

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Ecosystem and evidence**. Type: **software**.
Prerequisites: [1](1_ecosystem-core-audit.md).
Produces: `tooling-peer-audit`.
Consumes: `ecosystem-core-audit`.

## Objective and boundaries

Produce a reproducible baseline and a concrete tooling plan before adding features.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R011, OWE-R013

## Source audit

Read CMakeLists.txt, library.json, .github/workflows/ci.yml, tests/README.md and the sibling
example, version and deployment paths in SOURCE_MAP.md.

## Complete implementation work

- Establish the [CI ownership matrix](VERIFICATION.md#ci-ownership), including
  strict warnings, Debug, sanitizers and the selected GCC analyzer. Register
  the host entry point and pinned Doxygen job. Record gaps and their producers.

- Run the existing native tests and offline example. Inventory registration of sources,
  external consumers, version generation, platform wrappers, diagnostic commands and release
  checks in docs/tooling-plan.md.
- Choose shared example logic and board-local configuration. List supported compiler flags,
  SDK pins to verify and explicit absences. Identify one test path per acceptance claim.
- Define a reproducible host test entry point that discovers registered suites, fails on zero
  executed tests and runs in CI. Keep SDK and bench forecasts separate. Verify all examples
  and public Doxygen against the shipped headers as they land.
- Add a Doxyfile for the public headers that warns on undocumented members and enum values
  and fails on warnings, as the sibling libraries do. Document the command and record the
  Doxygen version. Warnings cannot establish that comments are correct; keep example
  compilation and declaration review.

## Verification and exit criteria

Rebuild from a clean directory, compile a minimal consumer of the umbrella header and verify
`RomId`, `crc8`, `crc16`, `familyCode` and `romCrcValid` stay accessible. Save commands,
actual results and the missing tool list.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_2.md` with the tested revision, source references,
delivered `tooling-peer-audit` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
