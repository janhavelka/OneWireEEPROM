# Prompt 50 — Isolate add-only EPROM programming and test its failure states

| Field | Value |
| --- | --- |
| Stage | 50 |
| Status | COMPLETE |
| Revision | ab221eea5a40080a7cb396c786ad1683eeaff411 |
| Outputs | `eprom-program` |
| Checks | PASS |

## Evidence

2027-01-01. Windows working diff against the inspected base above.
[49](prompt_49.md) supplies `eprom-read` at its recorded base
80a7c715fc27e20a4b1087eeb3982f23ee56b6f6. It is still PARTIAL.
The lead assigned simulation on the joined code pending acceptance.
[53](prompt_53.md) added the GX2505 read fixture. No alternative.
The scope row denotes only standard-speed DS2502 Rev 3/15 host
simulation for physical data, one page lock and one terminal link.

### Source and handoff

The [irreversible operations guide](../irreversible-operations.md#add-only-eprom-programming-is-simulation-only)
records the manufacturer URLs, editions, page locators, status maps
and contradictions. Rechecked DS2502 Rev 3/15 pp. 5–6, 10–13, 17,
20–22, DS2505 071107 pp. 5–7, 12–14, 18–19, 21, 23–24 and DS2506
062100 pp. 4–7, 12–13, 20, 22, 24–25 against the public ADI sheets.
See the [existing digests](../references/sources.json). No new PDF
digest or GXCAS authentication. Q019–Q020 remain open. No pulse for
DS2505, GX2505 or DS2506. No physical programming for any device.

- `tests/support/EpromPulse.h` supplies `Supply`, `Ticket`, `PulseMaster`,
  dispatch and release evidence. `FakeBus::inhibited` blocks callbacks
  across both channels. The `selectedSlot` responder reuses
  `EpromFixture.h` and `Chip::checksum` for the wire image. The pulse
  clock runs independently of the caller. The trace is host-only.
- `tests/support/EpromProgram.h` supplies `Program::run`, `Permit`,
  `Ledger` and `Result`. One library `Session` owns the entire request.
  `readEvidence` reaches the stage 49 AA and C3 physical reads with
  targeted checks and fresh Match ROM. `stage` uses `transferSelected`
  and `crc8`. `verify` compares the advanced stream's verify byte
  with the original physical address, neighbors and controls. Reuse
  `UnitResult::recordAttempt` and `recordReadback`. D035 excludes
  EEPROM `writeUnit`, `finishPoweredSlot` and automatic replay.
- The owner supplies a consistent lifetime record, exclusive access
  and immutable grants. Copying that record models persistence across
  restart. No storage implementation or protection against rollback.
  A disputed release keeps the master quarantined. Only the test
  teardown models external safety confirmation.
- `tests/test_eprom_program.cpp` uses `Rig::run` to compare each
  attempt with the latched command, ROM, address, value, CRC and
  duration. `sequence`, `exclusion`, `interruptions`, `wireFaults`,
  `restart`, `disturbances`, `statusMap`, `preflight`, `limits`,
  `refusals` and `mismatch` cover D034–D035. R014 keeps the
  [peer evidence convention](../peer-api.md) for partial outcomes.
  No general-purpose mutation route or public extension.
- CMake registers `eprom_program` with the EPROM selections.
  `scripts/run_host_tests.py` requires its execution and
  `scripts/check_repository.py` inventories the test files.

### Local verification

Windows GCC 15.2.0, CMake 4.2.1, Ninja 1.13.2, Python 3.13.12.
The focused strict Release DS2502 build and executable passed.
With B = `build/dev` and DS2502 selected, ran
`cmake --build build/dev --parallel 3 --target eprom_program`
and `build/dev/eprom_program.exe`. The selection uses the existing
read profile. This stage adds no product option.

~~~text
cmake -G Ninja -S S -B B -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release "-DCMAKE_CXX_FLAGS=-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -fno-exceptions -fno-rtti" OPTIONS
cmake --build B --parallel 3
python scripts/run_host_tests.py B
python scripts/check_console_replay.py B/console_host.exe IDS
& (Resolve-Path B/rom_crc_example.exe).Path
~~~

With S = `.` and B = `build/default`, the clean default build passed.
The host run passed 61/62. Two cases in `runner` read the report
index and failed with `REPORT_UNEXPECTED` for 50. Both
`python scripts/check_repository.py` and `python scripts/check_promptset.py`
reported the same error. The lead owns the tracking rows.

For the clean verification matrix S = `build/preview`. Compared all
443 source files byte for byte before building. Only the proposed
progress and index rows differed. The runner recognizes 50 as PARTIAL
there. The prompt checker still reports incomplete prerequisite 49.
Use the following B, OPTIONS and IDS. Prefix each part name with
`-DONEWIRE_EEPROM_PROFILE_` and append `=ON`. Pass each ID in the
listed order as `--profile=ID`.

- `build/host-default` with no options or IDs.
- `build/host-DS2502` with DS2502 and ID 19.
- `build/host-all` with `-DONEWIRE_EEPROM_OVERDRIVE=ON` and
  DS24B33A DS28E07 DS2433 DS2430A DS28EC20 DS28EC20A DS28E04 TMF0008
  TMF0020 TMF0064 DS2502 DS2505 DS2506 DS28E54 DS2432 GX2431 GXE00 GX2505.
  IDs 6,8,9,10,11,12,13,16,17,18,19,20,21,22,23,24,25,28.

All three strict builds, console replays and ROM examples passed.
Default passed 62/62 on the final run. Two prior default runs and
`ctest --test-dir build/host-default -C Release -R '^runner$' --output-on-failure`
hit the 300 s runner timeout. The diagnostic
`python build/preview/scripts/test_hil.py (Resolve-Path build/host-default/console_host.exe).Path`
passed 129/129 before the final full retry with unchanged timeouts.

DS2502 passed 64/64. All profiles plus overdrive passed 67/68.
`eprom_program` passed in 0.28 s and 0.33 s respectively. Only
`population` failed in the combined run. The two passive positions
at 5000 ns disagreed with the independent expectations in
`tests/test_population.cpp::recoveryLimits` for GX2431 and GX2505.
Reproduced on a clean `git archive` of the base SHA using the same
all-options configure with S = `build/base-cb3cfd2`, B = `build/pop-base`,
`cmake --build build/pop-base --parallel 3 --target population` and
`ctest --test-dir build/pop-base -C Release -R '^population$' --output-on-failure`.
All 92 profile and target diagnostics matched. Left both profile
records and independent expectations unchanged for lead review.
`git diff --check` passed. Checked report format and scope against
the proposed rows separately.

The offline `scripts/check_package.py` functions `validate_exports`,
`check_source_layout`, `check_distribution_text` and `write_support_archive`
passed. Checked that neither inventory includes any of the three new
test files. The working-copy native test-support archive uses
`unverified` identity. No PlatformIO or consumer pack was run.

## Review

Reread stage 50. An independent source reviewer checked the ADI maps,
the conflicting delay limits and the withheld parts. The DS2502
status fixture checks the four low protection bits with preserved usage
bits. A focused timeout test exposed the need for explicit teardown
of a quarantined master even after a late unlock. Retested the fix.

A separate fresh reviewer inspected the complete working diff. A 700 µs
caller stall reproduced a cutoff trace later than the 500 µs debit.
The backend now schedules absolute edges and checks power on both sides
of cutoff. A short arising before arm or trigger now blocks dispatch.
An accepted staging byte followed by a bad CRC retains its byte count
and unit error. The focused executable passed after all three repairs.
The reviewer rechecked the fixes and found all three resolved.

### Rechecks after joining, 2027-01-01

Another independent reviewer compared the sequence, the delays and the
pulse width with DS2502 Rev 3/15 and confirmed that neither the library,
the installed package nor the other tests contain the simulation. No
defect was found. The lead then removed 22 rules of
`tests/support/EpromProgram.h` and `tests/support/EpromPulse.h` one at a
time. Eighteen removals failed a test. New cases in `limits` and
`disturbances` cover two more, the pulse width range and the time
reserved for verification. The last two repeat another check, a second
balance check and a release flag implied by the ready flag.

### Acceptance, 2027-01-01

The independent review above found no defect. The lead accepted the two
new limit tests and the two redundant checks it named.

The [lead checks](prompt_40.md#acceptance) ran on the joined commit
`ab221ee`. Earlier notes above about missing tracker rows and checks
left to the lead describe the state before that commit.

## Next action

Hand off to 54. The simulation stays outside the library and grants no
programming. No hardware qualification. Hosted CI is deferred under D052.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"49": "ab221eea5a40080a7cb396c786ad1683eeaff411"},
  "reopened": null,
  "evidence": [
    {"reference": "Windows strict Release focused eprom_program on working diff", "result": "PASS"},
    {"reference": "Proposed rows, default 62/62 on full retry after runner timeouts", "result": "PASS"},
    {"reference": "Proposed rows, DS2502 64/64, both eprom_program runs, all three replays and ROM examples", "result": "PASS"},
    {"reference": "2027-01-01 lead acceptance of the joined commit ab221ee, host and Doxygen checks, sanitizer, package and ESP32-S3 checks of the same library at 0900480", "result": "PASS"}
  ],
  "scope": {"50:ds2502.rev315/program": "ab221eea5a40080a7cb396c786ad1683eeaff411"},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
