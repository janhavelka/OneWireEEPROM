# Prompt 41 — Distinguish DS2433 and DS24B33A from original DS24B33

| Field | Value |
| --- | --- |
| Stage | 41 |
| Status | COMPLETE |
| Revision | ab221eea5a40080a7cb396c786ad1683eeaff411 |
| Outputs | `family-23-eeprom` |
| Checks | PASS |

## Evidence

2027-01-01. Uncommitted diff on the inspected base above. Consumes
[26](prompt_26.md) at b4bd0e9, no alternative. The subsequent DS28E07
selection mask, guarded registration and checkout-only fast traces
extend the audited registry. The original profiles and D036 tests stand.
Scope revisions below identify the base of this diff pending integration.
Each read row includes raw and corroborated standard-speed host reads.
Program covers ordinary verified DS24B33A edits on a simulated continuous
supply. No physical qualification, archive identity or interoperability.

### Source audit and power gates

Compared [Maxim DS2433 preliminary 19-5581 10/10](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2433.pdf)
[source:DS2433] pp. 2, 6-10, 12-13, 17-21, the
[ADI migration note](https://www.analog.com/en/resources/design-notes/transitioning-from-the-ds2433-to-the-ds24b33-4kb-1wirereg-eeprom.html)
[source:ADI-B33-MIGRATION] and both variants in
[ADI DS24B33 19-5759 Rev 6](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf)
[source:DS24B33] pp. 2-4, 8-13, 16-22. Public online editions, no fresh
file hashes. The [register](../references/sources.json) has the archived
Rev 6 digest. See [comparison](../device-protocol-reference.md#family-23-eeprom-comparison)
and [lifetimes](../device-support.md). DS2433 specifies 50k cycles at
25 C and 5 V, no 85 C endurance or retention guarantee. A specifies
100k cycles and 25 years at 85 C for retention. Original retention is
40 years at 85 C. No product selection follows.

- DS2433 uses the date-only edition (revision field zero). F0 changes
  TA without changing E/S. Use the existing conservative slot and recovery
  minima plus 120 us maximum slot, 480 us minimum reset high and effective
  reset low below 960 us. The 5 us minimum covers note 6's 5 kohm
  case. Review actual charging and power-up presence independently.
  Fig. 7 allows a 5 ms idle-high copy at 4 V or more and at most
  2.2 kohm, otherwise assist within 3 us after tLOW0 for 5 ms.
  No maximum ILPROG in the p. 20 table. D033 withholds both routes.
  Neither undefined initial AA nor a missing Resume identifies a part.
- A uses 1 us minimum write-one, 5 us minimum read low and conditional
  reset limits. Start the 2 ms oscillator gate at 2.8 V (note 25).
  The original's 2 ms presence exclusion comes from note 15.
  Account for the typical 220 nF initial capacitance separately.
  The owner must control insertion or isolate the bus, retire the
  configuration and restart supply age after disturbance. The live
  `checkOwner` gate covers inventory and every target.
  Both variants draw up to 2 mA with a 2.8 V floor starting at the
  last E/S rise. Allow 6 ms for A, 5 ms for original. No switched
  handoff limit is published for A (Q023). Keep D036 original-only.

### Implementation and regression handoff

- D031 and D037. `src/Ds2433.h` and `src/Ds24b33A.h` supply distinct
  records, with `fitsDs2433` and `fitsDs24b33A` in their matching sources.
  `src/Profile.cpp` registers IDs 9 and 6 after optional ID 8.
  Preserve ID minus eight for IDs 8-38 and reserve bit 31 for the
  existing lower ID 6. Both binds compare `clientSelection`. On the
  same bound ROM a different part needs fresh owner provenance.
  See [build options](../../README.md#optional-512-byte-eeproms).
- D034. `Driver::read` and `Driver::write` in `src/Memory.cpp` reuse
  `readRange`, `writeRange`, `readPreimages`, `stageAndCopy` and
  `verifyUnit`. Each F0 retires staging. Two targeted full-page reads
  precede preservation or skipping. Hardware copies T through E.
  For both additions choose a full page independently for the migration
  guidance, full write CRC and neighbor verification. Only E=31 returns
  the inverted CRC-16, low byte first, over 0F, TA1, TA2 and data.
  Check AA scratchpad readback with no trailing CRC, both TA bytes,
  E/S=1F and all 32 bytes. Send 55 plus those three fields, require
  AAh before reset and two complete page reads. Stop on lost completion
  with whole-page uncertainty. No repeated copy or control access.
- [family23](../../tests/test_family23.cpp) covers selection mismatches,
  ambiguity including possible TI FRAM, bounds, side effects, D036 refusal,
  oscillator startup, insertion and power. [Shared cases](../../tests/support/Family23Cases.h)
  check page 15 vectors, crossings, preimage and staged faults, replacement,
  deadlines and lost completion. [ds2433_synthetic](../../tests/test_ds2433_synthetic.cpp)
  alone links a private registry with a fictional 1 mA maximum to test
  framing and uncertainty. It grants no DS2433 programming support.

## Review

Reread stage 41 against the diff. The first focused run exposed an
incorrect TA position in the test and a missing fixture lease.
Corrected both. The eight focused suites passed, including unchanged
original read, scratchpad and program cases. External source-list
inventories and out-of-directory component discovery passed on the host.

A fresh independent diff review found one coverage gap. Planning denials
alone did not exercise public control and protection calls with matching
region types. Added `unsupportedControls` in `test_family23.cpp` for both
parts. Check UnsupportedProfile, no wear and no bus traffic. The reviewer
reported no production defect. Integration acceptance remains open.

### Local verification

Windows, MinGW GCC 15.2, CMake 4.2.1, Ninja 1.13.2, Python 3.13.12.
The production archive with both options off has no optional objects
or new profile symbols. Direct default builds of Profile.cpp, Memory.cpp
and Driver.cpp matched the base objects byte for byte with
`g++ -O3 -DNDEBUG -std=c++17 -fno-exceptions -fno-rtti -Iinclude -c`.

- PASS. Clean Ninja Release builds with tests and examples enabled,
  strict CI warnings, no exceptions or RTTI. Ran
  `python scripts/run_host_tests.py build/<name>` and
  `python scripts/check_console_replay.py build/<name>/console_host.exe`
  with one `--profile` per listed ID. Default 51/51, ds2433 (9) 52/52,
  ds24b33a (6) 51/51 and both (9, 6) 52/52. All four replays passed.
  The temporary runner failed to launch the ROM CRC examples by relative
  path on Windows. All four passed when rerun by absolute path.
  An additional incremental build with DS28E07 and checkout-only
  overdrive traces passed 54/54 and replay (8, 9, 6).
- PASS. Host `test_distribution.verify_source_list` for baseline, each
  optional part and all three, `verify_idf_registration` with a host stub
  and `verify_source_guards`. Copied and installed combined clients passed,
  including rejection of invalid or conflicting installed options.
  Package export membership, source layout and distribution text passed.
  `python scripts/test_check_arduino.py` passed 12 offline cases.
  `python scripts/test_check_promptset.py` passed its host registration,
  export and offline checks and 282 metadata, evidence and resume cases.
- FAIL. `python scripts/check_repository.py` and
  `python scripts/check_promptset.py` report `REPORT_UNEXPECTED` for 41.
  The lead owns the shared rows. Both commands passed on a disposable
  copy with just the proposed progress and index rows applied.
- NOT RUN. WSL, PlatformIO, ESP-IDF and Doxygen checks are for the lead.
  No hardware access. Remote CI deferred under D052.

## Acceptance

A fresh Codex review found that provenance conflicts were checked for
two named parts only. The rule is independent of part names now and the
repeated scenarios pass. DS2433 copies and switched DS24B33A copies stay
disabled for the missing bounds.

The [lead checks](prompt_40.md#acceptance) ran on the joined commit `ab221ee`.

## Next action

Hand off to 44 and 64. No hardware qualification or independent
interoperability evidence. Hosted CI is deferred under D052.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"26": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"},
  "reopened": null,
  "evidence": [
    {"reference": "Focused Windows host tests and external CMake source-list checks on base plus working diff", "result": "PASS"},
    {"reference": "Clean strict Windows host suites 51, 52, 51, 52 and four replays, incremental all-options suite 54 and replay", "result": "PASS"},
    {"reference": "2027-01-01 lead acceptance of the joined commit ab221ee, host and Doxygen checks, sanitizer, package and ESP32-S3 checks of the same library at 0900480", "result": "PASS"}
  ],
  "scope": {
    "41:ds2433.1010/read": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "41:ds24b33a.rev6/read": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "41:ds24b33a.rev6/program": "ab221eea5a40080a7cb396c786ad1683eeaff411"
  },
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
