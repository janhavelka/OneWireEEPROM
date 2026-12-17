# 57 — Measure verified writes and safe recovery on scratch parts

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Hardware qualification**. Type: **physical**.
Prerequisites: [56](56_hil-observation.md).
Produces: `hil-programming`.
Consumes: `hil-observation`.

## Objective and boundaries

Exercise maintenance writes on explicitly authorized replaceable hardware in an ordinary
scratch region.

[Requirements](FULL_COVERAGE.md) · OWE-R004, OWE-R005, OWE-R006, OWE-R007, OWE-R008, OWE-R011

## Source audit

Read the exact observation report and confirm programming permission, scratch extent, cycle
budget, backup and power capability for each selected part.

## Complete implementation work

- Enforce [bench authorization](../verification.md#bench-authorization).
  Reserve cycles for all exposed units, uncertainty and restoration.
  Recheck expiry, revocation and replacement. Redact private identifiers.
  Report only the tested driver setup, with no consumer qualification.
- Before any mutation, expand each test vector's caller span to every physical unit it can
  program or leave uncertain under the exact profile, including programming units, recovery
  and restoration. Require that physical-risk span inside the authorized, backed-up scratch
  region and cycle budget, and reject a cross-boundary vector before mutation when this cannot
  be shown. Record caller span and physical-risk span separately in the authorization and
  capture evidence.
- Capture the original bytes and adjacent units. Test a bounded changed row, partial update,
  cross-unit change and unchanged update. Measure final slot, power hold, readback and bus
  release. Restore and verify permitted bytes after an unambiguous successful session.
- Use simulation for intentional corruption or power loss unless a separate destructive test
  is explicitly authorized. Quarantine uncertain results for diagnosis. Avoid automatic replay
  or implicit restoration after uncertainty.
- Repeat the workload comparison during programming. Measure remote voltage and current
  throughout the final-slot handoff, powered interval and recovery. Confirm budget admission
  and no missed acquisition deadlines under the chosen contention. Track attempts per physical
  unit, including uncertain and restorative copies. Require fresh target proof before any
  restoration.

## Verification and exit criteria

Compare independent before, written and restored images and measured timing under stated
conditions. Reject any neighbor change, unexplained result or missing capture. Never treat a
successful write as a lifetime test. Check that a vector whose physical-risk span leaves the
scratch region or exceeds the remaining cycle budget is refused before mutation.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Confirm fixture, action, scope and prior authorization before touching hardware. Record tool,
board and firmware revisions. Keep simulated observations separate from measured evidence.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_57.md` with the tested revision, source references,
delivered `hil-programming` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
