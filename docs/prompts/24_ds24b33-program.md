# 24 — Program and verify original DS24B33 pages

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Original DS24B33 and public API**. Type: **software**.
Prerequisites: [23](23_ds24b33-scratchpad.md).
Produces: `ds24b33-program`.
Consumes: `ds24b33-scratchpad`.

## Objective and boundaries

Implement original DS24B33 writes with shared status reporting and device-specific power,
timing and completion checks.

[Requirements](FULL_COVERAGE.md) · OWE-R003, OWE-R004, OWE-R005, OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R012

## Source audit

Review stage 3 original DS24B33 electrical limits, scratchpad copy flowchart and migration
notes with `docs/device-profile-contract.md` and the stage 12 backend guarantees.

## Complete implementation work

- Reuse [`writeRange` and `writeUnit`](REUSE.md#memory-and-profiles)
  from 19. Extract the common expected-byte check, merge, equal skip
  and `recordAttempt` update. Obtain stage 22 page evidence before
  stage 23's `stageUnit`. Use `finishPoweredSlot` from stage 12 with
  this part's timing origin. Keep reload effects and recovery explicit.
  Rerun both profiles, including the offset 7 edit.
- Apply [OWE-D026](../device-profile-contract.md#first-two-profiles) to
  the full physical extent before initiating a copy. Account for caller
  bytes separately from page wear. Test a refused neighboring range,
  cross-page edits and corrupted adjacent bytes despite a matching result
  for the requested subrange.
- For ordinary writes compare any expected full page with the final
  paired preimage under the lease before merging, skipping or staging
  under [D045](../decisions.md#evidence-and-conditional-writes). Skip every
  corroborated equal ordinary page. Keep D036 on its own path.
- Check [power and timing admission](SILICON.md#copy-admission) for each
  copy. Use the exact returned authorization and never insert a probe or memory read between verified
  staging and copy.
- Retain the reservation through the powered interval and completion check. Carry progress across
  pages and stop on the first failure.
- Update public capability evidence for the original part only. Reject unsupported controls
  and revisions.
- Recheck identity generation and preconditions before each copy. Use the final E/S slot
  timing origin, then check the alternating completion pattern before reset. Compare a fresh
  pair of independent 32-byte page reads with the intended data and preserved preimage under the same
  binding. Both checks are required for verified success.
- Implement only substantiated [D036 recovery](../device-profile-contract.md#interrupted-copy-recovery)
  (Rev 6 p. 10). Require separate authority, original image and location,
  verified backup and reserved budget for two additional consecutive full-page
  copies. Even with equal bytes, freshly stage and verify each attempt,
  charge each possible copy and stop on joint success or uncertainty.
  Only alternation plus two consistent reads of the same wrong page
  permits the separately authorized second attempt. Never replay
  automatically or rewrite the original result. Report caller and whole
  page risk separately under [EVIDENCE.md](EVIDENCE.md).
  Expose one synchronous recovery attempt per call. Between attempts
  retain the lease and deadline while the owner persists the result and
  any new reservation. For the one mismatch that may continue, return the
  complete corroborated 32-byte page in caller storage. The second attempt
  takes it as immutable input and compares every byte before staging.
  Include this storage in the bounds. Require fresh continuation evidence bound to that
  mismatch, request and page. Never call persistence code during staging,
  copy, hold or cleanup.
- Separate skipped equal spans from confirmed physical copies and bytes whose final values are
  verified. Preserve caller progress across gaps. Reject short, excess or inconsistent counts
  and conflicting callback statuses after copy. Keep the affected unit uncertain if evidence
  is missing, even when some bytes match.

## Verification and exit criteria

Test ambiguity with no memory commands. For recovery inject missing authority,
insufficient two-copy budget, equal preimage, changed image or address,
reused staging and first-attempt success. Trace a confirmed mismatch then
fresh success, two failures with no third attempt, and lost evidence on
either attempt. No generic update, reconnect or reset can start recovery.
Lose alternation with matching bytes and with mismatching bytes queued.
Read neither fixture. Neither case admits a second copy.
Reopen an exhausted record after restart and
interrupt a recovery copy. Reject both a renewed budget for the same
interruption and a nested recovery for the uncertain attempt.
Lose the first result acknowledgement, lose the second reservation
acknowledgement, change a neighboring byte and break continuity during
the wait in separate cases.
Require no second staging. Keep each debit until durable evidence
rules out dispatch.

Inject zero, short, excessive and contradictory counts after a possible copy. Check that
disagreement between completion and readback cannot produce success. Recheck generation before
each copy and inject a replacement between units. Test ordinary unchanged
and mixed requests. Trace zero staging and copies for equal pages and
one copy per successfully changed page. With the same binding, change
a neighbor in both final reads. Reject the stale expected page without
skipping or staging, even if the intended bytes now match.

Repeat the stage 12 final-bit and stage 19 completion tests with E/S 1Fh.
Require AAh before reset. Reject 55h and leave the verification pair
unread on lost or invalid completion, even if a later authorized read matches.
Test a correct pattern with corruption outside the edited
span, target loss during all-FF page verification and a generation change during the powered
interval. Simulate an interrupted copy and independent recovery without converting the
original result into success.

Run literal traces for partial, aligned, cross-page and full-image writes. Inject unavailable
power, late switching, cancellation during hold and a second-page failure. Check no retry
occurs and the first verified page remains accounted for.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

[Document and review the integrated changes](COMMON.md#deliver-and-review).

## Checkpoint and report

List the delivered `ds24b33-program` artifacts in `docs/reports/prompt_24.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
