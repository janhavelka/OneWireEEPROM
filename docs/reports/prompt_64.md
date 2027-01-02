# Prompt 64 — Integrate each selected optional profile into consumers

| Field | Value |
| --- | --- |
| Stage | 64 |
| Status | PARTIAL |
| Revision | 3f9f06ada9d6d0f0f5b96540407aecf756e1c45e |
| Outputs | `profile-integration` |
| Checks | PASS |

## Evidence

2027-01-02. The revision above delivered the DS28EC20 and DS28EC20A
host changes and identifies the inspected package. DS2430A retains
`e05c65d`, GXE00 retains `fb00948`, family 23h retains `b5eb10b` and
family 2Dh retains `50c2f26`. Read, controls and lock-status rows cover
standard speed on simulated port 1. Application-read and capture cover
the extracted DS2430A read-only client only.

### Inputs

- [26](prompt_26.md) at `b4bd0e9` supplied static selection. The current
  `src/Profile.cpp` registry shares `compiledPart` and `resolveProfile`
  with `supportsOperation` in `src/Memory.cpp`. Both binds compare
  `clientSelection`. The external caller is `tests/package_client/main.cpp`.
- [29](prompt_29.md), [30](prompt_30.md) and [33](prompt_33.md) at
  `2c77ef9` supplied `prepare_client`, the shared console and the runner.
  Later additions extended the inventories and fixtures. Compared the
  [joined acceptance](prompt_40.md#acceptance) recorded in `f3e8916`
  with the first checkpoint. Since `ab221ee` the base added the package
  harness and read-only test mode, then the DS2430A changes below.
  The GXE00 driver, timing predicate and registry match the producer.
- Checked the [comparison pins](../prompts/SOURCE_MAP.md#consumer-comparison)
  from local commit objects only. Read TEDS `b4ef8dc` files `64_hil-class-one.md`,
  `68_multi-node-adapter.md` and `72_legacy-register-adapter.md` for owner
  serialization, independent region evidence and origin.
  No private inputs, peer code or standards text imported. No adapter claim.
- Rechecked [ADI 19-5236 Rev 3/26, pp. 6-8, Fig. 6](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2430A.pdf#page=6)
  and [GXE00 V2.0 April 2023, p. 3](https://doc.chipmall.com/datasheet/rev_2503080505_gxcas-gxe00_c50598354.pdf#page=3)
  online for the read commands and family 14h collision. Other source
  editions and access limits follow the producer reports. No new file hashes
  for manufacturer documents.

All selected rows below use `ab221eea5a40080a7cb396c786ad1683eeaff411`.
They are producer inputs. The package matrix checks protocol 1 masks
across the registry. Packed console observations cover families 14h,
23h, 2Dh and 43h.
ID 14 requires the [45](prompt_45.md) simulator
through 46. Stage 50 supplies only a DS2502 simulation isolation check.
GX28E07 and GX28EC20 remain unavailable under [53](prompt_53.md).

| Producer | Exact row prefix | Producer operations |
| --- | --- | --- |
| [40](prompt_40.md) | `ds2430a.rev326` | read, program, lock-status, application-read, capture, copy-and-lock |
| [41](prompt_41.md) | `ds2433.1010` | read |
| [41](prompt_41.md) | `ds24b33a.rev6` | read, program |
| [42](prompt_42.md) | `ds28e07.rev7` | read, controls |
| [43](prompt_43.md) | `ds28ec20.rev10` | read, controls, program, protect-block |
| [43](prompt_43.md) | `ds28ec20a.rev10` | read, controls, program, protect-block |
| [46](prompt_46.md) | `ds28e05.rev3` | read, controls, program, protect-page, lock-copies |
| [47](prompt_47.md) | `ds28e04-100.rev1211` | discovery, target, read, controls, program-parasite, program-vcc, conditional, settings, activity, samples, write-outputs, pulse, reset-activity, write-mask, write-polarity, write-control, clear-porl |
| [48](prompt_48.md) | `tmf0008.slvsiv3` | read, controls |
| [48](prompt_48.md) | `tmf0020.slvsjq4` | read, controls |
| [48](prompt_48.md) | `tmf0064.slvsjq6a` | read, controls |
| [49](prompt_49.md) | `ds2502.rev315` | read |
| [49](prompt_49.md) | `ds2505.071107` | read |
| [49](prompt_49.md) | `ds2506.062100` | read |
| [50](prompt_50.md) | `ds2502.rev315` | program |
| [51](prompt_51.md) | `ds28e54.rev2` | read, controls, edit-user, program |
| [51](prompt_51.md) | `ds2432.201209` | rom |
| [52](prompt_52.md) | `gx2431d.v73` | read, controls |
| [53](prompt_53.md) | `gxe00.v20` | read |
| [53](prompt_53.md) | `gx2505.v20` | read |

### DS2430A observation

Rechecked the local comparison commits, the three TEDS documents above,
and ADI Rev 3/26 pp. 6–8 online. F0h takes one address byte. Status
uses 66h and key 00h. The existing [40](prompt_40.md) responder and
`Driver::readLock` already implement the two status values. No additional
firmware source or electrical assumption supplies a route.

- In `examples/common/Console.cpp`, `profileOperation` selects ReadLock
  for ID 10. Help and dispatch use `availableOn`. The handshake uses
  the same `supportsOperation` query. The [protocol](../prompts/CLI_CONTRACT.md#protocol-1-grammar)
  intersects profile mask 2059 with port mask 2051. Only the synthetic
  owner offers bit 11. The ordinary job uses the original `stepJob`.
  The lock query requests a separate one-byte grant, never OTP data.
- `Session::readDs2430a` in `src/Ds2430a.cpp` records a completed
  status acquisition after the closing target check. The appended
  `Ds2430aRead::lockAcquisitions` in `include/OneWireEEPROM/Ds2430a.h`
  survives failed cleanup. Rebuild consumers together. The original
  wire operations and privilege requirements are unchanged.
- Moved the slot responder from `tests/test_ds2430a.cpp` into
  `tests/support/Ds2430aChip.h`. `ConsoleFake` binds it on request.
  `console_host --campaign ds2430a` in `tests/console_host.cpp` uses
  `CampaignFake` in `tests/support/CampaignFake.h` to
  record the validation key and EEPROM offsets and refuse setup writes.
  `registerReads`, `captures` and `tests/test_console.cpp`'s
  `ds2430aObservation` cover both states, lost participation, invalid status,
  failed unlock, stale capability, denied observation and final-byte reads.
- `scripts/hil_plan.py` now holds `OPTIONAL_PROFILES` and validates
  the [native observation](../bench-runner.md) selected by `scripts/hil.py`.
  `hil_io.Native.open` selects the fixture. `hil_protocol.negotiate`
  and `hil_campaign.Runner.command` check the binding, exact reply,
  physical counts and trace. Each pair uses four searches, two matches
  and 26 TX bytes. Status returns two bytes, EEPROM returns 64.
  No live endpoint, worksheet, maintenance grant or inferred part.
  `scripts/test_hil.py` rejects malformed plans and altered evidence.
  `check_console_replay.check_observations` exercises both the checkout
  and the packed test path in `test_distribution.verify_profile_selection`.

### GXE00 observation

Rechecked the [April 2023 GXE00 V2.0 sheet, pp. 1, 3, 7-8, Fig. 6 and pp. 22-23](https://doc.chipmall.com/datasheet/rev_2503080505_gxcas-gxe00_c50598354.pdf#page=7)
through the distributor copy. The 14h ROM and one-byte address do not
establish compatibility with DS2430A. Use the existing [53](prompt_53.md)
ID 25 entry. The 15.3 kbit/s limit gives the producer's 65,360 ns slot
floor. No programming, application register, lock or V2.1 claim.

- Extracted the slot responder and two-device population from
  `tests/test_gxcas.cpp` into `tests/support/Gxe00Page.h`. Its F0h
  data are A0h through BFh. It rejects a second address byte or wrap.
  `ConsoleFake::setLine` retains the GXE00 and DS2431 A2+ population
  and 6 microseconds of recovery on reconfiguration. The transport is host-only.
  The two family 14h owners bind the same synthetic ROM independently.
- `console_host --campaign gxe00` uses the existing console read job.
  `CampaignFake` records both offsets. The `gxe00` plan in
  `scripts/hil_plan.py` requires port and profile masks of 3, two ROMs
  and observation only. `hil_campaign.execute` excludes live, bench and
  worksheet use. The runner compares a pair against four searches,
  256 triplets, six resets, two matches, 26 TX and 64 RX bytes, 275
  callbacks and zero effects. The minimum for 1,488 slots plus six
  mixed-line resets is 103,015 microseconds rounded down in `hil_protocol.py`.
- `gxe00Observation` in `tests/test_console.cpp` exercises a final-byte
  request, invalid span, revoked authority, sibling and route mismatch,
  unsupported commands and failure during acquisition. The runner tests
  reject wrong inventory, profile, mask and mode, and detect altered
  replies and addresses. Checkout and extracted replay check help and
  refusal without traffic in both directions, including both IDs enabled.

### Family 23h observation

Rechecked the public [Maxim DS2433 preliminary 19-5581 10/10, pp. 2, 7, 20–21](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2433.pdf#page=7),
[ADI DS24B33 19-5759 Rev 6, pp. 2–4, 7–8, 13](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=13)
and [ADI migration note](https://www.analog.com/en/resources/design-notes/transitioning-from-the-ds2433-to-the-ds24b33-4kb-1wirereg-eeprom.html)
online against [41](prompt_41.md). F0h takes TA1 and TA2 on all three.
DS2433 preserves scratchpad data. DS24B33A reloads it. The startup
fields are 5 and 2,000 microseconds respectively. The DS2433 field
does not replace the owner's charging and presence checks. Neither
DS2433 programming nor switched DS24B33A assist is available.

- `tests/support/Family23Read.h` shares the producer's page pattern and
  `attachFamily23` between `Ds24b33Fixture.h` and `ConsoleFake.h`.
  Both optional fixtures use a DS2431 A2+ peer on simulated port 1
  with 6 microseconds of recovery and no copy circuit. DS2433 uses the
  producer's synthetic idle bound of 8 microamps. DS24B33A uses its
  published maximum.
  `CampaignFake::configure` rejects setup traffic in either fixture.
- `family23Observation` in `tests/test_console.cpp` uses the ordinary
  console job and the registry from [26](prompt_26.md). The 255–256
  request exposes 224–287 and returns 19h 09h after four acquisitions
  (56 TX, 128 RX). The final byte returns 11h after two acquisitions.
  Reconfiguration retains the owner record. A revoked grant, a sibling
  ID, an edit or a range past the last byte produces no wire traffic.
- `scripts/hil_plan.py` and `hil_io.Native.open` select `ds24b33a`
  or `ds2433`. Profile masks 11 and 3 intersect port mask 3. The 6 ms
  DS24B33A copy hold is metadata only. The runner compares each complete
  512-byte read to 32 acquisitions, 448 TX, 1,024 RX, 64 searches,
  4,096 triplets, 96 resets, 32 matches and 4,355 callbacks.
  `scripts/test_hil.py` challenges identity, inventory, route, timing,
  data and TA2 at 256. Checkout and packed replay check all three owner
  selections passively, then run each enabled optional observation.
  Original DS24B33 campaigns remain in the checkout suite.
- `tests/package_client/CMakeLists.txt` adds `packed_family23 --read-only`.
  `tests/test_family23.cpp` runs declarations, disabled requests, grant
  checks, paired and raw reads before returning ahead of staging.
  Its normal entry point retains the programming and fault tests.
  `scripts/test_distribution.py` counts three compilations of
  `tests/profile_mismatch.cpp` for IDs 6, 9 and 10. Each independent
  client inverts one option and requires refusal at both binds.

### Family 2Dh observation

Rechecked the control maps in [ADI DS28E07 Rev 7, April 2022, p. 8](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E07.pdf#page=8),
[DS2431 Rev 16, May 2021, p. 7](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=7)
and [GXCAS V7.3, p. 7](https://atta.szlcsc.com/upload/public/pdf/source/20260312/2CC4646DCC0C6C9D54242D62C8219CCC.pdf#page=7).
The distributor copy has 29 pages and matches the [registered SHA-256](../references/sources.json).
The [V7.4 download](https://www.gxcas.com/uploads/files/202509/GX2431_datasheet_V7.4_20250919171626.pdf)
again contains only printed pages 1 and 31. No V7.4 protocol claim.
The registry, timing and memory sources for these profiles match `ab221ee`.
Keep Q013, Q016, Q017 and Q021 open. No revision probe or programming.

- `tests/support/ConsoleFake.h` uses the existing `ReadImage` responder.
  The original DS2431 A2+, DS28E07 and GX2431D share a synthetic ROM
  with separate records 19, 101 and 102. Each optional fixture has one
  participant at 3.3 V, 0 to 70 °C with no copy circuit. The 2 µA GX
  bound is synthetic. `family2dObservation` in `tests/test_console.cpp`
  checks provenance after reconfiguration, boundary reads, sibling
  refusals, authority loss, changed capabilities and control failures.
- `tests/console_host.cpp` selects `ds28e07` or `gx2431` before startup.
  The existing `Console.cpp` catalogue uses ReadControls for both
  `protection` and `lock`. These reach `Driver::readControls` and
  `decodeControls` in `src/Memory.cpp`. Each query sends F0 80 00 twice
  with 28 TX, 16 RX, four searches, two matches and 275 callbacks.
  The DS28E07 fixture expects copy lock 1 and modes [4,2,2,3].
  GX expects 0 and [2,3,4,2] despite the frozen last user byte.
  An ordinary full read uses 32 acquisitions, 448 TX, 256 RX and
  4,355 callbacks. Offsets 31–32 return BA 85 and 45 7A respectively.
- `scripts/hil_plan.py` binds each native-only template to mask 7,
  operations 6 and the synthetic observation grant. `hil_protocol.py`
  limits response fields. `Runner.command` and `check_control_trace`
  check values, counts, timing and callbacks. `check_console_replay.py`
  checks help, wrong routes, sibling IDs and update refusals before I/O.
- `tests/package_client/CMakeLists.txt` links `packed_ds28e07` and
  `packed_gx2431` against the extracted library and support archive.
  The producer tests keep reads, controls and refusal paths. GX private
  session staging runs only in the checkout. The harness stays external.

### Family 43h observation

Rechecked [ADI DS28EC20 Rev 10, pp. 5-6, 9-10, 17 and 25](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28EC20.pdf#page=10)
online against [43](prompt_43.md). The last data byte is 09FFh. The
first A5h CRC includes both address bytes and the command. A continuation
omits them. The 0A00h register page includes user bytes, ten controls
and two different locks. No copy or new electrical claim. The registry,
EC driver and shared memory path match `ab221ee`.

- `tests/support/ConsoleFake.h` uses the producer's selected-slot
  `Ds28ec20Chip` from `tests/support/Ds28ec20Chip.h`. The two native
  `console_host` fixtures share a synthetic ROM at 3.3 V and 0 to 70 degrees C
  with separate records 103 and 104. No copy circuit. `CampaignFake`
  checks the opcode against the address and records both address bytes.
- In `examples/common/Console.cpp`, `initializeJob` and CRC dispatch
  parse a chip offset independently of the 512-byte job limit.
  `planMemory` and `stepJob` retain the ordinary partition, collateral
  grants and per-unit dispatch. `JobResult::countRead` in `Job.h`
  keeps page CRC coverage separate from raw and paired bytes in
  `Protocol.cpp`. Help and dispatch use `availableOn`. A full selftest
  exceeds the limit. The A5h path cannot supply paired stress.
- Both control queries require 32 bytes. `Driver::readBlockControls`
  in `src/Ds28ec20.cpp` uses two F0 00 0A frames. ID 11 expects
  block lock only, ID 12 register lock only. Each query has 28 TX,
  64 RX, four searches, two matches and 275 callbacks. See
  `family43Observation` and `controlFailures` in `tests/test_console.cpp`.
  The tests cover short ordinary and control grants, revoked access,
  crossing 2047-2048 (31 51 or 02 62 hex), second-page CRC failure,
  the final byte, a failed closing search, disagreement and failed unlock.
- `scripts/hil_plan.py` selects `ds28ec20` and `ds28ec20a` with
  profile mask 15, port mask 7 and operations 6. `Runner.read` in
  `scripts/hil_campaign.py` covers the image in five bounded calls.
  `read_counts` and `check_trace` in `scripts/hil_protocol.py` require
  one fresh A5h per page. Each 512-byte window has 16 acquisitions,
  224 TX, 544 RX, 32 searches, 2,048 triplets, 48 resets, 16 matches
  and 2,195 callbacks. Each window has its own benchmark CRC32.
  `scripts/check_console_replay.py` rejects the other variant, TMF0020,
  wrong routes, updates, selftest and stress without callbacks.
- `tests/package_client/CMakeLists.txt` links `packed_ds28ec20`
  against the extracted library and support. `tests/test_ds28ec20.cpp`
  keeps the producer's read, admission and disabled cases. The private
  session and programming tests run only in the checkout. The external
  harness checks both independent inversions and the single shared source.

### Package checks

2027-01-01. The following package results were obtained on `8ea0c7d`
plus the harness changes that became `8629b6e`.

- `scripts/test_distribution.py` shares `build_console` between
  `verify_console` and `verify_profile_matrix`. The latter checks
  compiler inputs, the single archive in the link maps, one linked symbol
  per optional source and absence of the pulse simulator symbols.
  `verify_profile_selection` checks `version` and `profile` through
  `hil_protocol.negotiate`, then tests all four bits per ID. The
  compiled console must refuse every optional ID substituted for the
  selected DS2431, including its 2Dh siblings, with zero callbacks.
  Help here covers the selected original only.
- Moved the literal expectations from `scripts/test_hil.py` to
  `scripts/check_console_replay.py` as `OPTIONAL_PROFILES`. Both use
  the same protocol 1 fixtures, independent of production. The checkout
  replay now checks capacity, unit and operation masks too.
- `tests/package_client/CMakeLists.txt` links the isolated
  `tests/test_ds2430a.cpp` harness with the matching extracted fake.
  `packed_capture --read-only` uses `tests/profile_mismatch.cpp` to
  invert only ID 10 at both binds. With ID 10 off, including GXE00 alone,
  `selection` requires refusal before traffic. With it on, `reads`,
  `registerReads` and `captures` exercise the public driver. The
  responder checks every read fixture opcode. A successful two-region
  capture uses 66 C3 C3 F0 F0 66, 78 TX and 82 RX bytes under one lease.
  Incomplete reads, changing status, replaced sources and a mixed ROM
  cannot publish a capture. The default test retains mutation coverage.

### First checkpoint results

Windows, Python 3.12.10, CMake 4.0.1, MinGW GCC 15.1.0, Ninja 1.12.1,
PlatformIO Core 6.1.19. See [distribution](../distribution.md#verify-fixtures-and-source-selection).
The archives identify the base. The external harness includes this diff.

- PASS. `python scripts/check_package.py P --candidate 8ea0c7da93061945208df6c2847430673950e6bd` with CLI
  validation, 126 consumer and 13 support members. The isolated Release
  client and ROM example passed. `verify_console` passed baseline native
  replay and the swapped revision refusal using `ab221ee`.
- PASS. `python scripts/test_distribution.py OUT --profile-matrix P`.
  Release, MinGW Makefiles. Default, 18 single additions, combined and
  18 single omissions passed 114 CTest cases in 38 builds. A dirty copy
  with `Ds2430a.cpp` renamed to an unlisted source failed configuration.
  The package refused DS28E05 both without its required speed and with
  the checkout-only test flags. Substituting DS2430A expectations for
  the GXE00 binary failed both the symbol and handshake checks.
- PASS. Checkout Release with all 19 profile options, overdrive, tests
  and examples ON, using the strict flags in the native CI job. Built
  `console_host` and the focused targets with Ninja. CTest passed
  `profiles`, `runner_fuzz`, `overdrive`, `ds28e05`, `ds2430a`,
  `family23`, `ds28e07`, `ds28ec20`, `ds28e04`, `tmf`, `eprom`,
  `eprom_program`, `authenticated_memory`, `gx2431`, `gxcas` and
  `runner` (129/129). `python scripts/check_console_replay.py EXE`
  passed with one `--profile` per ID in order
  6, 8, 9, 10, 11, 12, 13, 14, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 28.
- PASS. `python scripts/check_repository.py`, `python scripts/check_promptset.py --next`,
  `git diff --check` and `git diff --cached --check`. The queue still selects 64.
- NOT RUN. Remote native, native-debug, sanitizer, runner, package,
  package-windows, doxygen and SDK jobs under OWE-D052. No target build,
  physical qualification, independent interoperability or publication.

### Second checkpoint results

2027-01-02, same Windows tools. Checked `8629b6e` plus this diff.

- PASS. Ninja Release with tests and examples enabled, using
  `-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -fno-exceptions -fno-rtti`.
  Enabled DS2430A alone, GXE00 alone and all 19 options with overdrive.
  In each, CTest passed `profile_layout`, `console`, `console_fuzz`,
  `runner_fuzz`, `ds2430a`, `gxcas` and `runner` (131/131). Console replay and
  `verify_profile_selection` passed against each checkout executable.
  ID 10 CLI template, dry run, native and replay passed with 293 bytes
  observed and no live result.
- PASS. `python scripts/check_repository.py`, `git diff --check` and
  `python scripts/check_promptset.py --next`. Stage 64 remains eligible.
- PASS. PlatformIO 6.1.19 CLI working-copy pack via
  `python scripts/check_package.py P`, 126 consumer and 13 support
  members. Extracted Release `packed_client` with expected selection
  `standard:1,2,3,4,10` and ROM example passed. Identity is `unverified`.
  Matching support, two-region client and full matrix require a new
  committed candidate. The earlier archive predates this console.
- PASS. `scripts/check_doxygen.py` with Doxygen 1.13.2 on an isolated
  copy of the consumer inventory, Doxyfile and scripts. 19 headers,
  1070 declarations and negative fixtures passed.
- NOT RUN. Hosted checks under OWE-D052, target builds, physical
  campaigns, independent interoperability and publication.

### Third checkpoint results

2027-01-02, same Windows tools. Checked `e05c65d` and the working diff.
The supplied 63-test native wrapper receipt is for `8629b6e` only.

- PASS. PlatformIO 6.1.19 CLI validation via
  `python scripts/check_package.py P --candidate e05c65dc9b835405a627dc07916fc831d755b84f`.
  Consumer (126 members) and support (13) identify the same revision.
  Repeated `python scripts/test_distribution.py OUT --profile-matrix P`
  with the original harness and with the new external fixtures. Each
  run covered the first checkpoint's 38 selections and 114 CTest cases
  including `packed_capture --read-only`. The final harness passed
  both family 14h replays where selected, opposite ID and speed
  refusals, linked symbol checks and separate missing-source rejections
  for `Ds2430a.cpp` and `Gxe00.cpp`.
- PASS. Working-copy pack after the guide edits, same member counts,
  identity `unverified`. Ninja Release direct `packed_client` with
  `standard:1,2,3,4,25` and `rom_crc_example` passed. The candidate
  above predates the guide edits.
- PASS. Same three strict Ninja Release selections and flags as the
  second checkpoint. Each passed `console`, `console_fuzz`, `ds2430a`,
  `gxcas`, `runner_fuzz`, `runner` (133/133) and checkout replay. Rebuilt
  and reran the console cases and replay after review. The ID 25
  `hil.py` template, dry run, native and replay passed with 292 bytes
  observed and no live result. The first ID 10 runner attempt read the
  report index during its revision update. After aligning the report and
  index, both single-option suites passed with those files held steady.
- PASS. Matched 60 operation rows across the 12 alternative reports to
  the input revisions and checked all five single-producer bindings.
  Rechecked the local comparison commits and the three TEDS inputs above.
  Repository, whitespace and prompt eligibility checks passed.
- NOT RUN. Hosted checks under OWE-D052. No target build, physical
  qualification, independent interoperability, acceptance or publication.

### Fourth checkpoint results

2027-01-02. Inspected `fb00948` plus this diff on the same Windows tools.
The supplied 63-test wrapper receipt covers `e05c65d` only.

- PASS. PlatformIO 6.1.19 via
  `python scripts/check_package.py P --candidate fb009489aaf447f872d09e10d606a35a77eb496d`
  with 126 consumer and 13 support members. Against that pair,
  `python scripts/test_distribution.py OUT --profile-matrix P` with
  the final external harness passed 38 standard selections, 152 CTest
  executions including both read-only clients, linked symbol and speed
  checks and four separate missing-source refusals. Inspected all 114
  mismatch compilations for the exact flag changes. The additional
  ID 6 plus 9 combination passed all four packed tests and replay.
- PASS. After editing the guides, a working-copy pack with the same
  member counts, identity `unverified`, passed the Ninja Release direct
  client with `standard:1,2,3,4,6,9` and the ROM example.
- PASS. Strict Ninja Release with tests, examples and the second
  checkpoint flags. DS2433 alone, DS24B33A alone, both together and
  all 19 with overdrive passed `console`, `console_fuzz`, `family23`,
  the four `ds24b33_*` cases, `ds2433_synthetic` where enabled and
  checkout replay. The documented `--profile 6 --profile 9` passed.
  CLI template, dry run, native and replay passed separately for each
  addition with 3,236 bytes observed and no live result.
- PASS. The two single-option builds and all-options build passed
  `runner` (135/135 each) and `runner_fuzz` with the initial fixture.
  After correcting provenance, rebuilt all three and reran the C++
  cases above, both new Python cases, replay and the CLI checks.
  The all-options rebuild also passed the full runner and runner fuzz.
- PASS. Rechecked the local comparison pins and TEDS files above.
  The 60 producer rows match their inputs. Each of seven delivered
  operation keys has one matching producer and revision. Repository,
  whitespace and prompt eligibility checks passed.
- NOT RUN. Hosted checks under OWE-D052. No ESP-IDF or Arduino target
  build, hardware, independent interoperability, acceptance or publication.

### Fifth checkpoint results

2027-01-02. Windows tools and strict flags as above. Checked `b5eb10b`
plus the working diff. The supplied 63-test wrapper receipt covers
`fb00948` only.

- PASS. `python scripts/check_package.py P --candidate b5eb10b3ab5afb05516d0f1e047504ce833feda5`
  with PlatformIO 6.1.19, 126 consumer and 13 support members.
  `python scripts/test_distribution.py OUT --profile-matrix P` with
  the external harness passed 38 standard selections, 228 CTest runs
  including `packed_capture --read-only`, archive and linked symbol
  checks, speed refusals and six missing-source refusals. Checked all
  190 one-option inversions against `compile_commands.json`.
  The extra ID 8 plus 24 selection passed six packed tests and replay.
  Repeated `verify_profile_selection` on all 39 builds after the fixes.
- PASS. Working pack after shipped guide edits, identity `unverified`,
  same member counts. Ninja Release client `standard:1,2,3,4,8,24`
  and `rom_crc_example` passed.
- PASS. Strict Ninja Release with tests and examples for DS28E07
  alone, GX2431 alone, both and all 19 with overdrive. Rebuilt and
  reran `console`, `console_fuzz`, `ds28e07`, `gx2431` and checkout replay
  on each. CLI template, dry run, native and replay passed for each
  single option with 828 logical bytes and no live result.
- PASS. Before the failure evidence fixes both singles and all options
  passed `runner` (137/137 each) and `runner_fuzz`. After fixes the
  all-option runner passed 138/138, runner fuzz and four focused
  campaign tests including DS2430A and corrupted control replies.
- PASS. Local comparison pins and TEDS files above, 60 producer
  rows and 11 exact consumer bindings, repository checks, whitespace
  and prompt eligibility.
- NOT RUN. Hosted checks under OWE-D052. No ESP-IDF or Arduino target
  build, hardware, independent interoperability, acceptance or publication.

### Sixth checkpoint results

2027-01-02. Inspected `50c2f26` plus the working diff on Windows with
Python 3.12.10, CMake 4.0.1, Ninja 1.12.1 and MinGW GCC 15.1.0.
The supplied 63-test wrapper receipt names `b5eb10b` plus its diff.

- PASS. PlatformIO 6.1.19 via
  `python scripts/check_package.py P --candidate 50c2f266ba5c792fe7455833b2a2fd2f4e14bad6`.
  Consumer 126 members, support 13. The first `--profile-matrix` run
  overlapped edits to the runner and failed a replay outcome check.
  The log did not identify the changed field. Rechecked both extracted
  payloads with `check_extracted_candidate` against a frozen Git archive
  of the base. Its `test_distribution.verify_profile_matrix` with
  `full=True` passed all 38 standard selections, 228 CTest executions,
  six missing-source refusals, linked symbols, speed checks and replay.
  Checked 190 one-option inversions against `compile_commands.json`.
- PASS. With the new external client CMake file and harness on a copy
  of those archives, `build_console` and `verify_profile_symbols` passed
  default, DS28EC20, DS28EC20A, both and all 18 packaged options.
  Seven tests per case including `packed_capture --read-only`, 35
  one-option inversions and separate missing-source refusals for IDs
  11 and 12. The extracted console at this revision predates the new
  command handling. Its family 43h replay requires the next commit.
- PASS. Working-copy pack after the console and shipped guide edits,
  same membership, identity `unverified`. Direct Release client with
  `standard:1,2,3,4,11,12` and `rom_crc_example` passed.
  `scripts/check_doxygen.py` on an isolated copy with Doxygen 1.13.2
  passed 19 headers, 1,070 declarations, links and negative fixtures.
- PASS. Strict Release with tests, examples and the second checkpoint
  flags. Each EC option alone, both and all 19 with overdrive passed
  the registered `console`, `console_fuzz`, `ds28ec20`, `population` and
  `provenance` tests and checkout replay. Rebuilt and repeated after
  review. The two single-option CLI templates passed dry run, native
  and replay with 10,340 logical bytes each and no live result.
- PASS. Both singles and all options passed `runner` (140/140 each)
  and `runner_fuzz` before the review repairs. After repairs the pair
  passed `test_family43_plans`, `test_family43_observations` and
  `test_failed_controls`. The all-option build repeated the runner
  and fuzz checks.
- PASS. Local comparison commit objects and TEDS files above, 60 producer
  rows and 15 exact bindings, repository, whitespace and prompt eligibility.
- NOT RUN. Hosted checks under OWE-D052. No ESP-IDF or Arduino target
  build, hardware, independent interoperability, acceptance or publication.

### Seventh checkpoint results

2027-01-02. Verified `3f9f06a` on Windows with the sixth checkpoint tools.
The supplied 63-test wrapper receipt names `50c2f26` plus its diff.

- PASS. `python scripts/check_package.py P --candidate 3f9f06ada9d6d0f0f5b96540407aecf756e1c45e`
  with PlatformIO 6.1.19 produced 126 consumer and 13 support members.
  `python scripts/test_distribution.py OUT --profile-matrix P` passed
  38 standard selections, 266 CTest executions including the two-region
  `packed_capture --read-only`, five speed refusals and eight missing-source
  refusals. Both EC options separately required `Ds28ec20.cpp`.
- PASS. Each EC variant ran observations and replay in 19 selections,
  including 17 with both enabled. The extracted console rejected sibling
  substitutions including TMF0020. Also ran `build_console`,
  `verify_profile_symbols` and `verify_profile_selection` separately for
  `standard:1,2,3,4,11,12`. All seven tests and replay passed.
- PASS. Compared each `profile_mismatch.cpp` command with the library
  configuration exposed to `main.cpp` in `compile_commands.json`. All
  266 matrix objects and seven extra pair objects inverted only their
  named option.
- NOT RUN. Hosted checks under OWE-D052, target builds, hardware,
  independent interoperability, acceptance and publication.

## Review

First checkpoint. Reread prompt 64 and checked the package and test diff. Passive
negotiation checks compiled masks only. `hil_plan.validate_plan` and
the fake owner still target the two originals. No firmware route,
authority, production command or earlier acceptance changed here.
The prompt checker initially read TEDS file numbers as project stage
references. Naming the exact external files resolved that error.

Second checkpoint. Reread the prompt and reviewed the integrated diff.
Two independent read-only reviews covered the changes
from `8ea0c7d` through `8629b6e` plus the working changes.
The console reviewer identified lost acquisition counts on failed lock
queries. A received byte alone cannot establish target participation.
The counter above and injected closing-search, FEh and cleanup failures
now distinguish zero, one and two acquisitions with no published value.
A fresh read-only review checked the corrected call path and regressions.
The runner reviewer requested the negative bit 11 check on the ordinary
port. Added it and documented the mask and nullable field. The all-option
checkout exposed a speed-blind expectation for ID 14 in the package test.
The test now requires matching port speed and rejects that combination.
An initial console regression needed fresh initialization after invalid
status. It now checks the invalidated driver before reinitializing.
An initial GXE00 runner run detected stale tool identity during line
ending normalization. All three reruns passed with the same runner
digest before and after the series (`ce9e58d634de`).
Phase c review and committed acceptance remain open.

Third checkpoint. Reread prompt 64. Two fresh parallel read-only reviews
inspected the stage from `8ea0c7d` through `e05c65d` plus the working diff.
The C++ review found incomplete failure assertions. An instrumented
replay confirmed that a conflicting pair reports 26 TX, 64 RX and two
acquisitions, while replacement before the closing check reports 12 TX,
32 RX and zero acquisitions. Tests now require those counts, zero valid
bytes and null data and CRC in both cases. The Python review found that
passive refusals could carry unexpected fields unnoticed. Reproduced
with a fabricated lock value. Replay now requires the exact target and
an empty refusal result, and rejected the injected field. Added a dirty
GXE00 package check alongside DS2430A. No production change was needed.

Fourth checkpoint. Reread prompt 64 and reviewed the diff. Two fresh
parallel read-only reviewers covered C++ and Python from `8ea0c7d`
through `fb00948` and the working changes. The C++ reviewer found
the same owner record on two ports for different parts sharing one ROM.
A new assertion failed for both additions. Assigned separate synthetic
records 19, 99 and 100 to original DS24B33, DS2433 and DS24B33A.
The assertion and reconfiguration check passed. The Python reviewer
distinguished passive original checks from full optional campaigns.
A fresh read-only review of the revised records, extracted client and
compile inventories found no remaining issue in that scope.

Fifth checkpoint. Two parallel independent reviews covered the integrated
diff from `8ea0c7d` through `b5eb10b` plus these edits. The C++ and
package review found no defect. I checked the failed cleanup transcript
against `ControlRead`. A failed closing search credits zero acquisitions.
Conflicting reads credit two and zero bytes. After corroboration an
unlock error retains eight bytes of progress and no decoded fields.

The runner reviewer found that changing only a successful lock status
to Transport yielded a conclusive failure. Reproduced on both parts.
`check_failed_control` now distinguishes supported failure evidence
from inconclusive or partial traces for IDs 8, 24 and 10. A fresh review
caught a missing quarantine event and deadline precedence. Instrumented
compiled tests measured 276 callbacks after failed unlock on all three
parts and 275 on comparison failure. Added assertions, matched the exact
`BackendFull` detail and checked clock consistency before deadline failure.
`test_failed_controls` challenges decoded fields, timing, counts, cleanup
and trace substitutions. A final independent review of the repairs
reported 30 passing in-memory cases and no further findings.

Sixth checkpoint. Reread the prompt. Two independent parallel reviews
covered the stage from `8ea0c7d` through `50c2f26` plus the working diff.

- The console reviewer found that one A5h frame completed `stress`
  without the required comparison. Reproduced 14 TX, 34 RX and one
  acquisition. Help and dispatch now refuse it for page CRC reads.
  The EC plans disable stress and reject attempts to enable it.
  Added short-grant tests covering 31 of 32 control bytes and 63 of
  64 ordinary bytes. Neither grant permits a callback.
- The runner reviewer found that a stale master, connection, configuration
  or epoch allowed discovery. Reproduced 69 callbacks per case.
  `validate_plan` now checks every synthetic target field up front.
  Shortening one simulated step by 7,000 microseconds also passed.
  `Runner.check_timing` now requires equal full-page step times and
  reconciles their sum with the polls and four microseconds for the
  synthetic lease. This rule applies only to native page CRC jobs.
- A fresh independent review confirmed rejection of all four stale
  values on all eight optional fixtures, both short grants, a one
  microsecond discrepancy and zero-traffic refusals on both EC variants.
  The original DS24B33 retained paired stress. No further finding.

Seventh checkpoint. Two parallel read-only reviews covered the integrated
changes from `8ea0c7d` through `3f9f06a`. The provenance review confirmed
the producer links. Only four consumer revisions changed. The package
review found that `unavailable` in `tests/test_ds28ec20.cpp` uses absent
IDs, so its driver rejection alone cannot isolate a selection mismatch.

Rechecked both enabled IDs with a temporary copy of the pair harness.
In `Fixture` before the normal driver bind, passed its valid configuration
to `rejectsOppositeDS28EC20` and `rejectsOppositeDS28EC20A` using the
pair build's mismatch objects and extracted libraries. Both inversions
rejected bus and driver binds. The matching driver bind succeeded.
The trace stayed empty throughout for both IDs. This extra probe is
outside the registered suite.

## Next action

Continue 64 b. Check the TMF0020 sibling and the other TI FRAM profiles
against [48](prompt_48.md).
Preserve each status layout and check the last partial window.
DS24B33A programming still needs its own consumer checks. Keep OTP, changes to locks, secrets and EPROM pulses
outside the console.
Compare literal traces per operation, finish
native selection coverage and bind each delivered row to its producer.
ESP-IDF and Arduino both lack new route evidence. Follow the two-pass
reopening procedure for 31 or 32 and affected reviews when adding routes.
Keep switched assists subject to Q023 and fast routing with 65.

## Evidence record

~~~json
{
  "alternative": 40,
  "inputs": {
    "26": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f",
    "29": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "30": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "33": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "40": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "41": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "42": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "43": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "46": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "47": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "48": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "49": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "50": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "51": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "52": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "53": "ab221eea5a40080a7cb396c786ad1683eeaff411"
  },
  "reopened": null,
  "evidence": [
    {
      "reference": "8ea0c7d consumer and support archives, direct client and original console identity controls",
      "result": "PASS"
    },
    {
      "reference": "38 standard package selections with DS2430A capture and refusal tests",
      "result": "PASS"
    },
    {
      "reference": "Strict all-profile checkout, 16 focused CTest cases and console replay",
      "result": "PASS"
    },
    {
      "reference": "DS2430A host observation and lock status on 8629b6e plus diff, CLI replay, layout and Doxygen",
      "result": "PASS"
    },
    {
      "reference": "e05c65d extracted package, two-region client and 38 selections with both family 14h owners",
      "result": "PASS"
    },
    {
      "reference": "GXE00 native read, refusal and replay on e05c65d plus diff, three strict checkout selections",
      "result": "PASS"
    },
    {
      "reference": "fb00948 plus diff, DS2433 and DS24B33A read observations, replay and provenance controls",
      "result": "PASS"
    },
    {
      "reference": "fb00948 archives, 38 selections with both read clients and 114 single-option inversions",
      "result": "PASS"
    },
    {
      "reference": "b5eb10b extracted archives, 38 standard selections and 190 one-option inversions",
      "result": "PASS"
    },
    {
      "reference": "b5eb10b plus diff, DS28E07 and GX2431D reads and controls, failure evidence and replay",
      "result": "PASS"
    },
    {
      "reference": "50c2f26 archives, 38 selections and five extracted builds with the new EC client",
      "result": "PASS"
    },
    {
      "reference": "50c2f26 plus diff, DS28EC20 and DS28EC20A bounded reads and paired control inspection",
      "result": "PASS"
    },
    {
      "reference": "3f9f06a verified package, 38 selections plus EC pair, compiled observations and replay",
      "result": "PASS"
    }
  ],
  "scope": {
    "64:ds2430a.rev326/read": "e05c65dc9b835405a627dc07916fc831d755b84f",
    "64:ds2430a.rev326/lock-status": "e05c65dc9b835405a627dc07916fc831d755b84f",
    "64:ds2430a.rev326/application-read": "e05c65dc9b835405a627dc07916fc831d755b84f",
    "64:ds2430a.rev326/capture": "e05c65dc9b835405a627dc07916fc831d755b84f",
    "64:gxe00.v20/read": "fb009489aaf447f872d09e10d606a35a77eb496d",
    "64:ds2433.1010/read": "b5eb10b3ab5afb05516d0f1e047504ce833feda5",
    "64:ds24b33a.rev6/read": "b5eb10b3ab5afb05516d0f1e047504ce833feda5",
    "64:ds28e07.rev7/read": "50c2f266ba5c792fe7455833b2a2fd2f4e14bad6",
    "64:ds28e07.rev7/controls": "50c2f266ba5c792fe7455833b2a2fd2f4e14bad6",
    "64:gx2431d.v73/read": "50c2f266ba5c792fe7455833b2a2fd2f4e14bad6",
    "64:gx2431d.v73/controls": "50c2f266ba5c792fe7455833b2a2fd2f4e14bad6",
    "64:ds28ec20.rev10/read": "3f9f06ada9d6d0f0f5b96540407aecf756e1c45e",
    "64:ds28ec20.rev10/controls": "3f9f06ada9d6d0f0f5b96540407aecf756e1c45e",
    "64:ds28ec20a.rev10/read": "3f9f06ada9d6d0f0f5b96540407aecf756e1c45e",
    "64:ds28ec20a.rev10/controls": "3f9f06ada9d6d0f0f5b96540407aecf756e1c45e"
  },
  "uses": {
    "64:ds2430a.rev326/read": {
      "40:ds2430a.rev326/read": "ab221eea5a40080a7cb396c786ad1683eeaff411"
    },
    "64:ds2430a.rev326/lock-status": {
      "40:ds2430a.rev326/lock-status": "ab221eea5a40080a7cb396c786ad1683eeaff411"
    },
    "64:ds2430a.rev326/application-read": {
      "40:ds2430a.rev326/application-read": "ab221eea5a40080a7cb396c786ad1683eeaff411"
    },
    "64:ds2430a.rev326/capture": {
      "40:ds2430a.rev326/capture": "ab221eea5a40080a7cb396c786ad1683eeaff411"
    },
    "64:gxe00.v20/read": {
      "53:gxe00.v20/read": "ab221eea5a40080a7cb396c786ad1683eeaff411"
    },
    "64:ds2433.1010/read": {
      "41:ds2433.1010/read": "ab221eea5a40080a7cb396c786ad1683eeaff411"
    },
    "64:ds24b33a.rev6/read": {
      "41:ds24b33a.rev6/read": "ab221eea5a40080a7cb396c786ad1683eeaff411"
    },
    "64:ds28e07.rev7/read": {
      "42:ds28e07.rev7/read": "ab221eea5a40080a7cb396c786ad1683eeaff411"
    },
    "64:ds28e07.rev7/controls": {
      "42:ds28e07.rev7/controls": "ab221eea5a40080a7cb396c786ad1683eeaff411"
    },
    "64:gx2431d.v73/read": {
      "52:gx2431d.v73/read": "ab221eea5a40080a7cb396c786ad1683eeaff411"
    },
    "64:gx2431d.v73/controls": {
      "52:gx2431d.v73/controls": "ab221eea5a40080a7cb396c786ad1683eeaff411"
    },
    "64:ds28ec20.rev10/read": {
      "43:ds28ec20.rev10/read": "ab221eea5a40080a7cb396c786ad1683eeaff411"
    },
    "64:ds28ec20.rev10/controls": {
      "43:ds28ec20.rev10/controls": "ab221eea5a40080a7cb396c786ad1683eeaff411"
    },
    "64:ds28ec20a.rev10/read": {
      "43:ds28ec20a.rev10/read": "ab221eea5a40080a7cb396c786ad1683eeaff411"
    },
    "64:ds28ec20a.rev10/controls": {
      "43:ds28ec20a.rev10/controls": "ab221eea5a40080a7cb396c786ad1683eeaff411"
    }
  },
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
