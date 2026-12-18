# 3 — Pin DS2431 and original DS24B33 protocol evidence

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Ecosystem and evidence**. Type: **software**.
Prerequisites: [1](1_ecosystem-core-audit.md).
Produces: `first-profile-evidence`.
Consumes: `ecosystem-core-audit`.

## Objective and boundaries

Resolve the first two parts from manufacturer documents, independently of other planned
devices.

[Requirements](FULL_COVERAGE.md) · OWE-R003, OWE-R005, OWE-R006, OWE-R009, OWE-R011, OWE-R013

## Source audit

Use docs/references/sources.json, docs/device-protocol-reference.md and
docs/device-profile-contract.md. Check errata and applicability against the current complete
manufacturer PDFs.

## Complete implementation work

- Produce docs/first-profile-evidence.md with revisions, source hashes and section references
  for reset, selection, CRC scope, scratchpad, protection, copy, readback and electrical
  limits.
- Record the original part separately from A revisions. Derive annotated literal reference
  transactions independently of library code, including failing E/S and short power budget.
  Preserve restricted source material outside Git.
- Use the [silicon notes](SILICON.md) to compare command-specific CRC coverage, the point at
  which the copy can start, minimum powered interval and required completion evidence. Pin the
  applicable ROM search algorithm and derive independent bit-triplet vectors for collisions
  and vanished responders.
- Record separate limits for startup, normal and overdrive slots, rise and recovery, supply
  droop, and timing under the declared multidrop load. Derive which guarantees the transport
  must supply and which require measurement.
- Resolve or retain [OWE-Q018 and Q022](../open-questions.md#silicon-questions).
  Pin the [profile policies](../device-profile-contract.md#first-two-profiles)
  and [recovery note](../device-profile-contract.md#interrupted-copy-recovery).
  Trace an ordinary edit, four verified DS2431 FFh preparations plus an
  independent transition, and both DS24B33 recovery outcomes. Mark the
  acquisition counts, caller span and whole units exposed in each phase.

## Verification and exit criteria

Check the time origin for each programming interval. Compare DS24B33 partial
staging ending at offsets 30 and 31 with full-page edit policy (Rev 6 pp. 9–10,
20). Reject assumed short DS2431 CRC positions and legacy timing shortcuts.
Confirm the same-family profiles remain distinguishable in the evidence table.

A second pass must reproduce both traces and boundary values from the citations. Flag typical
versus guaranteed limits. Block only work needing unresolved facts and record which exact
evidence is absent.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_3.md` with the tested revision, source references,
delivered `first-profile-evidence` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
