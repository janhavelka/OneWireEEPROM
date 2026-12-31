# 67 — Run the frozen HIL campaign and review the measurements

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Hardware qualification**. Type: **physical**.
Prerequisites: [66](66_hil-rehearsal.md).
One of: [36](36_audit-idf.md), [37](37_audit-arduino.md).
Produces: `hil-campaign`.
Consumes: `hil-rehearsal`.

## Objective and boundaries

Run the rehearsed campaign once per frozen configuration and report the measurements, exclusions and independent verdicts without developing software on the bench.

[Requirements](FULL_COVERAGE.md) · OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R011, OWE-R012, OWE-R013, OWE-R014

## Source audit

Require `python scripts/hil.py --check-software` to pass. Check every
selected case against the exact stage 66 inventory, backend verdicts and
unchanged candidate. Resolve software omissions offline and refreeze before
proceeding. The plan grants no access. Require [private authorization](../verification.md#bench-authorization)
per setup, unit and operation. Skip cases outside scope with the reason.

Before the bench, [restore CI](VERIFICATION.md#development-with-ci-deferred).
Run 38 and 61 on the frozen candidate and reopen 62 with their results. A
failure returns to its software stage, followed by a new rehearsal.

## Run the frozen procedure

Use the single attended invocation recorded by 66. The following are case
instructions and evidence checkpoints inside that run. No separate coding
sessions, automatic flashing or automatic continuation after uncertain state.

1. Follow [56](56_hil-observation.md) for standard baseline observations,
   including the complete soak and capture checks.
2. Follow [57](57_hil-programming.md) only for matching observed units and
   independently permitted ordinary scratch operations. Recheck authority,
   backup, wear and loaded supply before dispatch. Stop on uncertainty.
3. Use [58](58_hil-extended.md) for independently eligible extensions.
   Each programming row needs its own matching local observation. Preserve
   independent routes when a baseline device is absent.
4. Close safely, retain original evidence privately and run the offline
   [59 audit](59_audit-hardware.md) on every delivered row. Retain per-case
   checkpoints, including refusals. An abort, unsafe ending state or missing
   signal blocks dependent work. Never change code or limits to finish a run.

## Verification and exit criteria

Compare every selected case and setup with its frozen expected outcome.
Keep failures and missing evidence explicit. Require a completed 59 review
of real measurements and at least one accepted row before reporting a
qualified subset. No failures may be counted as passes. Route defects to
the responsible software stage, repeat rehearsal and retest affected cases
on the replacement image. Preserve old records.

## Documentation and delegation

Use [two independent reviewers](DELEGATION.md#audit-stages) for 59.
Reconcile public claims with 60 and reopen 62 when its inputs change.
Preserve CI and release requirements. Never publish private grants or traces.

## Checkpoint and report

List the delivered `hil-campaign` artifacts in `docs/reports/prompt_67.md`.
Keep reports 56–59 in evidence order and identify unmeasured scope.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
