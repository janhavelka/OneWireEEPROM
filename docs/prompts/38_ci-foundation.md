# 38 — Run the first two profile CI matrix

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Continuous integration**. Type: **ci**.
Prerequisites: [34](34_audit-software.md), [35](35_consumer-handoff.md).
Produces: `ci-foundation`.
Consumes: `audit-software`, `consumer-handoff`.

## Objective and boundaries

Establish a repeatable exact-commit check for the portable driver and every enabled consumer.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R010, OWE-R011, OWE-R013, OWE-R014

## Source audit

Inspect .github/workflows/ci.yml, tests and the build plan. Check current build logs before
changing jobs.

## Complete implementation work

- Reconcile all [owned jobs](VERIFICATION.md#ci-ownership) through the
  foundation, including strict conversions, Debug GCC analysis, ASan,
  UBSan, parser checks and SDK size evidence. For every completed 31
  and 32 row keep its producer SHA in [scope](../reports/index.md#conditional-scope)
  and record the SDK job on this exact candidate in `ci`. Include
  unadvertised backend rows here.

- Reconcile the [D024 matrix](VERIFICATION.md#backend-builds) and
  [structural CI](VERIFICATION.md#structural-ci) from 31–32. Require
  separate SDK-free and opt-in jobs, clean offline component selection,
  exact packed members and isolated clients. Verify PM-enabled builds,
  object and ELF checks, pinned interrupt configurations and negative
  fixtures. Report missing or unproved combinations individually.

- Extend native jobs for the actual host, archive, CLI and consumer tests. Include verified
  target build jobs when available. Preserve existing checks and revisions, pin new external
  dependencies, and isolate board tests from generic hosted runners.
- Record job URLs, toolchains and which profiles linked. Keep unavailable target paths
  explicit. Trigger only when needed and authorized.
- Verify the stage 2 [Doxygen 1.13.2 job](VERIFICATION.md#public-api-documentation)
  against the public header and guide inventories. Reproduce failure for
  an undocumented member, enum value and parameter independently.
  Recheck the production and reference guards, then check
  generated version drift, relocated package consumers and the
  complete host entry point, including prompt regression tests. Include actual packed
  PlatformIO and SDK consumers once available. Keep each unavailable target open.

## Verification and exit criteria

Verify terminal results on the actual commit and test that a broken profile fixture fails in
an isolated checkout. No earlier green run or skipped job can qualify a changed path.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Record the candidate SHA and terminal job outcomes. Preserve workflow triggers and checks.
Keep implementation, evidence review and Git ownership separate.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_38.md` with the tested revision, source references,
delivered `ci-foundation` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
