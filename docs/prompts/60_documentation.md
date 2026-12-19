# 60 — Finish the integration guide and capability ledger

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Release review**. Type: **software**.
Prerequisites: [35](35_consumer-handoff.md).
Produces: `documentation`.
Consumes: `consumer-handoff`.

## Objective and boundaries

Give a firmware author an accurate first-use path for the verified subset.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R003, OWE-R007, OWE-R009, OWE-R010, OWE-R011, OWE-R012, OWE-R013, OWE-R014

## Source audit

Check README.md, docs/device-support.md, docs/architecture.md, docs/consumer-integration.md
and current verification records. Include optional work only when present.

## Complete implementation work

- Link `docs/irreversible-operations.md` from README and the integration
  guide. Review DS2431 and all delivered extensions, including blocked
  operations. Export it with `SECURITY.md` and the delivered `docs/esp-idf.md`
  under D025. Check manifest and independent archive expectations, actual
  members, extracted links and versioned examples. Keep developer files out.
- Create `docs/release-checklist.md` in the checkout using the
  [MB85RC comparison](SOURCE_MAP.md#tooling-and-project-files). Cover
  revision and prerelease, generated files, license, change log, security
  policy, API docs, packed clients, exact CI, matrix gaps, qualification
  limits, private evidence and downstream pins. Name the evidence, owner
  and outstanding gates per item for 61 and 62. The checklist authorizes
  nothing, including hardware access, tags or publication.
  Include the [consumer checklist](../consumer-integration.md#release-candidate-checklist)
  and reconcile any available stage 39 rows against the advertised scope.

- Record the [advertised rows and all supporting rows](../reports/index.md#conditional-scope)
  at their producer revisions. Require affirmative 36 or 37, 54 and 59
  reviews as applicable. Include the exact 64 integration for an optional
  profile and 65 for overdrive, including overdrive-only parts. Exclude
  stage 50 simulation and standalone stage 45 transitions from claims.
  Keep missing, planned, measured and qualified capabilities distinct in
  the [ledger](ASSURANCE.md#capability-ledger).

- Provide compile-tested examples for a single sensor, multidrop discovery, memory size
  selection, bounded read, maintenance write and replacement. Document migration from I²C and
  AT21CS, intentional differences and profile selection.
- List source, host, SDK, hardware and interoperability evidence separately. Document update
  behavior, rights, endurance assumptions and unknown outcomes. Refresh the change log and
  decision register.
- Check installed API documentation against declarations, including all status values and
  mutation guarantees. Verify the generated version against the manifest and mandatory license
  notices. Reject a broken documented example in an isolated negative check.

## Verification and exit criteria

Build the documented minimal consumer and verify all documented method names against headers.
Test the unsupported-profile example. Ensure no example silently programs at startup and
remove any unjustified qualification language.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_60.md` with the tested revision, source references,
delivered `documentation` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
