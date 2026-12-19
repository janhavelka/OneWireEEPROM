# 39 — Audit readiness of the initial memory driver

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Independent review**. Type: **audit**.
Prerequisites: [34](34_audit-software.md), [35](35_consumer-handoff.md).
Produces: `baseline-review`.
Consumes: `audit-software`, `consumer-handoff`, `sibling-parity`.

## Objective and boundaries

Give a scoped verdict on the two original parts while other profiles remain independent.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R002, OWE-R003, OWE-R004, OWE-R005, OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R010, OWE-R011, OWE-R012, OWE-R013, OWE-R014

## Source audit

Compare OWE-R001 through OWE-R014 against the candidate revision, package, traces and any
completed firmware reviews. Record unavailable target evidence separately.

## Complete implementation work

- Recheck every [parity matrix](PARITY.md) row in `docs/peer-api.md`.
  Reproduce baseline helper, CLI, runner and package evidence from 34–35,
  compare available firmware reviews and justify omissions against the pins.
  List outstanding SDK, soak, documentation and release work by owner.

- Keep the local audit status separate from the product verdict. Record
  all delivered backend rows and revisions in the [evidence record](../reports/index.md#conditional-scope).
  Identify missing backends and the status of each matching review.

- Create a claim matrix per chip and operation. Split implemented, host tested, target built,
  measured and reader-tested evidence. Identify any missing behavior and repair first-profile
  software regressions.
- Exercise a real downstream build from the reviewed artifact. Keep board tests and wider
  device support separate from the software verdict.

## Verification and exit criteria

Run the initial test suite. Inspect exact CI results where available and withhold release
readiness without them. Rerun the stage 35 owner examples without TEDS.
Check the callback boundary, dispatch limit, stale delivery and unresolved
write cases against the public contract. Record any TEDS adapter evidence
by repository revision. Keep end-to-end claims open without it. Keep
unresolved hardware tests visible. Do not publish a release.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Use independent reviewers to check original evidence and integrated behavior. Reproduce
findings before fixing them. Rerun the affected stage checks and record unresolved claims
separately.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

After the baseline verdict fill the [consumer release candidate checklist](../consumer-integration.md#release-candidate-checklist)
in this report. Match the 35 archive and 38 CI to the candidate or
record the gap. Hand each row and its open evidence to 60–62.

Write `docs/reports/prompt_39.md` with the tested revision, source references,
delivered `baseline-review` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
