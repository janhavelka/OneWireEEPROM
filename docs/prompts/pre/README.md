# Pre-promptset

Six packages that close the [audit findings](../../audit-2026-12-16.md) too
large for a direct fix. Run them before [stage 1](../1_ecosystem-core-audit.md).
They correct the plan, its contracts and its checkers. They do not execute a
numbered stage and leave stage progress untouched.

## Packages

| ID | Package | Requires | Status |
| --- | --- | --- | --- |
| [P1](P1_decisions.md) | Owner decisions and execution policy | — | NOT_STARTED |
| [P2](P2_silicon-electrical.md) | Silicon, programming-voltage and electrical contracts | P1 | NOT_STARTED |
| [P3](P3_transport-backends.md) | Transport contract, real masters and backends | P1 | NOT_STARTED |
| [P4](P4_plan-gates-checkers.md) | Plan structure, capability gates and checkers | P2, P3 | NOT_STARTED |
| [P5](P5_parity-tooling.md) | Sibling feature parity and tooling | P1, P4 | NOT_STARTED |
| [P6](P6_teds-consumers.md) | TEDS and firmware consumer alignment | P1 | NOT_STARTED |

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
- Keep stage IDs stable. Add new stages with new IDs from 63 and place them in
  array order in [SEQUENCE.json](../SEQUENCE.json). Update the prompt, sequence,
  index, handoffs, progress, coverage and package list together.
- Run `python3 scripts/check_promptset.py --next`,
  `python3 scripts/test_check_promptset.py`, `python3 scripts/check_repository.py`
  and `git diff --check` after each plan or checker change (`python` on Windows).
  Run the native build and tests after a code change.
- Add every new tracked file to `export.include` in
  [library.json](../../../library.json) unless P1 changes the package policy.
- Commit one package at a time. Set its status here to `COMPLETE`, or to
  `PARTIAL` with the open item. Mark the matching rows in the audit record.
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
