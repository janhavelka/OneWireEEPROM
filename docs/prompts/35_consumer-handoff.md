# 35 — Document the reviewed memory interface for firmware and TEDS

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Firmware and consumers**. Type: **software**.
Prerequisites: [34](34_audit-software.md).
Produces: `consumer-handoff`.
Consumes: `audit-software`.

## Objective and boundaries

Publish an exact consumer contract usable by the separate TEDS adapter and firmware owners.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R007, OWE-R010, OWE-R011, OWE-R012, OWE-R013, OWE-R014

## Source audit

Check docs/consumer-integration.md, the active public headers and the TEDS reader contract.
Review the current SensorCore stage 27 expectations where accessible and record the
revision read. The driver neither provides, reserves nor interprets an on-media commit
marker; image layout and recovery records belong to the consumers. Record any conflict
between consumer layouts for their owners. Recheck the [consumer revisions](SOURCE_MAP.md#consumer-comparison)
and [TEDS ordering and lock rules](../consumer-integration.md#durable-handoff-by-physical-unit).
Test the [SensorCore provisioning limits](../consumer-integration.md#sensorcore)
with opaque fixtures. A single D026 copy and a temporary page 0 retaining
the original payload cannot promise two marker transitions. Record the
unresolved layout and interruption cases. Keep initialization closed on
unknown erased values even when the ROM CRC passes.

## Complete implementation work

- Adapt the peer request/poll API in the external owner example. Run
  read, write, fill, verify and update jobs one admitted unit at a time
  after [whole-request preflight](EVIDENCE.md#mutation-evidence-by-physical-unit).
  Retain the checked images and lease across a multi-unit mutation.
  Bound time between polls and refuse admission without a scheduling
  guarantee. Finish mandatory holds and cleanup within the synchronous
  unit. Expose bounded progress by request ID,
  cancel, timeout and exactly-once result retrieval. Test stale IDs,
  cancellation during a hold, busy rejection and no automatic resume
  after possible programming. Preserve the original deadline and evidence.
- Exercise the [durable handoff](../consumer-integration.md#durable-handoff-by-physical-unit)
  with a restartable fake owner store. Use [stage 27](27_memory-convenience.md)
  unit queries, `readOnce`, `writeOnce` and `verifyOnce`. For a supplied
  32-byte page show four aligned DS2431 rows at offsets 0, 8, 16 and 24
  or one full original DS24B33 page under D026. Preflight all exposures,
  including both page 0 steps. Refuse a stale preimage under the same ROM.
  Save the pending binding, full original and immutable approved images
  and ordered plan durably before mutation.
- Before each possible copy recheck authority and budget, durably record
  the attempt ID, phase, complete range and possible debit, wait for
  acknowledgement, then revalidate target, generations, authorization,
  cancellation, power, protection, budget and deadline before dispatch.
  Under the lease, corroborate the expected full unit for this step
  with [D034 reads](EVIDENCE.md#read-integrity-and-preservation) after
  the wait. Budget both persistence and rechecks in the original deadline.
  Call conditional `writeOnce` with that exact expected unit, including
  verified temporary bytes on the return to page 0. Require the driver's
  own final comparison before a skip or staging. Trace persistence outside every
  non-interruptible interval. Hold the lease through verification. Persist
  outcome, uncertainty, progress and cleanup before advancing. Preserve
  both images and block admission until durable closure after verified
  completion or successful reauthorized reconciliation under TEDS-D058.
- Feed opaque page fixtures in TEDS-D038 order. For changes to pages 2
  and 3 alone, preflight and verify temporary 0, 2, 3 and final 0 in
  sequence. Compare final 0 with temporary 0 for skip decisions. Match
  each full page to its planned bytes before advancing and the entire
  approved image before closure. Simulate the external validation result
  at each required boundary. TEDS owns temporary checksum invalidation,
  validation and editing. Report lock state or unknown
  only where supported. TEDS-D037 leaves irreversible commands solely
  with a separately authorized owner after verification. Never lock here.
- Adapt MB85RC `resumeVerifiedWrite` as a separately authorized,
  read-only reconciliation after safe release. Reject stale IDs and
  changed bindings. Check current contents with fresh profile evidence.
  Even a match cannot resolve missing completion evidence. Keep the
  original failure and prove zero copies, including on mismatch. Keep
  [D036 recovery](../device-profile-contract.md#interrupted-copy-recovery)
  separate from this path and from ordinary single-unit helpers.

- Regenerate the [consumer and test-support archives](VERIFICATION.md#candidate-archive-identity)
  from this candidate. Verify the exact owner example in the consumer
  package and the fake only in the separate test support. Record the
  member and content fingerprints of each.

- Check [OWE-D029 and D030](../consumer-integration.md#blank-state-and-bench-ownership)
  with unknown erased value, incomplete reads, contradictory samples and
  an idle-high line. Pass through the erased-value source or unknown,
  exact counts, participation, integrity and cleanup. The TEDS adapter
  compares complete captures and decides logical blank state. Only the
  product may authorize initialization. Prove these cases emit no writes.
  Keep adapter and product qualification evidence distinct.
- Deliver a native C++17 owner example with exact region, profile, ROM, binding epoch,
  connection and configuration generations, deadline, verified progress and error mapping. Compile
  the example logic without a test dependency in the consumer build.
  Exercise it against the separate reusable fixture for both original
  chips, with no board, driver framework, SDK or TEDS dependency.
- Show two ports sharing a simulated executor with a guarded acquisition window. Query total
  and non-preemptible time, power requirements, backend contention and cleanup costs before
  admission. Compare the plan with observed trace timestamps. Keep scheduling, deadlines for
  other devices and any sample-quality decisions with the owner.
- Demonstrate a read-only binding that denies all mutations. Test lease retention separately
  with a simulated maintenance operation. Recheck the exact target at each unit and expose
  per-unit copy attempts for wear accounting. Keep durable backups, enrollment, recovery
  records and calibration policy outside this library.
- Publish the driver-side data contract for the optional TEDS adapter. Show local and remote
  ownership and a product that omits the library. Record the inspected revision, licensing and
  gates still needed for a reviewed tagged release. Do not edit consumers or publish a
  release.

## Verification and exit criteria

With the checkout hidden, exercise both geometries in host CI using
the extracted example and the matching test-support fixture. Reject
an older fixture even when its version string matches.

- Assert zero mutations on initial save failure or loss of its acknowledgement,
  insufficient aggregate budget, stale preimage, unsupported order or
  denial of either page 0 step. Check that a single changed page has no
  extra page 0 step and an equal image has no debit. Verify separate
  attempts on a repeated changed unit.
- Fail the record or lose its acknowledgement before each unit. Exhaust
  budget, revoke authority, expire the deadline or replace the target
  during persistence. Also change a neighbor during the wait without a
  generation change, including on temporary page 0 before its final edit.
  Separately inject two consistent changed reads inside `writeOnce`
  after a passing owner check. Require no skip, staging or copy of that
  unit and no dispatch of later units.
  Retain earlier verified progress and the original error. Restart once
  with durable proof the trigger was unsent and once with only the attempt
  record. Charge zero copies in the first case and one possible copy in
  the second, even if the simulator observed no dispatch.
- Change a byte of the temporary page or reject external validation of
  that page. Neither case may reach page 2. Reject a changed neighbor
  or failed final validation even if all individual copies succeeded.
- Lose acknowledgement during copy, fail the outcome save or final close,
  then restart from durable data alone. Require no replay, retain possible
  debits and block admission even with matching bytes. Cover a single
  changed page with exact approved bytes and a torn multi-page image
  that passes simulated external validation. Missing expected
  or unreadable records must block every potentially affected port.
  Trace durable acknowledgement before staging and result storage only
  after synchronous return, including hold and cleanup failures.
- Reconcile against the exact original, exact approved and neither image.
  Require fresh authority, a stable full readback, applicable external
  checks and resolved chip effects before durable closure of either exact
  outcome. Refuse closure on a torn image or unresolved dispatch.
- In a separate D036 fixture retain the original pending operation,
  fresh recovery plan and each attempt. Lose persistence after a confirmed
  first mismatch or before a second copy and require no new staging.
  Interrupt an admitted second copy and restart. Preserve the original
  and recovery debits, refuse a third attempt and keep admission blocked.

Test guard-window refusal, failed pull-up, stale results after replacement, timeout during a
powered hold and failed cleanup. Show the read-only example emits no programming commands.
Confirm unchanged updates consume no copy attempts and uncertain attempts remain visible in
the separate maintenance simulation. This handoff is a host result only.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_35.md` with the tested revision, source references,
delivered `consumer-handoff` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
