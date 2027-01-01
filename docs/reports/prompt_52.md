# Prompt 52 — Implement a revision-specific GXCAS GX2431 profile

| Field | Value |
| --- | --- |
| Stage | 52 |
| Status | COMPLETE |
| Revision | ab221eea5a40080a7cb396c786ad1683eeaff411 |
| Outputs | `gx2431d` |
| Checks | PASS |

## Evidence

2027-01-01. The revision and scope hashes identify the inspected base
plus the uncommitted stage diff. [26](prompt_26.md) supplies `audit-core`
at b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f, an ancestor of this checkout.
No alternative selected. Compared the registry and row path with the
current optional profiles. OWE-R014 follows the
[24Cxx inventory](../peer-api.md) at 104dd7e3cd680a298f1118130307446060bab8ff
for borrowed context and synchronous range operations. No code imported.

### Source audit

Checked the [comparison](../gx2431-compatibility.md) against the indexed
29-page [GXCAS V7.3](https://atta.szlcsc.com/upload/public/pdf/source/20260312/2CC4646DCC0C6C9D54242D62C8219CCC.pdf)
[source:GX2431-V73] and the public
[V7.4 extract](https://www.gxcas.com/uploads/files/202509/GX2431_datasheet_V7.4_20250919171626.pdf)
[source:GX2431-V74], printed pp. 1 and 31. See the [register](../references/sources.json).
No PDF redistributed or local checksum reverified.

- Q011. The GX2431D-T&R DFN-6 is 4 × 4 mm, pitch 0.95 mm,
  GND 1, DQ 2, NC 3–6. DS2431Q uses a different footprint and ground
  pin. The extract cannot settle electrical or command revisions, T or
  DVS interchangeability, or lot applicability. Require the exact order,
  package, revision and lot in the owner's provenance. The ROM has no
  documented field for them. An ambiguous 2Dh device stays inventory-only.
- V7.3 pp. 5, 7–10, 12–13, 19–20. F0h takes TA1 then TA2, LSB first,
  with no data CRC. Four 32-byte pages end at 007Fh. The eight-byte
  control row starts at 0080h. Page modes 55h and AAh mean protected
  and EPROM emulation respectively. Either locks copies at 0084h.
  Immutable 0085h selects user bytes (55h) or manufacturer ID (AAh)
  at 0086h–0087h. Keep unknown selectors unknown. Exclude 0088h–008Fh
  despite the streaming example.
- Q016. Pages 7 and 13 conflict on protected copy, refresh and AA.
  Q017. The 0.5 mA and 9 ms prose on pp. 5–6, 2.8 V programming floor
  on p. 13, 0.8 mA maximum at 5 V on p. 21 and 8 typical / 10 maximum
  ms on p. 22 give neither a guaranteed 3.3 V current nor a tWR origin.
  Require a GXCAS correction, timing diagram and guaranteed load and hold
  for the supplied revision. No ADI offset, timed programming, refresh,
  control mutation, provisioning or overdrive traffic.

### Delivered gx2431d

- OWE-D037. Default-off `ONEWIRE_EEPROM_PROFILE_GX2431`, ID 24 and bit 16
  in `include/OneWireEEPROM/Profile.h`, registry in `src/Profile.cpp`.
  [Selection](../distribution.md) and [usage](../optional-profiles.md#optional-gx2431)
  require `clientSelection` at both binds. The existing row and line
  fields are available independently of part selection.
- `src/Gx2431.h` supplies `gx2431` and `src/Gx2431.cpp` supplies
  `fitsGx2431`. V7.3 pp. 16–18 and 21–23 constrain worst-case timing
  including sample before 15 µs and the slot ceiling. Reuse
  `LineEnvelope::valid`, `fitsPopulation`, `linePower` and `admitsTarget`.
  Require a 4 mA sink check at 400 mV and an owner idle bound since
  IDDS is specified at 70 °C with rail conditions. Keep the 2 ms policy
  and explicit startup review. No claimed GXCAS startup guarantee.
- OWE-D031, D034. `Driver::read` uses `readRange` and
  `Session::readEvidence` in `src/Memory.cpp` for two independent F0h
  reads per aligned eight-byte row with whole-row authority. The matching
  control layout selects `decodeControls` via `Driver::readControls`.
  No second driver. The exact record has no copy requirement or origin.
- `tests/test_gx2431.cpp` exercises both selections and
  `rejectsOppositeGX2431`. `reads`, `registers`, `timing`, `refusals`
  and `overdriveRecovery` check neighbors, conflicting evidence, masks,
  voltage, timing intersections and silence. The last is calculation only.
  `syntheticStaging` uses the fake `selectedSlot` hook, `mergeUnit`,
  `Session::stageUnit` and `takeStagedRow`. For the 23h edit the independent
  reflected A001 vectors (initial zero, inverted low byte first) give
  F6 41 over 0F 20 00 and eight bytes, D1 16 over AA 20 00 07 and
  the returned bytes. Check the three single-use fields for 55 20 00 07
  without sending Copy. Reject corrupt CRCs, PF, AA and wrong TA.
  `tests/test_population.cpp` and `tests/test_provenance.cpp` exercise
  mixed lines and corrected declarations in both directions.

### Host verification

Focused Windows Release build with GCC 15.2.0, CMake/CTest 4.2.1,
Ninja 1.13.2 and Python 3.13.12. The GX2431-only `gx2431`, `population`
and `provenance` tests passed during development.

Clean Windows Release builds use B = `build/final-default`,
`build/final-gx` or `build/final-all`. FLAGS adds
`-DONEWIRE_EEPROM_PROFILE_<part>=ON` for each selected part. TRACE adds
`-DONEWIRE_EEPROM_OVERDRIVE=ON` only for the combined host trace.
IDS repeats `--profile <id>` in order. PREFIX is absolute B-install.
SELECTION appends those comma-separated IDs to `standard:1,2,3,4`.
OPPOSITE is ON for default and OFF otherwise. CONFIG is the installed
`OneWireEEPROMConfig.cmake`.

~~~text
cmake -S . -B B -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_CXX_FLAGS=-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -fno-exceptions -fno-rtti" -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON FLAGS TRACE
cmake --build B --parallel 2
python scripts/run_host_tests.py B
python scripts/check_console_replay.py B/console_host.exe IDS
B/rom_crc_example.exe
cmake --install B --prefix PREFIX
cmake -S tests/package_client -B B-client -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=PREFIX -DONEWIRE_TEST_PROVIDER=installed -DONEWIRE_TEST_EXPECTED_SELECTION=SELECTION FLAGS
cmake --build B-client --parallel 2
ctest --test-dir B-client --output-on-failure --no-tests=error
cmake -DONEWIRE_EEPROM_PROFILE_GX2431=OPPOSITE -P CONFIG
~~~

Combined order is DS24B33A, DS28E07, DS2433, DS2430A, DS28EC20,
DS28EC20A, DS28E04, TMF0008, TMF0020, TMF0064, DS2502, DS2505,
DS2506, DS28E54, DS2432, GX2431 (6,8,9,10,11,12,13,16,17,18,19,20,21,22,23,24).

Default and GX2431 alone each passed 60 host tests. Combined passed 65.
All three console replays, ROM examples and installed clients passed.
All three opposite installed requests failed with the expected GX2431
selection conflict.

- Ran `check_source_layout`, `check_distribution_text` and
  `verify_source_list` from `scripts/test_distribution.py` for default,
  gx2431 and combined. Passed inventory, selection metadata, nested clients,
  invalid values and omitted definitions. Refreshed the copied sources
  after review, rebuilt each with `cmake --build B --parallel 1` and ran
  `ctest --test-dir B --output-on-failure --no-tests=error` under
  `build/source52/source-{default,gx2431,combined}`. All passed.
  Rechecked the rejected GX2431 definitions omission.
- `python scripts/test_check_arduino.py` passed 12 offline cases.
  `python scripts/test_check_promptset.py` initially reported a package
  size mismatch when Profile.h changed during the fixture. The rerun
  passed host discovery and omission, export, reference and 282 metadata
  checks. `git diff --check` passed.
- `python scripts/check_repository.py` and `python scripts/check_promptset.py`
  passed before the report. With the report both fail only with
  `[REPORT_UNEXPECTED] 52` because the lead reserved the index and
  progress rows. Both passed structurally on a disposable copy with
  those two proposed rows. The copy has no independent Git history.

Compared the ten default objects with a Release build from
`git archive HEAD` using the same flags. Eight were byte-identical.
`Memory.cpp` and `Profile.cpp` changed with shared row and line policy
and the 0087h check. `ar t` and `nm -C` showed no GX2431 archive member
or symbol. Coordinate the unconditional fields with the parallel layout work.

## Review

Reread [prompt 52](../prompts/52_gx2431d.md). A fresh read-only reviewer
checked the working diff against the base, manufacturer evidence, option
registration, default effects and write refusals. The reviewer found that
Table 1 marks 0087h with the self-protection footnote despite the generic
user-byte description. Reproduced a false `userWritable` in `registers`.
Added `Profile::lastUserByteLocks` and applied it in `decodeControls` for
55h and AAh at 0087h. A non-locking value and the existing DS2431 fixture
provide positive controls. Corrected the historical status in the
[assessment](../gx2431-compatibility.md) and [catalogue](../device-support.md).
Used the stricter diagram bounds inside 1–15 µs for effective write-one
low, including uncertainty without charging rise twice.
`cmake --build build/focus --parallel 2 --target gx2431 provenance population`
and `ctest --test-dir build/focus -R 'gx2431|provenance|population' --output-on-failure`
passed after the fixes. Independent acceptance of the final diff is pending.

## Acceptance

A fresh Codex review compared the profile with V7.3. The total slot
limit and the missing pull-up tolerance are documented in the
[guide](../optional-profiles.md#optional-gx2431). Re-review ACCEPT.
Copies stay disabled for Q016 and Q017.

The [lead checks](prompt_40.md#acceptance) ran on the joined commit `ab221ee`.

## Next action

Hand off to 54 and 64. Ask GXCAS about Q016 and Q017 before any copy. No
hardware qualification or independent interoperability evidence. Hosted
CI is deferred under D052.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"26": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"},
  "reopened": null,
  "evidence": [
    {"reference": "Focused GXCAS simulator and mixed-line tests", "result": "PASS"},
    {"reference": "185 host test executions, three replays, ROM examples, installed clients and opposite selection checks", "result": "PASS"},
    {"reference": "Three nested source-list clients and offline package and runner fixtures", "result": "PASS"},
    {"reference": "Disposable repository and promptset checks with the proposed rows", "result": "PASS"},
    {"reference": "2027-01-01 lead acceptance of the joined commit ab221ee, host and Doxygen checks, sanitizer, package and ESP32-S3 checks of the same library at 0900480", "result": "PASS"}
  ],
  "scope": {
    "52:gx2431d.v73/read": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "52:gx2431d.v73/controls": "ab221eea5a40080a7cb396c786ad1683eeaff411"
  },
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
