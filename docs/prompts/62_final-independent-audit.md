# 62 — Audit release readiness and remaining work

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Independent review**. Type: **audit**.
Prerequisites: [39](39_baseline-review.md), [60](60_documentation.md).
Produces: `final-independent-audit`.
Consumes: `baseline-review`, `documentation`, `sibling-parity`.

## Objective and boundaries

Close the engineering review for the actual subset and state what remains unqualified.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R002, OWE-R003, OWE-R004, OWE-R005, OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R010, OWE-R011, OWE-R012, OWE-R013, OWE-R014

## Source audit

Re-read every active prompt, OWE decision and requirement, including optional and blocked
rows. Trace every claimed device to its own evidence.

## Complete implementation work

- Refresh every stage 39 [consumer checklist](../consumer-integration.md#release-candidate-checklist)
  row in this report. Compare 60 and any available 61 results with the
  exact source, archive, CI and physical scope. For each review or
  measurement from an earlier revision check the [image comparison](VERIFICATION.md#ci-ownership).
  Recheck the stage 35
  and any selected stage 64 clients against the final package.
  Distinguish host fixtures from real
  adapter and product tests. Test that changed source, package or setup
  reopens the affected verdict. Specify what can carry to an owner-authorized
  tag and what the consumer still has to verify. Do not create a tag.

- Reconcile the entire [OWE-R014 matrix](PARITY.md) in `docs/peer-api.md`
  against the pins, reviews 26 and 39, candidate archive, CI, checklist and
  available campaign reviews. Verify reasons for all omissions. Report
  each unmet applicable feature and withhold full parity while any remain.

- Independently regenerate both [candidate archives](VERIFICATION.md#candidate-archive-identity)
  using [the stage 29 checker](../../scripts/check_package.py) in a
  fresh directory. Independently check the inventories used by
  `validate_exports` and `verify_archive` against the reviewed inputs.
  Check the generated revision header against the candidate SHA.
  Run the isolated consumer alone before adding matching test support.
  For release readiness use the exact stage 61 commit even if a later
  commit updates only reports. Compare both fingerprints per archive
  and check the recorded metadata. A partial verdict still requires
  packing the actual reviewed commit.
- Record [all delivered rows](../reports/index.md#conditional-scope),
  including unadvertised work. Independently check the advertised subset
  in 60, its supporting rows and applicable 36 or 37, 54 and 59
  acceptances. Reopen 60 for unsupported claims even for a partial
  verdict. Missing 54 or 59 for delivered extensions or campaigns limits
  the verdict to partial.

- Replay selected [stage 25 faults](25_cross-profile-faults.md) through
  the [stage 28 client and stage 34 console tests](REUSE.md#tests-and-tools).
  Derive expected traces from device sources. Inspect transport cleanup,
  profile selection, mutation outcomes, public conventions, adapter
  boundaries and package claims. Repair confirmed issues, then repeat
  applicable earlier checks including stage 61 for changed inputs.
- Produce a per-operation verdict and list remaining gates with exact resumption inputs.
  Preserve this promptset and all progress. Do not tag, publish or edit consuming products.
- Check 39 and 60, and every delivered extension and hardware campaign against reviews 54 and
  59 as applicable. Require the exact verification scope of 38 and 61
  for release readiness. Rerun for a new candidate or changed inputs.
  Verify a later report-only commit separately without replacing the
  candidate under review.

## Verification and exit criteria

Reproduce the local baseline and resolve discrepancies. Require exact CI results for any
release-ready verdict. If unavailable, keep 38 or 61 blocked and issue only a local review. A review may finish with a partial product verdict. Reopen on any newly
completed scope.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

Run [two independent reviews concurrently](DELEGATION.md#audit-stages). Reproduce findings and retest fixes.

## Checkpoint and report

List the delivered `final-independent-audit` artifacts in `docs/reports/prompt_62.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
