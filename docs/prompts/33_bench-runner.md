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
  per-command sequence IDs. Use the [versioned console contract](CLI_CONTRACT.md) and validate
  a complete correlated terminal result. Start in replay or observation mode and keep
  structured evidence with identifiable firmware versions and redacted public fixture IDs.
- For scratch tests require an authorized ordinary region, captured preimage, bound ROM,
  expected generations and per-unit cycle budget including restoration. Keep recovery evidence
  outside the sensor before dispatch. Preserve the backup and account conservatively for
  uncertain attempts across timeout, disconnect or reboot. Never silently retry or restore
  after uncertainty.
- Connect the runner to the compiled stage 30 command processor and fake transport in native
  tests. Verify each supported route, full handshake and expected bus trace. Use scripted byte
  streams separately to inject parser and framing faults.

## Verification and exit criteria

Test truncated, stale, reordered and duplicate replies, unsolicited startup output, target
swaps, reboot during write, missing backup and unexpected additional devices. A lost reply
after actual programming must not cause another copy. Make inconclusive, rejected and
successful campaigns distinguishable in both result data and exit status.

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
