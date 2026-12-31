# OneWireEEPROM engineering instructions

These instructions apply to the whole repository. `AGENTS.md` is the single
source of project guidance; `CLAUDE.md` imports it.

## CI and local verification

- For numbered development and promptset maintenance run
  `python scripts/check_promptset.py --next` first. When it reports
  [deferred CI](docs/prompts/VERIFICATION.md#development-with-ci-deferred),
  run local checks and keep test registration, but omit remote dispatch,
  polling and CI waits even for major changes. The owner also disabled the
  workflow in GitHub on 2026-12-31. Do not enable it before
  [67](docs/prompts/67_hil.md), which restores CI. This temporary exception
  leaves merge and release requirements and hooks intact.
- Work with CI in mind from the start: inspect the relevant workflows and checks
  before implementation, reuse their commands, and keep changes compatible with
  their platforms, pinned dependencies, generated files and test registration.
- Run focused local checks for each change. Reserve remote CI dispatch and waiting
  for major changes: substantial behavior/API changes, cross-module integration,
  persistence/security changes, build/toolchain/dependency/workflow changes, and
  release or major integration milestones. Judge impact, not just diff size.
- Small documentation, comment, formatting and low-risk isolated edits need
  appropriate local verification, not a CI run after every commit or push. Batch
  related work before requesting CI; do not repeatedly dispatch unchanged suites.
- For major changes, use existing CI and verify the exact final commit through
  terminal results; dispatch it if needed. Fix confirmed failures without weakening
  checks. Report checks not run, blocked or failed honestly; never claim an older
  green run verifies a new commit. Honor required merge/release checks and existing
  hooks; do not change workflow triggers or bypass checks to avoid CI.
- Before tagging a release, check CI for every commit pushed for the release
  and for the exact commit to tag. Fix each failure at its cause without
  weakening checks, push the fix and tag only a commit whose complete CI run
  passed. After pushing the tag, confirm its own CI run passes. If a run fails
  before the release is published, fix it and move the unpublished tag to the
  fixed commit. Report each failed run with its cause and fixing commit.

## Git workflow

In [AgentCore](docs/prompts/START_HERE.md#agentcore) and the
[standalone Codex runner](docs/prompts/START_HERE.md#standalone-codex-runner),
the runner alone owns fetch, synchronization, staging,
commits and pushes. This applies when the session is dispatched by a runner.
Use read-only Git commands, leave reviewed changes in place and report
local results against the base and diff. Follow the dispatch instructions
for handing off checked files. The lead verifies any required remote checks
on the exact pushed SHA outside the worker. In manual sessions perform the
Git steps below directly.

- Before editing, inspect status, branch, HEAD, configured remote and upstream.
  Fetch and check incoming changes; fast-forward only when safe.
- Keep the whole promptset on its existing branch. Do not create a branch or
  worktree per prompt or agent unless the user asks.
- Assume concurrent agents. Preserve unrelated changes; never stash, discard,
  overwrite or commit them. A dirty worktree alone is not a blocker.
- After relevant checks pass, stage only your own files or hunks, then commit
  and push each meaningful completed chunk, including multiple times within
  one prompt and before finishing. No further permission is needed (OWE-D020).
- When using subagents, the lead owns shared contracts, integration and Git
  mutations. Assign disjoint write scopes or read-only reviews.
- Confirm synchronization with the intended repository's upstream. Report
  conflicts or unavailable access; never force-push or rewrite shared history
  to resolve them.
- Tags and releases need explicit publication authorization from the owner.
- Sibling repositories are read-only references. Inspect pinned clean sources
  or record local modifications separately; do not fetch into, edit, build,
  push to or dispatch CI on them. Put any needed separate clone outside this repo.
- Never commit review overlays, raw reviewer notes, restricted documents or
  private consumer details; keep them in an ignored or external location.

## Scope and evidence

Read README.md, docs/decisions.md and the relevant contracts before editing.
Current user instructions take precedence. OneWireEEPROM is a public, portable
1-Wire memory library. Keep chip access separate from TEDS interpretation and
application policy. Record material decisions with stable IDs.

Distinguish planned capability, implemented code, host verification, target builds,
physical qualification and independent interoperability. A successful build or an
agreement between reviewers is not hardware evidence or standards certification.
Never invent supported devices, electrical limits, normative clauses or test results.

## Implementation boundaries

- Use original C++17 core code. Public headers and core sources must not include
  Arduino, ESP-IDF, FreeRTOS or product-specific types.
- The caller owns hardware, scheduling, physical bus serialization, buffers and
  programming power. No hidden tasks, global bus, logging, heap requirement,
  exceptions or board pin defaults in the portable core.
- Keep 1-Wire reset, search, timing and programming-power semantics explicit.
  Do not disguise this bus as generic SPI/I2C byte transfer.
- Implement exact device profiles. A ROM family code does not identify a unique
  part or establish write compatibility. Uncertain profiles must not enable writes.
- Bound deadlines, retries and memory. Preserve uncertain or partial write results.
  Treat protection/OTP actions separately from ordinary reads and writes.
- TEDS parsing, calibration admission, access permissions and lifetime selection
  belong above the driver. Optional adapters must not create circular dependencies.

## Sources and public distribution

Use manufacturer and standards-body primary sources. Record source URLs, editions,
access limits and the features they support. Public summaries do not replace
normative text. Keep restricted standards, credentials, private firmware and
unlicensed reference copies out of this public repository.

Adopt dependencies only at a reviewed exact revision with license/provenance.
Do not fetch dependencies automatically during builds. Preserve required notices.
The original repository code and documentation use MIT; referenced publications
retain their owners' terms.

## Verification

Run `python3 scripts/check_repository.py` and `git diff --check` (use `python` where
`python3` is unavailable, as on Windows). Run the relevant
native tests/builds for executable changes. Add target and physical evidence only
when actually available. Do not write dummy tests or weaken checks to pass.

Keep documentation concise, link sources and state remaining material limitations.
Draft emails; send them only when explicitly instructed.

## Review and bench access

For numbered audits follow [OWE-D021](docs/prompts/DELEGATION.md). Keep
the two reviewers independent of the author and each other. A runner's
single audit does not replace the two required scopes. Apply the
[private grant rules](docs/verification.md#bench-authorization) before
bench access. This repository grants no physical permissions.

## Numbered implementation work

Use [START_HERE.md](docs/prompts/START_HERE.md) and [COMMON.md](docs/prompts/COMMON.md)
for numbered stages. Before adding code, use the [reuse guide](docs/prompts/REUSE.md)
to locate the producer's implementation, a caller and a regression test.
Extend the existing path where behavior agrees. Keep protocol differences
explicit. Hand off actual file and symbol names in the stage report.
Preparation is [complete](docs/audit-2026-12-16.md).
Use `python3 scripts/check_promptset.py --next` and check actual evidence
before resuming. Run
`python3 scripts/check_promptset.py` and `python3 scripts/test_check_promptset.py`
when changing the plan. Review or preparation alone does not start implementation.

## Commit and pull request attribution

Credit human contributors for their work. Omit AI co-author trailers, AI-generated
signatures or sign-offs, generated-by footers, session links, and other AI
attribution from commit messages and pull request titles and descriptions.
