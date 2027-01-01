# Prompt 53 — Evaluate GXE00, GX28E07, GX28EC20 and GX2505 independently

| Field | Value |
| --- | --- |
| Stage | 53 |
| Status | COMPLETE |
| Revision | ab221eea5a40080a7cb396c786ad1683eeaff411 |
| Outputs | `gxcas-candidates` |
| Checks | PASS |

## Evidence

2027-01-01. Revision and scope refer to the inspected base of this
uncommitted Windows diff. [26](prompt_26.md) supplies `audit-core` at
b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f, confirmed as an ancestor.
No alternative. Simulated devices only. See the [usage and line
limits](../optional-profiles.md#optional-gxcas-reads).

### Source audit

The [register](../references/sources.json) distinguishes GXCAS sheets
on distributors' servers from extracts. Inspected public document text
without redistributing files or recomputing historical hashes. No grant
to republish these sheets was established.

- [GXE00 April 2023 V2.0](https://doc.chipmall.com/datasheet/rev_2503080505_gxcas-gxe00_c50598354.pdf)
  [source:GXE00-V20] pp. 3-9, 15-19, 21-23. Family 14h. F0 reloads
  the 32-byte scratchpad and takes one address byte. Stop before wrap.
  No payload CRC. A raw read supplies no integrity claim. Corroboration
  compares two fresh complete 32-byte pages. Require the p. 22
  2.8-5.25 V band within the wider summary, 15 uA maximum idle,
  4 mA sink at 400 mV, reviewed startup, at least 65,360 ns per slot
  and rise allowance in both write windows. Extend passive multidrop
  recovery beyond 5 us. Standard reset low is 480-960 us.
  0F stages, AA reads back, 55 A5 copies the entire page. The separate
  eight-byte application register has 99/C3 volatile access before
  permanent 5A A5 copy and lock. 66 00 reports FF or FC. Neither
  0.5 mA nor 10 ms establishes the precise validation-key reference.
  Do not import note 19 p. 17 from the [2021 edition](https://datasheet4u.com/pdf/1579121/GXE00.pdf)
  [source:GXE00-INITIAL]. Withhold all mutations and application access.
  Future provisioning requires its own irreversible permit and independent
  evidence over the full affected extent. No DS2430A implementation reuse.
  The V2.1 extract cannot establish equivalence (Q053A).
- [GX2505 July 2022 V2.0](https://cdn.semikey.com/upload/pdfs/35/ce/35cea9ab91da2951abe9b85aea1de186.pdf)
  [source:GX2505-V20-MIRROR] pp. 4-12, 19-24. Family 0Bh.
  64 add-only pages of 32 bytes. AA covers 000-007h page locks,
  020-027h link locks, 040-047h usage and 100-13Fh links in aligned
  groups of eight. Locks are active low. TMEX follows complemented
  targets with FF terminal. First AA and terminal F0 check inverted
  CRC-16 over opcode, low/high address and returned bytes, low CRC
  byte first. Partial F0 compares two acquisitions of the requested
  span. A5 checks opcode, address and link, then a fresh CRC over
  32 bytes. Use 3-6 V per note 2, no TA2 workaround. Require a reviewed
  idle bound because 5 uA is typical, 4 mA sink at 400 mV, 2 ms startup
  policy, slots below 120 us and write-one lows below 15 us.
- GX28E07 [source:GX28E07] lacks a complete V6.3 command flow, family,
  control and reserved map, CRC, startup, electrical and copy tables.
  GX28EC20 [source:GX28EC20] lacks complete V1.5 family, page and block
  map, protection semantics, read and scratchpad CRC coverage, timing,
  load and programming conditions. [Q053B and Q053C](../open-questions.md#silicon-questions)
  stay open. Neither has a profile, ID, option or supported claim.

D035 and Q019-Q020 exclude both 0Bh programming paths. GX2505
pp. 18-19, 23-24 report 7-8 V, 10 mA minimum, 480 us minimum at
-40 to 50 C and +8.0 V absolute maximum. The 12 V legends on
pp. 16 and 21 cannot authorize a pulse. DS2505 071107 pp. 23-24
[source:DS2505] gives 11.5-12 V. Require GXCAS authentication,
resolved waveforms, maximum duration and cumulative per-address
limits from the respective manufacturers. No program backend or shared
route. No interrupted program can start. Stages 45 and 50 authorize
no device traffic. Require 64, 65 and 54 before any 58 trial.

### Implementation and verification

`src/Gxe00.h`, `src/Gx2505.h` and their sources provide the records,
`fitsGxe00` and `gx2505Map`. The two default-off Kconfig
and CMake selections use IDs 25 and 28, bits 17 and 20. Both binds
check `clientSelection`. `src/Profile.cpp` uses `compiledPart`,
`resolveProfile`, `fitsPopulation`, `linePower` and `admitsTarget`.
`Profile::multidropRecovery` (`ExtendPassive` for GXE00, `Standard` for
GX2505) selects the shared `fitsRecovery` check.
`src/Memory.cpp` uses the address layout in `readHeaderBytes`.
`planMemory`, `checkRange`, `nextUnit`, `Driver::read`, the shared
session and `src/EpromRead.h` serve the reads. Only `readTmex`
traverses links. No new transport, staging or power implementation.

`tests/test_gxcas.cpp` exercises both selections and their opposites,
single-address slots, mixed discovery including two 0Bh devices,
incompatible line limits, conflicting reads, changed generation,
independent A5 bytes, disabled commands and refusal without traffic.
`screen` models individual exclusions with hypothetical limits only.
It checks exact identity, separate route, participants, extrema and
overshoot, current, temperature, width, address debit, exhaustion,
authentication, mismatch and stale generation. Each case also calls the
real disabled write path and checks zero callbacks and power.
`tests/support/EpromFixture.h` adds GX2505 to the existing wire,
CRC, redirection and fault cases. `tests/test_population.cpp`
checks pair intersections. The first strict Release focused run passed
all five tests including redirection fuzzing.

Windows, MinGW GCC 15.2.0, CMake 4.2.1, Ninja 1.13.2, Python 3.13.12.
The first default build exposed a test reference to an optional sink
field. The corrected test checks rejection at 1212 ohms and admission
at 1213 ohms for the 5250 mV ceiling. A binary comparison found the
new recovery flag shifted the idle current field. Moving it after
the current field restored all ten default objects byte for byte
against the base at the same strict Release flags. The two static
archives differ only in member timestamps on this host.

The first combined run failed the provenance suite because its
device table had no responder for the newly shared families.
`tests/test_provenance.cpp` and `tests/support/GxcasProvenance.h`
now exercise both directions of 14h and 0Bh corrections with a
compatible line. The focused run rejected all four stale corrections
before traffic. Fresh records admitted reads. Only the correction
to DS2430A produced a simulated copy.

The independent source list fixture from `scripts/test_distribution.py`
passed 19 selections and 34 invalid or omitted definition rejections.
It used an earlier snapshot before the final field placement. The
first archive fixture detected a concurrent header edit. Repeating
`check_exports` with stable inputs passed, including after the move.
`check_host_runner` passed missing, skipped and disabled test cases.
`python scripts/test_check_arduino.py` passed 12 offline checker tests.
No framework build is inferred.

After the provenance fix, four clean Ninja Release builds with tests
and examples used `-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion
-Werror -fno-exceptions -fno-rtti`. `python scripts/run_host_tests.py`
passed 60/60 default, 60/60 GXE00, 61/61 GX2505 and 65/65 with all 17
options plus `ONEWIRE_EEPROM_OVERDRIVE=ON` for native traces only.
All four ROM examples, console replays and installed package clients
passed with the independent selections and working-copy identity.

`git diff --check` passed. `python scripts/check_repository.py` and
`python scripts/check_promptset.py` report REPORT_UNEXPECTED for 53
with the reserved tracking files unchanged. Both passed on a disposable
copy with the proposed progress and index rows.

## Review

Author traced both reads and refusals against the stage and shared
cleanup. A fresh independent read-only review of the diff, both full
GXCAS sheets, profile and mismatch selection, tests and packaging
found no confirmed defects. The reviewer checked the subsequent sink
test, recovery field placement and provenance fixture changes and
noted the pending tracking rows.
This review does not authenticate the distributor copies, cover
the parallel layout changes or constitute stage 54 acceptance.

## Acceptance

Fresh Codex reviews found that GXE00 charged the rise time twice and
refused valid write lows. `fitsGxe00` uses the effective lows now. GXE00
and GX2505 ACCEPT. GX28E07 and GX28EC20 stay without a profile.

The [lead checks](prompt_40.md#acceptance) ran on the joined commit `ab221ee`.

## Next action

Hand off to 54 and 64. Q053B and Q053C stay open. No hardware
qualification or independent interoperability evidence. Hosted CI is
deferred under D052.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"26": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"},
  "reopened": null,
  "evidence": [
    {"reference": "Windows strict Release focused tests on working diff", "result": "PASS"},
    {"reference": "Four clean Release host suites, examples, replay and installed clients after provenance repair", "result": "PASS"},
    {"reference": "Default MinGW Release objects against inspected base", "result": "PASS"},
    {"reference": "Both checks on disposable copy with proposed rows", "result": "PASS"},
    {"reference": "2027-01-01 lead acceptance of the joined commit ab221ee, host and Doxygen checks, sanitizer, package and ESP32-S3 checks of the same library at 0900480", "result": "PASS"}
  ],
  "scope": {
    "53:gxe00.v20/read": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "53:gx2505.v20/read": "ab221eea5a40080a7cb396c786ad1683eeaff411"
  },
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
