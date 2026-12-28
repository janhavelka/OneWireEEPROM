# 66 — Implement and rehearse the complete HIL campaign offline

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Bench preparation**. Type: **software**.
Prerequisites: [55](55_bench-protocol.md).
Produces: `hil-rehearsal`.
Consumes: `bench-protocol`, `bench-runner`.

## Objective and boundaries

Deliver one tested campaign command for every selected case, including admission, capture, replay, stop handling and reporting, before connecting a fixture.

[Requirements](FULL_COVERAGE.md) · OWE-R003, OWE-R004, OWE-R005, OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R011, OWE-R012, OWE-R013, OWE-R014

## Source audit

Start with [33](33_bench-runner.md), [55](55_bench-protocol.md),
[the planner](../../scripts/hil.py), [the evidence rules](EVIDENCE.md) and
[the bench contract](../verification.md#bench-authorization). Read every
case below and compare the selected capabilities with the actual commands
and tested images. Trace each requirement to a handler and regression.
Use fake transports, instruments, clocks and grants only. Run no discovery,
flashing, programming or port access.

## Complete implementation work

Extend `scripts/hil.py` over the stage 33 runner and stage 55 validator.
Implement the attended entry point and every device command, instrument
adapter, operator checkpoint, transcript parser, measurement calculation,
evidence export and offline replay needed by the frozen plan. Keep the
planner and replay hardware-free. Do not fork device commands in Python.
Require explicit attended mode, private grants and exact image, setup and
case selection before any access. Never infer write permission from a read.

| Case | Implement and prove with synthetic fixtures |
| --- | --- |
| [56](56_hil-observation.md) | Validate inventory, repeated reads, population and topology binding, acquisition interference, the full read-only soak and absence of mutation commands. Reject an absent target with a responding peer, changed topology, ambiguous profiles, disagreeing reads, excess capacitance and inadequate recovery. |
| [57](57_hil-programming.md) | Exercise ordinary scratch vectors through the conditional owner, authorization and wear ledger. Check every power threshold and refusal below, before and after each attempt. |
| [58](58_hil-extended.md) | Match exact profile, speed, setup, operation and image to 36 or 37 and the reviews of 64 and 65 where applicable. Check local observation before scratch. Exercise missing current bounds, speed or population change, partial authority, corrupted integrity evidence, TMF hard reset and mixed 0Bh programming. Reject substitution of another alternative, standard speed for overdrive or a read-only verdict for writes. Refuse unsupported power, authentication, EPROM and irreversible requests. |
| [59](59_audit-hardware.md) | Export the original records and independent replay inputs. Reject a swapped part, stale boot, clipped timing, missing channels, shortened soak, relaxed limits and substituted consumer records. Keep rejected rows and exclusions visible. |

For 57 test the full DS2431 row and original DS24B33 page against a one-byte
grant, a cross-page edit outside the grant by one neighbor and insufficient
reserve for a second recovery copy. Reject 2.8 V before nonzero uncertainty,
a hold short by one tick, a handoff gap and late release. Inject a changed
second read, lost completion despite equal bytes and matching changes to
a neighbor in both final reads before restore. Require no skip, staging,
copy or later dispatch on that mismatch. Retain the backup and quarantine
uncertainty. Test restoration and write-soak permission and budgets separately.
Require refusal of observation-only power, host-only shutoff, stale firmware,
wrong backend, revoked grants and replacement. Simulate corruption and power
loss only. Preserve every [electrical limit](57_hil-programming.md).

## Verification and exit criteria

Run the [registered checks](VERIFICATION.md) including the fake backend,
CLI, replay and complete campaign with labelled synthetic inputs. Exercise
interruption at each state boundary, safe release, failed cleanup, missing
or duplicate outcomes, stale checkpoints and restart with a changed image.
Require one terminal disposition per planned case and configuration. No
silent skip, automatic mutation replay or physical credit from simulation.
Test the packaged images and pin the exact binaries, tools, case matrix,
command lines, equipment settings, operator steps and acceptance thresholds
in the handoff. Run the entire procedure without source edits. A missing
handler, scripted check or replay is unfinished software. A missing physical
measurement remains for 67.

## Documentation and delegation

Document the single attended invocation, read-only default, grant boundaries,
manual equipment steps, abort path and offline replay. Review the end-to-end
negative cases independently. Keep private records outside Git.

## Checkpoint and report

List the delivered `hil-rehearsal` artifacts in `docs/reports/prompt_66.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
