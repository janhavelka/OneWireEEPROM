# 30 — Build one bounded CLI for diagnostics and maintenance

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Memory API and distribution**. Type: **software**.
Prerequisites: [27](27_memory-convenience.md).
Produces: `shared-console`.
Consumes: `memory-convenience`, `profile-selection`.

## Objective and boundaries

Share parsing, command policy and output across firmware shells and native tests.

[Requirements](FULL_COVERAGE.md) · OWE-R002, OWE-R007, OWE-R008, OWE-R009, OWE-R012, OWE-R014

## Source audit

Review CLI_CONTRACT.md, AT21CS11 BringupCli.h, MB85RC CliStyle.h and 24Cxx Eeprom24CxxCli.cpp
and ConsoleOutput.h. Use the accepted command and result interfaces.

## Complete implementation work

- Put bounded job progress, cancellation and terminal results in a small
  parser-free example in `examples/common`. Use the same step function
  for manual and automatic polling and [the owner example](35_consumer-handoff.md).
  Check [admission](../consumer-integration.md#bounded-operations) before
  dispatch. Keep authorization, storage and output outside that function.
  Test it without a terminal. Add no queue or scheduler to the driver.

- Implement the [diagnostic commands](CLI_CONTRACT.md#diagnostic-commands).
  Include passive transfer counters and assertions (`xfer_stats`, `xfer_assert`),
  console-loss counters, shell heap reporting, bounded read-only `stress`
  and `watch`, whole-memory read `selftest` with CRC32, range `crc` and
  read-only protection and lock queries. Keep mutating demos and benchmarks
  behind exact-target maintenance, whole-unit checks and cycle reservations.
  Test counts, failed assertions, overflow, console loss, absent heap hooks,
  unsupported locks, CRC vectors, incomplete reads, stop limits and cancellation.
  Exercise manual and automatic job steps, expiry while paused, stale IDs
  and output backpressure during a mandatory hold on the fake transport.
  Trace each read route and deny unauthorized mutations through every alias.

- Implement the bounded [CLI parser fuzz regressions](ASSURANCE.md#parser-and-build-assurance) alongside the parser. Run them in native and sanitizer CI.

- Read the [stage 26 registry](CONVENTIONS.md#static-profile-selection).
  Bind help, routing and machine capabilities to the same selection.
  Test a disabled profile and mode with no traffic. Publish the exact
  handshake for 33, 64 and 65. Inject the [version and source identity](CONVENTIONS.md#version-and-source-identity)
  from the shell. Use two synthetic revisions with the same prerelease
  for native tests. Stages 31 and 32 bind the actual stage 29 fields.

- Implement `examples/common` with a single bounded command catalogue for help, identity,
  status, enumeration, selection, profile, read, verify and authorized maintenance. Use the
  peer help layout and plain replay mode. Freeze arguments, aliases, command risk and output
  fields in the [console contract](CLI_CONTRACT.md) before either shell integrates.
- Use one versioned machine format with request sequence, build and boot identity, session,
  port, ROM, profile and owner generations. Emit one terminal result per accepted request.
  Report status, phase, actual counts, mismatch, physical attempts and uncertainty. Keep human
  ANSI output out of machine records.
- Separate passive state from bus activity. Bind every mutation to the exact target, extent,
  expected bytes, current session, generation and external authority. Reject duplicate or
  stale mutation requests before I/O. Exclude raw write bypasses, OTP,
  lock changes, secret access and EPROM programming. Test that the
  read-only `lock` query rejects setters and cannot alter protection.
- Route ordinary maintenance, including every paused job step and
  separately authorized restore, through [conditional `writeOnce`](27_memory-convenience.md).
  Bind the full expected unit to the command and step. Use the verified
  backup initially and the last verified image for repeated units.

## Verification and exit criteria

Run the compiled parser over a native fake bus. Test single and multi-device routing, wrong
arity, malformed and overflowing numbers, long and fragmented lines, embedded controls,
duplicate sequence IDs and reconnects. Assert zero wire activity for passive commands and
invalid requests, and zero programming during startup and read-only operations.
After a pause and before restoration, separately inject two matching
reads of a changed neighbor with the same ROM and generations. Assert
no equal skip, staging or copy for that unit, no later dispatch and
retention of the backup and earlier outcomes.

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
