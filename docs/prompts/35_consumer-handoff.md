# 35 — Document the reviewed memory interface for firmware and TEDS

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Firmware and consumers**. Type: **software**.
Prerequisites: [34](34_audit-software.md).
Produces: `consumer-handoff`.
Consumes: `audit-software`.

## Objective and boundaries

Publish an exact consumer contract usable by the separate TEDS adapter and firmware owners.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R007, OWE-R010, OWE-R011, OWE-R012, OWE-R013, OWE-R014

## Source audit

Compare the [consumer inputs](SOURCE_MAP.md#consumer-comparison) with the
public headers. Record revisions, licenses and gaps to a reviewed tag.
Check SensorCore's port, discovery and provisioning stages and MachineCore's
local and remote paths where accessible. Leave layout conflicts with their
owners. Do not edit consumers, reserve marker bytes or publish a release.

## Complete implementation work

1. **Build a small external owner.** Start from the stage 26 public C++17
   client. Reuse the stage 30 [parser-free job](REUSE.md#clients-and-backends)
   without a console, SDK, test dependency or TEDS. Bind port,
   ROM, exact profile, region, epoch and both generations. Keep scheduling,
   buffers, backups, wear and validation in the caller. Pair the existing
   fake clock and transport with a restartable store and opaque images
   in [test support](REUSE.md#tests-and-tools).
2. **Read first.** Demonstrate direct, read-only chip access and a bounded
   callback following [the reader contract](../consumer-integration.md#reading-a-coherent-image).
   Mirror the synchronous `noexcept` read (context, offset, destination)
   and owner check (context) with local types. Borrow only for the call.
   Use range `read` for arbitrary chunks and `readOnce` for one unit.
   Read raw with target evidence. The adapter's two complete captures
   supply the second acquisition.
   Document error mapping and evidence available to the future adapter.
   Deny every mutation on this binding.
3. **Poll outside the driver.** Adapt peer request/poll behavior for read,
   write, fill, verify and update. Advance one admitted unit per
   `stepJob` call after
   [whole-request preflight](EVIDENCE.md#mutation-evidence-by-physical-unit).
   Keep the checked images, lease and deadline across a mutation. Bound
   poll gaps. Report progress by ID, cancellation, timeout and one result
   retrieval. Finish mandatory holds and cleanup inside the call.
4. **Simulate maintenance separately.** Follow every step of the
   [durable handoff](../consumer-integration.md#durable-handoff-by-physical-unit)
   using `verifyOnce` for the owner's post-save comparison of the expected
   unit. Pass the same expectation to conditional `writeOnce`. Use its
   verified result directly. Surround the shared step with the owner's
   saves. Use public unit queries for the plan
   and independent expected offsets for tests. Trace the owner's
   post-save D034 check and the driver's own final D045 comparison.
   Simulate format validation at the specified boundaries. Report lock
   state, unknown or a part without controls. Never lock a part.
5. **Reconcile read-only.** Adapt the review portion of MB85RC
   `resumeVerifiedWrite` after safe release. Require fresh authority and
   binding. Reject stale IDs and changed targets. Preserve the original
   failure, issue zero copies and keep any [D036 recovery](../device-profile-contract.md#interrupted-copy-recovery)
   separate. A match cannot supply missing completion evidence.

## Verification and exit criteria

Regenerate [both archives](VERIFICATION.md#candidate-archive-identity).
Record both member and content fingerprints and provenance. With the
checkout hidden, run the extracted example on both originals in host CI.
Reject an older fixture even with the same version. Repeat the stage 29
composition checks. Keep adapter and product qualification separate.

### Read and scheduling cases

- Reject invalid source ranges before any callback. Cross physical 7/8
  and 31/32 with two-byte callbacks from a nonzero origin. Inject short,
  excess and idle-high results, cancellation, failed cleanup and source
  change after the last chunk. An error wins over exact or misleading
  counts. Check actual count, valid prefix, participation, integrity,
  both causes and unchanged prior output. Prove zero mutations.
- Under [D029](../consumer-integration.md#blank-state-and-bench-ownership)
  report erased value or unknown. Change one byte between two complete
  captures on a stable binding. Reject without retry. Keep D034 separate.
- Read two ROMs under a borrowed lease. Change the first during the last
  read, including a content revision change within one generation.
  Test pending maintenance and failed Class 1 restoration.
  Reject mixed images and quarantine an
  unsafe port. Exercise two ports on one executor with mixed profiles,
  then identical ROMs on separate lines. Preserve independent progress.
- Compare [all three budgets](../consumer-integration.md#bounded-operations)
  with trace timestamps. Refuse a short dispatch window despite a long
  deadline, including when each chunk fits but the synchronous snapshot
  loop does not. Reject acquisition conflicts, circular storage waits and
  unbounded poll gaps. Show a passing window with upstream contention.
- Test busy and stale requests, failed pull-up, cancellation or expiry
  during a hold, slot reuse and late completion. Keep work buffers through
  cleanup and retain effect evidence without stale delivery. Reconnect the
  same ROM or change configuration before consumption. In local and
  remote-only examples reject stale results at the cycle boundary. Remote
  consumption issues no local I/O.

### Maintenance and restart cases

- For one 32-byte page expect four rows at 0, 8, 16, 24 or one D026 page.
  Equal images consume no attempts. A single changed page needs no extra
  step. For changes to 2 and 3 verify temporary 0, 2, 3 and final 0 in
  order. Compare each complete page with its immutable bytes before
  advancing. Base final 0 on verified temporary 0. Account for both exposures.
  Show [why provisioning stays gated](../consumer-integration.md#sensorcore)
  for two marker changes and for unknown blank state even with a valid ROM CRC.
- Refuse before mutation on initial save or acknowledgment failure, stale
  preimage, insufficient aggregate budget, unsupported order or denial of
  either page 0 step. Before each unit fail the save or acknowledgment,
  exhaust budget, revoke authority, expire time or replace the target.
  Change a neighbor while waiting, including on temporary 0. Separately
  inject two consistent changed reads inside `writeOnce` after a passing
  owner check. Require no skip, staging or later dispatch. Preserve prior
  verified progress and error.
- For a changed unit count the owner's post-save data pair, the driver's
  final preimage pair and the driver's readback pair separately. An equal
  skip needs only the first two pairs. Reject a redundant `verifyOnce`
  after either result. Count control reads, job preflight and complete
  image validation separately.
- Supply wrong temporary bytes with a bad checksum and separately a
  valid checksum. Also fail external validation. None may reach page 2.
  Reject a changed neighbor or failed final validation despite successful
  copies. Trace durable acknowledgment before staging and result storage
  only after return, including hold and cleanup failures.
- Lose acknowledgment during copy, fail the outcome save or the final
  close. Restart from durable data alone. Charge zero for proven unsent
  and one possible copy for an attempt without outcome even if the fake
  saw no dispatch. Keep admission blocked without replay even for matching
  approved bytes or a torn image passing external validation.
- Move the pending target to another port and replace it on the first.
  Carry no old permission forward. Block all possibly affected ports on
  missing or unreadable records. Reconcile exact original, exact approved
  and neither. Require full stable readback, external validation and resolved
  effects before durable closure of either exact outcome.
- For D036 retain the original operation, fresh recovery plan and each
  attempt. Lose persistence after a confirmed first mismatch or before a
  second copy. Require no new staging. Interrupt the admitted second copy
  and restart. Preserve all debits, block admission and refuse a third.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

[Document and review the integrated changes](COMMON.md#deliver-and-review).

## Checkpoint and report

List the delivered `consumer-handoff` artifacts in `docs/reports/prompt_35.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
