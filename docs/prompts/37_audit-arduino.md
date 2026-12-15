# 37 — Review Arduino adapter parity and resource lifetimes

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Independent review**. Type: **audit**.
Prerequisites: [32](32_arduino-backend.md), [33](33_bench-runner.md).
Produces: `audit-arduino`.
Consumes: `arduino-backend`, `bench-runner`.

## Objective and boundaries

Verify an Arduino consumer can inspect a sensor without implicit writes.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R006, OWE-R007, OWE-R008, OWE-R011, OWE-R012

## Source audit

Inspect the actual PlatformIO package versions, backend configuration and the final example
startup path.

## Complete implementation work

- Check that locks, timeouts, command framing and result preservation agree with the portable
  driver. Inspect setup and teardown for implicit discovery, unexpected output enable, blocked
  callbacks and stale context.
- Compare CLI transcripts and capability flags across simulated and selected targets. Review
  version conflicts in framework-specific components separately.

## Verification and exit criteria

Relink from a clean build directory. Reproduce a line fault, wrong ROM and timeout through a
controllable backend. Confirm no mutation can bypass the same maintenance policy.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Use independent reviewers to check original evidence and integrated behavior. Reproduce
findings before fixing them. Rerun the affected stage checks and record unresolved claims
separately.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_37.md` with the tested revision, source references,
delivered `audit-arduino` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
