# Prompt 64 — Integrate each selected optional profile into consumers

| Field | Value |
| --- | --- |
| Stage | 64 |
| Status | PARTIAL |
| Revision | e05c65dc9b835405a627dc07916fc831d755b84f |
| Outputs | `profile-integration` |
| Checks | PASS |

## Evidence

2027-01-02. The revision above delivered the DS2430A host changes and
identifies the inspected package. Its read and lock-status rows cover
standard speed on native fake port 1. Application-read and capture cover
the extracted read-only client only. The new GXE00 read row uses the
inspected base provisionally pending the runner commit. It also covers
native fake port 1 only.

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
across the registry and exercises the two family 14h fixtures below.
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
  `check_console_replay.check_family14` exercises both the checkout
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

## Next action

Continue 64 b. Update the provisional GXE00 row to the implementing
commit and repack it. Next compare family 23h reads on DS2433,
DS24B33A and the original DS24B33 with exact owner records. Keep OTP,
changes to locks, secrets and EPROM pulses outside the console.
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
    }
  ],
  "scope": {
    "64:ds2430a.rev326/read": "e05c65dc9b835405a627dc07916fc831d755b84f",
    "64:ds2430a.rev326/lock-status": "e05c65dc9b835405a627dc07916fc831d755b84f",
    "64:ds2430a.rev326/application-read": "e05c65dc9b835405a627dc07916fc831d755b84f",
    "64:ds2430a.rev326/capture": "e05c65dc9b835405a627dc07916fc831d755b84f",
    "64:gxe00.v20/read": "e05c65dc9b835405a627dc07916fc831d755b84f"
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
    }
  },
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
