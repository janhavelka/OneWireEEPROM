# 26 — Review both profiles and settle the portable API

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Independent review**. Type: **audit**.
Prerequisites: [13](13_audit-bus.md), [21](21_audit-ds2431.md), [22](22_ds24b33-read.md), [23](23_ds24b33-scratchpad.md), [24](24_ds24b33-program.md), [25](25_cross-profile-faults.md), [63](63_master-mapping.md).
Produces: `audit-core`, `profile-selection`.
Consumes: `audit-bus`, `audit-ds2431`, `ds24b33-read`, `ds24b33-scratchpad`, `ds24b33-program`, `cross-profile-faults`, `master-mapping`, `sibling-parity`.

## Objective and boundaries

Use independent native evidence to decide whether both exact profiles satisfy OWE-D014. Review
the portable contract without requiring a physical board.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R002, OWE-R003, OWE-R004, OWE-R005, OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R010, OWE-R011, OWE-R012, OWE-R013, OWE-R014

## Source audit

Recheck `docs/decisions.md`, `docs/open-questions.md`, `docs/requirements.md`,
`docs/consumer-integration.md` and the sibling sources from stage 1.

## Complete implementation work

- Recheck the [OWE-R014 matrix](PARITY.md) in `docs/peer-api.md` against
  the two-profile client. Verify the exact D032 factory and const snapshot
  on both. Confirm the verified path supports the [stage 27](27_memory-convenience.md)
  policy of skipping corroborated equal units for ordinary writes.
  Require a way to compare an owner's expected full unit against the
  driver's final preimage before skipping or staging. Check that the
  owner can persist between D036 attempts without breaking the lease.
  Keep D027 preparation and D036 recovery separate. Resolve core gaps before
  settlement and retain a named producer and test for each later feature.

- Independently verify the [stage 63 matrix](63_master-mapping.md) against
  the callback inventory, both profiles and the stage 13 refusal tests.
  An unresolved mandatory requirement blocks settlement, OWE-Q001 closure
  and completion of 26. Mandatory means a portable contract or native test
  requirement of a stage up to 26. A limit that only hardware needs stays
  with its backend stage as a tested refusal. Record optional unsupported operations explicitly.
- Settle and test [static profile selection](CONVENTIONS.md#static-profile-selection).
  Freeze stable IDs and the registry query with the baseline client.
  Test a disabled ID, duplicate ID and inconsistent library/client settings.
  Register the disabled ID in tests only. Compile the client's selection
  into a value it passes at bind and reject a mismatch there.

- Build an external C++17 consumer using the umbrella header and both profiles. Exercise
  discovery, targeted binding, readback, protection refusal, error reporting and teardown
  without any SDK or TEDS dependency.
- Through the public read interface request raw and corroborated data
  separately. Check the returned counts and integrity against the fake
  trace. A failed second acquisition must never yield a corroborated
  result. Hand this case to the owner and console tests.
- Exercise the public [D046 queries](../consumer-integration.md#bounded-operations)
  without traffic. Compare both profiles' predicted physical spans, attempts,
  workspace, time and power with independent traces. Require the basic
  client to read across a unit boundary using slot-based selection and
  participation checks without optional triplet, connector detection
  or power switching. Check exact counts, lifetime and failure semantics.
  Fix gaps and rerun independent traces before closing OWE-Q001.
  Publish the worst-case duration at standard speed of a target check, raw
  and corroborated unit reads, one conditional unit write and a full-image
  read for both profiles.
- Trace a minimal read and a failed two-unit write from the public header
  through cleanup. Remove redundant owners, counters or forwarding layers
  while preserving compatibility and independent evidence. Map each
  requirement to evidence or its remaining gate. Publish the software
  contract for a future optional adapter in TEDS.
- Check [REUSE.md](REUSE.md) against the actual symbols and tests a new
  profile extends. Verify that the stage 25 registry and ordinary driver
  build without stage 27 or later code. Hand off the exact native revision,
  test-only transport and minimal public two-profile client. Record unsupported
  operations and erased-value sources or unknown. A consumer can start
  adapter simulation here. Stage 35 adds the packaged owner example.
  Neither checkpoint authorizes product adoption.

## Verification and exit criteria

Audit [OWE-D029](../consumer-integration.md#blank-state-and-bench-ownership)
in the client for both profiles. Require actual counts and integrity,
participation and generation evidence on complete, partial, contradictory
and idle-high captures, including unknown erased value. Fail settlement
if a driver declares logical blank state or implies permission to initialize.
Retain D034 comparisons independently of the adapter's blank checks.

Require clean native tests and examples, preserved CRC clients and a reproducible fault
matrix. Keep target builds, electrical qualification, independent readers and release approval
separately tracked.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

Run [two independent reviews concurrently](DELEGATION.md#audit-stages). Reproduce findings and retest fixes.

## Checkpoint and report

List the delivered `audit-core`, `profile-selection` artifacts in `docs/reports/prompt_26.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
