# Prompt 43 — Implement DS28EC20 and DS28EC20A block protection and extended reads

| Field | Value |
| --- | --- |
| Stage | 43 |
| Status | COMPLETE |
| Revision | ab221eea5a40080a7cb396c786ad1683eeaff411 |
| Outputs | `ds28ec20` |
| Checks | PASS |

## Evidence

2027-01-01. The revision is the inspected base. All new rows describe
its uncommitted diff on Windows. Input [26](prompt_26.md) at
`b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f` covers the shared core.
The later optional registry and trace changes preserve that entry path.
No target, board, independent interoperability or physical evidence.

### Source and admission

[ADI 19-6067 Rev 10, January 2024](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28EC20.pdf)
[source:DS28EC20], public manufacturer PDF reviewed online. No local
copy or fresh digest. The online extraction omitted the diagram inside
Fig. 7-4. The command description on p. 17, CRC definition on p. 25
and transaction on p. 27 supply the frame rules independently.
Pages 1, 3–6 and the revision history on p. 28
give separate supply tables. The low table covers 3.3 V ±5% at 0–70 °C.
The high table covers 4–5.25 V at −40 to 85 °C. Both options accept
only standard speed. Reject a gap or a window spanning both tables.

`src/Ds28ec20.h` and `src/Ds28ec20.cpp` supply `ecFacts`,
`fitsEcTiming`, `fitsEcWindow` and `fitsEcPower`. The caller declares
the exact variant, provenance and population. No 43h family default.
`LineEnvelope::valid` in `src/Transport.cpp` gates even discovery.
Count 2 ms from reaching the applicable minimum, plus any longer
charging bound. High-table note 26 assigns oscillator startup to A.
Low-table note 25 applies to both. The initial presence exclusion
also covers the high-table original. Typical 2000 pF and 220 nF initial
loads cannot bound charging. Require a reviewed line, controlled or
isolated insertion during programming and at least 3.5 µA per original
peer and 30 µA per A peer. A detected insertion changes the owner's
connection and configuration and restarts the power clock.

High-table notes 19–20 and low-table notes 18–19 specify 900 µA,
10 ms and the last E/S rising edge plus at most 5 µs at standard speed.
Bound total path loss at the actual load by the table case of 900 µA
through 2.2 kΩ. Include fixed loss, droop, peers, charging and board
loads. Check source limits and overshoot even on a peer copy. Keep the
transport's own loaded floor, current, switch and release checks.
The zero profile floor marks a required table proof. ADI gives no
numeric programming floor or guaranteed maximum initial capacitance.
Unproved configurations cannot program.

### Operations and reuse

- `src/Profile.cpp` registers IDs 11 and 12 independently through
  `_onewireeeprom_profile`, Kconfig and `ProfileSelection`. Both binds
  require matching selections. Each scope below refers to one Rev 10
  standard-speed core operation on the synthetic transport.
- **read** uses `Driver::read`, `readRange`, `Session::readEvidence` and
  `readFrame` in `src/Memory.cpp`. Raw F0 can return a slice. For each
  corroborated page start A5 afresh with both address bytes and all 32
  bytes before the inverted low-byte-first CRC. The shared `readFrame` and `receiveCrc`
  check first-frame coverage. Never accept a continuation as fresh
  evidence or fall back on F0. See Fig. 7 and pp. 17, 25 and 27.
- **controls** uses `Driver::readBlockControls` and two matching targeted
  F0 reads of 0A00h–0A1Fh. Decode ten blocks and the two independent
  locks. No factory area or TMF0020 control access. See pp. 9–12.
- **program** uses `Driver::write`, `footprint`, `checkEcControls` and
  `Session::readPreimages` to check every block and retain every
  complete page before staging. `stageUnit` checks the Write and Read
  Scratchpad CRCs, TA, E/S and all bytes. F0 and A5 set internal BS.
  A matching echo cannot recover a token invalidated by a read. Only
  fresh staging clears BS. `stageAndCopy` consumes the token once and
  `verifyUnit` requires fresh evidence for every programmed page.
- **protect-block** uses `Driver::permanentlyProtectBlock` and the same
  copy path for one explicit 55h change. Require the exact 32-byte
  register page, expected image, one exact 256-byte block in `protectionScope`
  and a one-shot permit. Preserve both exposures on denial. See the
  [guide](../irreversible-operations.md#ds28ec20-block-protection).
  EPROM conversion, setting either lock, protected refresh and arbitrary
  register edits have no admitted request here.

`tests/test_ds28ec20.cpp` uses a selected-device callback in
`tests/support/FakeBus.cpp` with an independent CRC recurrence.
`limits` covers all four startup combinations at 1999 and 2000 µs,
timing, load and peer voltage. `reads` checks boundaries, independent
CRC vectors, short and excess counts, missing and corrupt CRCs and
the valid prefix. `writes`, `protection`, `invalidation` and `insertion`
check preflight, collateral grants, both scratchpad frames, BS, wear,
an uncertain second copy and safe release on a retired route.

### Checks

Windows, Python 3.13.12, CMake 4.2.1, Ninja 1.13.2, MinGW GCC 15.2.0.
For each D and option list below, run the following from the root with
TEMP and TMP set to the checkout's `build/tmp`.

~~~sh
cmake -G Ninja -S . -B D -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Release -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON "-DCMAKE_CXX_FLAGS=-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -fno-exceptions -fno-rtti" OPTIONS
cmake --build D --parallel 3
python scripts/run_host_tests.py D
python scripts/check_console_replay.py D/console_host.exe PROFILES
./D/rom_crc_example.exe
~~~

| D | OPTIONS | PROFILES | Result |
| --- | --- | --- | --- |
| build/final-default | none | none | PASS 51/51 and replay |
| build/final-ec | -DONEWIRE_EEPROM_PROFILE_DS28EC20=ON | --profile 11 | PASS 51/51 and replay |
| build/final-eca | -DONEWIRE_EEPROM_PROFILE_DS28EC20A=ON | --profile 12 | PASS 51/51 and replay |
| build/final-both | -DONEWIRE_EEPROM_PROFILE_DS28EC20=ON -DONEWIRE_EEPROM_PROFILE_DS28EC20A=ON | --profile 11 --profile 12 | PASS 51/51 and replay |

`python scripts/check_promptset.py --next` passed before edits. Stage 36
was next in sequence. The assigned stage uses completed input 26.
CI deferred. No dispatch. `ctest --test-dir build/focus -R ds28 --output-on-failure`
passed 2/2 with both variants. An earlier integration run of
`test_distribution.verify_source_list` passed six independent inventories
and rejected invalid and omitted definitions for each option. Repeated
all six external clients with the final sources using
`python build/audit/recheck_source.py`. Each passed the source inventory,
selection text and linked registry check. The local matrix wrapper
could not start the offline example by relative path on Windows.
`python build/audit/check_results.py` checked the four suite and replay
logs and ran all four examples successfully by absolute path.

`python scripts/test_check_promptset.py` passed 282 cases and the host
runner, package and inventory regressions. `python build/audit/check_installs.py`
tested the four installed libraries against `tests/package_client`.
All four independent selections passed and CMake rejected all eight
single-option conflicts. The checkout-only trace with DS28E07, both EC
options and `-DONEWIRE_EEPROM_OVERDRIVE=ON` passed 1/1 with
`ctest --test-dir build/43-trace -R '^overdrive$' --output-on-failure --no-tests=error`.
No EC overdrive operation was added.

`python scripts/check_repository.py` and `python scripts/check_promptset.py`
reported only `REPORT_UNEXPECTED` before the progress and index rows
were integrated. Both passed in an ignored file copy with those rows
and the same Git history, then in the joined working tree.
`git diff --check` and `git diff --cached --check`
passed. No Git writes.
WSL, PlatformIO archives, ESP-IDF and Doxygen NOT RUN.

## Review

Reread stage 43. Fresh independent review of the diff and untracked
implementation and tests identified a narrow low-voltage check and a
missing supply check when programming a peer. Corrected both against
pp. 1 and 28, tested a 3.6 V peer rail and overshoot, corrected public
API comments and added a changed preserved neighbor on the last page
to `writes`. The focused retest passed. The simulated console handshake
checks registry selection only. Block grants, writes and register views
are core calls. The shipped ESP32 board descriptor cannot declare EC
participants, so binding an EC target there stays disabled. Consumer
command integration belongs to 64 and overdrive to 65.

The initial original-only EC run passed 48/51. The three simulated
adapters (`idf_transport`, `arduino_basic`, `arduino_multi`) crashed
after rejecting startup. `Master::begin` checks the waveforms of every
compiled part. Requiring a populated line for that query incorrectly
excluded boards using only the initial devices. Moved exact population
admission to `checkWindow`. Kept timing in `fitsProfile` and startup
load admission in `LineEnvelope::valid`. Added the zero-count regression
to `limits`. Independent re-review found no further blocker. The three
adapters and `ds28ec20` passed 4/4 on the repaired build.

## Acceptance

Fresh Codex reviews found two faults in the shared electrical rule, a
typical idle current taken as a maximum and contradictory supplies
accepted outside copies. Both are corrected. The final reviews accepted
the shared rule and the changed limits of this stage.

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
    {"reference": "2027-01-01 final working diff, four clean selections at 51/51 each, four replays and offline examples, six source-list and four installed clients", "result": "PASS"},
    {"reference": "2027-01-01 working diff, focused ds28e07 and ds28ec20 after review, 2/2", "result": "PASS"},
    {"reference": "2027-01-01 lead acceptance of the joined commit ab221ee, host and Doxygen checks, sanitizer, package and ESP32-S3 checks of the same library at 0900480", "result": "PASS"}
  ],
  "scope": {
    "43:ds28ec20.rev10/read": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "43:ds28ec20.rev10/controls": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "43:ds28ec20.rev10/program": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "43:ds28ec20.rev10/protect-block": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "43:ds28ec20a.rev10/read": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "43:ds28ec20a.rev10/controls": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "43:ds28ec20a.rev10/program": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "43:ds28ec20a.rev10/protect-block": "ab221eea5a40080a7cb396c786ad1683eeaff411"
  },
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
