# 41 — Distinguish DS2433 and DS24B33A from original DS24B33

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Additional memory profiles**. Type: **software**.
Prerequisites: [26](26_audit-core.md).
Produces: `family-23-eeprom`.
Consumes: `audit-core`.

## Objective and boundaries

Implement two separate 512-byte EEPROM profiles with independent command and power evidence.

[Requirements](FULL_COVERAGE.md) · OWE-R003, OWE-R004, OWE-R005, OWE-R006, OWE-R009, OWE-R011

## Source audit

Compare the DS2433 specification, ADI migration note and both DS24B33 variants in
docs/device-protocol-reference.md. Check docs/device-support.md for lifetime distinctions.

## Complete implementation work

- Record startup, speed, read side effects, address authorization, copy duration,
  programming-power activation deadline and current limits for each part, using the DS2433
  entry in [SILICON.md](SILICON.md). Share framing only where the complete traces agree. Do
  not identify a DS2433 by a missing Resume response.
- Implement bounded reads, scratchpad verification, partial-page preservation and verified
  writes where admitted. Keep unresolved family 0x23 ineligible for all
  memory commands, including when a TI FRAM is possible.
- Review the published startup delay for DS24B33A and its supply threshold separately. Do not
  copy the resulting gate into the older parts by inference. Treat insertion of a DS24B33A,
  with its typical 220 nF initial capacitance, as a bus-wide event. For each profile rederive
  quantity copied, read and write CRC availability, completion check and safe interrupted-copy
  handling.
- Apply [EVIDENCE.md](EVIDENCE.md) to paired page reads, whole-unit
  authority, partial updates and masked-address tests. Apply the
  [separate power limits](SILICON.md#additional-profile-checks). Do not
  inherit D026 or D036 from the original part. Withhold unbounded paths.

## Verification and exit criteria

Reject the original's 5 ms hold on DS24B33A (Rev 6 p. 3), DS2433
typical-only current as a guarantee, a differing second preimage and
any memory command under ambiguity. Check the physical extent on refusal.

Simulate late DS24B33A insertion during initialization. Test one tick
before and at the [startup limit](SILICON.md#reset-speed-and-startup-limits)
from the supply threshold. No reset or traffic before admission.
Insert during a peer's powered hold. Preserve the hold and safe release,
invalidate bus state and retain uncertainty for the exposed unit.
Cover replacement after a valid staging read and lost completion after
possible authorization. Never substitute the shortest profile wait.

Use independent vectors for both profiles and the original. Exercise the last byte, page
crossings, changed scratchpad state, time budgets sufficient for only one revision and
ambiguous family selection. Verify unsupported operations emit no copy.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_41.md` with the tested revision, source references,
delivered `family-23-eeprom` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
