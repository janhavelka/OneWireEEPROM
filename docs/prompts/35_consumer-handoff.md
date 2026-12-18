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
between consumer layouts for their owners.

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
- Adapt MB85RC `resumeVerifiedWrite` as a separately authorized,
  read-only reconciliation after safe release. Reject stale IDs and
  changed bindings. Check current contents with fresh profile evidence.
  Even a match cannot resolve missing completion evidence. Keep the
  original failure and prove zero copies, including on mismatch.

- Regenerate and verify the [archive from this candidate](VERIFICATION.md#candidate-archive-identity), including the exact owner example, and record its fingerprints.

- Check [OWE-D029 and D030](../consumer-integration.md#blank-state-and-bench-ownership)
  with unknown erased value, incomplete reads, contradictory samples and
  an idle-high line. No driver status may authorize initialization.
  Keep adapter and product qualification evidence distinct.
- Deliver a native C++17 owner example with exact region, profile, ROM, binding epoch,
  connection and configuration generations, deadline, verified progress and error mapping. Run
  it from a clean source distribution against the reusable test fixture for both original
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
