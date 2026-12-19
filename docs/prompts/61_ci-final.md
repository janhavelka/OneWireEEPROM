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
  Repeat the stage 29 two-revision identity test and strict Doxygen job,
  check packaged user guides and exclude the developer checklist.
  Report outstanding items without tagging or publishing.

- Regenerate both [candidate archives](VERIFICATION.md#candidate-archive-identity).
  Reconcile the [CI matrix](VERIFICATION.md#ci-ownership). Require the
  exact advertised scope from 60, including all supporting rows, the
  applicable 36 or 37, 54 and 59 acceptances and the matching SDK jobs.
  Reopen 60 for unsupported claims. Deliver [release-candidate metadata](ASSURANCE.md#parser-and-build-assurance).

- Repeat the [stage 54 selection matrix](CONVENTIONS.md#static-profile-selection)
  for each enabled integration from 64 and 65, including isolated packages,
  examples and applicable target jobs. Check matching independent reviews
  by exact combination. Removing a feature must remove code, registry and
  command routes together without breaking the baseline.

- Run base-only, all available profiles and disabled-feature builds. Confirm native and
  package consumers, console and replay tests, verified target jobs and metadata checks. Audit
  artifact contents and license notices.
- Record exact commit results, fix regressions and repeat affected jobs. List missing SDK and
  physical combinations without weakening checks.

## Verification and exit criteria

Prove optional feature removal excludes the corresponding implementation. Confirm exact-SHA CI
status, archive identity and public compatibility with a clean client. Reopen if later work
changes inputs.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Record the candidate SHA and terminal job outcomes. Preserve workflow triggers and checks.
Keep implementation, evidence review and Git ownership separate.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_61.md` with the tested revision, source references,
delivered `ci-final` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
