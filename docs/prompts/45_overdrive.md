# 45 — Implement bounded overdrive entry and recovery

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Additional memory profiles**. Type: **software**.
Prerequisites: [26](26_audit-core.md).
Produces: `overdrive`.
Consumes: `audit-core`.

## Objective and boundaries

Make high-speed operation an explicit bus-session capability with separate entry rules for
dual-speed and overdrive-only devices.

[Requirements](FULL_COVERAGE.md) · OWE-R002, OWE-R003, OWE-R006, OWE-R008, OWE-R009, OWE-R012

## Source audit

Use docs/architecture.md and the exact device timing diagrams linked from
docs/device-protocol-reference.md. Check the transport clock resolution and speed-switch
contract.

## Complete implementation work

- Require both profile and transport capability. Preserve exclusive ownership across
  selection, speed changes, reset and recovery. Guard broadcast transitions on shared buses.
- Invalidate selection and search state when the speed or generation changes. Recover to an
  evidenced state on interrupted entry or exit, otherwise require fresh initialization.
- Distinguish Overdrive Match from Overdrive Skip. Trace each bit across the speed transition,
  any required fast reset and explicit reselection. Derive which other attached devices could
  remain in overdrive. Cover the standard reset for dual-speed parts and the distinct
  overdrive-only path.
- Verify timing and supply compatibility for the entire permitted population. Require
  capability checks for the active backend. A standard-speed scan cannot certify absence of
  overdrive-only parts. Record unsupported backend combinations separately.

## Verification and exit criteria

Test a second previously selected fast device, incompatible mixed participants, a failed
return to normal speed and an intervening search. Block stale Resume and accidental broadcast
access.

Trace standard and fast slots, direct overdrive-only entry, mixed-speed peers, absent
presence, interrupted switching, clock wrap and incompatible supply windows. Prove a failed
transition cannot authorize the next write.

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
