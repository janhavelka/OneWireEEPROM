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
  row in this report. Compare 60 and 61 with the exact source, archive,
  CI and physical scope. Recheck the stage 35 and any selected stage 64
  clients against the final package. Distinguish host fixtures from real
  adapter and product tests. Test that changed source, package or setup
  reopens the affected verdict. Specify what can carry to an owner-authorized
  tag and what the consumer still has to verify. Do not create a tag.

- Reconcile the entire [OWE-R014 matrix](PARITY.md) in `docs/peer-api.md`
  against the pins, reviews 26 and 39, candidate archive, CI, checklist and
  available campaign reviews. Verify reasons for all omissions. Report
  each unmet applicable feature and withhold full parity while any remain.

- Independently regenerate both [candidate archives](VERIFICATION.md#candidate-archive-identity).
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

- Independently inspect transport cleanup, profile selection, mutation outcomes, public
  conventions, adapter boundaries and package claims. Repair confirmed issues, then repeat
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

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Use independent reviewers to check original evidence and integrated behavior. Reproduce
findings before fixing them. Rerun the affected stage checks and record unresolved claims
separately.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_62.md` with the tested revision, source references,
delivered `final-independent-audit` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
