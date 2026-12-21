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
  under D025. Use stage 29's [package checker](../../scripts/check_package.py)
  to check the manifest, independent archive expectations and actual
  members. Test extracted links and versioned examples. Keep developer files out.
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
  reviews as applicable. A programming route also needs its accepted 57 or
  58 measurement. Include the exact 64 integration for an optional
  profile and 65 for overdrive, including overdrive-only parts. Exclude
  stage 50 simulation and standalone stage 45 transitions from claims.
  Keep missing, planned, measured and qualified capabilities distinct in
  the [ledger](ASSURANCE.md#capability-ledger).

- Use the same [client code](REUSE.md#clients-and-backends) in the guide
  and tests. Lead with the portable-only stage 28 client compiled
  against the extracted library. Show one sensor, exact profile and
  memory size selection, a bounded read and failure handling. Reuse
  the stage 28 cases for multidrop discovery and replacement, stage 35
  maintenance writes and stage 30 diagnostics in separate examples. Link SDKs
  and optional profiles where delivered. Compile every example. Run
  simulations with the separate test support from the same revision.
  Explain migration from I²C and AT21CS and intentional differences.
- List source, host, SDK, hardware and interoperability evidence separately. Document update
  behavior, rights, endurance assumptions and unknown outcomes. Refresh the change log and
  decision register.
- Extend the [stage 2 Doxygen inputs](VERIFICATION.md#public-api-documentation)
  for the delivered guides. Check installed API documentation against declarations,
  including all status values and mutation guarantees. Run the stage 29
  `scripts/generate_version.py check` against the manifest and verify
  mandatory license notices. Reject a broken documented example in an
  isolated negative check.

## Verification and exit criteria

Build the documented minimal consumer and verify all documented method names against headers.
Test the unsupported-profile example. Ensure no example silently programs at startup and
remove any unjustified qualification language.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

[Document and review the integrated changes](COMMON.md#deliver-and-review).

## Checkpoint and report

List the delivered `documentation` artifacts in `docs/reports/prompt_60.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
