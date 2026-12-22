# 14 — Encode exact DS2431 and original DS24B33 profiles

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **DS2431 and exact profiles**. Type: **software**.
Prerequisites: [13](13_audit-bus.md).
Produces: `exact-profiles`.
Consumes: `audit-bus`.

## Objective and boundaries

Represent both device geometries and capability limits without selecting a destructive
operation from a ROM family code.

[Requirements](FULL_COVERAGE.md) · OWE-R003, OWE-R004, OWE-R008, OWE-R009, OWE-R011, OWE-R012

## Source audit

Trace each field to stage 3 source tables and `docs/device-profile-contract.md`. Check
collisions and revision distinctions in `docs/device-support.md`.

## Complete implementation work

- Under [OWE-D031](../device-profile-contract.md#exact-identity-and-bounded-access)
  keep ambiguous devices visible in ROM inventory. Reject memory access
  before issuing any memory command, including an identification read at
  008Eh on an ambiguous 2Dh device. Test colliding families 23h and 2Dh.
- Use typed IDs and small immutable records for manufacturer, revision,
  permissions, address order, page, scratchpad, copy granularity, timing
  and power evidence. Use direct profile functions for command behavior.
  Keep silicon facts separate from available operations.
- Require caller provenance for the [original DS2431 marking and DS24B33
  variant](SILICON.md). Distinguish an original DS2431 branded A1 from
  the automotive DS2431-A1 order code. A family code cannot identify
  either distinction. Require an exact part before any memory command.
- Implement [`checkRange` and `nextUnit`](REUSE.md#memory-and-profiles)
  once for [queries and execution](../consumer-integration.md#bounded-operations).
  Check `offset <= capacity` then `length <= capacity - offset` before
  translating from the checked region origin. Return physical start,
  size, alignment and covered slice. On nonempty input each step must
  advance. Distinguish page, scratchpad and programming boundaries.
  Separate ordinary, control, OTP and reserved regions. A query never
  probes or grants authority.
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
  Use the requested operation to add affected controls, neighbors and
  repeated units to the full risk. Compare a one-row edit with a four-row
  D027 preparation at the same address. Combine footprints with stage 6
  bounds for time, power, attempts, workspace and evidence capacity.
  Include recovery before staging.
  A protection or lock observation needs a matching source and generation.
  Otherwise report unknown and require explicit checks where applicable.
  Report a part without protection controls, such as the original
  DS24B33, as its own value and never as unknown.
- Own one public, passive query for the
  [bounds and workspace](../consumer-integration.md#bounded-operations) of a
  request. Expose it with the stage 16 client. Each operation producer
  supplies its worst-case factors and tests misaligned, overlapping and
  short storage. Stages 26, 27 and 30 use the same query.
- Bind the caller's grant to route, bus epoch, ROM, exact profile,
  connection and configuration generations, operation and allowed region
  and span. Include all exposed units and maximum copies for mutations.
  Check scope against the request and current stage 6 owner state before
  traffic and recheck before each trigger. Keep permission policy in the
  owner. Size caller workspace and records for the complete physical plan.
  Require no storage for unrelated units.

## Verification and exit criteria

Reject ambiguous reads, controls and writes even at a common address.
With identical spans and generations, substitute a grant for another
ROM, route, epoch, profile or operation, one at a time. Refuse each
without traffic. Repeat on the real bindings as operations land.
Compare a one-byte edit with row-only and page-wide authority. Reject
short DS24B33 driver staging and an FFh snapshot as preparation evidence.

Demonstrate the two initial parts cannot inherit each other’s copy size, CRC assumptions or
programming clock origin. Reject a revision with unresolved limits during write admission.
Refuse the automotive part on the original path and an unresolved
DS24B33 versus DS24B33A binding even with a valid ROM. Withhold programming
on an original DS2431 of unknown marking even if offered a 12.5 ms hold.

Trace the two-byte edit at offset 7 in the reuse guide. Check each slice
against independently written expectations. Exercise both geometries,
full capacity, last byte, zero length, extreme offsets and lengths,
shared families 0x2D and 0x23 and unsupported revisions. Confirm no writes are advertised
before implementation. Test a partition starting at byte 1 and one
ending inside a unit. Allow in-range reads. Reject a first or last byte
edit exposing an unauthorized neighbor. Check overflow and zero traffic.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

[Document and review the integrated changes](COMMON.md#deliver-and-review).

## Checkpoint and report

List the delivered `exact-profiles` artifacts in `docs/reports/prompt_14.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
