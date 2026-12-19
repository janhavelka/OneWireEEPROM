# 5 — Define synchronous status and memory results

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Bus and transport**. Type: **software**.
Prerequisites: [4](4_audit-foundations.md).
Produces: `status-results`.
Consumes: `audit-foundations`.

## Objective and boundaries

Design the smallest internal vocabulary that explains a failed synchronous call and its effect
on memory. Keep the public API provisional under OWE-D014.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R007, OWE-R012, OWE-R014

## Source audit

Compare `AT21CS11/include/AT21CS/Status.h`, 24Cxx `Status.h` and `Types.h` and
`MB85RC/include/MB85RC/Status.h` with `docs/device-profile-contract.md`.

## Complete implementation work

- Check the [OWE-D032 factories](CONVENTIONS.md#status-and-settings)
  against the pinned signatures. Compile `Status::Ok()` and
  `Status::Error(Err, const char* message, int32_t detail = 0)` from
  a public client. Check the exact function types, default zero and
  explicit negative detail, static message lifetime, `ok()` and `is()`.
  Reject accidental substitution of the AT21CS11 detail-only form.
- Implement scoped `Err`, `Status{code, detail, msg}`, static messages, `ok()`, `is()`,
  `Ok()`, `Error()` and readable enum names. Preserve `onewireeeprom`, existing CRC and ROM
  helpers and the original backend detail, phase and index.
- Define request-relative accepted, completed, verified and skipped counts. Distinguish
  accepted scratchpad data, possible programming, confirmed completion and verified contents.
  Report the caller span and planned [physical-risk span](EVIDENCE.md#mutation-evidence-by-physical-unit)
  on every mutation, including refusal. Distinguish an unknown extent on
  ambiguous input from a known empty request. Separate attempts by unit and phase
  including uncertain, corrective, recovery and restoration attempts. Test a
  one-byte request exposing a whole page and repeated attempts on that page.
- Keep compare, write, verification and cleanup outcomes distinct. Report the first failing
  range, any uncertain range, valid read prefix and the first mismatch offset with expected
  and actual bytes only for permitted ordinary data. Mark fields without observations
  unavailable. Never retain caller pointers in snapshots.
- Distinguish a stale expected preimage before staging from a mismatch
  after a possible copy. For a stale unit report no skip or attempt.
  Preserve earlier progress, the failed unit and any cleanup failure.

## Verification and exit criteria

Compile a native client. Check unknown enum values, contradictory success evidence, protocol
and cleanup failures together, full counts with a timeout, a verified prefix followed by an
uncertain unit and no transfer on invalid inputs. A failure cannot become success just because
all bytes were sent.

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
