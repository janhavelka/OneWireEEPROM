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
When [CI is deferred](VERIFICATION.md#development-with-ci-deferred), skip
38 and 61 and retain the local checks. This queue grants no hardware access.

## AgentCore

Select `docs/prompts` and compare the proposed queue with `--next` and the current
reports before each run. Select eligible prompts explicitly, including
reopened work. A previous runner completion can outlive a reopened row.
Check alternative and retirement prerequisites here even if the runner
only checks file order. When `--next` reports [deferred CI](VERIFICATION.md#development-with-ci-deferred),
**All remaining prompts** omits 38 and 61. Local checks and independent
reviews still apply. Otherwise follow the [CI checkpoints](VERIFICATION.md#remote-ci-and-release-readiness).

## Run the sequence or resume

~~~text
Work in OneWireEEPROM. Read AGENTS.md, README.md, docs/prompts/START_HERE.md,
COMMON.md, SEQUENCE.json, PROGRESS.md, HANDOFFS.md and REUSE.md in docs/prompts.
Recheck blocked items and the actual predecessor artifacts before resuming.
Before adding code, trace the existing function, caller and test. Extend
that path where it fits. Hand off the actual symbols and regression tests.
Skip archived entries. Execute eligible unfinished prompts in array order. Require all depends_on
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
that scope select stages 1–25, 63, 26–39, 55–57 and 59–62 with at least
one of the two backends and its review. Leave the other stages
`NOT_STARTED`. `--next` always follows the full array and suggests 40
after 39, so select these prompts explicitly. Any extension completed
later reopens 62.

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
