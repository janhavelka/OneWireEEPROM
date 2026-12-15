# Implementation and independent review

Give each reviewer the stage number, exact input revision, related requirements,
test command, exclusions and expected evidence. Use parallel reviewers for
independent questions when available. Keep reviewers read-only and let one lead
own Git, shared contracts, integrated fixes, progress and reporting.

1. Ask one reviewer to reconstruct the required behavior from original sources
   and independently derive an expected example.
2. Ask another to inspect implementation, invalid inputs, loss of evidence,
   build boundaries and the public API from a caller's perspective.
3. Compare each finding against actual code and tests. Fix confirmed defects
   in scope, add regression tests, then reread the entire prompt and diff.
   Include dismissed findings with reasons when they affect acceptance.

A contributor may implement a disjoint test file against frozen interfaces.
Do not assign competing edits to the same header, manifest or state machine.
If delegation is unavailable, perform separate fresh review passes, disclose
the limitation and leave any explicitly independent evidence open. An agent
review cannot replace a named external reader, standard or measurement.
