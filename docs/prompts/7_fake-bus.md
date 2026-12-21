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

- Start the [reusable fixture](REUSE.md#tests-and-tools) in `tests/support/`
  by implementing stage 6's descriptor. Keep virtual time, ownership,
  line levels, programming power and the bounded trace in the fake bus.
  Give each responder its own state even when two share a `RomId`.
  Model simultaneous responses independently of the search algorithm.
- Log timestamps, resource occupancy, transfer counts, mode, copy attempts by unit and
  cleanup. Inject indexed faults, partial or contradictory results, removal, cancellation,
  clock stalls and failed releases. Make truncation or lost trace continuity explicit.
  Drive generation, cancellation and authority changes through the stage 6
  owner callback.
- Use literal source-derived expected traces with provenance. Avoid generating expectations
  from production serializers or CRC routines. Provide a reusable fixture interface that an
  external C++17 client can compile without the test runner, SDK or TEDS. Extend its chip
  models as the profiles land. Give each fault a short name and record
  profile, phase, injected event, expected calls, effect and cleanup.
  Reuse these cases without a second simulator or a trace scripting language.
- Register host tests with CTest. Keep the fixture out of the production library target and
  core include tree.
- Add a [bridge profile](ENGINEERING.md#master-conformance) with two or
  more lines on one DS2482-800-like master, one channel selector, shared
  speed/APU/assist, busy polling and an independent upstream lease.
  Model SBR, TSB and DIR updates separately from busy clearing, including
  the third slot on 11. Model off/armed/active/uncertain assist and both
  reset scopes. Reject the bridge's host-only release. Add a synthetic
  external cutoff with a clock independent of caller progress for the
  positive hold tests.

## Verification and exit criteria

Run the simulator against hand-authored streams and compile a second standalone test client.
Change a bit, omit a release, exceed log capacity and inject an extra callback. Each mutation
must yield a specific diagnostic in Release builds too.
Inject wrong channel readback, stale triplet status, stuck busy, reset
while armed, lost release confirmation and unexpected bridge reset.
Check blocked siblings and a separate unaffected master by timestamp.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

[Document and review the integrated changes](COMMON.md#deliver-and-review).

## Checkpoint and report

List the delivered `fake-bus` artifacts in `docs/reports/prompt_7.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
