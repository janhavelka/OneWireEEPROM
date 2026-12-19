# 34 — Review public API consistency and host evidence

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Independent review**. Type: **audit**.
Prerequisites: [27](27_memory-convenience.md), [28](28_native-qualification.md), [29](29_distribution.md), [30](30_shared-console.md), [33](33_bench-runner.md).
Produces: `audit-software`.
Consumes: `memory-convenience`, `native-qualification`, `distribution`, `shared-console`, `bench-runner`, `sibling-parity`.

## Objective and boundaries

Check the first release candidate independently of board and SDK availability.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R004, OWE-R006, OWE-R007, OWE-R008, OWE-R010, OWE-R012, OWE-R013, OWE-R014

## Source audit

Re-read the peer API matrix, convenience layer, archive policy and first two profile test
traces. Inspect the actual exported headers.

## Complete implementation work

- Use `docs/peer-api.md` and the [parity inventory](PARITY.md) to check every stage 27 helper
  and stage 30 diagnostic. Reproduce the runner's soak threshold failures
  offline. Record uncovered routes explicitly.

- Regenerate both [archives from this candidate](VERIFICATION.md#candidate-archive-identity)
  before testing the stage 27 API. Record both sets of fingerprints,
  rebuild the isolated consumer and test the matching fake separately.
  Repeat the stage 29 variants using the isolated copy of
  `tests/package_client`. Check actual compile inputs and the link map
  against the reviewed inventory.
  Deliberately offer a conflicting second driver and confirm rejection
  before either can be used.
- Run the stage 29 fixture generator on this candidate. Feed each compiled version
  and revision through the actual stage 30 handshake and stage 33 runner
  in host CI. Exercise each matching pair, then swap only the revision
  at the same prerelease. Require rejection before simulated dispatch.
  Stages 36 and 37 repeat the identity check for their firmware shells.

- Compile the same caller scenario against explicit operations and
  shortcuts. Independently check the shared fault cases against source
  traces. Compare call counts, verified progress, errors and side effects.
  Trace every mutating console path to its profile gate. Compare aliases
  with canonical commands through [`findCommand`](REUSE.md#clients-and-backends).
  Compare manual and automatic `stepJob` calls. Check each accepted
  request yields one `emitResult`
  record matching the [console contract](CLI_CONTRACT.md#common-command-protocol)
  and observed effect independently of the runner's verdict.
  Repeat the paused-job and restore faults in 30 and 33. Reject an
  ordinary mutation that bypasses the final full-unit comparison.
- Inspect packaging and example ownership for accidental SDK dependencies, sibling includes,
  unbounded waits and stale success reports. Fix discrepancies at their source.

## Verification and exit criteria

Use the newly packed candidate for the external client and negative packaging tests.
Repeat a deliberately corrupted trace and a partial multi-row write. Flag any missing
SDK or physical result independently.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

Run [two independent reviews concurrently](DELEGATION.md#audit-stages). Reproduce findings and retest fixes.

## Checkpoint and report

List the delivered `audit-software` artifacts in `docs/reports/prompt_34.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
