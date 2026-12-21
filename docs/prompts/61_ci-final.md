# 61 — Verify the integrated driver and distribution

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Continuous integration**. Type: **ci**.
Prerequisites: [38](38_ci-foundation.md), [60](60_documentation.md).
Produces: `ci-final`.
Consumes: `ci-foundation`, `documentation`.

## Objective and boundaries

Check the exact combined revision including all currently enabled optional profiles.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R010, OWE-R011, OWE-R013, OWE-R014

## Source audit

Review workflows, delivered examples and the selected feature matrix. Reconcile all additions
after 38.

## Complete implementation work

- Exercise the stage 60 release checklist against the exact candidate.
  Repeat the stage 29 two-revision identity test. Feed both builds to
  the stage 34 handshake test. Rerun stage 2's strict Doxygen job.
  Check packaged user guides and exclude the developer checklist.
  Report outstanding items without tagging or publishing.

- Regenerate both [candidate archives](VERIFICATION.md#candidate-archive-identity)
  with [the stage 29 checker](../../scripts/check_package.py). Run the
  [isolated client](../../tests/package_client/CMakeLists.txt) alone,
  then the stage 35 owner with matching test support.
  Reconcile the [CI matrix](VERIFICATION.md#ci-ownership). Require the
  exact advertised scope from 60, including all supporting rows, the
  applicable 36 or 37, 54 and 59 acceptances. Require SDK jobs for every
  delivered 31 and 32 row, advertised or not.
  Reopen 60 for unsupported claims. Deliver [release-candidate metadata](ASSURANCE.md#parser-and-build-assurance).

- Repeat the [stage 54 selection matrix](CONVENTIONS.md#static-profile-selection)
  for each enabled integration from 64 and 65, including isolated packages,
  examples and applicable target jobs. Check matching independent reviews
  by exact combination. Removing a feature must remove code, registry and
  command routes together without breaking the baseline.

- Run base-only, all available profiles and disabled-feature builds.
  Reuse the [workflow jobs](../../.github/workflows/ci.yml) reconciled
  in 38 and the [tests registered since then](REUSE.md#tests-and-tools).
  Confirm host CI still
  runs `scripts/check_repository.py` and
  `scripts/test_check_promptset.py`. Check native and package
  consumers, the stage 30 console, stage 33 replay, verified target
  jobs and metadata. Include stage 49 parser regressions and stage 55
  synthetic replay when delivered. Keep CI offline for bench cases.
  Audit artifact contents and license notices.
- Record exact commit results, fix regressions and repeat affected jobs. List missing SDK and
  physical combinations without weakening checks.

## Verification and exit criteria

Prove optional feature removal excludes the corresponding implementation. Confirm exact-SHA CI
status, archive identity and public compatibility with a clean client. Reopen if later work
changes inputs.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

Record [terminal results for the exact candidate SHA](VERIFICATION.md#ci-ownership). Preserve triggers and checks.

## Checkpoint and report

List the delivered `ci-final` artifacts in `docs/reports/prompt_61.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
