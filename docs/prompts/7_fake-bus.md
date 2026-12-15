# 7 — Build a deterministic native bus simulator

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Bus and transport**. Type: **software**.
Prerequisites: [6](6_transport-contract.md).
Produces: `fake-bus`.
Consumes: `transport-contract`.

## Objective and boundaries

Give the host suite an independent way to drive the transport and check exact protocol order
without hardware.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R002, OWE-R006, OWE-R007, OWE-R012

## Source audit

Review `tests/README.md`, `tests/test_crc_rom.cpp`, `CMakeLists.txt` and the failure matrix in
`docs/verification.md`.

## Complete implementation work

- Add a test-only backend with virtual time, explicit ownership, responder ROMs, line levels,
  programming-power events and a bounded operation log. Model simultaneous responders
  independently of the search algorithm.
- Support indexed faults, short transfers, device removal, cancellation, clock stalls and
  failed cleanup. Use source-derived literal expected traces with provenance. Avoid generating
  expectations from production serializers or CRC routines.
- Register native tests with CTest and keep test doubles out of the production library target.

## Verification and exit criteria

Run the simulator against hand-authored event streams. Deliberately change a bit, omit a
release, exceed log capacity and supply an extra callback. Each mutation must yield a specific
diagnostic in Release builds too.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_7.md` with the tested revision, source references,
delivered `fake-bus` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
