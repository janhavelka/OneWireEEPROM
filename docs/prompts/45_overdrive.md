# 45 — Implement bounded overdrive entry and recovery

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Additional memory profiles**. Type: **software**.
Prerequisites: [26](26_audit-core.md).
Produces: `overdrive`.
Consumes: `audit-core`, `profile-selection`.

## Objective and boundaries

Make high-speed operation an explicit bus-session capability with separate entry rules for
dual-speed and overdrive-only devices.

[Requirements](FULL_COVERAGE.md) · OWE-R002, OWE-R003, OWE-R006, OWE-R008, OWE-R009, OWE-R012

## Source audit

Use docs/architecture.md and the exact device timing diagrams linked from
docs/device-protocol-reference.md. Check the transport clock resolution and speed-switch
contract.

## Complete implementation work

- Provide the portable transition and synthetic traces behind the
  [default-off option](CONVENTIONS.md#static-profile-selection). Hand
  actual profile and backend integration to [65](65_overdrive-integration.md).
  Record the two [transition traces](../reports/index.md#conditional-scope)
  separately as `45:dual-speed` and `45:overdrive-only`.
  Stage 45 alone enables no firmware route or qualification.

- Require both profile and transport capability. Preserve exclusive ownership across
  selection, speed changes, reset and recovery. Guard broadcast transitions on shared buses.
- Invalidate selection and search state when the speed or generation changes. Recover to an
  evidenced state on interrupted entry or exit, otherwise require fresh initialization.
- Distinguish Overdrive Match from Overdrive Skip. Trace each bit across the speed transition,
  any required fast reset and explicit reselection. Derive which other attached devices could
  remain in overdrive. Cover the standard reset for dual-speed parts and the distinct
  overdrive-only path.
- Apply the [speed windows](SILICON.md#reset-speed-and-startup-limits)
  of the DS2431, DS24B33, DS28E07, DS28EC20, DS28E04-100 and DS28E54. In
  overdrive a valid reset low of at most 80 µs keeps overdrive, at least 480 µs returns to
  standard speed, and strictly between 80 and 480 µs resets the device at undetermined speed.
  A DS28E04-100 needs at least 504 µs for a standard reset at `VPUP` ≤ 4.5 V, and the DS24B33
  reset maximum depends on the preceding recovery. Intersect every applicable minimum and
  maximum with the backend's timing uncertainty; apply no universal recovery width. Use the
  distinct overdrive-only path where required. When the observed or guaranteed duration is not
  wholly inside one window, invalidate speed and selection. Require a full
  standard reset for dual-speed recovery only on a compatible line.
  Reject a standard reset on an overdrive-only line.
- Verify timing and supply compatibility for the entire permitted population. Require
  capability checks for the active backend. A standard-speed scan cannot certify absence of
  overdrive-only parts. Record unsupported backend combinations separately.
- Reapply the [line envelope](SILICON.md#line-envelope) and
  [copy admission](SILICON.md#copy-admission) at the active speed.
  Withhold DS24B33 legacy-rate timing pending [Q022](../open-questions.md#silicon-questions).

## Verification and exit criteria

Reject reused standard-speed qualification, a stale pull-up or load,
legacy shortcuts with unresolved threshold and an assist that meets a
standard offset but misses the overdrive origin. Never switch modes
between staging and the trigger.

Test a second previously selected fast device, incompatible mixed participants, a failed
return to normal speed and an intervening search. Block stale Resume and accidental broadcast
access.

Trace standard and fast slots, direct overdrive-only entry, mixed-speed peers, absent
presence, interrupted switching, clock wrap and incompatible supply windows. Prove a failed
transition cannot authorize the next write.

Test overdrive resets at 80 µs and 480 µs, a stretched reset anywhere in 81–479 µs, a
duration whose uncertainty spans a window edge and a 480 µs return with a DS28E04-100 at
4.5 V. Check that an inconclusive duration invalidates speed and selection before further
traffic and that the DS28E04-100 case is rejected before the reset.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_45.md` with the tested revision, source references,
delivered `overdrive` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
