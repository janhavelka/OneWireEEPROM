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
  reads. Never issue Extended Read `A5` on the final partial status page (TMF0008
  `03C0–03D3`, TMF0020/0064 `1FC0–1FC5`), for which no CRC is documented. Base protection
  decisions only on documented, non-reserved status fields read with `F0` under corroborated
  evidence, and refuse the decision when that evidence is unavailable.
- Follow TI's copy contract (TMF0008 p. 15, TMF0020/0064 pp. 15–16). Copy Scratchpad copies
  nothing unless a preceding Read Scratchpad verified the address and data. After the
  authorization keep the bus idle for at least the 1 ms maximum `tPROG` before any reset,
  then check the alternating pattern, the AA flag and full readback. `tPROG` is specified by
  design and not production tested; `tSTARTUP` 10 ms is nominal, not a guaranteed deadline.
- Record the 500 Ω pull-up with 1 % or tighter tolerance, `CCABLE` of at most 1.7 nF and no
  added decoupling or bypass capacitor on SDQ as board conditions. TI specifies no
  programming current or strong pull-up; that absence does not prove the supply sufficient.
  Enforce the [line and power gates](SILICON.md#line-envelope). Withhold
  the >5 ms hard reset and any startup relying on it, including on an
  isolated line, pending [Q014 and Q015](../open-questions.md#silicon-questions).
- TI's out-of-range address-masking text conflicts with the flowcharts, so that behavior is
  unresolved. Never send an address beyond the last status byte, inside the undocumented
  TMF0020 range `0A00–1F9F` or at a reserved status byte. Require every returned TA to equal
  the request, and do not test aliasing as defined behavior.
- Keep standard-speed support independent of stage 45. An actual overdrive path also requires
  [integration and review](65_overdrive-integration.md). Model each status-region map, block controls
  and read effects separately, including the final short blocks. Implement only proven
  protection operations under independent permission.
- Apply the shared generation and attempt accounting even for FRAM. Distinguish staging,
  committed data and readback. Derive response lengths and CRC boundaries from TI sources
  rather than borrowing EEPROM timing or geometry.
  Require [two independent F0 reads or a complete first-page A5 CRC](EVIDENCE.md)
  per data page and two F0 reads per defined status field. Authorize and
  report affected units and protection blocks separately from caller bytes.

## Verification and exit criteria

Reject ambiguous reads, disagreement on the second F0 lock observation,
unproven current, excess cable capacitance and missing presence after a
slow ramp. Verify no hard reset, including during recovery. Stop an A5
stream before it enters the partial status page.

Inject a boundary-spanning request with a protected final block, an intervening memory read
and stale authorization. Test the protection preflight both with valid `F0` lock evidence and
with that evidence unavailable.

Exercise each final page and block, 0x1FA0 versus 0x0A00 for TMF0020, rejected family-only
writes, corrupted page CRC, a copy without a preceding Read Scratchpad, a reset requested
before `tPROG` and interrupted copy. Prove that no `A5` read of the final partial status page
and no out-of-range or undocumented address is emitted.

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
