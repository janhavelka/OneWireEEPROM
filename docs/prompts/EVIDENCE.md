# Protocol evidence

Start with the [source inventory](../references/sources.json), [reference
policy](../references/README.md) and manufacturer documents linked in
[device protocols](../device-protocol-reference.md). Record the applicable
revision, part and document hash, the exact page, command diagram, timing table,
conditions and exceptions. Preserve the prior revision when an upstream URL changes.

Derive literal traces independently for reset, selection, reads, staging, copy,
power hold, readback and failed cleanup. Annotate byte order, address, bit count,
CRC parameters and coverage. State what a callback can actually observe.
Use the [test provenance](../../tests/README.md) for existing helper vectors.
An implementation and its own simulator can share the same bug.

Separate datasheet guarantees, derived bounds, typical examples and measured
conditions. Missing command documentation restricts only that profile or function.
Never store restricted PDFs, secret values or third-party sensor dumps in Git.

## Read integrity and preservation

Carry the selected ROM, exact profile, session and owner generation from admission to
publication. A successful slot count and a bus-wide presence pulse can coexist with a
missing target. Check targeted participation and owner continuity around a read when
needed to trust its source. Keep operations within one deadline. Do not insert probes
or reads that invalidate an active scratchpad sequence. Software cannot guarantee
detection of a transient disconnect the hardware and owner cannot observe.

A legitimate erased region may consist entirely of 0xFF. Test that case separately
from an idle-high response to an absent ROM. Before preserving neighboring bytes,
evaluating controls, skipping equal data or verifying a mutation, require appropriate
integrity evidence. For an ordinary read with no payload CRC use bounded matching
independent reads under a stable binding or equivalent documented evidence. Refuse
a discrepancy. Do not silently retry until two reads happen to agree. Document what
an uncorroborated read means and avoid interpreting it as verified storage.

## Mutation evidence by physical unit

Before each trigger recheck generation, target, request authorization, available time
and power without disturbing staged state. Retain the observation across any mandatory
hold and recheck identity before trusting the result. A new generation can invalidate
the outcome but cannot shorten the interval.

- Report the requested span, skipped equal spans, staged bytes, physical units attempted,
  confirmed copies, verified caller bytes, preserved neighbors and any uncertain physical
  extent separately. A verified no-op consumes zero program cycles. A one-byte change
  can cause an entire physical unit to be programmed.
- Distinguish a trigger known unsent from one sent or possibly sent. Charge uncertain
  attempts conservatively to the caller's wear budget. Never add a guessed device-wide
  lifetime count. Keep per-unit evidence bounded by caller storage or a declared limit.
- Test short, excess and contradictory counts alongside timeout and cleanup faults.
  Invalid or conflicting evidence after a possible copy cannot establish success or
  rollback. Retain the primary failure, cleanup result, last verified progress and
  affected range. Never reinterpret a partially changed image as an atomic operation.
- Recovery starts from fresh observations under explicit owner authority. Respect
  profile-specific recovery rules, bounded attempts and the existing backup. Record a
  new operation independently. A later successful reconciliation cannot retroactively
  verify the earlier uncertain copy.
