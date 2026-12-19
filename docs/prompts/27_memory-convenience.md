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

- Provide `readByte`, `writeByte`, `read`, `write`, `verify` and `update` behavior under the
  reviewed names. Provide bounded single-unit `readOnce`, `writeOnce` and
  `verifyOnce` for owners with narrow time windows. One unit still
  requires its complete evidence, hold and cleanup sequence.
  Reject a multi-unit request to that path before I/O. Route all helper mutations through the
  same range, profile and protection checks.
- Provide conditional `writeOnce` with an immutable expected full unit.
  Compare every byte, including neighbors, with the driver's last
  corroborated preimage under the lease before either an equal skip or
  staging. Use that same preimage for the merge. On drift report a stale
  preimage and zero attempts. An earlier owner read cannot replace this
  check. This comparison provides no atomicity against an external writer.
- Compare before programming an update. Distinguish bytes already equal, bytes copied,
  physical attempts and verified progress. Preserve one absolute deadline, failing unit
  offset, compare result, write effect, readback mismatch and cleanup evidence through the
  convenience API.
- Apply [whole-unit authority and corroboration](EVIDENCE.md) before
  preserving or skipping. Reject ambiguous memory access and conflicting
  second reads. Verify a helper cannot enter or replace explicit DS2431
  preparation or DS24B33 interrupted-copy recovery.
- Ship the helpers as public C++17 APIs via the umbrella header. Keep
  codecs and range utilities in `MemoryHelpers.h` outside command framing.
  Forward range, unit start and remaining-length queries to the stage 14
  calculation settled in 26. Check both unit and ordinary region bounds.
  Preflight the complete ordinary range before traffic. Use bounded
  storage and the same verified transfer path for every I/O helper.
  Carry one absolute deadline through all chunks, checks and cleanup.
- `fill` repeats one byte over the requested range. `writeVerify` and
  `fillVerify` expose the same mandatory verification as `write` and `fill`.
  Report programming and readback separately. Never issue an extra copy
  for verification. Typed writes use this same write policy. Budget a
  possible copy per exposed unit even for equal input. `updateByte` is
  a one-byte `update`. For all ordinary helpers, skip every unit whose
  complete intended image equals the corroborated preimage. Never skip
  on uncertain evidence.
  Charge each attempted unit, including uncertain copies. No helper
  may disable verification or retry a possible mutation.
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

Accept `read` and refuse `readOnce` for two bytes at physical 7 on
DS2431 and 31 on DS24B33. Repeat with a nonzero region origin in the
client. Compare the planned costs of a range and a single unit with
their traces. Check exact-fit, misaligned, overlapping, one-short and
overflowing workspace or evidence storage before mutation.

For each helper on both profiles compare the detailed result and bus trace
with explicit operations. Cover rejected bounds, deadline expiry between
units, partial reads, failed cleanup and unchanged output sentinels. Check
fill edges and preserved neighbors, changed and equal `updateByte`, zero
copies for equal units, one per changed unit on success, mismatches
and lost completion for every mutator. Assert zero copies for all read
routes. Check CRC32 of ASCII `123456789` against
`0xCBF43926` across chunk splits for buffer and device inputs. Test the
empty range and a failed final chunk. Test independent byte vectors in both
orders at unaligned and cross-unit offsets, integer extrema, boolean
normalization, signed zero, infinity, NaN bits and unsupported float formats.

Test first and last bytes, zero length, an oversized single-unit request, a protected
neighbor, overlap, unaligned values and loss after two verified units. Exercise changed and
unchanged DS2431 rows and DS24B33 pages in one update for each profile. Confirm no redundant
copy and identical detailed faults through shortcut and explicit routes.
Change both final preimage reads consistently after owner preflight.
Reject a changed neighbor and an unexpected match to the intended image
before staging or reporting a skip.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_27.md` with the tested revision, source references,
delivered `memory-convenience` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
