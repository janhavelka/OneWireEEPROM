# Prompt 42 — Implement DS28E07 data and protection rules

| Field | Value |
| --- | --- |
| Stage | 42 |
| Status | COMPLETE |
| Revision | ab221eea5a40080a7cb396c786ad1683eeaff411 |
| Outputs | `ds28e07` |
| Checks | PASS |

## Evidence

### Integrated checks on 2026-12-31

The two Rev 7 rows use `1489b7e`, the last change to their compiled
selection and source guard after `508d566`. [Host verification](prompt_30.md)
covers baseline, optional and combined builds, mismatch refusal and
the synthetic boundary cases. At `fde20b8` packed IDF examples selected
and linked ID 8 on S3 and S2 under both SDKs. At `2c77ef9` both Arduino
boards compiled it in all four archive modes and linked it in opt-in,
basic and multi. The S3 core probe wrongly expected retention. Its
link returned zero and the version-only client drops unused code,
as confirmed on S2. These are build checks only.

### Earlier checkpoint at b4bd0e9

2026-12-31. Uncommitted changes on b4bd0e9 consume
[26](prompt_26.md), restored at b4bd0e9 with the same handoff.
Since that review, convenience calls and distribution metadata extend
the same driver. No alternative input. Both scope rows describe host
standard-speed reads on ADI DS28E07 under Rev 7. The read row includes
raw and paired reads. The controls row covers inspection only.
The original rows used the inspected base before integration.

[ADI 19-7674 Rev 7, April 2022](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E07.pdf)
[source:DS28E07], pp. 2-4, 7-13, 15-19. Compared with
[DS2431 Rev 16](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf)
[source:DS2431], pp. 2-4, 7-12. Public editions inspected online.
The [source register](../references/sources.json) records the archived
DS28E07 SHA-256. No fresh PDF digest or hardware evidence.

- D037. ID 8 is default-off. See [REUSE](../prompts/REUSE.md) for build
  inputs. `src/Profile.cpp` checks `parts` against `ProfileSelection` and
  rejects duplicate IDs. Rebuild consumers for the appended mask. Pass
  `clientSelection` to both binds. An omitted selection expects only
  IDs 1-4. Both binds check the selection before callbacks. `src/Ds28e07.h` and
  `src/Ds28e07.cpp` supply geometry and the standard timing intersection.
  Compared with DS2431, require 3 V minimum and 60 us minimum write-zero.
- D031 and D034. [Read tests](../../tests/test_ds28e07.cpp) exercise
  `Driver::read` and `readControls` via `nextUnit`, `Session::readEvidence`
  and `decodeControls` in `src/Memory.cpp`. Separate F0 pairs cover each
  row or the eight administrative bytes. Fig. 5 and pp. 8-9 give the
  same page, copy lock and factory codes as DS2431. Under Q013,
  pp. 8 and 13 contradict Fig. 7b. Reserved 00FFh yields no valid bytes,
  including when the supplied buffer contains FFh.
- Q021. Note 20 requires a maximum standard hold-off. Page 2 supplies
  only a typical value. The real profile has no copy requirement and
  refuses edits and provisioning before traffic. Overdrive offset zero
  does not resolve standard timing or the Q023 switched handoff.
- [Simulation](../../tests/test_ds28e07_synthetic.cpp) alone links a
  recompiled registry with [test data](../../tests/synthetic/Ds28e07.h).
  A synthetic 6 us offset permits exercising the existing `runWrite`,
  `readPreimages`, `checkTransition`, `stageAndCopy` and `verifyUnit`
  path against Fig. 7. Both CRCs cover their own frame. Require E/S 07h,
  alternating completion and two readbacks. D027 requires four verified
  FFh copies, fresh paired whole-page checks and separate authority.
  These tests confer no programming scope.
- A fixed release ceiling reserves equal budgets. With the same
  programmable timer rule, 911 callbacks at 50000 us, a 100 us arm
  and 9 us rise, error and recovery overhead, the one-row budgets are
  45560114 us for A2+, 45562115 us for synthetic DS28E07 and 45562614 us
  for A1. The simulated deadline distinguishes all three.

## Review

Full prompt rechecked on 2026-12-31 against the integrated tree.
The independent recheck confirmed the selection repair at `1489b7e`
and accepted both operations after external discovery passed at
`fde20b8`. The two inherited-setting controls subsequently passed at
`2c77ef9` in 29 and 32. No memory logic changed in those follow-ups.

### Prior review at b4bd0e9

Reread the assignment. Focused native read and synthetic timing tests
passed after accounting for the full backend release ceiling.
Independent diff review identified differing C++ class definitions across
builds. Moved the flag-dependent value out of the class. The separately
compiled [opposite client](../../tests/profile_mismatch.cpp) exercises
both bindings. Extended host component registration cases and installed
CMake option validation. A second review caught IDF normalization hiding
an invalid explicit value. The component now rejects it.
The first enabled suite exposed fixed console reply widths and a mismatched
standalone CLI fixture. Tests now measure the recorded version reply and
verify the baseline CLI rejects a different selection.
A fixed timer reserves equal time, so only the
programmable timer comparison varies the per-request release ceiling.

Windows GNU 15.2, Ninja, Release, three build jobs. Clean default 50/50
and DS28E07 51/51 passed with `python scripts/run_host_tests.py`.
A second 51/51 run also enabled only DS28E07.
Host component stubs passed enabled, default and disabled inventories
and rejected conflicting and invalid flags. Both standalone clients ran.
The enabled run includes the corrected console suite. The default archive
contains no DS28E07 object or symbol (`ar t` and `nm -C`).
Before integration the repository and promptset checks reported
`REPORT_UNEXPECTED` for 42 because the shared rows were pending.
Both checks passed on a disposable copy with those rows.
CI deferred. WSL, PlatformIO, ESP-IDF and Doxygen NOT RUN.

### Integration, 2026-12-31

The lead reviewed the full diff and merged it after 6da58e3. Stage 26
was restored at b4bd0e9, the base of this work, with the same handoff.
The input record now names that revision instead of 612d98c. The host
runner reads all enabled options from one table, and the stage 45
traces pass `clientSelection` so both options can be built together.
Clean builds passed 50/50 by default, 51/51 with either option and 52/52
with both. `check_console_replay.py` failed on the DS28E07 console
because it expected only the four default profiles. It now takes the
expected optional IDs as `--profile` and passes on all four builds. It
still rejects a missing or unexpected profile.
Acceptance was pending at that checkpoint.

### Source-list retest, 2026-12-31

The earlier combined run missed a baseline registry in the trace and
in application-owned components. On a9897ad plus the repair,
`OneWireEEPROMSources.cmake` supplies the validated option, sources,
selection text and numeric definitions together. Apply the definitions
PUBLIC to the owning target and PRIVATE to the standalone trace.
`verify_source_list` and `overdrive` checked independent ordered ID lists.
Both failed before the fix, passed after it and failed again with the old
mapping in scratch builds. The selected source rejected omitted definitions
in the same CMake directory. Clean strict Release host runs passed 50/50
by default, 51/51 with each option alone and 52/52 together. All four
console replays passed, using `--profile 8` when selected. The earlier
record errors cleared. PlatformIO builds remain for the lead.

### Component discovery, 2026-12-31

The independent reviewer accepted the memory path and the source-list
repair and found an older defect of the root component. Its relative
paths resolved only when CMake started inside the library. Confirmed
with ESP-IDF 6.1.1, where the documented archive commands failed to
configure. Earlier target builds had started in the checkout and hid
this. All paths before registration now follow the component file.
ESP-IDF 6.0.1 and 6.1.1 configure the S3 example from the parent and an
unrelated directory. `CONFIG_ONEWIRE_EEPROM_PROFILE_DS28E07=y` selects
the source and definition in both. `verify_idf_registration` runs the
discovery step outside the library and fails without the repair.
`check_idf.py` now starts CMake in the output directory. Complete target
builds remain to be repeated.

### Consumer checks, 2026-12-31

The reviewer accepted the component repair on fde20b8 and reproduced two
false passes in the checks of stages 29 and 32. Inherited PlatformIO
variables could remove the option from the native client build, or give
it to the Arduino client alone, and both checks still passed. The driver
itself refused the mismatch. PlatformIO 6.1.19 confirmed the first case
on fde20b8. Both checks now drop such variables. The native client gets
its expected selection separately and must fail when the option is lost.
The Arduino check rejects any library option that is not reviewed. Its
new cases in `test_check_arduino.py` fail on the old checker.

### Acceptance, 2027-01-01

Stage [44](prompt_44.md) added the 10 mA absolute maximum of Rev 7 p. 2
to the line check (`ratedSinkMa`) and the shared timing for two bound
drivers. Both change which lines a DS28E07 read accepts, so the rows
move to this revision. Commands and controls are unchanged.
The [lead checks](prompt_40.md#acceptance) ran on the joined commit
`ab221ee`. Earlier notes above about missing tracker rows and checks
left to the lead describe the state before that commit.

## Next action

Hand off to 54 and 64. Copies stay disabled for the missing maximum
hold-off. No hardware qualification. Hosted CI is deferred under D052.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"26": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"},
  "reopened": null,
  "evidence": [
    {"reference": "2026-12-31 integrated review at 2c77ef9, optional profile host matrix and packed selection checks", "result": "PASS"},
    {"reference": "Clean Windows native default 50/50 and DS28E07 51/51 on base plus working diff", "result": "PASS"},
    {"reference": "2026-12-31 source_list and trace registry retest, four host suites and console replays, repository and promptset checks", "result": "PASS"},
    {"reference": "2027-01-01 lead acceptance of the joined commit ab221ee, host and Doxygen checks, sanitizer, package and ESP32-S3 checks of the same library at 0900480", "result": "PASS"}
  ],
  "scope": {
    "42:ds28e07.rev7/read": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "42:ds28e07.rev7/controls": "ab221eea5a40080a7cb396c786ad1683eeaff411"
  },
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
