# 58 — Qualify additional profiles independently

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Hardware qualification**. Type: **physical**.
Prerequisites: [55](55_bench-protocol.md).
Produces: `hil-extended`.
Consumes: `bench-protocol`.

## Objective and boundaries

Extend the same evidence process to a selected optional part without inheriting another
profile’s results.

[Requirements](FULL_COVERAGE.md) · OWE-R003, OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R011, OWE-R013

## Source audit

Require the implemented profile, its source, tests and review from 40–54, plus an applicable
backend review. Inspect the specific board and permitted experiment.

## Complete implementation work

- Create one qualification row per exact alternative part, bus mode and environment. Begin
  with passive identification, boundaries and disallowed-command checks. Test supported normal
  storage only within the bench grant.
- For unsupported power, authentication or irreversible functions, verify safe refusal using
  host simulation. Never exercise irreversible operations as part of routine qualification.

## Verification and exit criteria

Compare measured traces with profile-specific literal vectors. Record unsupported
configurations and uncertainty per part. A single compatible sample cannot qualify a
manufacturer family.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Confirm fixture, action, scope and prior authorization before touching hardware. Record tool,
board and firmware revisions. Keep simulated observations separate from measured evidence.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_58.md` with the tested revision, source references,
delivered `hil-extended` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
