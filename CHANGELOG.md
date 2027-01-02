# Changelog

All notable changes are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses
[Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

<!-- Development version: 0.1.0-dev.1 -->

Hardware qualification remains open.

### Added

- Add simulated DS28EC20 and DS28EC20A reads across the full address
  range, separate page CRC evidence and read-only block and register
  lock queries. Keep each console job within 512 bytes.
- Add DS28E07 and GX2431D read and control observations to the native
  console fixtures, offline runner and extracted package tests. Check
  same-ROM substitutions and withhold decoded results on failure.
- Add simulated DS2433 and DS24B33A read observations and replay.
  Check same-ROM substitutions against the original DS24B33 and test
  both optional profiles from an extracted package.
- Exercise read-only GXE00 observations in the simulated console and
  offline runner. Check that DS2430A and GXE00 refuse each other's IDs
  even with the same ROM.
- Add simulated DS2430A EEPROM reads and read-only application lock status
  to the console and offline runner. Rebuild clients with the library for
  the appended `Ds2430aRead::lockAcquisitions` count.
- Add optional GXCAS GX2431 V7.3 standard-speed paired reads of data and
  controls, including GX2431D with verified provenance, and standard-speed
  reads for GXE00 (April 2023 V2.0) and GX2505 (July 2022 V2.0). Each
  needs an explicit line population. Programming, application locking,
  protected refresh and overdrive stay unavailable for all GXCAS parts.
  GX28E07 and GX28EC20 still need complete datasheets.
- Add a synthetic electrical worksheet and capture validation to the
  offline bench runner. Replay checks identity, coverage, slot and rise
  timing, recovery, supply margins and instrument uncertainty.
  Regenerate journals after runner changes.
- Require an admitted campaign and a current grant set for attended bench
  access. Bind captures to the run, preserve conditional wear and check the
  complete stored export. A rehearsal covers the campaign without hardware.
- Allow separate DS28E54 user-byte edits at 0086h and 0087h with
  paired control checks and full-row verification. DS2431 and DS28E54
  `EditUser` grants must cover exactly one register row and one copy.
- Add the default-off DS28E04-100 profile for standard-speed addressed discovery, corroborated EEPROM and control reads and verified page edits.
- Add explicitly granted conditional checks, PIO sampling, latch writes, pulses, activity resets and volatile register changes. Require independent address and supply evidence. Rebuild clients for the appended LinePart and Profile fields.
- Add default-off DS2502, DS2505 and DS2506 standard-speed physical data
  and status reads with device-end voltage checks and explicit, bounded
  TMEX resolution. EPROM programming remains unavailable.
- Rebuild consumers for the new profile map and read request fields.
- Add default-off DS28E54 legacy reads, control inspection and verified
  eight-byte edits with continuous copy power. Even ordinary reads
  require paired rows and authority over their full extent.
- Add an optional DS2432 ROM-only profile. All DS2432 memory access
  and both parts’ security and provisioning operations remain disabled.
- Rebuild clients for the appended Profile fields and pass clientSelection
  to both binds.
- Add separate default-off DS28EC20 and DS28EC20A Rev 10 standard-speed
  profiles with fresh addressed A5 page CRCs, register inspection and
  verified full-page edits across protection blocks.
- Add explicit permanent block write protection, bus-wide startup and
  insertion checks and synthetic fault coverage. No hardware qualification.
- Add `checkControlReply` and `checkOwner` for owners that acquire the bus
  directly. The example owners now reject malformed callback replies and
  stop before channel selection when authority is lost. They keep a
  disputed reservation, quarantine the master after a failed release for
  explicit recovery and charge the live checks to the callback bound.
  A clock that steps back counts as a timeout. A release that lost its
  verified route reports `StaleBinding`.
- Add explicit ROM probes, programming-unit queries, callback budgets and
  idle job statistics to the console. The mixed demo includes a separate
  probe as step action 5, so readers of its results must accept it.
- Reject a console `set` or `timeout` with `StaleBinding` if the
  connection changed after its selection check.
- Exercise conditional fill and verification in a simulation-only timeout
  sweep of the bench runner.
- Add optional standard-speed DS2430A support with corroborated EEPROM
  reads, verified whole-image edits and a read-only capture of both regions.
  Permanent application programming needs separate one-use authorization.
- Add default-off DS2433 and DS24B33A profiles for standard-speed raw and
  corroborated reads. DS24B33A also offers verified page edits on continuous
  power with a 6 ms interval. DS2433 edits stay disabled because the
  manufacturer specifies only a typical programming current.
- Add independent, default-off TI TMF0008, TMF0020 and TMF0064
  standard-speed reads. Verify data with a full-page CRC and read defined
  status bytes twice. Writes and protection changes stay disabled because
  TI gives no maximum programming current.
- Require explicit SDQ line and startup evidence for TI parts. Rebuild all
  consumers for the added envelope, plan and grant fields.
- Require fresh provenance when the exact family 23 part changes for an
  already bound ROM. Page recovery remains exclusive to original DS24B33.
- Add default-off ADI DS28E07 standard-speed data reads and paired
  protection inspection. Revision-byte access, copies and overdrive
  remain disabled.
- Add an optional profile mask to `ProfileSelection` and `clientSelection`
  for the profiles compiled into a client. Rebuild clients and pass
  `clientSelection` to both binds when an optional profile is enabled.
  A mismatch is rejected before any callback.
- Supply profile options, sources and numeric definitions together in
  `OneWireEEPROMSources.cmake`. Components that include this list must
  apply `onewireeeprom_definitions` PUBLIC.

- Add optional native simulations of overdrive entry by Match, Skip and
  dedicated fast lines, checking shared clock edges, peer reset state
  and recovery. Firmware, public memory operations and installed
  targets stay at standard speed.

- Test the README examples for corroborated scalar reads and conditional
  page edits on simulated devices.

- Add a portable external owner example for bounded two-pass reads,
  polled requests and simulated maintenance. Test durable per-unit
  outcomes, read-only reconciliation and separately approved DS24B33
  recovery with the matching native support package.
- Check the packed console's version and revision in native campaigns.
  Bind fake maintenance permissions to the original target and keep
  pending job inputs immutable. Diagnostics now report the selected
  driver's offline threshold after switching ports. Failed lookups
  clear unresolved route fields in the reply. Soak checks reject
  queue limits or high-water marks smaller than observed records.
- Add checkout-only campaign planning, fake-console benchmarks, read-only
  soak checks, conditional maintenance fixtures and private transcript replay.
- Add opt-in Arduino GPIO registration and two PlatformIO console
  examples for ESP32-S3 and ESP32-S2. Both start with wire access disabled.
- Discard buffered commands across UART service calls after receive
  loss in both ESP32 console integrations.
- Add a separate ESP-IDF GPIO master and a passive-by-default UART
  shell. Copy needs an independent external sequencer and board evidence.
- Add a bounded console and parser-free jobs in `examples/common`.
  The checkout includes fake-only host replay, parser regressions and
  conditional maintenance tests.
- Package the portable library for direct and installed CMake consumers.
  Expose the manifest version and the verified source revision of an archive.

- Add byte and explicit-endian typed access, one-unit operations,
  comparisons, fill and CRC32 for ordinary memory on both initial profiles.
  Update and verify aliases share the existing verified writer.
- Check the client's `ProfileSelection` at Bus and Driver bind. Rebuild
  existing clients for the appended configuration fields. The standard
  declarations and CRC and ROM helper signatures remain unchanged.
- Align planning and access checks with the writer for empty edits on
  read-only DS2431 parts. These requests return `Err::UnsupportedProfile`
  without traffic.

- Expose the standard-speed DS2431 and original DS24B33 registry through
  `compiledPart`, `matchesSelection` and `supportsOperation`. Host tests
  exercise mixed lines, independent owners and faults through cleanup.
- Enable verified original DS24B33 edits at standard speed. Preserve
  full pages, check optional expected images and distinguish equal skips,
  completed copies and uncertain pages. Add separate owner-authorized
  recovery for interrupted programming, one attempt per call.
- Add internal original DS24B33 full-page staging with paired preimage
  reads, write CRC and exact scratchpad echo checks. Covered by host
  simulation.
- Enable raw and corroborated reads of original DS24B33 memory through
  byte 511. Host tests cover full-page comparisons and scratchpad reloads.
- Add separate DS2431 page protection, FFh preparation, emulation,
  user-byte edits and final copy lock. Host tests use simulated devices.
  The irreversible operations guide ships with the library.
- Add verified ordinary writes for original DS2431 A1 and A2+ at standard
  speed. Check control history and optional expected rows, preserve neighbors
  and report equal skips, copy attempts and uncertain rows separately.
  Verification uses a simulated master and scripted devices.
- Add paired DS2431 control reads and a source-bound protection check
  for ordinary edits. Register changes and refresh remain unavailable.
- Add bounded raw and corroborated DS2431 reads with separate physical
  counts, valid prefix, target evidence and cleanup status.
- Add synchronous Driver binding, targeted initialization, neutral probes,
  recovery under one lease and passive health snapshots for both originals.
- Add passive memory estimates, source-bound grants, caller storage
  checks and separate DS2431 preparation history validation.
- Add exact original DS2431 and DS24B33 silicon records, command
  evidence and partition-aware unit traversal without chip access.
- Add programming power admission, a single timed authorization slot,
  and independent dispatch and release evidence. Exercise cancellation,
  expired arms and shared-master recovery in the host simulator.
- Add a bounded target probe, full Match ROM selection inside a session
  and live owner checks for a unique or isolated target.
- Add bounded, read-only Search ROM pages with caller-owned cursors,
  raw diagnostics and an explicit inventory completeness flag.
- Add reviewed line envelopes, standard reset and presence checks,
  LSB-first byte transfers and host tests for timing and interrupted slots.
- Add caller-owned Bus bindings, bounded ROM claims, shared master
  sessions and explicit recovery under acquired or borrowed ownership.
- Add a checkout-only 1-Wire simulator and standalone host client for
  ROM responses, shared bridge faults and autonomous power tests.
- Add a borrowed 1-Wire transport with checked callback
  evidence, passive time and power bounds, shared master reservations
  and independent copy release.
- Add synchronous status and result types for valid read
  prefixes, per-unit write progress, uncertain copies and cleanup failures.
- Add portable C++17 CRC-8, raw CRC-16 and ROM-ID helpers, native tests and
  an offline example. Provide CMake, core-only ESP-IDF component registration
  and PlatformIO metadata.
- Document the public helpers and [private reporting route](SECURITY.md).
  Check generated API pages, registered host tests and offline source integrity.
- Document exact device profiles, electrical limits, programming risks,
  GX2431D compatibility and ownership of firmware integration. Link format
  and standards work to the independent [TEDS library](https://github.com/janhavelka/TEDS).
- Complete the [promptset review](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/audit-2026-12-16.md).
  The [numbered plan](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/prompts/README.md)
  covers sibling parity, backend checks, durable writes and verification
  of advertised capabilities.

### Changed

- Keep public layouts independent of the selected profiles. Rebuild all
  consumers. On MinGW x64 the default Profile grows by 40 bytes, LinePart
  by 10 and MemoryRequest by 8. The caller's TMEX trace grows by 800
  bytes to compare repeated status frames and page data.
- Require longer recovery on shared lines where specified in the
  [profile table](docs/optional-profiles.md#recovery-on-a-shared-line).
  Enforce the DS2432 standard slot minimum of 65,360 ns.

- Keep a named transport descriptor alive through finish. `TransportCall::open`
  now rejects temporaries. Use a typed pointer when selecting the overload.
- Update example callers for `JobAdmission`, `JobRelease` and the
  `onewireeeprom::example::maintenance` namespace. Validators receive
  original bytes. The port owns rollback and reports release separately.
- Regenerate bench journals. Capture and replay reject impossible callback
  counts, step times and polling gaps. They check deadlines, submission
  authority and durable wear accounting. Framing failures retain bounded
  native reply bytes.
- Initialize the first verification or conditional read buffer to the
  complement of its reference so an unwritten byte cannot match by
  coincidence. Exercise both original profiles with incomplete replies.
- Include the requested region kind in passive memory plans. Reject
  contradictory transfer and preparation records.
- Require recovery after unexpected power during session setup and
  reject conflicting circuit and supply limits. Discard read credit
  if unlock reports lost authority or binding.
- Reserve the full authorization byte before programming. Require a
  bounded circuit for raw copy calls and honor its minimum idle time
  after cutoff. Quarantine on lost master state or impossible slot timing.
- Stop ROM inventory on all-low samples even after a page boundary.
  Reject inconsistent pending branches before resuming a search.
- Check the host worksheet's pull-up, input low voltage and temperature
  against every participant's limits, including uncertainty.
- Require matching copy speeds and explicit recovery after unexpected
  programming power. Reject idle-high reports that overlap a sampled
  zero. Reserve the full sampling uncertainty in the host worksheet.
- Limit the consumer package to portable sources, build inputs, license,
  user documentation and the example. Check the packed contents, line
  endings and an isolated client. Run strict native, analysis and sanitizer CI.

### Fixed

- Require an explicit population and owner idle-current bound for DS2433
  reads. Reject zero or too-short switched activation times before bus
  callbacks. An unknown time still allows reads.
- Stop at contradictory TMEX observations, preserving the checked prefix
  and failure location without additional traffic. Valid transfers with
  malformed links or exhausted visit limits leave raw reads available.
  Report FFh as unprogrammed data only in ordinary DS2502/5/6 memory.
- Calculate refused page and lock effects from the actual control map.
  Record DS28E04 identical refresh capability without enabling refresh.
  Correct DS28E54 control history requirements for ordinary edits.

- Load the ESP-IDF component from any project directory. Configuration
  failed unless CMake was started inside the library, including with the
  documented archive commands. The target check now starts outside it.

- Withhold health credit and stale mismatch details when the source changes
  at unlock. Preserve the comparison phase, first failure and confirmed work.
  Report the failed DS2431 register row without blaming unread data rows.
- Honor console stops and pauses under reply pressure and defer automatic
  steps while UART input is buffered. Detect failed ESP32 pull-downs and
  late presence or data samples.
- Validate temporary edits before copying and check readback separately.
  Account for approval, rollback and reconciliation time. Report oversized
  edits, early refusals and retained leases without a second unlock.
- Correct simulated DS2431 scratchpad state and completion handling and
  expose possible repeated DS24B33 copies.
- Isolate PlatformIO consumer checks from inherited build settings and
  detect missing or inconsistent optional profiles.
- Reject unexpected files in extracted packages and multiline source
  overrides before building clients.

[Unreleased]: https://github.com/janhavelka/OneWireEEPROM/tree/main
