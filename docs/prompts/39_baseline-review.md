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
- Trace a direct edit, a CLI job and the packaged owner example to the
  [shared driver](REUSE.md#memory-and-profiles). Compare the same unit's
  dispatch, wear and cleanup on failure. Separate the owner's required
  checks from redundant driver traffic. Check for private header imports.

- Keep the local audit status separate from the product verdict. Record
  all delivered backend rows and revisions in the [evidence record](../reports/index.md#conditional-scope).
  Identify missing backends and the status of each matching review.

- Create a claim matrix per chip and operation. Split implemented, host tested, target built,
  measured and reader-tested evidence. Identify any missing behavior and repair first-profile
  software regressions.
- Build the stage 29 isolated client and the stage 35 owner from the reviewed archive. Builds
  of TEDS or another sibling are not a prerequisite. Keep board tests and wider
  device support separate from the software verdict.

## Verification and exit criteria

Run the initial test suite. Inspect exact CI results where available and withhold release
readiness without them. Rerun the stage 35 owner examples without TEDS.
Check the callback boundary, dispatch limit, stale delivery and unresolved
write cases against the public contract. Record any TEDS adapter evidence
by repository revision. Keep end-to-end claims open without it. Keep
unresolved hardware tests visible. Do not publish a release.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

Run [two independent reviews concurrently](DELEGATION.md#audit-stages). Reproduce findings and retest fixes.

## Checkpoint and report

After the baseline verdict fill the [consumer release candidate checklist](../consumer-integration.md#release-candidate-checklist)
in this report. Match the 35 archive and 38 CI to the candidate or
record the gap. Hand each row and its open evidence to 60–62.

List the delivered `baseline-review` artifacts in `docs/reports/prompt_39.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
