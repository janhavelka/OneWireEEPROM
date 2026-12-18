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

## Structured evidence

Append an `Evidence record` level-two heading and a single tilde-fenced
`json` block to each stage report. Use these keys. The values below
illustrate a blocked stage with no prerequisites.

~~~json
{
  "alternative": null,
  "inputs": {},
  "reopened": null,
  "evidence": [{"reference": "Reviewed source access in the stage work log", "result": "BLOCKED"}],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~

- `alternative` holds the selected `requires_any` ID as an integer, or
  null where no alternative applies. In `inputs`, map each unconditional
  prerequisite and the selected alternative to its full commit SHA. Stage 44
  also lists the resolved extensions, using the retirement report's revision
  for each owner-closed extension. An owner-closed report has empty inputs
  and a null alternative.
- `reopened` is null for fresh work. Use an ISO date for a reopened report
  and record the reason, prior evidence and affected scopes in prose. Retain
  prior input revisions during reopening. Complete reports must cite current
  complete inputs, with owner retirement accepted only as a disposition at 44.
- `evidence` lists concrete references to artifacts, commands with results
  or logged blockers. Use the same result vocabulary as `Checks`. Include
  passing evidence for a completed stage. Explain any uncommitted candidate
  diff and remaining limits in the prose sections.
- `scope` maps each exact `producer-stage:scope-id` to the producer's report
  revision. Use lower-case identifiers with letters, digits, dot, underscore,
  slash or hyphen. Document how each ID resolves to the exact device, revision,
  mode, operation, backend, board and configuration as applicable. Stages
  31–32, 40–43, 45–53, 56–58 and 64–65 record delivered rows. Reviews 36, 37,
  44, 54 and 59 copy the rows they reviewed at their producing revisions,
  covering all complete inputs in their review scope. Stage 60 lists exactly the
  rows advertised in the docs and package. Stage 61 and 62 use the same list
  and require matching completed reviews for those rows. Remove unsupported
  claims from the advertised set and describe them in the partial verdict.
  Leave `scope` empty where none applies.
- `archive` at 29, 34, 35, 61 and 62 is an object containing `candidate`,
  `members_sha256` and `contents_sha256` from the exact
  [candidate packaging procedure](../prompts/VERIFICATION.md#candidate-archive-identity).
  Use null where the check is still open or outside the stage scope.
- `ci` maps each required job at 38 and 61 to an object with `revision`,
  `result` and `url`. Use the report candidate SHA and a link to the job.
  Results are `success`, `failure`, `cancelled`, `pending`, `skipped` or
  `unavailable`. Only terminal success counts, and unavailable jobs may have
  an empty link. Include `native`, `native-debug`, `sanitizer`, `package`
  and `runner` and all applicable SDK jobs. For completed SDK rows at 38
  and advertised SDK rows at 61 use `idf/<scope-id>` or `arduino/<scope-id>`
  as the required result key.
  Record every required variant and its link even when several contribute to
  the same scope. Use an empty object in other stages.
- `verdict` at completed stage 62 is `partial` or `release-ready`. The latter
  needs verified CI and the same regenerated archive as 61. Use null elsewhere.

The checker verifies report shape, claim coverage and locally available Git
commit objects. Reviewers verify the artifact contents, test logs, links,
physical evidence and authorization. Keep private details out of the report.
