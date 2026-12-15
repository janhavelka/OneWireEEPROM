# 30 — Build one bounded CLI for diagnostics and maintenance

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Memory API and distribution**. Type: **software**.
Prerequisites: [27](27_memory-convenience.md).
Produces: `shared-console`.
Consumes: `memory-convenience`.

## Objective and boundaries

Share parsing, command policy and output across firmware shells and native tests.

[Requirements](FULL_COVERAGE.md) · OWE-R002, OWE-R007, OWE-R008, OWE-R009, OWE-R012

## Source audit

Review CLI_CONTRACT.md, AT21CS11 BringupCli.h, MB85RC CliStyle.h and 24Cxx Eeprom24CxxCli.cpp
and ConsoleOutput.h. Use the accepted command and result interfaces.

## Complete implementation work

- Implement examples/common with fixed line and response bounds, help, identity, status,
  enumeration, profile, read, verify and explicit maintenance commands. Separate passive state
  from actual bus I/O. Match the familiar help layout, grouped topics, ANSI styling and plain
  replay output.
- Bind the write gate to the selected ROM, region, expected generation and exact profile. Keep
  OTP, lock, secret and EPROM operations out of the general console. Record build, boot,
  operation and transfer identities.

## Verification and exit criteria

Replay fragmented lines, malformed numbers, overflow, ambiguous ROMs, embedded control
characters, reconnects and stale authorizations. Assert zero programming traffic at startup,
on malformed input and in every read-only command.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_30.md` with the tested revision, source references,
delivered `shared-console` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
