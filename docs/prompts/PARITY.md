# Sibling feature parity

OWE-R014 applies [OWE-D019](../decisions.md) to the [pinned sources](SOURCE_MAP.md).
This is the minimum inventory for stage 1. The stages below own planned
work. No row establishes implementation, permission or qualification.

## Review procedure

Stage 1 expands each group into one row per peer feature in `docs/peer-api.md`.
Inventory the public declarations, command tables, examples, tests, docs,
scripts, workflows, manifests and release files in each pinned tree. Include
features found in only one peer. Record repository, full SHA, path and symbol
or job, adopt/adapt/omit, target interface or artifact, reason, producer,
acceptance test and remaining evidence. Map aliases to their equivalent.
Account for template differences separately, including files absent here.
A missing tool, optional stage or unavailable device leaves an applicable
feature open. Only protocol inapplicability or a specific safety conflict
justifies omission. Cite the controlling contract or primary evidence.

The OWE-R014 owners in [FULL_COVERAGE](FULL_COVERAGE.md) cover the
minimum groups below. Also look up the current stage in the producer
column of the [detailed matrix](../peer-api.md#reading-the-matrix),
including ranges. Supporting stages supply evidence for those owners
even without a separate R014 label. For example, 8 tests route claims,
15 exercises them through the driver and 26 checks the public client.
Each producer records its rows, revision, checks and limitations
in its report. Independently compare the inventory against the pins and
the candidate at 26 (portable contract), 39 (baseline delivery) and 62
(all rows). Record added, removed and changed features and challenge every
omission. Reject missing rows, unexplained gaps and stale evidence. Preserve
separate host, target, bench and interoperability results. Withhold the
affected parity claim until its evidence is complete.

## Minimum inventory

A = AT21CS11, E = 24Cxx, M = MB85RC. Grouped rows cover the union of
the listed peers' features. Owners include verification stages.

| Area | Peer features | Decision | Stages | Adaptation, test or reason |
| --- | --- | --- | --- | --- |
| API | A/E/M lifecycle, detection, identity, bus recovery and health | adapt | 5, 15, 26 | Check D028 and D032 with two exact profiles, replacement and ambiguous inventory. Preserve CRC and ROM clients. |
| API | A security, ROM zones, freeze and speed, M high speed | adapt | 20, 40, 50, 51, 65 | Use only documented profile-specific regions and modes. Test independent authority, refused transitions and disabled paths. |
| API | E/M geometry, byte, block, `readOnce`, `writeOnce`, `verifyOnce`, detailed results and verification | adapt | 26, 27, 28 | Bound one physical unit with all required checks. Test transfer limits, partial progress, mismatch, cleanup and uncertainty. |
| API | E/M cooperative requests, progress, poll, cancel, timeout and result retrieval | adapt | 35 | Demonstrate a bounded external owner job over verified synchronous units. Never split a required hold or resume an uncertain copy. |
| API | M `resumeVerifiedWrite` | adapt | 35 | Require fresh authority for read-only reconciliation. Preserve the uncertain operation under D008 and D034. |
| API | E/M `readCurrentAddress`, pointer tracking and wrap | omit | 1 | Implicit position or rollover defeats explicit range and target checks under R004 and R009. |
| API | M `enterSleep` and wake | omit | 1 | No approved baseline sleep capability in the [profile contract](../device-profile-contract.md). Never substitute bus recovery for a private wake operation. Revisit per extension. |
| CLI | E `wp` write-protect pin control, M external WP assumptions | omit | 1 | Board wiring cannot establish chip protection or grant permission. Keep board interlocks with the owner under D006. |
| API | E `waitUntilReady` and ACK polling | omit | 1 | A bus response cannot replace profile-specific completion, hold and readback under D008. |
| Helpers | E/M `fill`, `writeVerify`, `fillVerify`, E `update`, `updateByte` | adapt | 27, 34 | Compare traces to the explicit path, including equal skips and faults. |
| Helpers | E range, page and bank utilities, E/M `crc32Update` and `crc32` calculations | adapt | 27, 34 | Use profile unit and region limits in place of I²C banks. Check bounds, chunk splits and unchanged failed outputs. |
| Helpers | E/M typed memory and codecs including M `TypedMemory.h` | adapt | 27, 28 | Verify public fixed-width, boolean and floating-point vectors and failed output preservation. |
| CLI | A/E/M help, build, lifecycle, configuration, identity, memory inspection and speed | adapt | 30, 34 | Compare raw ROM and decoded identity, staged settings, mode refusals and escaped text searches. Speed transitions require the separate integration above. |
| CLI | E `job` auto/step, timeout, cancellation, progress and `hilmark` | adapt | 30, 33, 34 | Step at safe unit boundaries. Use session and sequence framing. Reject stale steps and deadline extensions. |
| CLI | E `xfer_stats`, `xfer_assert`, `xfer_reset`, `console` and E/M `heap` | adapt | 30, 31, 32, 36, 37 | Check passive counters, assertions, console loss and heap against native transcripts. |
| CLI | E paired `stress`, `watch`, read-only `selftest`, E/M range `crc` | adapt | 30, 33, 34 | Check whole ordinary-memory coverage, stop limits and zero programming. |
| CLI | A ROM-zone and security-lock inspection via `protection` and `lock` | adapt | 30, 34 | Require exact-profile status evidence. Test unsupported queries and rejected setters. |
| CLI | M mutating stress and self-test, E/M read/write suite, transfer, typed, mixed and random scratch demos | adapt | 30, 33, 34 | Separate maintenance commands from read-only diagnostic names. Test denial and backup retention. |
| CLI | E/M write and restore commands, A page writes and security inspection | adapt | 30 | No shortcut around D007, D022 or D034. Use authorized ordinary maintenance and read-only lock status. Exclude secret dumps and automatic restore to prevent disclosure and replay. |
| Examples | A/E/M single-device bring-up, A multi-device, shared CLI and board configuration | adapt | 31, 32, 35, 60 | Compile both shells, shared and independent lines, offline owner and replacement cases. |
| Tests | A/E/M fake transport, coverage, fault, consumer, command and transcript suites | adopt | 4, 28, 33, 34 | Require registered executable cases, independent traces, negative controls and public-only clients. |
| Tests | E/M HIL, `soak`, telemetry and wear accounting | adapt | 33, 55, 66, 56, 57, 58, 59, 67 | Replay bounds and outcomes per setup. Exclude M recovery and write suites from observation under D022 and D028. Require separate authority and cycle reserves for write soaks. |
| Documentation | A/E/M API, integration, migration, provenance, hardware validation and security policy including `Doxyfile`, `SECURITY.md` and A `ESP_IDF.md` | adapt | 2, 31, 38, 60 | Strict Doxygen, link checks, evidence limits and compiled instructions. |
| Documentation | A `IRREVERSIBLE_OPERATIONS.md` | adapt | 20, 40, 50, 51, 60 | Review each permanent effect, blocked operation and uncertain outcome against its tests. |
| Tooling | A/E/M `generate_version.py`, Windows wrapper, contract, timing and package guards | adapt | 2, 29, 30, 31, 32, 33, 34 | Test prereleases, source identity, exit codes, parser regressions, structural and package failures. |
| Tooling | A production placeholder guard and E reference archive checker | adapt | 2, 38 | Reject unfinished production code and mismatched reference hashes offline. Keep restricted sources out of the public tree under D013. |
| Tooling | E bench procedures, timeout sweeps and evidence guards, E/M transcripts and reports | adapt | 33, 55 | Check deadlines, explicit live-run requirements, private storage, interruption and redaction offline. |
| Tooling | E standalone firmware flashing and dry run | adapt | 55 | Check the explicit target, image, port and separate flashing grant under D022. No automatic flash during observation. |
| CI | A/E/M native, sanitizer, documentation, SDK, section and package jobs | adapt | 2, 38, 61 | Check producer registration, pinned dependencies and exact terminal results under D041. |
| Packaging | A/E/M CMake, PlatformIO, component manifests, license and clean clients | adapt | 29, 31, 32, 61 | Compare actual packed bytes, local IDF registration and opt-in providers under D025. |
| Release | A/E/M metadata and change history, M `RELEASE_CHECKLIST.md` | adapt | 60, 61, 62 | Reconcile source, version, candidate, checks and qualification gaps. No publication authority. |
| Review | A/E/M full inventory and template differences | adopt | 1, 4, 26, 39, 62 | Require the row-by-row evidence and omission reviews above. |
