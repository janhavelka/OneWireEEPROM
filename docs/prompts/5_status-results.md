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
  Reject the AT21CS11 detail-only form with a nonzero integer.
  In C++17 literal zero can bind to the message pointer. Test both
  `Error(err, 0)` and `Error(err, nullptr)` with a safe static fallback
  message and the original error code. Keep one factory signature.
- Use scoped `Err` and `Status{code, detail, msg}` for one outcome.
  Supply readable enum names. Preserve `onewireeeprom`, CRC and ROM
  clients. Keep phase, index and backend detail with the transfer.
  Give distinct codes to confirmed absence, line fault, transport failure,
  CRC failure, conflicting reads, unsupported profile, stale binding,
  expired deadline, cancellation and busy. Compare them with the
  [TEDS reader outcomes](SOURCE_MAP.md#consumer-comparison) so an adapter
  can map each one without guessing.
  Use the [shared result types](REUSE.md#portable-core) for a read's
  valid prefix and a write's caller-bounded unit records. Derive caller
  progress from unit outcomes, including equal skips. Give `recordAttempt`
  one slot per attempt. Update it as dispatch evidence arrives. Derive
  wear from confirmed and possible copies. Keep programming history out
  of the basic read result.
- Count physical transfers apart from the request-relative valid prefix.
  Credit each caller byte once, after its required checks, however many
  acquisitions read it. State which destination bytes are valid on failure.
- Add the new types to the [checked public declarations](VERIFICATION.md#public-api-documentation).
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

Reject inconsistent totals. Confirm an equal skip counts verified bytes
and a failed staging can count accepted bytes, both with zero copies.
Refining one possible copy to confirmed must never charge it twice.

Compile a native client. Check unknown enum values, contradictory success evidence, protocol
and cleanup failures together, full counts with a timeout, a verified prefix followed by an
uncertain unit and no transfer on invalid inputs. A failure cannot become success just because
all bytes were sent.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

[Document and review the integrated changes](COMMON.md#deliver-and-review).

## Checkpoint and report

List the delivered `status-results` artifacts in `docs/reports/prompt_5.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
