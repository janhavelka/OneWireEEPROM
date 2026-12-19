# Start OneWireEEPROM development

Read [AGENTS.md](../../AGENTS.md), the [index](README.md) and
[execution contract](COMMON.md). Run `python3 scripts/check_promptset.py --next`
from the repository root. The command suggests a stage without executing it.
Complete the [pre-promptset](pre/README.md) first; it corrects this plan from
the [promptset audit](../audit-2026-12-16.md). Then begin at
[1](1_ecosystem-core-audit.md) for a fresh sequence.

The first shared API review is stage 26. The initial downstream handoff is 35.
The host archive, SDK builds and physical campaigns have separate evidence
requirements.

In AgentCore compare the proposed queue with `--next` and the current
reports before each run. Select eligible prompts explicitly, including
reopened work. A previous runner completion can outlive a reopened row.
Check alternative and retirement prerequisites here even if the runner
only checks file order. Follow the [CI checkpoints](VERIFICATION.md#remote-ci-and-release-readiness)
when the candidate requires a push before review can finish.

## Run the sequence or resume

~~~text
Work in OneWireEEPROM. Read AGENTS.md, README.md, docs/prompts/START_HERE.md,
COMMON.md, SEQUENCE.json, PROGRESS.md and HANDOFFS.md in docs/prompts.
Recheck blocked items and the actual predecessor artifacts before resuming.
Execute every eligible unfinished prompt in array order. Require all depends_on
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

## Run one stage

~~~text
Work in OneWireEEPROM. Read AGENTS.md and docs/prompts/COMMON.md.
Run only the next eligible stage in docs/prompts/SEQUENCE.json. Verify actual
inputs and applicable external prerequisites. Complete the original prompt,
review the diff, run applicable checks, update its report and linked records,
then stop at the checkpoint. Record a precise blocker if work cannot finish.
~~~

## Prepare the library

~~~text
Work in OneWireEEPROM. Execute only prompts 1–4 using docs/prompts/COMMON.md.
Review the original sources and existing foundation. Produce the comparison,
evidence and independent review records. Stop before implementation prompt 5.
~~~

For a specific range, name the stage IDs and apply the same dependency rules.
For an audit of the promptset itself, inspect the instructions and run the
checkers without executing numbered stages or changing their progress.
Use the [review procedure](DELEGATION.md), [verification guide](VERIFICATION.md)
and [report format](../reports/index.md) for numbered work.
