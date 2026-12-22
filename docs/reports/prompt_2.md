# Prompt 2 — Map build and test conventions to this package

| Field | Value |
| --- | --- |
| Stage | 2 |
| Status | COMPLETE |
| Revision | 20b7aa007ec10fc5be7c24760cb0e155c1508813 |
| Outputs | `tooling-peer-audit` |
| Checks | PASS |

## Evidence

### Verified candidate on 2026-12-22

The [Linux documentation check](https://github.com/janhavelka/OneWireEEPROM/actions/runs/50834594997/job/156890442589)
at `5bdcab4` rejected Doxygen 1.13.2 because the binary reported its source
commit in parentheses. [Fix 9e86b11](https://github.com/janhavelka/OneWireEEPROM/commit/9e86b11643d1dada02a2e7d9d77f175a93855a39)
accepts that optional 40-digit hexadecimal suffix and retains the exact
version and archive checksum checks. [All five jobs passed](https://github.com/janhavelka/OneWireEEPROM/actions/runs/50908006757)
on the fix.

Verified the checkout SHA in all five logs of [Foundation checks](https://github.com/janhavelka/OneWireEEPROM/actions/runs/50912689122)
at the report revision. This candidate includes the revised tooling plan,
evidence rules and checker regressions. Consumer files match `5bdcab4`.

| Ubuntu 24.04 job | Verified result |
| --- | --- |
| [native](https://github.com/janhavelka/OneWireEEPROM/actions/runs/50912689122/job/157161143677) | GCC 13.3.0, CMake 3.31.6, Python 3.12.3. Release crc_and_rom 1/1, valid ROM example (0x02), repository checks, runner and inventory controls and 249 prompt cases passed. |
| [native-debug](https://github.com/janhavelka/OneWireEEPROM/actions/runs/50912689122/job/157161143654) | Debug GCC analysis passed, crc_and_rom 1/1. |
| [sanitizer](https://github.com/janhavelka/OneWireEEPROM/actions/runs/50912689122/job/157161142995) | Nonrecovering ASan and UBSan passed, crc_and_rom 1/1. |
| [package](https://github.com/janhavelka/OneWireEEPROM/actions/runs/50912689122/job/157161143466) | PlatformIO 6.1.19 CLI verified 13/13 members and their bytes. Isolated packed_client 1/1 and packed ROM example (0x02) passed. |
| [doxygen](https://github.com/janhavelka/OneWireEEPROM/actions/runs/50912689122/job/157161143464) | Verified the Linux archive checksum and Doxygen 1.13.2. Three headers, five declarations, both links, the documented control and all six negative cases passed. |

Repeated the Windows Release commands below in `build-p2-close/native`
with the same tools and `-C Release` on the test runner. The clean build,
crc_and_rom (1/1), offline example (0x02), Doxygen 1.13.2 checks and
249 prompt cases passed. The stage 1 delivery record added in `0b1095d`
changes only its report.

### Initial work on 2026-12-21

2026-12-21 • Initial base fd123ec7dc4f1985d85fe81ac0a34765048ef3c3.
The [stage 1 report](prompt_1.md) supplies `ecosystem-core-audit` and
`sibling-parity`. Only its report, the index and progress changed since
the recorded input. Rechecked the [matrix](../peer-api.md), original
prompt, CRC and ROM helpers, their callers and native tests. Retain the
two independent stage 1 reviews and their corrected matrix.

Before inventory edits, `python scripts/check_promptset.py --next`
selected 2 and `python scripts/test_check_promptset.py` passed the
checkout, export and archive controls and 242 prompt checks.

Resumed at `511e0be3632dc8e2da0813402417c387137a3350` on main, matching local origin/main,
with no later edits. Verified the stage 1 matrix hash against both final
reviews. Replayed the initial base with `git archive` and
`python build-pre2/scripts/test_check_promptset.py`. Inventory controls
and 242 checks passed. The extracted snapshot lacks the Git object fixture,
which runs in the checkout. The checkpoint added package inputs, a partial
Doxyfile setup, the extended client and records, without a host runner or CI.

Confirmed the reporting address in library.json against the two published
security policies at the [A and M pins](../peer-api.md#source-key).
No message sent or delivery test claimed. Inspected Git objects for the
[tooling paths](../prompts/SOURCE_MAP.md#tooling-and-project-files)
at A, E and M, plus both TMP wrapper pins. No sibling builds or writes.

Read-only `git ls-remote` matched local origin/main at A, E, M's later
documentation-only revision and TMP1x2 at 0d5b1ab0858db48cb7ce5210097498e2b95461ca.
TMP11x main bd5d16c6332775d7107d46c09bad83be310d7975 matches the pinned
wrapper and Linux Doxygen digest. Ignored unrelated untracked editor
state in that sibling and used Git objects only.

### Local builds on 2026-12-21

The [tooling plan](../tooling-plan.md) traces the CMake targets, tests,
job ownership and future checks. The working change completes header
documentation, README and example links, workflow and developer checks.
No signatures or portable implementation changed. Windows, Python 3.12.10,
CMake/CTest 4.0.1 and MinGW GCC 15.1.0. Ran separately from the root.

~~~powershell
cmake -S . -B build-stage2/native -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER=g++ -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS="-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -fno-exceptions -fno-rtti"
cmake --build build-stage2/native --config Release --parallel 2
python scripts/run_host_tests.py build-stage2/native
./build-stage2/native/rom_crc_example.exe
cmake -S . -B build-stage2/debug -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER=g++ -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS="-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -fno-exceptions -fno-rtti -fanalyzer"
cmake --build build-stage2/debug --config Debug --parallel 2
python scripts/run_host_tests.py build-stage2/debug -C Debug
& "$HOME/.platformio/penv/Scripts/python.exe" scripts/check_package.py build-stage2/package-offline --offline
cmake -S build-stage2/package-offline/client -B build-stage2/client -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON
cmake --build build-stage2/client --config Release --parallel 2
ctest --test-dir build-stage2/client -C Release --output-on-failure --no-tests=error
./build-stage2/client/OneWireEEPROM/rom_crc_example.exe
~~~

PASS for clean strict Release and Debug analysis, crc_and_rom 1/1 each,
both examples (valid, family 0x02) and packed_client 1/1. Checked the
explicit failure count in tests/test_crc_rom.cpp. The client includes
only the umbrella and checks RomId, familyCode, romCrcValid, crc8 and
the fixed 0xBB3D crc16 vector. PlatformIO Core 6.1.19 offline filters
and prepare_client verified 13/13 members and their bytes including
SECURITY.md. Member fingerprint
`0f60436eb026a200d93de3cd865c9cde23447040c4ca9fb19279cb00821be702`,
contents `365aabcd4613b138381ee1bfbad05294e150cae096dea0ba85469deb5c208919`.

The first online check without --offline stopped on SPDX 3.27.0 lookup.
The same happened with the user-profile core. Approval for those script
retries failed. Resolved by running the installed 6.1.19 CLI directly
on the prepared dirty copy with network access.

~~~powershell
pio pkg pack build-stage2/package/dirty -o build-stage2/package/library.tar.gz
~~~

PASS for CLI validation and both matching fingerprints. Called
scripts/check_package.py verify_archive on that tarball against the root,
extracting into build-stage2/package/client/OneWireEEPROM beside a copy
of tests/package_client. Repeated the four client commands above using
build-stage2/package/client and build-stage2/cli-client. PASS for the
isolated build, packed_client 1/1 and example. Checked both generated
include lists for the extracted path alone.

In an ignored copy of tests/test_crc_rom.cpp changed just the first
0xBB3D expectation to 0xBB3C. Compiled with
`g++ -std=c++17 -O3 -DNDEBUG -Iinclude build-stage2/fault.cpp build-stage2/native/libOneWireEEPROM.a -o build-stage2/fault.exe`.
Running the copy returned 1 for the raw CRC-16 check string as required.

### Checkout and documentation

~~~powershell
python scripts/check_promptset.py --next
python scripts/check_promptset.py
python scripts/test_check_promptset.py
python scripts/check_repository.py
python scripts/check_doxygen.py
git diff --check fd123ec7dc4f1985d85fe81ac0a34765048ef3c3
git diff --check
git diff --cached --check
~~~

The checkout regression suite passed before the new developer inventory
and after registration, including the Git object fixture and 242 prompt
checks. Repeated after the review fixes. PASS for the 65-stage plan,
repository and whitespace checks including new files. Stage 2 remained
PARTIAL pending CI. Cleanup approval failed for ignored build-pre2 and
build-stage2 outputs. The latter holds the generated pages in docs-final
so build/doxygen is available for a fresh run.

The three native jobs call
scripts/run_host_tests.py run_suites. check_host_runner in
scripts/test_check_promptset.py exercises two registrations and rejects
failed, missing, empty, skipped and disabled suites. With --no-tests=error
CTest itself rejects an all-disabled run. An all-skipped run needs the
fresh JUnit count. Corrected the expected diagnostic and verified both.
check_exports exercises developer leaks and missing user docs against
validate_exports and verify_archive. check_repository.py main calls
check_production and check_local_sources. check_offline_guards verifies
the clean controls, markers, unsafe paths, absent file and digest failures.
Nine historical hashes have valid syntax. No local paths are inventoried,
so no real reference bytes were verified.

PASS for `doxygen --version` and clean `doxygen Doxyfile` through
scripts/check_doxygen.py main. Installed WinLibs Doxygen 1.13.2 executable
SHA-256 `9534819a71ec49d8721d3cc3ff7322196fc7640b0935a961188ff7b809959b2c`.
Compared the three headers and five declarations with the packed files
and check_public_pages output. The example and security links resolve.
check_warnings passed the documented fixture and three isolated removals
after matching the actual promoted error wording. The [Linux pin and license](../tooling-plan.md#repository-and-api-checks)
were reviewed separately. Download access was denied locally. MinGW
lacks libasan and libubsan and WSL is absent. The Ubuntu jobs above
verified the Linux archive and ran the sanitizers. No SDK, serial,
hardware or interoperability result claimed.

## Review

### Final review on 2026-12-22

Reread the full prompt and checked the changes since `5bdcab4`. Two
independent reviews at `20b7aa0` found no remaining stage 2 issues.
The tooling review checked the five job logs and exercised the version
check with both valid forms and nine invalid inputs. The handoff review
recomputed the stage 1 matrix hash, the historical 17-file review digest
and both package fingerprints. All matched.

### Initial review on 2026-12-21

No prior stage 2 reviews. Two independent read-only reviews ran
concurrently on the initial base through 511e0be plus the working diff,
including docs/tooling-plan.md and both new Python scripts. The first
input fingerprint was
`1aa48b70f580ec318d1adf578e05797d92c270e4f44e18f57eaa42442da6abb6`.
Both independently rechecked the fixes at
`e2d332d159ead2c4088de770224645aa264f7cafffd7a74940bf4fe9dc884983`.
Each is SHA-256 over 17 sorted paths changed since the initial base,
excluding reports and progress. Concatenate each UTF-8 repository-relative
path with forward slashes, one NUL and the raw SHA-256 of its file bytes.

- Sources and requirements checked the pinned tooling, ownership, private
  route and stage 2 parity rows. Removed a second development version
  literal from the plan to prevent drift. Kept the manifest authoritative.
- Implementation and consumers found two gaps. Reproduced acceptance of
  an added documented struct and global function, rejection of toDouble
  and missed stub_read, readStub and stubbed markers. Now check public
  compound kinds and file members, and distinguish marker boundaries.
  check_inventory_failures rejects each added declaration and a missing
  example link separately. Repeated the original probes and offline
  controls. Both reviewers cleared their respective changes.

Reread the [full prompt](../prompts/2_tooling-peer-audit.md) and integrated
changes. No remaining disagreement or unrelated checkout edits. No
matrix disposition changed. The current core contains no waits,
allocation, logging or device operations. Timing and allocation fault
tests remain with 6 and 28, connector and irreversible-action guidance
with 20 and 60, retired names with 26 and 60, version generation with
29 and retired artifacts with 38.

## Next action

[Stage 3](../prompts/3_first-profile-evidence.md) checks both original
device profiles against manufacturer sources. [Stage 4](../prompts/4_audit-foundations.md)
consumes the tooling plan and repeats the baseline after stage 3 passes.
SDK builds, physical qualification and interoperability remain open.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"1": "b89d9b8885a65f57c9edd350bd861c6b89c61c7b"},
  "reopened": null,
  "evidence": [
    {"reference": "Pre-change checkout and archive controls and 242 prompt cases", "result": "PASS"},
    {"reference": "Clean strict Release and Debug analysis, crc_and_rom and offline example", "result": "PASS"},
    {"reference": "PlatformIO 6.1.19 CLI and offline packs, 13 members, packed_client and example", "result": "PASS"},
    {"reference": "Doxygen 1.13.2 pages, three warning failures and three inventory failures", "result": "PASS"},
    {"reference": "Host runner, offline guards, checkout and archive regressions", "result": "PASS"},
    {"reference": "Two independent reviews and focused retests on e2d332d1 fingerprint", "result": "PASS"},
    {"reference": "Foundation checks run 50912689122 at the report revision, 5/5 jobs including Linux Doxygen and sanitizers", "result": "PASS"},
    {"reference": "Final tooling and handoff reviews, Windows Release, Doxygen and 249 prompt cases", "result": "PASS"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
