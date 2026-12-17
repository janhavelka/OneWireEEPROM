# Pre-promptset

Six packages that close the [audit findings](../../audit-2026-12-16.md) too
large for a direct fix. Run them before [stage 1](../1_ecosystem-core-audit.md).
They correct the plan, its contracts and its checkers. They do not execute a
numbered stage and leave stage progress untouched.

## Running the packages

Read [package progress](PROGRESS.md) and the [accepted decisions](../../decisions.md#p1-engineering-decisions).
In AgentCore select `docs/prompts/pre` directly. Check that the first
unfinished package has its prerequisites. Work through P1–P6 in order.
The parent [sequence](../SEQUENCE.json) and checker cover the numbered
stages only. Finish all six packages before starting stage 1.

Run one package at a time in this checkout. P3, P4 and P5 update the
same sequence and checks. P6 owns the consumer comparison. If a
prerequisite is missing, record the gap and keep that package open.

## Rules

- Follow [AGENTS.md](../../../AGENTS.md). Work on the existing branch.
- Apply the accepted decisions in the owning contracts, stage files and
  checks. Resolve ordinary implementation details against primary sources
  and the pinned peers. Do not stop at a list of recommendations.
- Preserve accepted IDs. If evidence contradicts an accepted decision,
  identify the affected requirements, record a proposed revision under a
  new ID and isolate only the work needing owner input. Never infer
  permission to operate hardware, publish or change external repositories.
- Verify every finding against the current tree before acting on it. Drop a
  finding that no longer applies and say so in the audit record. The
  independent verdicts in the [audit record](../../audit-2026-12-16.md#independent-verification)
  limit several proposed corrections; follow them.
- Use manufacturer documents for every electrical or protocol statement and
  cite revision and page. Never write an unverified value. Mark DS2505, the
  GX2505 document and the other unresolved interpretations as open until a
  primary source settles them.
- Keep stage IDs stable. Give new stages IDs above the current maximum and
  place them in [SEQUENCE.json](../SEQUENCE.json) in execution order. Update the prompt, sequence,
  index, handoffs, progress, coverage and package list together.
- Run `python3 scripts/check_promptset.py --next`,
  `python3 scripts/test_check_promptset.py`, `python3 scripts/check_repository.py`
  and `git diff --check` after each plan or checker change (`python` on Windows).
  Run the native build and tests after a code change.
- Keep the explicit [export list](../../../library.json) in sync until
  P3 migrates it with the package tests under OWE-D025. After that, check
  the consumer package and repository inventory separately.
- Update the [package table](PROGRESS.md) and matching audit rows. Mark
  unfinished work `PARTIAL` and identify the open item.
- In AgentCore, leave Git operations to the runner. Keep the active prompt
  files, project instructions and agent settings unchanged. Record any
  required changes to those inputs for separate review. For a manual run,
  follow the repository Git workflow and commit one package at a time.
- A package is complete when its exit conditions hold on the committed tree.
  A recorded decision without the matching change is not complete.

## Start a package

~~~text
Work in OneWireEEPROM. Read AGENTS.md, docs/audit-2026-12-16.md and
docs/prompts/pre/README.md. Execute only package P<n>. Verify its findings
against the current tree, implement its accepted decisions, make the
changes, run the listed checks and update the status table and the audit
record. Do not start a numbered stage.
~~~
