# 51 — Separate DS2432 and DS28E54 memory and authentication capabilities

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Additional memory profiles**. Type: **software**.
Prerequisites: [26](26_audit-core.md).
Produces: `authenticated-memory`.
Consumes: `audit-core`.

## Objective and boundaries

Implement each documented subset independently. Keep security features disabled wherever the
complete authoritative source or permission is missing.

[Requirements](FULL_COVERAGE.md) · OWE-R003, OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R013, OWE-R014

## Source audit

Read docs/open-questions.md OWE-Q007 and the exact documents linked from
docs/device-protocol-reference.md. Require the complete DS2432 command source and DS28E54
security guide for their respective protected functions.

## Complete implementation work

- Extend `docs/irreversible-operations.md` separately for DS2432 and
  DS28E54. Distinguish legacy access from provisioning, secrets and locks.
  Cite permitted source locators, missing evidence, separate authority,
  redaction, interrupted outcomes and synthetic tests. Leave unsupported
  operations disabled and exclude sensitive material.

- Use [`checkRange` and `readEvidence`](REUSE.md#memory-and-profiles)
  for the documented DS28E54 legacy area only. Keep its region limits
  and command checks in the profile. Gate DS2432 transactions and each
  authenticated operation by its own evidence, power requirements and
  independent known-answer vectors.
- For DS28E54 legacy operations require [paired full-row reads](EVIDENCE.md)
  and the [copy-specific power budget](SILICON.md#programming-power).
  Authorize and report the entire exposed scope without secrets. Do not
  transfer legacy read or current guarantees to security operations.
- Use caller-owned authorization and key handling with synthetic test material. Isolate
  provisioning, redact secrets and exclude security regions from discovery, dumps and ordinary
  access.
- Document supported access modes and their side effects before exposing discovery or ordinary
  reads. Ensure a denied operation produces no protected traffic and a generation change
  invalidates authorization. Separate public command evidence from licensed material and keep
  sensitive input out of all reports and traces.

## Verification and exit criteria

Reject a DS28E54 flavor probe on ambiguous 2Dh, a conflicting second
read, missing physical authority and security admission from copy current.
Keep DS2432 memory commands disabled with only the abridged source.

Exercise failure on unavailable operations, changed profile, lost response after a possible
mutation and incomplete cleanup using synthetic data. Reject misleading success based on
ordinary region access alone.

Test missing capability, failed authorization, interrupted operations and legacy-range
overflow. Refuse an ordinary two-byte read at 0x007F before traffic.
Inspect diagnostic output for leaked test material. Leave unavailable
operations explicitly blocked while retaining verified subsets.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

[Document and review the integrated changes](COMMON.md#deliver-and-review).

## Checkpoint and report

List the delivered `authenticated-memory` artifacts in `docs/reports/prompt_51.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
