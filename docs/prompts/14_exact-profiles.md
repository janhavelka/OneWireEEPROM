# 14 — Encode exact DS2431 and original DS24B33 profiles

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **DS2431 and exact profiles**. Type: **software**.
Prerequisites: [13](13_audit-bus.md).
Produces: `exact-profiles`.
Consumes: `audit-bus`.

## Objective and boundaries

Represent both device geometries and capability limits without selecting a destructive
operation from a ROM family code.

[Requirements](FULL_COVERAGE.md) · OWE-R003, OWE-R004, OWE-R008, OWE-R009, OWE-R011

## Source audit

Trace each field to stage 3 source tables and `docs/device-profile-contract.md`. Check
collisions and revision distinctions in `docs/device-support.md`.

## Complete implementation work

- Under [OWE-D031](../device-profile-contract.md#exact-identity-and-bounded-access)
  keep ambiguous devices visible in ROM inventory. Reject memory access
  before issuing any memory command, including an identification read at
  008Eh on an ambiguous 2Dh device. Test colliding families 23h and 2Dh.
- Create typed profile IDs with manufacturer, revision applicability, region permissions,
  address order, page, scratchpad, copy granularity, timing and power evidence. Separate
  reported silicon facts from available driver operations.
- Require caller provenance for the [original DS2431 marking and DS24B33
  variant](SILICON.md). Distinguish an original DS2431 branded A1 from
  the automotive DS2431-A1 order code. A family code cannot identify
  either distinction. Require an exact part before any memory command.
- Implement one checked range and next-unit calculation for passive
  [queries and execution](../consumer-integration.md#bounded-operations).
  Cover physical origin, region kind and capacity, unit start, size,
  alignment, covered slice and full risk. Distinguish page, scratchpad
  and programming boundaries. Separate ordinary, control, OTP and
  reserved regions. A query never probes or grants authority.
- Represent command-specific CRC availability, completion pattern, timing origin and read side
  effects separately from memory geometry. Bind each capability to the chosen revision,
  operating window, declared bus population and backend. Keep unavailable or conflicting
  evidence unavailable to the write path.
- Use the [evidence rules](EVIDENCE.md) for all subsequent profiles. Describe the minimum
  preimage and verification extent for each operation and the physical programming units at
  risk.
- Model [D026 and D027](../device-profile-contract.md#first-two-profiles)
  separately from silicon geometry. Record legal partial DS24B33 ranges,
  full-page driver policy, DS2431 preparation and distinct activation authority.
  Combine footprints with stage 6 bounds for time, power, attempts,
  workspace and evidence capacity. Include recovery before staging.
  A protection or lock observation needs a matching source and generation.
  Otherwise report unknown and require explicit checks where applicable.

## Verification and exit criteria

Reject ambiguous reads, controls and writes even at a common address.
Compare a one-byte edit with row-only and page-wide authority. Reject
short DS24B33 driver staging and an FFh snapshot as preparation evidence.

Demonstrate the two initial parts cannot inherit each other’s copy size, CRC assumptions or
programming clock origin. Reject a revision with unresolved limits during write admission.
Refuse the automotive part on the original path and an unresolved
DS24B33 versus DS24B33A binding even with a valid ROM. Withhold programming
on an original DS2431 of unknown marking even if offered a 12.5 ms hold.

Exercise both geometries, full capacity, last byte, zero length, extreme offsets and lengths,
shared families 0x2D and 0x23 and unsupported revisions. Confirm no writes are advertised
before implementation. Test a partition starting at byte 1 and one
ending inside a unit. Allow in-range reads. Reject a first or last byte
edit exposing an unauthorized neighbor. Check overflow and zero traffic.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_14.md` with the tested revision, source references,
delivered `exact-profiles` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
