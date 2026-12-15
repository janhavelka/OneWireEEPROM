# 48 — Add TI TMF0008, TMF0020 and TMF0064 FRAM profiles

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Additional memory profiles**. Type: **software**.
Prerequisites: [26](26_audit-core.md).
Produces: `tmf-fram`.
Consumes: `audit-core`.

## Objective and boundaries

Implement each FRAM independently with its own status map and protection geometry.

[Requirements](FULL_COVERAGE.md) · OWE-R003, OWE-R004, OWE-R005, OWE-R006, OWE-R007, OWE-R009, OWE-R011

## Source audit

Check the three TI datasheets in docs/device-protocol-reference.md, especially the conflicting
final extended-status endpoints. Compare the memory API in MB85RC only for conventions.

## Complete implementation work

- Model 960, 2,560 and 8,096 ordinary bytes respectively. Separate reserved holes and partial
  protection blocks. Gate overdrive by the TI operating window and actual transport
  capability.
- Implement reads, page CRC checks, staging and verified copy without intervening memory
  reads. Withhold unresolved terminal status operations while testing documented regions
  independently.
- Keep standard-speed support independent of stage 45. An actual overdrive path also requires
  its reviewed transition and capability checks. Model each status-region map, block controls
  and read effects separately, including the final short blocks. Implement only proven
  protection operations under independent permission.
- Apply the shared generation and attempt accounting even for FRAM. Distinguish staging,
  committed data and readback. Derive response lengths and CRC boundaries from TI sources
  rather than borrowing EEPROM timing or geometry.

## Verification and exit criteria

Inject a boundary-spanning request with a protected final block, an intervening memory read
and stale authorization. Test terminal uncertainty without accessing any unresolved status
bytes.

Exercise each final page and block, 0x1FA0 versus 0x0A00 for TMF0020, rejected family-only
writes, corrupted page CRC and interrupted copy. Prove unresolved status ranges remain
inaccessible.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_48.md` with the tested revision, source references,
delivered `tmf-fram` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
