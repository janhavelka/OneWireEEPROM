# Implementation and independent review

The lead owns shared contracts, integrated changes, progress and reporting.
Git follows the [ownership rules](COMMON.md#ownership).
Contributors may implement disjoint files against frozen interfaces. Keep
reviewers read-only and independent of the changes they assess. Give each
reviewer the original prompt, stage IDs, exact revision and any uncommitted
diff, relevant references, owned question, acceptance checks and exclusions.
Use separate build directories for concurrent tests.

For parallel implementation, give each contributor the relevant
[reuse rows](REUSE.md), producer revision and existing callers. Assign
one writer to a shared function and its tests. Agree on the inputs,
result and ownership first. Integrate the shared change once and rerun
both callers before handing it on.

## Audit stages

Under [OWE-D021](../decisions.md#p1-engineering-decisions) start at least
two reviewers concurrently. Each is a different person or fresh agent
session that did not author the work. Give them the same original sources,
revision and diff without the author's verdict or each other's notes.
Collect each result before comparing them. Use only reviewers permitted
to see the material. No external service is required. The runner's own
single audit cannot stand in for these two independent scopes.
Some AgentCore providers start sessions without a subagent tool. Dispatch
an audit stage only to a provider that can start two reviewers. Otherwise
the lead runs both reviews on the pushed revision and records them.

1. **Source and requirements review.** Reconstruct expected behavior from
   primary sources and derive a test expectation independently of production code.
   Check which steps genuinely match between parts. Verify ROM selection,
   scratchpad authorization, power holds and the meaning
   of partial or uncertain writes against the exact device revision.
2. **Implementation and consumer review.** Challenge the public API, error
   paths, negative tests, build and package boundaries from a caller's perspective.
   Follow each route to the actual shared function. Check for duplicate
   acquisition, traffic or result accounting. Check backend ownership,
   recovery, failed transfers, target replacement and public memory API
   consistency across ordinary and diagnostic paths.

For a planning audit, apply these questions to the proposed behavior, test
coverage, handoffs and execution paths. Do not start implementation stages
to obtain evidence for a plan review.

## Reconcile and verify

- Reproduce each finding using the original evidence, diff or a focused test.
  Resolve disagreements explicitly. Fix confirmed issues at their source,
  add regression checks where applicable and repeat affected verification.
- Reread the complete prompt and integrated changes after fixes. Obtain a fresh
  independent check of material changes to previously reviewed behavior.
- Record reviewer scopes, revisions, findings, dispositions, fixes, retests and
  remaining limitations in the [stage report](../reports/index.md). Identify
  any invalidated consumer evidence and reopen it under [COMMON](COMMON.md).

If concurrent independent review is unavailable, perform separate self-review
passes and record the limitation. Keep the required audit open until independent
review is available. Continue unrelated work. A reviewer cannot substitute for
a primary source, a named external reader, an actual target build or a measurement.
