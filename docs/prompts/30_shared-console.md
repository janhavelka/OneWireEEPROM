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
  parser-free example in `examples/common`. Share [`stepJob`](REUSE.md#clients-and-backends)
  between manual and automatic polling and [the owner example](35_consumer-handoff.md).
  Preflight the entire request using public stage 27 queries and retain
  its lease and deadline. Execute one admitted unit per step through the
  matching single-unit call. Never restart preflight or reset the budget
  on each poll. Recheck current authority before dispatch.
  Check [admission](../consumer-integration.md#bounded-operations) before
  dispatch. Keep authorization, storage and output outside that function.
  Test it without a terminal. Add no queue or scheduler to the driver.

- Implement the [diagnostic commands](CLI_CONTRACT.md#diagnostic-commands).
  Include passive transfer counters and assertions (`xfer_stats`, `xfer_assert`),
  console-loss counters, shell heap reporting, bounded read-only `stress`
  and `watch`, whole-memory read `selftest` with CRC32, range `crc` and
  read-only protection and lock queries. Use stage 27 range CRC for `crc`
  and `crc32Update` on each `selftest` chunk. Finalize once. For the
  [stage 33 soak](ASSURANCE.md#read-only-soak) feed the checksum only
  corroborated chunks from the public stage 26 read path. Preserve
  acquisition evidence in the reply. Keep mutating demos and benchmarks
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

- Use a single bounded command catalogue in `examples/common` for help,
  identity, status, enumeration, selection, profile, read, verify and
  authorized maintenance. Resolve each command and alias with `findCommand`.
  Use the same entry for help, argument checks, risk and dispatch.
  Keep both firmware shells to board setup, I/O and platform hooks. Use the
  peer help layout and plain replay mode. Freeze arguments, aliases, command risk and output
  fields in the [console contract](CLI_CONTRACT.md) before either shell integrates.
- Use one versioned machine format with request sequence, build and boot identity, session,
  port, ROM, profile and owner generations. Use `emitResult` for one
  terminal record per accepted request, immediate or polled.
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
Repeat the [peer demo cases](../peer-api.md#console-and-example-matrix)
in the native shell and runner at 33. Reject confirmation alone. Lose
the first write response and assert no follow-up fill, write or restore.
With a terminal result awaiting collection, refuse a new job and a
wrong-ID take without traffic or changes to result or output storage.
Allow one matching take. Passive display remains available.
After a pause and before restoration, separately inject two matching
reads of a changed neighbor with the same ROM and generations. Assert
no equal skip, staging or copy for that unit, no later dispatch and
retention of the backup and earlier outcomes.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

[Document and review the integrated changes](COMMON.md#deliver-and-review).

## Checkpoint and report

List the delivered `shared-console` artifacts in `docs/reports/prompt_30.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
