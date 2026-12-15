# 33 — Implement a reproducible host runner and trace replay

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Firmware and consumers**. Type: **software**.
Prerequisites: [28](28_native-qualification.md), [30](30_shared-console.md).
Produces: `bench-runner`.
Consumes: `native-qualification`, `shared-console`.

## Objective and boundaries

Make board evidence reproducible without assuming access to a physical sensor.

[Requirements](FULL_COVERAGE.md) · OWE-R002, OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R011, OWE-R012

## Source audit

Read CLI_CONTRACT.md, peer HIL scripts and the exact device command traces. Inspect the
console grammar at its delivered revision.

## Complete implementation work

- Implement a host runner with explicit port, target, time budget, capability negotiation and
  per-command sequence IDs. Default to replay or observation. Save structured results with
  redacted fixture IDs and identifiable firmware versions.
- For optional scratch testing require a bounded ordinary region, backup, allowed cycle count
  and explicit maintenance scope. Abort on target change or uncertain completion. Never
  silently retry a mutation.

## Verification and exit criteria

Exercise synthetic UART streams with truncated, stale, reordered and duplicate replies, reboot
during write, missing backup and unexpected additional devices. Verify that every inconclusive
run exits distinctly from success.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_33.md` with the tested revision, source references,
delivered `bench-runner` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
