# 12 — Protect the programming interval through cancellation

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Bus and transport**. Type: **software**.
Prerequisites: [11](11_rom-selection.md).
Produces: `programming-power`.
Consumes: `rom-selection`.

## Objective and boundaries

Implement the bus-level power primitive with synthetic timing requests before attaching it to
chip-specific copy commands.

[Requirements](FULL_COVERAGE.md) · OWE-R006, OWE-R007, OWE-R012

## Source audit

Review `docs/architecture.md` and `docs/device-profile-contract.md` against stage 3 timing,
current and final-slot diagrams. Inspect shared holds in `AT21CS11/include/AT21CS/Bus.h`.

## Complete implementation work

- Use the [OWE-D023 target](SILICON.md#programming-master). Exercise the
  last slot, part-specific interval origin, a stalled caller and bounded
  release in a fake. A passing simulation cannot qualify the board.
- Drive the [assist state machine](../architecture.md#shared-masters-and-power-states)
  on the backend's own clock. Require autonomous, bounded shutoff despite
  caller stall or host link loss. Reject a host command alone. While armed
  permit only the authorized backend final slot. Confirm disarm before
  any reset or abort of an unsent slot. During active or uncertain assist
  block every slot, reset, channel switch and teardown across the master.
  Require positive release evidence and safe recovery before reuse.
- Validate available power, activation latency, guaranteed hold time and remaining budget
  before authorizing a final slot. Require the backend to perform the timed handoff without a
  scheduling gap.
- Implement [copy admission](SILICON.md#copy-admission) against the stage 9
  record. Use worst-case supply, available current, source and switch
  impedance, loop and transient losses and aggregate load. Enforce both
  voltage bounds and profile-specific start, hold and release under error.
  Recheck before trigger. Ordinary assist can never supply an EPROM pulse.
- Keep exclusive access for the entire required interval. Defer cancellation during the hold.
  Report uncertain programming separately from inability to confirm power release.
- Prevent resets, transfers and teardown on an unsafe line until explicit recovery confirms a
  safe state.
- Distinguish a board-qualified continuous supply from a switched low-impedance assist.
  Compute the safe release time from the profile-specific last-slot reference, required
  offsets, duration and backend uncertainty. Ensure any switched assist is inactive before the
  first read slot. See [programming evidence](SILICON.md).
- Distinguish a final slot known unsent, sent or possibly sent. In the last two cases preserve
  the full required hold even on a late callback, owner generation change, stalled application
  clock or timeout. Require a backend that can bound the hold and release independently of a
  stalled caller. A lost power guarantee leaves the unit uncertain.

## Verification and exit criteria

At each speed test the [stage 57 limits](57_hil-programming.md) exactly
and just outside them. Reject a nominally adequate source after path loss,
a peer exceeding the load budget, a typical-only limit, arithmetic overflow,
an unverified speed or a stale board record. Assert zero final slots.
For original DS24B33, simulate a 3.3 V source, 300 Ω pull-up, 2 mA
load and no other losses. The unassisted 2.7 V fails the 2.8 V floor
even if a later bypass covers the rest of the hold. Test a valid
handoff and reject every unrelated slot while armed.
Freeze caller time before and after the trigger. Observe the independent
timer, earliest allowed end and latest release without host intervention.
Expire an unused arm on that clock and reject a delayed final slot.
Require proof the slot was unsent before treating expiry as a clean abort.
If dispatch raced expiry, preserve the full hold for a possible trigger.
Inject failed disarm, unsolicited bridge reset and lost trigger status.
Verify quarantine across both channels. Charge exposure and retain
uncertainty for every affected unit.
Reject host-terminated assist before arming.

Inject a missing final callback after the trigger, stale completion, insufficient power, early
and late release and a cancellation exactly at the boundary. Verify no competing traffic or
premature reset can enter and uncertain attempts are visible to the owner.

Test just-short and exact budgets, missing capability, late activation, interrupted power,
cancellation on either side of authorization, a competing reset and failed release. Assert
timestamps and ownership from the simulator log.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_12.md` with the tested revision, source references,
delivered `programming-power` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
