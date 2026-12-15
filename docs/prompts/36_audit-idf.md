# 36 — Review ESP-IDF callback timing and shutdown

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Independent review**. Type: **audit**.
Prerequisites: [31](31_idf-backend.md), [33](33_bench-runner.md).
Produces: `audit-idf`.
Consumes: `idf-backend`, `bench-runner`.

## Objective and boundaries

Establish what the ESP-IDF transport can guarantee before a bench session.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R006, OWE-R008, OWE-R011, OWE-R012

## Source audit

Trace the exact SDK and peripheral code behind reset, TX/RX completion, timing, power handoff,
timeout and teardown.

## Complete implementation work

- Review every reachable wait from acquisition to callback completion and buffer release.
  Recompute the maximum sequential delays, scheduling margins, masked interrupt intervals and
  upstream occupancy. Compare the result with exposed bounds, including shortest and longest
  supported tick conversions.
- Confirm no end, cancellation, disconnect, late interrupt or peer operation can preempt an
  admitted powered hold or touch an expired buffer. Verify disabled and faulty connector
  inputs cannot establish chip identity. Narrow advertised capabilities where bounds are
  missing.
- Rebuild the example and independent ESP-IDF consumer from the reviewed distribution. Inspect
  the final source selection and map for the intended backend and exactly one core. Compare
  actual console handling with native runner transcripts using controlled inputs.

## Verification and exit criteria

Recheck each supported target separately and record unbuilt combinations. Inject missing
power, short deadlines and failed shutdown. Verify disabled operations fail before transfer,
late completions cannot revive invalid state and electrical limits still require measured
evidence.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Use independent reviewers to check original evidence and integrated behavior. Reproduce
findings before fixing them. Rerun the affected stage checks and record unresolved claims
separately.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_36.md` with the tested revision, source references,
delivered `audit-idf` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
