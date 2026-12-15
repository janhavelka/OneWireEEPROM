# 5 — Define synchronous status and memory results

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Bus and transport**. Type: **software**.
Prerequisites: [4](4_audit-foundations.md).
Produces: `status-results`.
Consumes: `audit-foundations`.

## Objective and boundaries

Design the smallest internal vocabulary that explains a failed synchronous call and its effect
on memory. Keep the public API provisional under OWE-D014.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R007, OWE-R012

## Source audit

Compare `AT21CS11/include/AT21CS/Status.h`, `24Cxx/include/EEPROM24Cxx/Types.h` and
`MB85RC/include/MB85RC/Status.h` with `docs/device-profile-contract.md`.

## Complete implementation work

- Implement scoped `Err`, `Status{code,detail,msg}`, static messages, `ok()`, `is()`, `Ok()`,
  `Error()` and readable enum names. Preserve a backend error alongside phase and index.
- Separate requested, accepted, completed and verified counts. Return the affected unit,
  uncertain address range, cleanup outcome and valid read prefix. Never count scratchpad
  acceptance as EEPROM completion.
- Keep `onewireeeprom` and existing CRC and ROM helpers source compatible. Document output
  validity on each failure.

## Verification and exit criteria

Compile a native client. Check unknown enum handling, simultaneous protocol and cleanup
errors, a verified prefix followed by an uncertain unit and zero traffic on invalid inputs.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_5.md` with the tested revision, source references,
delivered `status-results` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
