# Start OneWireEEPROM development

Read [AGENTS.md](../../AGENTS.md), the [index](README.md) and
[execution contract](COMMON.md). Run `python3 scripts/check_promptset.py --next`
from the repository root (`python` on Windows). The command suggests a
stage without executing it. Use [REUSE.md](REUSE.md) to locate the
shared code for that stage. A fresh
sequence begins at [1](1_ecosystem-core-audit.md).

Stage 26 reviews the shared API and hands off the native two-profile
client. Stage 35 adds the packaged owner example.
The host archive, SDK builds and physical campaigns have separate evidence
requirements.

## Standalone Codex runner

Run one queue per checkout. The scheduled runner compares its private
handoff with the single `Next candidate:` line from a successful `--next`.
Use the stage ID from the filename and follow array order. If they disagree,
check the reports and correct the handoff before resuming. Keep runner
files and logs outside the repository.

- **b** covers assessment and delivery. Resume any checked work and keep
  the stage `PARTIAL` until review and acceptance succeed.
- **c** reviews the whole stage in a fresh session. Audits still require
  [two concurrent independent reviewers](DELEGATION.md#audit-stages).
- **d** checks the committed source. After a repair repeat acceptance on
  the new commit. Only close a stage when all applicable checks pass.
  Update the report, index and progress together and supply the completion
  marker requested by the runner.

Work only on the assigned stage and phase. Follow the runner header for
the private commit request and handoff. Leave [Git writes](COMMON.md#ownership)
to the wrapper. After a completion or recorded blocker, rerun `--next`.
Hand off the next eligible stage at b, or idle if no candidate remains.
Use plain `--next` for scheduled work. It leaves the attended campaign
unresolved even when all offline work has passed.
When [CI is deferred](VERIFICATION.md#development-with-ci-deferred), skip
38 and 61 and retain the local checks. This queue grants no hardware access.

## AgentCore

Use one runner at a time. AgentCore 0.10.2 commits all working changes
after each session, even on interruption. Check for unrelated edits
before starting. Select `docs/prompts` in **Run Prompts** and compare the
first proposed task with `--next`, the reports and the actual prerequisites.
Check alternatives, retirements and reopened work before each dispatch.
An earlier Git result can outlive a reopened row. Use **Choose prompts**
to select the eligible work explicitly if the queue differs.

Before switching runners, stop the previous queue and verify the last
checkpoint, report, index and progress on synchronized `main`. Check for
an interrupted turn or a pending push before replacing a stale handoff.
Select the current offline candidate even if another computer completed
stages without AgentCore commits. The deferred queue accepts stage 3's
local review at `43d95e1`. Its `ci-pending` result supplies no CI evidence.

AgentCore gives its interrupted stage 4 commit `85d4968` priority over
the progress row. The [foundation audit](../reports/prompt_4.md) passed
at `93f5ec6` and closed in `5924fe8`. Its `archived` flag in
[SEQUENCE.json](SEQUENCE.json) removes only that completed audit from
dispatch. The checker still verifies the report and every dependency.
Remove the flag when [reopening](COMMON.md#checkpoint-and-resume-rules)
stage 4. CI stages 38 and 61 have separate deferral rules.

For unattended work select software and reviews through 62 in manifest
order, including [66](66_hil-rehearsal.md) before 60. Exclude the last
physical assignment. Reports 56–59 are evidence records inside 67.

Work only on the assigned stage. Run the [local checks](VERIFICATION.md)
and update the [report, index and progress](COMMON.md#checkpoint-and-resume-rules)
together. Use a short `CHECKPOINT:` line for evidence paths and outstanding
work. Leave Git writes to AgentCore. Its fresh review checks the full
change and any fixes. Audit stages still need [two concurrent independent
reviewers](DELEGATION.md#audit-stages).

End the review with `RESULT: COMPLETE` only after all applicable gates pass.
Use `RESULT: INCOMPLETE: <reason>` for local work and
`RESULT: BLOCKED: <missing input>` for an external prerequisite.
A blocker pauses the queue. Select independent eligible work in a new run.
Use `RESULT: CI_PENDING` only for a [required final CI check](VERIFICATION.md#remote-ci-and-release-readiness)
when CI has been restored. Neither runner grants physical access.

## Run the sequence or resume

~~~text
Work in OneWireEEPROM. Read AGENTS.md, README.md, docs/prompts/START_HERE.md,
COMMON.md, SEQUENCE.json, PROGRESS.md, HANDOFFS.md and REUSE.md in docs/prompts.
Recheck blocked items and the actual predecessor artifacts before resuming.
Before adding code, trace the existing function, caller and test. Extend
that path where it fits. Hand off the actual symbols and regression tests.
Skip archived entries and stop before physical work. Execute eligible
unfinished prompts in array order. Require all depends_on
entries and at least one requires_any entry when that list is present.
For stage 44, require a completed report or owner retirement for every
requires_resolved entry. Use only completed extensions as implementation inputs.
Use concurrent independent reviewers for audit stages. Reread the full prompt,
fix confirmed gaps and verify the integrated changes. Update each report,
index, progress row and repository inventory together. Update the consumer
export only for shipped files. Keep the existing branch
and follow the Git and CI checkpoint rules. Preserve other work. Record exact
blockers, proceed with independent stages and revisit new evidence. Stop when
no selected work can advance. Report tested revisions and remaining gates.
Do not tag, publish or delete the promptset.
~~~

## Finish the two original parts first

Optional profiles do not block a release of the two original parts. For
that scope select stages 1–25, 63, 26–39, 55, 66 and 60–62 with at least
one of the two backends and its review. Leave the other stages
`NOT_STARTED`. `--next` always follows the full array and suggests 40
after 39, so select these prompts explicitly. Any extension completed
later reopens 62.

## One attended campaign

Only the operator uses `python scripts/check_promptset.py --next --attended`
to include the campaign after offline review. This grants no device access.
Run `python scripts/hil.py --plan` offline to list the evidence gates.
`--check-software` also exits 2 while the offline handoff is pending.
Finish every active software and audit stage, including blocked work.
Only explicitly owner-retired options may be omitted.
Neither option touches a port or establishes physical eligibility.
The [rehearsal](66_hil-rehearsal.md) must deliver and test the attended
mode before use. After a successful offline handoff, select only
[67](67_hil.md) with the required [private grants](../verification.md#bench-authorization).
Keep 56–59 in their original report slots for traceability. Reopen
affected reviews and public claims when measurements change their inputs.

## Run one stage

~~~text
Work in OneWireEEPROM. Read AGENTS.md, docs/prompts/COMMON.md and
docs/prompts/REUSE.md. Locate the shared code and tests in producer reports.
Run only the next eligible stage in docs/prompts/SEQUENCE.json. Verify actual
inputs and applicable external prerequisites. Complete the original prompt,
review the diff, run applicable checks, update its report and linked records,
then stop at the checkpoint. Record a precise blocker if work cannot finish.
~~~

## Prepare the library

~~~text
Work in OneWireEEPROM. Execute only prompts 1–4 using docs/prompts/COMMON.md.
Use docs/prompts/REUSE.md to compare the proposed split with the existing
foundation and original sources. Produce the comparison,
evidence and independent review records. Stop before implementation prompt 5.
~~~

For a specific range, name the stage IDs and apply the same dependency rules.
For an audit of the promptset itself, inspect the instructions and run the
checkers without executing numbered stages or changing their progress.
Use the [review procedure](DELEGATION.md), [verification guide](VERIFICATION.md)
and [report format](../reports/index.md) for numbered work.
