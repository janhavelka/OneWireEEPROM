# Execution contract

Work on the requested scope. The dependency list governs execution, while the
[roadmap](../roadmap.md) describes the product. A roadmap milestone can span
many prompts. Existing foundation code stays in service and needs regression tests.

## Start and resume

1. Read [AGENTS.md](../../AGENTS.md), the [decisions](../decisions.md),
   [requirements](../requirements.md), [architecture](../architecture.md), the
   selected prompt and its relevant shared contracts. Check branch, HEAD, upstream
   and local changes. Preserve concurrent work and use a safe fast-forward only.
2. Run `python3 scripts/check_promptset.py --next`. Use the
   [sequence](SEQUENCE.json) array in order. The command suggests a stage from
   [progress](PROGRESS.md). Verify the [handoffs](HANDOFFS.md) against **actual**
   files, tests and revisions. The command cannot establish source access,
   physical availability or permission. Check those separately.
3. Identify the deliverable, affected paths, cited evidence, acceptance tests
   and anything unavailable. Reuse verified work. Inspect public sibling
   repositories read-only and record the exact revisions consulted.
4. In a whole-set run, record a blocked stage once, continue independent work,
   then revisit it when inputs change. Stop when no selected stage can advance.
   Recheck earlier partial or blocked rows on resume. Never infer that a later
   stage closed an earlier gap.

## Execute and review

- Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md),
  [evidence](EVIDENCE.md) and [coverage](FULL_COVERAGE.md). Use one complete,
  usable change per work unit. Avoid placeholders, guessed constants, fake
  successes, hidden dependency downloads and untested public surfaces.
- Add focused positive and negative tests alongside behavior. Update public
  API comments, examples, command handling, package manifests, change log and
  coverage claims affected by the change. Preparation work produces the named
  research and evidence outputs. Keep hardware and product policy external.
- Re-read the original prompt after implementing. Check each bullet and error
  path against the integrated diff and rerun affected tests. Follow
  [review guidance](DELEGATION.md). During an audit, inspect the original
  prompts and source independently, reproduce defects, add regressions, repair
  confirmed problems and repeat verification.
- Keep one active writer responsible for shared state. Use the existing branch
  throughout unless directed otherwise. Inspect unstaged and staged diffs.
  Commit scoped verified work and synchronize when authorized. Preserve other
  changes, never force-push and report any unsynced commit. Do not tag, publish,
  delete the promptset or change sibling projects through these prompts.

## Evidence and checkpoints

Record a report under [docs/reports](../reports/index.md) and update the
[progress ledger](PROGRESS.md) at every checkpoint, including a stop for missing
evidence. Record the base commit and tested code revision. Add the final commit
to the handoff or a subsequent checkpoint rather than guessing a future hash.
Keep source excerpts and fixtures subject to their own distribution rights.
Keep test doubles out of production targets and preserve the portable public headers.

Use `NOT_STARTED` before work, `PARTIAL` for resumable work in progress,
`BLOCKED` when an external input prevents completion, and `COMPLETE` only with
the required outputs and evidence. Reserve `CLOSED` for explicit owner retirement.
A closed or blocked stage never supplies a completed dependency. Record the
precise missing input and remaining acceptance checks. If previously verified
work changes, reopen affected consumers, audits and CI results. An audit can
finish with an accurate partial product verdict. It cannot grant missing evidence.

Software tests normally use captured data, a simulator or an offline client.
Only use identified hardware within the authorized scope. Never infer a fixture
from a serial port. A build grants no permission to flash a board, write a sensor,
program an irreversible field or release a package. Reuse existing applicable
authorization. If a necessary input is missing, continue independent software work.
