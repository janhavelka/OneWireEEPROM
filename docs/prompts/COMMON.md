# Execution contract

Work on the requested scope. The [roadmap](../roadmap.md) describes the product.
The [sequence](SEQUENCE.json) orders its implementation and reviews.
Preserve the CRC and ROM helpers. Use caller-owned buses, exact device profiles
and a separate transport. Keep TEDS parsing and product policy outside the driver.

## Start or resume

1. Read [AGENTS.md](../../AGENTS.md), the [decisions](../decisions.md),
   [requirements](../requirements.md), [architecture](../architecture.md), the
   original stage prompt and the shared contract sections it links. Inspect
   the branch, HEAD, upstream and local changes. Preserve concurrent work.
   Leave synchronization to the dispatching runner. In manual sessions
   fast-forward only when safe.
2. Run `python3 scripts/check_promptset.py --next`. Check [progress](PROGRESS.md)
   and the [reports](../reports/index.md). Skip entries with `archived: true`
   and follow the [CI deferral](VERIFICATION.md#development-with-ci-deferred)
   when reported. Work in array order among eligible stages.
   Every ID in `depends_on` must be `COMPLETE`. If `requires_any` is
   present, at least one ID from that flat list must also be `COMPLETE`.
   Record which alternative supplied the evidence for each delivered row.
   Other alternatives keep their own status and scope. Stage 44 alone uses `requires_resolved` to
   accept an owner retirement as a documented disposition. Only completed
   extension inputs supply implementation evidence.
3. Verify [handoffs](HANDOFFS.md) by opening the producer prompts, reports,
   files and tests at the recorded revisions. Check each consumed artifact
   against the current tree. Record paths and any changes since review.
   A status flag cannot establish source access, hardware identity or permission.
   Check the external inputs named by the prompt before relying on them.
4. For implementation work, use [REUSE.md](REUSE.md) and the producer's
   report. Open the definition, a caller and its test at the current revision.
   Search for equivalent behavior even if a suggested name is absent.
   Check availability against the actual prerequisites. Profiles that
   depend only on 26 can proceed before 27 or 30 and independently of
   other optional profiles.
5. Identify the deliverable, affected files, original sources, acceptance tests
   and remaining limitations. Use the [source map](SOURCE_MAP.md) to inspect
   sibling code read-only. Distinguish the published revision from local edits.

## Deliver and review

- Prefer the smallest readable change under [D048](../decisions.md#consumer-fit-and-simplicity).
  Call the existing function when its behavior fits. If part differs,
  share the identical steps and keep the difference at the relevant
  profile, backend or caller. Introduce a helper at the first real need
  for sharing. Preserve independent checks and test expectations.
- For a shared edit, trace one successful call and one failure through
  cleanup. Retest the original caller alongside the new one. Check counts,
  effects and cleanup as well as output. For design work use a walkthrough.
  Leave missing required producer work with its owning stage under the
  [reopening rules](#checkpoint-and-resume-rules). Avoid a parallel workaround.
- A later stage may extend earlier code additively. Rerun that code's tests
  and record the change in its own report. Reopen the producer only if its
  reported behavior, its tests or an audited claim changes.
- Split a large stage into checkpoints that each build and pass, such as a
  read path before its programming path. Between them leave the stage
  `PARTIAL` with the next action.
- Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md),
  [evidence](EVIDENCE.md) and [coverage](FULL_COVERAGE.md). Use primary
  sources for protocol and format claims. Name the exact missing source for
  any unresolved behavior. Never invent constants, fixtures or passing tests.
- For OWE-R014 use the [parity inventory](PARITY.md). Stage 1 creates
  `docs/peer-api.md`. Each producer checks its assigned rows there and
  records the feature, revision, test, result and limits in its report.
  Update the matrix when a disposition changes.
- Deliver a usable unit with its negative cases, error handling, tests and
  documentation. Register new tests in the relevant test entry point. Update
  affected API comments, examples, CLI, guides, change log and coverage claims.
  When a consumer is still planned, identify the later stage that owns its
  integration and retest. Keep scope and dependency changes consistent across
  prompts, sequence, indexes, handoffs, requirements and tests.
- After integrating, reread the entire original prompt. Check each requirement
  and failure path against the actual changes. Follow the
  [review procedure](DELEGATION.md). Delegate disjoint reviews where
  available. Audit stages require at least two concurrent independent
  reviewers. Reproduce findings, retest fixes and record unresolved claims.
- Use the [verification procedure](VERIFICATION.md) for affected checks and
  remote CI. It names the [stages that wait for CI](VERIFICATION.md#ci-ownership).
  A missing toolchain, device, publication or remote run blocks the work or
  claim that requires it. Continue independent local checks, development
  and reviews. For each unavailable check name the exact
  missing input and a reproducible way to resume. Preserve CI triggers
  and checks. In CI stages 38 and 61 keep implementation, evidence review
  and [Git ownership](#ownership) separate.
  For physical work record tool, board and firmware revisions separately
  from simulated results.

## Checkpoint and resume rules

Keep `NOT_STARTED` until work begins. Record every started stage, including
an immediate stop, in the [report and index format](../reports/index.md).
Include the tested revision, sources, delivered artifacts, checks and
remaining evidence. Update its [progress row](PROGRESS.md) in the same
change. Reread the prompt before the [Git checkpoint](#ownership).

Under [OWE-D025](../decisions.md#p1-engineering-decisions), keep prompts,
reports, tests and tooling in the repository only. The sequence and
report index account for numbered additions. Maintain other required
developer inputs in [the repository checker](../../scripts/check_repository.py).
Stage 29 supplies the fake separately as native test support.
For consumer changes update both the exact [manifest](../../library.json)
and [expected archive](../../scripts/check_package.py). Run the
[packed-client checks](VERIFICATION.md#plan-documentation-and-package-inventory).
Keep restricted sources, private inputs and local build products out of both.
Group local outputs under an ignored build directory. Use a fresh
subdirectory for each package check or changed toolchain. Once results
are recorded, clean up your own finished builds and disposable fixtures.
Preserve evidence needed for an open review, failed check or handoff.

Follow the [conditional scope rules](../reports/index.md#conditional-scope)
when writing each report. Producers in 31–32, 40–43 and 45–53 record
each delivered operation or transition at its exact revision. Integrations
64–65 and campaigns 56–58 also record the producer rows in `uses`.
Reviews 36, 37, 44, 54 and 59 distinguish all reviewed rows from the
`accepted` subset. Keep missing evidence in the report. An alternative
opens work only for the rows it actually supplies.

| Status | Meaning |
| --- | --- |
| `PARTIAL` | Work has started and can continue. Record the next concrete action. |
| `BLOCKED` | Progress needs an unavailable input. Name the missing input and remaining checks. |
| `COMPLETE` | Required work, reviews and checks for this scope passed. |
| `CLOSED` | The owner explicitly retired this work. Record the decision and remaining scope. |

A partial product verdict is allowed in a completed audit if the assigned
review passed and the missing product evidence is explicit. No review supplies
missing implementation, physical or CI evidence. Only `COMPLETE` supplies an
implementation handoff.

On resume, revisit earlier blocked items against new evidence. If ready, change
the row, report and index together to `PARTIAL` before continuing. In whole-set
mode, record a blocker once and continue to the next independent eligible stage.
In [AgentCore](START_HERE.md#agentcore), a blocked review pauses dispatch.
Select independent eligible work in the next run.
When no selected stage can advance, report the remaining inputs. Do not retry
the same blocked work indefinitely.

If evidence becomes stale, reopen the producer and every affected downstream
stage transitively as `PARTIAL` or `BLOCKED` in one consistent update. Include
reviews, package and CI results, conditional consumers and final claims.
When reopening stage 4, remove its `archived` flag in the same update.
Check whether an alternative still covers the actual inputs. Retain dated
history and repeat the invalidated tests before restoring completion. In the
[structured record](../reports/index.md#structured-evidence), set the reopening
date and retain previously accepted input revisions while an affected
producer is reopened. Keep the date through retesting so downstream reports
can identify an open producer. Clear it and record current inputs when
restoring completion. New work requires eligible prerequisites.
An owner may record a retirement at any time without claiming that work began.

## Ownership

Keep the existing branch unless directed otherwise. During a scheduled
[Codex run](START_HERE.md#standalone-codex-runner) or [AgentCore](START_HERE.md#agentcore) session,
the runner owns all Git writes. In a manual session the lead reviews working
and staged diffs, then commits and pushes each verified, scoped chunk under the
[AGENTS.md Git workflow](../../AGENTS.md#git-workflow) (OWE-D020). Verify upstream
status and identify any unsynced commit. Never force-push, modify sibling
projects, retire the promptset, tag or publish through these prompts.
Tests may create commits only in a fresh disposable repository without a remote.

Use the [bench authorization rules](../verification.md#bench-authorization)
for every physical action, including discovery. Keep the grant private.
A missing grant blocks only the affected hardware steps. Document the
gap and continue independent offline checks.
