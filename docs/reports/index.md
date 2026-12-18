# Stage reports

Use one row per started stage, in [sequence](../prompts/SEQUENCE.json) order.
Update the existing row on resume. Include blocked and owner-closed stages.
Keep unstarted stages in [progress](../prompts/PROGRESS.md) only.

| Stage | Report | Revision | Status |
| --- | --- | --- | --- |

## Checkpoint format

Replace `N` with the numeric ID, `TITLE` with the exact sequence title and
`SHA` with the full 40-character lowercase hexadecimal commit ID. Use the
tested revision when available. If the change is still uncommitted, use the
inspected base commit and identify the tested diff in the evidence. Never
invent a future hash. Use the same revision and status in the report and index.

Add this row to the table above. Use the current status in place of `STATUS`.

~~~text
| N | [report](prompt_N.md) | SHA | STATUS |
~~~

Keep the first two cells of the stage's progress row unchanged. Its third
cell is exactly `NOT_STARTED` before work. Once started, use the following
form with `PARTIAL`, `BLOCKED`, `COMPLETE` or `CLOSED` in place of `STATUS`.

~~~text
STATUS [report](../reports/prompt_N.md)
~~~

Create `docs/reports/prompt_N.md` in Git. Its index and progress links
belong to the [repository inventory](../prompts/COMMON.md#checkpoint-and-resume-rules).
Never add a report to the consumer export. Start the file with the heading below. List all declared
`produces` IDs in sequence order, each in backticks and separated by a comma
and space. Use only one ID if there is only one output. Describe missing
outputs in the body. Use `PASS`, `FAIL`, `BLOCKED` or `NOT RUN` for `RESULT`.
A `COMPLETE` stage requires `PASS` for its assigned checks and evidence.

~~~markdown
# Prompt N — TITLE

| Field | Value |
| --- | --- |
| Stage | N |
| Status | STATUS |
| Revision | SHA |
| Outputs | `first-output`, `second-output` |
| Checks | RESULT |

## Evidence

Describe the actual scope, changed files, consumed and produced artifacts,
paths, revisions and limitations. Identify any selected alternative.
Cite primary sources, permissions, tool versions, executed commands, named
test cases, results and any unavailable checks. Record CI links and the
tested SHA where applicable. Distinguish the base from uncommitted changes.

## Review

Record the full prompt reread, review scopes, inspected revisions, findings,
decisions, fixes and retests. State which evidence remains unverified.

## Next action

Name the next integration owner and retests, or the exact missing input and
resumption step. State remaining qualification limits and any unsynced work.
~~~

Replace all instructional text with actual evidence. Keep each section
nonempty. For an immediate blocker, state what was inspected and what could
not be reviewed. For `CLOSED` append the following section with the explicit
owner decision. Keep unexecuted checks visible.

~~~markdown
## Owner decision

Record the owner instruction, date, scope retired and remaining work.
~~~

Retain dated earlier evidence under the relevant sections on resume. Keep a
single current metadata table. Follow [COMMON](../prompts/COMMON.md) for
reopening and [verification](../prompts/VERIFICATION.md) for exact CI results.
