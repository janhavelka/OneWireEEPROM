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
- Build a deterministic matrix covering each callback boundary from lease acquisition through
  cleanup. Vary clock wrap, cancellation, malformed results, unplug, same-family replacement
  and lost power. Include a lost completion report after a successful simulated copy.
- Compare actual per-unit attempts against the independent fake trace. Check verified
  prefixes, mismatches, uncertain ranges, original backend detail and cleanup state. Exercise
  reentry and concurrent access during a hold. Reacquire identity and reread affected units
  before any explicit recovery decision. Forbid automatic replay.
- Use two mixed-profile ports on one simulated executor. In the test owner, reserve an
  acquisition window and check the stage 6 timing bounds against virtual traces for both
  profiles. Include the longest declared backend wait, line recovery, programming current
  refusal and a bridge-bus conflict. Do not put an acquisition scheduler in the driver.
- Supply the two-entry baseline for the [static registry](CONVENTIONS.md#static-profile-selection).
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

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_25.md` with the tested revision, source references,
delivered `cross-profile-faults` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
