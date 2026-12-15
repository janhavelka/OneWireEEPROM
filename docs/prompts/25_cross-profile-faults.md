# 25 — Exercise both profiles under bus and power faults

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Original DS24B33 and public API**. Type: **software**.
Prerequisites: [24](24_ds24b33-program.md).
Produces: `cross-profile-faults`.
Consumes: `ds24b33-program`.

## Objective and boundaries

Demonstrate the same result and recovery guarantees with two device profiles on a shared line
and independent owners on separate lines.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R002, OWE-R003, OWE-R004, OWE-R005, OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R012

## Source audit

Compare `docs/verification.md`, `docs/consumer-integration.md`, `tests/README.md` and the
actual DS2431 and DS24B33 traces.

## Complete implementation work

- Build a deterministic fault matrix covering each callback boundary from lease acquisition
  through cleanup. Vary clock wrap, cancelled operations, truncated reads, unplugging,
  same-family replacement and lost power.
- Assert per-unit effects, verified prefix, uncertain range, original backend detail and
  cleanup state. Include a lost completion report after a successful simulated copy.
- Attempt reentry and concurrent use during the hold. Reacquire identity and reread affected
  units before any explicit recovery decision. Forbid automatic replay.

## Verification and exit criteria

Run the matrix with both profiles, alternate the selected ROM, reverse the execution order and
repeat under available sanitizers. Preserve failing seeds and minimal traces. Verify
unaffected memory and independent buses remain unchanged.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_25.md` with the tested revision, source references,
delivered `cross-profile-faults` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
