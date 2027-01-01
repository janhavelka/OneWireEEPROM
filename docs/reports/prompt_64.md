# Prompt 64 — Integrate each selected optional profile into consumers

| Field | Value |
| --- | --- |
| Stage | 64 |
| Status | PARTIAL |
| Revision | 8ea0c7da93061945208df6c2847430673950e6bd |
| Outputs | `profile-integration` |
| Checks | PASS |

## Evidence

2027-01-01. Package selection checkpoint on the inspected base above
plus the test and documentation diff below. The shipped files and
separate test support match HEAD. No completed integration row yet.

### Inputs

- [26](prompt_26.md) at `b4bd0e9` supplied static selection. The current
  `src/Profile.cpp` registry shares `compiledPart` and `resolveProfile`
  with `supportsOperation` in `src/Memory.cpp`. Both binds compare
  `clientSelection`. The external caller is `tests/package_client/main.cpp`.
- [29](prompt_29.md), [30](prompt_30.md) and [33](prompt_33.md) at
  `2c77ef9` supplied `prepare_client`, the shared console and the runner.
  Later additions extended the inventories and fixtures. Compared the
  [joined acceptance](prompt_40.md#acceptance) recorded in `f3e8916`
  with HEAD. No change since `ab221ee` to core, options, examples,
  profile tests or package inputs before this diff.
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
They are producer inputs. Only the protocol 1 capability bits are compared
by the package matrix. ID 14 requires the [45](prompt_45.md) simulator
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

### Package checks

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

### Local results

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

## Review

Reread prompt 64 and checked the package and test diff. Passive
negotiation checks compiled masks only. `hil_plan.validate_plan` and
the fake owner still target the two originals. No firmware route,
authority, production command or earlier acceptance changed here.
The prompt checker initially read TEDS file numbers as project stage
references. Naming the exact external files resolved that error.
Phase c review and committed acceptance remain open.

## Next action

Continue 64 b with exact optional targets in the host owner, catalogue
eligibility, dispatch and runner replay. Start with DS2430A reads and
read-only lock status. Keep OTP, changes to locks, secrets and EPROM
pulses outside the console. Compare literal traces per operation, finish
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
      "reference": "Verified HEAD consumer and support archives, direct client and original console identity controls",
      "result": "PASS"
    },
    {
      "reference": "38 standard package selections with DS2430A capture and refusal tests",
      "result": "PASS"
    },
    {
      "reference": "Strict all-profile checkout, 16 focused CTest cases and console replay",
      "result": "PASS"
    }
  ],
  "scope": {},
  "uses": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
