# 27 — Provide familiar byte and block memory helpers

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Memory API and distribution**. Type: **software**.
Prerequisites: [26](26_audit-core.md).
Produces: `memory-convenience`.
Consumes: `audit-core`, `sibling-parity`.

## Objective and boundaries

Expose the useful 24Cxx and MB85RC convenience operations through the same verified transfer
path.

[Requirements](FULL_COVERAGE.md) · OWE-R004, OWE-R005, OWE-R006, OWE-R007, OWE-R008, OWE-R012, OWE-R014

## Source audit

Compare the stage 1 matrix and accepted synchronous driver with 24Cxx
`BlockingMemory.h` and `MemoryHelpers.h` and MB85RC `MB85RC.h` and `TypedMemory.h`.

## Complete implementation work

Expose the helpers through the C++17 umbrella header. Keep byte codecs
and range utilities in `MemoryHelpers.h`. Forward physical bounds, unit
start and remaining length to the stage 14 calculation reviewed in 26.
Use [`readRange` and `writeRange`](REUSE.md#memory-and-profiles) through
the driver's existing entries. Keep `writeUnit` private. For a one-unit
operation constrain the range before dispatch. The traversal may take a
private bounded fill source or chunk consumer for fill, verify and CRC32
under the same session and deadline. Keep the [stage 6 transport and passive
owner checks](6_transport-contract.md). Never call user fill, stream,
logging or persistence hooks inside a protocol sequence. Do not implement
range writes by looping over public `writeOnce` calls with separate preflights.

| Public operation | Implementation |
| --- | --- |
| `read`, `readByte`, typed reads | Read a bounded range. Decode successful results in the caller's requested representation. |
| `verify` | Corroborate each required extent with `readEvidence`, then compare the requested slice. Report the first mismatch as a failure. Never program. |
| `write`, `update`, `writeVerify` | Use one verified range write. Compare before programming and return both programming and readback results. |
| `writeByte`, `updateByte`, typed writes | Encode once and call the corresponding range operation. |
| `fill`, `fillVerify` | Fill the caller slice in the existing unit merge step. Keep preflight and all neighboring bytes. No range-sized fill buffer. |
| `readOnce`, `writeOnce`, `verifyOnce` | Constrain the same operation to one physical unit. Refuse a crossing before I/O. Keep all required evidence, hold and cleanup. |

- Validate bounds for the complete ordinary range before traffic. Keep bounded
  storage, one lease and one deadline across all chunks and cleanup.
  [Whole-unit checks](EVIDENCE.md#mutation-evidence-by-physical-unit)
  apply before any staging. For writes reserve a possible copy per
  exposed unit, including units that may turn out equal.
- For conditional `writeOnce` accept an immutable expected unit. Compare
  every byte including neighbors against the driver's final corroborated
  preimage before skipping or staging. Merge from that same preimage.
  Drift means stale input and zero attempts for the unit. An earlier
  owner read cannot replace this check or exclude an external writer.
- Skip each corroborated equal ordinary unit. Fail on ambiguity or
  conflicting reads. Never add a compare pass or copy for an alias,
  disable verification, retry a possible mutation or enter D027 or D036.
  Preserve equal and copied bytes, attempts including uncertainty, verified
  progress, failing offset, comparison, write effect, mismatch and cleanup.
- Provide pure buffer `crc32Update` and `crc32` helpers. Use them to stream
  range `crc32` over ascending ordinary bytes with the 24Cxx
  `MemoryHelpers.h` reflected polynomial `0xEDB88320`, initial state and
  final XOR `0xFFFFFFFF`. Finalize once. The empty range returns zero
  without traffic. Keep this application checksum separate from wire CRCs.
- Supply typed reads, writes and byte codecs for bool (write 0/1, read
  nonzero as true), signed two's-complement and unsigned 8/16/32/64-bit
  integers and IEEE 754 binary32 and binary64. Require explicit little-
  and big-endian forms for each multibyte type. Use byte shifts and
  bit-preserving copies without alignment, padding or host-order assumptions.
  Refuse unsupported float representations before traffic, leaving the
  integer API available. Publish byte, scalar and CRC outputs only on
  complete success including cleanup. Leave them unchanged on failure.
  Block reads retain only the documented valid prefix.

## Verification and exit criteria

Run every applicable stage 25 fault at each reachable callback on both
profiles. Compare each helper with the explicit operation, including
detailed results, selections, preimage reads, triggers and cleanup. Reject
redundant traffic. Pure helpers and passive refusals issue no I/O.

- **Bounds.** Test first and last bytes, zero length, overlap and oversized
  single-unit requests. Accept `read` and refuse `readOnce` for two bytes
  at physical 7 on DS2431 and 31 on DS24B33. Repeat with a nonzero region
  origin. Check range and unit estimates against traces. Exercise exact-fit,
  misaligned, overlapping, one-short and overflowing workspace and evidence
  storage before mutation.
- **Reads.** Assert zero copies. Test partial results, failed cleanup,
  unchanged output sentinels, expiry between units and a failed final chunk.
  For buffer and device CRC32 check ASCII `123456789` gives `0xCBF43926`
  across chunk splits. Test the empty range.
- **Comparisons.** Run `verify` and `verifyOnce` on the same slice.
  When two identical full units differ from the expected slice, report
  the first differing request offset, expected and actual bytes. A disagreement even on
  a neighbor gives conflicting reads, no conclusive mismatch. Assert
  identical traces, no third acquisition and no writes. Repeat through
  the console and owner jobs at 30 and 35.
- **Codecs.** Repeat the [offset 7 write](REUSE.md#memory-and-profiles)
  with `0x1234` in both byte orders. Use independent byte vectors at
  unaligned and cross-unit offsets. Cover integer extrema, boolean normalization,
  signed zero, infinity, NaN bits and unsupported float formats.
- **Writes.** Check fill edges, protected and preserved neighbors, changed
  and equal `updateByte` and a mix of changed and equal units in one update.
  Expect zero copies on equal units and one per changed unit on success.
  Inject mismatch and lost completion for every mutator. For multi-unit
  calls also fail after two verified units. No ordinary helper may enter
  D027 preparation or D036 recovery.
- **Conditional writes.** After owner preflight change both final preimage
  reads consistently. Reject a changed neighbor and an unexpected match to
  the intended image before staging or reporting a skip.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

[Document and review the integrated changes](COMMON.md#deliver-and-review).

## Checkpoint and report

List the delivered `memory-convenience` artifacts in `docs/reports/prompt_27.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
