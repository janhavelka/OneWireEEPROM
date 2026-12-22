# 19 — Program and verify DS2431 data across rows

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **DS2431 and exact profiles**. Type: **software**.
Prerequisites: [18](18_ds2431-scratchpad.md).
Produces: `ds2431-program`.
Consumes: `ds2431-scratchpad`.

## Objective and boundaries

Complete ordinary synchronous DS2431 programming, including partial progress reporting and
preservation of unaffected bytes.

[Requirements](FULL_COVERAGE.md) · OWE-R003, OWE-R004, OWE-R005, OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R012

## Source audit

Review the Copy Scratchpad diagram and silicon timing notes from stage 3,
`docs/architecture.md` and the verified stage 12 and 18 traces.

## Complete implementation work

- [`writeRange`](REUSE.md#memory-and-profiles) uses `nextUnit` for
  whole-request preflight and again for execution under one lease.
  Check all affected pages with the stage 17 decoder. Pass each slice and
  retained preimage to `writeUnit`. Reuse 18's merge and `stageUnit` after
  the applicable comparisons below. Never re-enter the public write.
- Recheck each uninterrupted interval. Consume the freshly verified
  authorization once with `finishPoweredSlot`. Update `recordAttempt`
  from dispatch evidence even if release fails. Preserve the lease and
  required power through completion. Use `readEvidence` for the
  post-completion readback.
- Follow [copy admission](SILICON.md#copy-admission) and
  [whole-unit reporting](EVIDENCE.md#mutation-evidence-by-physical-unit).
  Require two independent full-row reads for preservation, ordinary equal
  skips and post-copy comparison. Skip every corroborated equal ordinary
  row before staging. Never treat a skip as D027 preparation.
- Support [D045](../decisions.md#evidence-and-conditional-writes) in the verified
  row path. If an owner supplied an expected row, check it against the
  final paired reads before merging, skipping or staging.
- Expose the verified write. Stop at the first failure without replay.
  Explain unchanged, partial, mismatched and uncertain results.
- Recheck generation and power capability immediately before each authorization. Start the
  DS2431 programming interval `tREHMAX` after the trailing rising edge of the last E/S slot
  (5 µs at standard speed, 0 µs in overdrive; Rev 16 p. 2 and note 20) and apply the
  revision-specific maximum in [SILICON.md](SILICON.md). `tREHMAX` is distinct from the
  recovery time `tREC`. Keep the bus reserved through completion, reset, reselection and
  verification.
- Require the alternating completion response before reset and a consistent full-row readback
  from the same binding before reporting verified success. Record attempted and uncertain
  physical units separately from verified caller ranges as specified in [EVIDENCE.md](EVIDENCE.md).
- Separate skipped equal spans from confirmed physical copies and bytes whose final values are
  verified. Preserve caller progress across gaps. Reject short, excess or inconsistent counts
  and conflicting callback statuses after copy. Keep the affected unit uncertain if evidence
  is missing, even when some bytes match.

## Verification and exit criteria

Refuse an ambiguous profile, a grant ending inside the last row or
insufficient aggregate current before staging. Test a one-byte edit with
an eight-byte uncertain extent when only the second readback differs.
Distinguish two identical wrong reads as a confirmed mismatch.

Inject zero, short, excessive and contradictory counts after a possible copy. Check that
disagreement between completion and readback cannot produce success. Recheck generation before
each copy and inject a replacement between units. Test ordinary unchanged
and mixed requests. Trace zero staging and copies for equal rows and
one copy per successfully changed row. With the same binding, change a
neighbor in both final reads. Reject the stale expected row without
skipping or staging, even if the intended bytes now match.

Repeat the stage 12 final-bit cases with the real authorization.
After safe power release require the first eight completion slots to
give AAh before reset. Reject 55h despite alternation. On missing or
invalid completion leave matching readback queued and the row uncertain.
A later authorized read cannot repair the lost result.

Test corruption in an untouched byte, a valid
all-0xFF row and loss of the device while verifying such a row. A generation change after
possible copy preserves the uncertain unit and stops later rows.

Inject faults before authorization, at the final slot, during hold and on readback. Test the
A1 timing distinction, refusal before staging for an unknown marking
despite a 12.5 ms budget, cancellation between rows and a second-row
mismatch after a verified first row. Check that the time origin uses `tREHMAX` for the active
speed and never adds `tREC`, including its overdrive value, as a programming-start offset.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

[Document and review the integrated changes](COMMON.md#deliver-and-review).

## Checkpoint and report

List the delivered `ds2431-program` artifacts in `docs/reports/prompt_19.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
