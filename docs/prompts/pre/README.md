# Pre-promptset

Six packages that close the [audit findings](../../audit-2026-12-16.md) too
large for a direct fix. Run them before [stage 1](../1_ecosystem-core-audit.md).
They correct the plan, its contracts and its checkers. They do not execute a
numbered stage and leave stage progress untouched.

## Running the packages

Check [package progress](PROGRESS.md) before starting. P1 requires owner
decisions. If any are pending, resolve them in the [decision register](../../decisions.md#p1-owner-review)
before resuming P1. Every other package depends on P1.

Once the decisions are recorded, select `docs/prompts/pre` in AgentCore
and use **Only the next prompt** to finish P1. Check its result before
queuing P2–P6. The six original files run in order from
P1 through P6. The parent [sequence](../SEQUENCE.json) and its checker
cover the numbered stages after these packages.

P3, P4 and P5 can add stages and edit the same sequence and checker. Run those
changes one at a time in that order. P2 and P6 edit different files and may run
in parallel with P3. P1 must finish first: the other packages implement its
decisions and must not reopen them.

## Rules

- Follow [AGENTS.md](../../../AGENTS.md). Work on the existing branch.
- P1 records each open choice as a **Proposed** decision with a recommended
  default and the evidence behind it. Implement a decision only after the owner
  accepts it. OWE-D019 (sibling parity) and OWE-D020 (commit and push model) are
  already accepted.
- When the work or a primary source contradicts an accepted decision, record a
  new decision with the next free ID that names the one it refines or replaces.
  Never reuse or silently change an accepted ID.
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
- Add every new tracked file to `export.include` in
  [library.json](../../../library.json) unless P1 changes the package policy.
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
