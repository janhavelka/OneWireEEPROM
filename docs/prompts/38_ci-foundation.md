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

- Extend the existing workflow with the stage 2 host entry point,
  `scripts/check_package.py`, the isolated `tests/package_client` builds,
  stage 30 CLI tests and stage 33 runner suite. Reuse the
  [registered checks](REUSE.md#tests-and-tools) and compare executed test names and
  counts with the producer inventories. Include verified target build jobs
  when available. Preserve existing checks and revisions, pin new external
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

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

Record [terminal results for the exact candidate SHA](VERIFICATION.md#ci-ownership). Preserve triggers and checks.

## Checkpoint and report

List the delivered `ci-foundation` artifacts in `docs/reports/prompt_38.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
