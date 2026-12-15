# 49 — Read DS2502, DS2505 and DS2506 data and redirection maps

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Additional memory profiles**. Type: **software**.
Prerequisites: [26](26_audit-core.md).
Produces: `eprom-read`.
Consumes: `audit-core`.

## Objective and boundaries

Expose read-only access to legacy add-only memories, preserving raw physical addresses and
explicit redirection results.

[Requirements](FULL_COVERAGE.md) · OWE-R003, OWE-R004, OWE-R008, OWE-R009, OWE-R012

## Source audit

Recheck all three EPROM command tables, CRC diagrams, sparse status maps and page redirection
rules in the references linked from docs/device-protocol-reference.md.

## Complete implementation work

- Separate DS2502 CRC-8 processing from DS2505 and DS2506 CRC-16 framing. Validate redirection
  information independently from the data it selects.
- Implement bounded traversal with caller-owned state, explicit hop limits and errors for
  malformed destinations. Prevent all ordinary EEPROM write and programming-power paths on
  these profiles.
- Provide physical and resolved views separately. Validate status storage, redirection and
  payload before trusting each hop. Keep the first known-good prefix and the exact failure
  location on traversal faults. Distinguish per-command CRC availability and address framing.

## Verification and exit criteria

Test a self-link, two-node cycle, exact maximum valid chain, malformed target, alias beyond
physical capacity and loss of the device while resolving the last hop.

Test first and last pages for every capacity, corrupt redirection and payload CRCs separately,
and inject cycles, invalid targets and sparse status holes. Assert read and discovery traces
contain no programming pulse.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_49.md` with the tested revision, source references,
delivered `eprom-read` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
