# 35 — Document the reviewed memory interface for firmware and TEDS

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Firmware and consumers**. Type: **software**.
Prerequisites: [34](34_audit-software.md).
Produces: `consumer-handoff`.
Consumes: `audit-software`.

## Objective and boundaries

Publish an exact consumer contract usable by the separate TEDS adapter and firmware owners.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R007, OWE-R010, OWE-R011, OWE-R012, OWE-R013

## Source audit

Check docs/consumer-integration.md, the active public headers and the TEDS reader contract.
Review the current SensorCore stage 27 expectations where accessible.

## Complete implementation work

- Provide a compilable standalone owner example with region, exact profile, ROM, deadline,
  generation, error and verified-progress mapping. Include replacement, cleanup and
  maintenance cancellation. Record the inspected revision for integration and all remaining
  qualification gates.
- Define the data passed to an optional adapter without importing TEDS. Show one local and one
  remote ownership case, including a product that omits the library entirely. Preserve
  public/private project boundaries.

## Verification and exit criteria

Link the example without TEDS and exercise failed replacement and stale-read handling.
Demonstrate that consumer policy can deny all writes. Distinguish this handoff from a tagged
dependency or firmware adoption.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_35.md` with the tested revision, source references,
delivered `consumer-handoff` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
