# 25 — Exercise both profiles under bus and power faults

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Original DS24B33 and public API**. Type: **software**.
Prerequisites: [24](24_ds24b33-program.md).
Produces: `cross-profile-faults`.
Consumes: `ds24b33-program`.

## Objective and boundaries

Demonstrate the same result and recovery guarantees with two device profiles on a shared line
and independent owners on separate lines.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R002, OWE-R003, OWE-R004, OWE-R005, OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R012

## Source audit

Compare `docs/verification.md`, `docs/consumer-integration.md`, `tests/README.md` and the
actual DS2431 and DS24B33 traces.

## Complete implementation work

- Extend the existing sanitizer job with all cross-profile faults.
  Run ASan and UBSan with `-fno-sanitize-recover=all` and keep reduced
  cases in the native suite.

- Exercise the [first two profile policies](../device-profile-contract.md#first-two-profiles)
  with the same one-byte request. Verify the different physical extents,
  permission checks and refusal of implicit irreversible operations.
- Use [one case table](REUSE.md#tests-and-tools) keyed by profile,
  operation, phase and injected event. Run each case through the stage 7
  fixture and compare with its independently derived trace and result.
  Cover every callback boundary from
  acquisition through cleanup. Vary clock wrap, cancellation, malformed
  results, unplug, same-family replacement and lost power. Include lost
  completion after a successful simulated copy. Hand the cases to 27 and
  28 for each reachable callback on each shortcut.
- Compare actual per-unit attempts against the independent fake trace. Check verified
  prefixes, mismatches, uncertain ranges, original backend detail and cleanup state. Exercise
  reentry and concurrent access during a hold. Reacquire identity and reread affected units
  before any explicit recovery decision. Forbid automatic replay.
- Use two mixed-profile ports on one simulated executor. In the test owner, reserve an
  acquisition window and check the stage 6 timing bounds against virtual traces for both
  profiles. Include the longest declared backend wait, line recovery, programming current
  refusal and a bridge-bus conflict. Change a previously valid line
  configuration. Require new limits before use. Keep scheduling outside
  the driver.
- Reference the stage 14 records from the two-entry [static registry](CONVENTIONS.md#static-profile-selection).
  Derive supported operations from their compiled implementations.
  Avoid a second geometry list in discovery or the public query.
  Exercise exact IDs, absent features and the default build in the
  external client. Hand it to 26 for independent review.

## Verification and exit criteria

Use independent [evidence traces](EVIDENCE.md) for D026, D027 and D031.
Reject a page grant short by one neighbor, activation after a skipped
preparation row or without its own grant, ambiguous reads and an intervening
probe. Inject a corrupt second read, peer load above the [power bound](SILICON.md#copy-admission)
and loss on the second recovery attempt. Check full risk spans and debits,
including the original uncertain copy, with no third recovery attempt.
On a two-unit edit corrupt the second unit's preimage or exhaust the
preimage buffer. Assert neither unit reaches staging.

Vary the remaining window just below, at and above the required duration. Confirm unsuitable
work is rejected before traffic, an admitted hold is never cut short and overlap remains
observable by timestamp. Reverse port order, verify unrelated memory and buses are unchanged,
repeat in sanitizer CI and retain reduced regression cases.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

[Document and review the integrated changes](COMMON.md#deliver-and-review).

## Checkpoint and report

List the delivered `cross-profile-faults` artifacts in `docs/reports/prompt_25.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
