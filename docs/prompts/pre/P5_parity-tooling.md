# P5 — Plan full sibling feature parity and tooling

Apply the [pre-promptset rules](README.md). Requires: [P1](P1_decisions.md),
[P4](P4_plan-gates-checkers.md).
Resolves: OWE-A080, A090, A091, A092 (configuration part), A094, A096, A097,
A098, A099 and A101.

## Why

The owner wants every feature of the sibling memory libraries (OWE-D019).
The plan copies their core memory API but drops helpers, diagnostics, soak
testing, documentation and release support, and it never checks parity.

## Read first

[OWE-D019](../../decisions.md), [CONVENTIONS](../CONVENTIONS.md),
[CLI_CONTRACT](../CLI_CONTRACT.md), [SOURCE_MAP](../SOURCE_MAP.md), stages 1, 2,
20, 27, 29, 30, 33, 38, 40, 50, 51, 55, 56, 59–62, and AT21CS11, 24Cxx and
MB85RC at their pinned revisions, read-only. The parity review in the
[audit record](../../audit-2026-12-16.md) lists the features found.

## Work

1. **Requirement and matrix (A090).** Add OWE-R014 from OWE-D019 with its
   acceptance evidence. Widen stage 1's adopt, adapt or omit table to API,
   helpers, CLI, examples, tests, documentation, tooling, CI, packaging and
   release, with a reason for every omission (for example current-address
   read, sleep, write-protect pin, ACK polling). Recheck the matrix in 26, 39
   and 62.
2. **Helpers (A091).** List the required helpers in stage 27: `fill`,
   `fillVerify`, `writeVerify`, `updateByte`, range CRC, and typed little- and
   big-endian integer and floating-point helpers. Decide public or example
   placement, byte order, failed-read behavior, deadlines and programming side
   effects, with tests for each. Every helper uses the verified transfer path.
3. **CLI diagnostics (A099).** Add to stage 30: passive transfer counters and
   assertions, console-loss counters, bounded stress and watch, whole-memory
   read self-test with CRC, `crc`, read-only protection and lock queries, and
   platform heap reporting in the firmware shells. Mutating diagnostics keep
   the exact-target maintenance controls.
4. **Soak (A096).** Add a bounded, read-only soak mode to the runner (33) with
   predeclared duration, workload, failure thresholds and heap and console
   telemetry, a dry run at 55, execution at 56 and review at 59. Write soaks
   need separate authority and cycle budget.
5. **Irreversible-operations guide (A097).** Stage 20 creates
   `docs/irreversible-operations.md` for DS2431; 40, 50 and 51 extend it; 60
   links and exports it.
6. **Project files (A098).** Assign SECURITY.md, an ESP-IDF integration guide
   (31) and a release checklist that authorizes nothing (60). Record deviations
   from the sibling template repository in stage 1.
7. **Documentation configuration (A092).** Specify the Doxyfile options and
   the pinned Doxygen version stage 2 and 38 now require.
8. **Version identity (A094).** Define the version grammar (prerelease kept),
   a development bump rule or package-time source identity, and a test that two
   revisions are distinguishable, for stage 29.
9. **Source map (A080) and conventions (A101).** Add the sibling files stages
   tell executors to inspect: HIL runners, Doxyfiles, `idf_component.yml`, CI
   workflows, package checkers, the IRAM check, IRREVERSIBLE_OPERATIONS.md and
   RELEASE_CHECKLIST.md at the pinned revision. Verify [OWE-D032](../../decisions.md#p1-engineering-decisions)
   in stages 5 and 15 and document the peers that use a different signature.

## Verify and exit

- Every sibling feature in the audit's parity review is planned by a named
  stage or omitted with a recorded reason. Promptset and repository checks pass.
