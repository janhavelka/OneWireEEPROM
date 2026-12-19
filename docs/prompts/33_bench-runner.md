# 33 — Implement a reproducible host runner and trace replay

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Firmware and consumers**. Type: **software**.
Prerequisites: [28](28_native-qualification.md), [30](30_shared-console.md).
Produces: `bench-runner`.
Consumes: `native-qualification`, `shared-console`, `profile-selection`.

## Objective and boundaries

Make board evidence reproducible without assuming access to a physical sensor.

[Requirements](FULL_COVERAGE.md) · OWE-R002, OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R011, OWE-R012, OWE-R014

## Source audit

Read CLI_CONTRACT.md, peer HIL scripts and the exact device command traces. Inspect the
console grammar at its delivered revision.

## Complete implementation work

- Implement the [read-only soak](ASSURANCE.md#read-only-soak) with a
  predeclared duration, workload, failure thresholds and heap and console
  telemetry. Keep dry-run and replay port-free. Reject write soaks in
  this mode regardless of permission. Deliver deterministic fake-clock
  fixtures for completion, cancellation, overrun, lost data, counter reset,
  revocation and forbidden writes. Prove zero programming and restoration.
  Test the separate programming campaign gates offline. Reject a write
  soak with ordinary scratch permission alone or an insufficient cycle
  reservation for even one unit.
- Adapt the [HIL tools](SOURCE_MAP.md#tooling-and-project-files) with
  bounded benchmarks, scripted procedures, timeout sweeps and negative
  guards on the native fake. Check declared firmware, framework, capacity
  and transfer limits against the handshake. Keep timestamped transcripts
  and checkpointed machine records private. Bind the plan, baseline digest,
  runner revision and effective options to each run. Reject duplicate
  fields, contradictory transfer evidence and missing finalization.
  Report per-command timing and the slowest operation. Generate redacted
  Markdown summaries. Test interruption, stale evidence and an explicit live-run
  requirement that rejects dry runs. Never open a port, reset or flash
  hardware as a side effect of planning or replay.

- Own host runner and replay CI. Add the bounded [runner parser fuzz regressions](ASSURANCE.md#parser-and-build-assurance), including invalid session and sequence inputs.

- Compare the [static selection](CONVENTIONS.md#static-profile-selection),
  backend, speed and per-operation capabilities in the handshake with
  the campaign request. Reject absent, stale or mismatched combinations
  before dispatch. Reject an unverified source or a different commit
  with the same version for live use. Supply positive and refusal replay
  fixtures to 64–65.

- Implement a host runner with explicit port, target, time budget, capability negotiation and
  per-command sequence IDs. Use the [versioned console contract](CLI_CONTRACT.md) and validate
  a complete correlated terminal result. Start in replay or observation mode and keep
  structured evidence with identifiable firmware versions and redacted public fixture IDs.
- Restrict scratch tests and all mutating diagnostics to an authorized
  region of ordinary memory. Enforce the [maintenance rules](CLI_CONTRACT.md#diagnostic-commands)
  independently in the runner and firmware. Test disguised commands,
  exhausted per-unit budgets and revoked restoration permission.
  Record the caller span and [entire physical-risk span](EVIDENCE.md#mutation-evidence-by-physical-unit)
  separately and require both to fit that region. Bind the ROM and expected
  generations. Require a verified backup and a cycle budget for every exposed
  unit, including recovery and restoration. Keep recovery evidence outside
  the sensor before dispatch. Preserve the backup and account conservatively
  for uncertain attempts across timeout, disconnect or reboot. Never silently
  retry or restore after uncertainty.
  Send the full expected unit for each ordinary step under the
  [maintenance rules](CLI_CONTRACT.md#diagnostic-commands). Reject a
  missing or stale expectation independently of console checks.
- Connect the runner to the compiled stage 30 command processor and fake transport in native
  tests. Verify each supported route, full handshake and expected bus trace. Use scripted byte
  streams separately to inject parser and framing faults.

## Verification and exit criteria

Reject a valid caller range whose final exposed page exceeds the grant.
In a separate native fixture, provide a grant, backup and cycle budget
covering the full DS2431 register row `0080h–0087h`. Set the simulated
factory byte at `0085h` to `55h` and leave copy protection open. Target the writable
user byte `0086h` in that row ([Rev 16, Fig. 5 p. 7 and p. 8](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=7)).
Require the runner to refuse the scratch test before dispatch. Submit the
same target directly to the console for both update and scratch test.
Both must reject the nonordinary register with zero bus traffic.

Test truncated, stale, reordered and duplicate replies, unsolicited startup output, target
swaps, reboot during write, missing backup and unexpected additional devices. A lost reply
after actual programming must not cause another copy. Make inconclusive, rejected and
successful campaigns distinguishable in both result data and exit status.
Exercise the compiled console on both geometries. After a successful
runner check, inject matching changed preimage reads after a pause
and before restore. Require a stale result without skip, staging,
copy or later dispatch. Preserve the original backup and prior debits.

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
