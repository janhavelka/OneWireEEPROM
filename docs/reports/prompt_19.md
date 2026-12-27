# Prompt 19 — Program and verify DS2431 data across rows

| Field | Value |
| --- | --- |
| Stage | 19 |
| Status | PARTIAL |
| Revision | 9acbb304e6367690aa13ee06db7324fe46b01883 |
| Outputs | `ds2431-program` |
| Checks | FAIL |

## Evidence

### Independent checkpoint review

Reopened 2026-12-27 at 9acbb30. Control history, scratchpad
and power release failures could report the wrong phase. No completed
downstream consumer depends on this result. Retest after repair.

### Resumed implementation

On 2026-12-27 `--next` selected 19. Resumed on main at c8d3962,
one commit ahead of local origin/main (88b00b6). The checkpoint had
21 changed paths, with no later, dirty or untracked work. Reviewed
the diff from 8de5e9d through the saved stage 18 review, c8d3962
and the working changes. Recomputed the stage 18 hashes below from
88b00b6. The saved preflight and authorization expiry regressions
still pass. The stage 3 traces, stage 12 power suites and stage 16
paired read tests match their producer revisions. Both cached PDFs
matched the digest below. Rechecked Fig. 7b, the timing table, notes,
successful copy sequence and Rev 16 history offline.

Tested c8d3962 plus the working diff. Final SHA-256 prefixes for
[Memory.cpp](../../src/Memory.cpp) and [test_ds2431_program.cpp](../../tests/test_ds2431_program.cpp)
are `cb7e1cf08a0b` and `00d0616d4067`. The diff also updates caller
guidance, test documentation, check workspaces and the ledger.
The [source and verification record](#original-inputs) below describes
the pre-checkpoint inputs. No alternative or reopened dependency.

### Original inputs

On 2026-12-27 the clean main checkout matched local origin/main at
88b00b6. AgentCore owns Git writes and synchronization. Reviewed all
14 changed paths from 8de5e9d, including the saved review edits.
[Stage 18](prompt_18.md) already recorded both independent rechecks
at 737453e plus fixes. Memory.cpp, Session.h and the scratchpad suite
matched SHA-256 prefixes `549cd226`, `d44d2627` and `643e138e`.
The original stage 17 inspection correction is included. Rebuilt strict
Release before editing in `build/prog19/Release`. CTest passed 30/30,
the ROM example passed and `git diff 8de5e9d --check` passed. The
scratchpad handoff remains valid. No alternative input.

Rechecked [stage 3 traces](../first-profile-evidence.md),
[stage 12 power](prompt_12.md), [planning](prompt_14.md),
[paired reads](prompt_16.md) and [controls](prompt_17.md).
The local [DS2431 data sheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=11)
[source:DS2431] matched 19-4675 Rev 16, May 2021, 27 pages, SHA-256
`17faab651646bde679172e60068bcfe7b4471cda3bcb4e0f59b1bb5cb2141e98`.
Checked the revision history and pp. 2–4 notes 19–21, Fig. 7b
and pp. 12, 21–22 with PyMuPDF 1.27.2.2. E/S 07h ends with a zero
slot. From its trailing rising edge reserve tREHMAX (5 µs standard,
zero overdrive) and 12.5 ms for A1 or 10 ms for A2 and later at up
to 0.8 mA. Recovery is separate. The first eight completion slots
must give AAh before reset. Use full Match and fresh targeted reads.

### ds2431-program handoff

- [Driver::write](../../include/OneWireEEPROM/Driver.h) accepts an ordinary
  Edit for a known original DS2431 A1 or A2+ at standard speed.
  [Profile.cpp](../../src/Profile.cpp) enables only these records.
  See the [crossing example](../../README.md#writing-ordinary-ds2431-data)
  for grants, owner history, optional expected bytes and storage.
- [Memory.cpp](../../src/Memory.cpp) uses `planMemory`, `checkScope`,
  `checkStorage` and `checkHistory` before opening once. Under the
  lease, `Session::writeRange` shares `readPreimages` with
  `prepareOrdinary`. Decode paired controls, check every affected
  page and retain two-read evidence for each physical row before
  staging. D045 compares whole expected rows before merge or skip.
  Both passes use `nextUnit`. `writeUnit` merges only the caller
  slice, skips equal rows or calls `stageUnit` and `copyRow`.
  Neither skips nor ordinary FFh copies grant D027 preparation.
- `copyRow` consumes `takeStagedRow` once, reselects the same ROM,
  sends 55h and both address bytes, checks the grant and uses
  [finishPoweredSlot](../../src/Bus.cpp) for E/S. `recordAttempt`
  retains even a possible dispatch with failed release. Only safe
  release and AAh allow two fresh `readEvidence` acquisitions.
  `recordReadback` compares the whole row. `summarizeWrite` separates
  confirmed copies from verified caller bytes. No automatic replay.
- [Session.h](../../src/Session.h) and [Transport.cpp](../../src/Transport.cpp)
  use `estimateJob` for the whole reservation. Recheck remaining work
  through authorization and the live circuit at the powered slot.
  Raw calls retain the one-trigger limit. Cancellation alone during
  a possible copy permits completion and verification of that row
  before stopping. Closing source loss invalidates the last outcome
  while retaining earlier progress, wear and the primary failure.
- [FakeBus](../../tests/support/FakeBus.cpp) uses `CopyScript` for
  independent scratchpad, completion and stored images. See
  [test provenance](../../tests/README.md#ds2431-ordinary-writes).
  CMake, the host runner, checkout inventory and Doxygen declaration
  list include the new coverage. No shipped path changed membership.

### Local checks

Windows x64, MinGW GCC 15.1.0, CMake and CTest 4.0.1, console
Python 3.12.10. Outputs retained under `build/resume19` for review.

- PASS for Release and Debug, each 31/31 including `ds2431_program`,
  `ds2431_scratchpad`, `ds2431_controls`, paired reads, `power`,
  `power_timer`, `copy_limits`, `transport_contract` and result accounting.
  Used `cmake -G "MinGW Makefiles" -S . -B <dir> -DCMAKE_CXX_COMPILER=g++ -DCMAKE_CXX_EXTENSIONS=OFF -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=<config>`
  with the [workflow CMAKE_CXX_FLAGS](../../.github/workflows/ci.yml)
  including Debug `-fanalyzer`. Ran `cmake --build <dir> --config <config> --parallel 3`,
  `python -B scripts/run_host_tests.py <dir> -C <config>` and
  `<dir>/rom_crc_example.exe` for each. Release uses active CHECKs
  under NDEBUG. Both examples passed.
- PASS for `python -B scripts/check_package.py build/resume19/pack --offline`
  with PlatformIO 6.1.19, 29 byte-matched members. Configured only
  `pack/client` in `client` with the strict Release flags and examples.
  Built with `--parallel 2`, ran `ctest --test-dir build/resume19/client -C Release --output-on-failure --no-tests=error`
  (1/1) and the packed ROM example. Compiled the README write fragment
  with `g++ -std=c++17 -O3 -DNDEBUG`, workflow warnings, packed headers
  and library alone. Ran the unknown-profile refusal with zero wear.
- PASS for `python -B scripts/check_doxygen.py` in a fresh byte-checked
  copy. Doxygen 1.13.2 verified 11 headers, 661 declarations, both
  links and nine negative fixtures.
- PASS for `python -B scripts/test_check_promptset.py` including
  host registration, inventory, archive, source checks and 269 cases.
  Ran `python -B scripts/check_promptset.py` with and without `--next`,
  `python -B scripts/check_repository.py`, `git diff --check`,
  `git diff --cached --check` and baseline whitespace checks from
  88b00b6 and 8de5e9d. Recompared all packed and Doxygen inputs.
- BLOCKED locally for the workflow sanitizer configuration. MinGW
  failed its compiler link probe for `-lasan` and `-lubsan`. Repeat
  with both runtimes installed. Online PlatformIO CLI and SPDX
  validation NOT RUN in offline scope. Repeat without `--offline`
  when available. Under D052 remote native, native-debug, sanitizer,
  package and doxygen NOT RUN. Merge and release gates still apply.

## Review

Reread the [full assignment](../prompts/19_ds2431-program.md) and
checked the integrated changes in two self-review passes. This is
a software stage. No independent verdict was available from the
interrupted session. Rebuilt its local probes against the repaired
Release libraries with `g++ -std=c++17 -O2`. These are local reruns,
with overlapping coverage. AgentCore's fresh review remains separate.

- **Protocol and evidence.** `build/prog19-source/probe.cpp` reproduced
  four CRC pairs and checked all 256 completion bytes on both leases.
  Only AAh permitted readback. Passed 15,420 callback interruptions and
  all 8,256 nonempty spans (51,776 changed rows). Checked exact and
  one-microsecond-short budgets at staging and E/S. `literal` and
  `copy_limits` distinguish standard tREHMAX from recovery and test
  the zero overdrive offset synthetically. No overdrive memory path.
- **Consumer and cleanup.** Rebuilt `budget`, `cleanup`, `matrix` and
  `spans` from `build/prog19-consumer`. Passed seven budget probes,
  eight unlock cases, 9,270 callback injections and 8,385 spans
  including empty edits, 34,872 changed and 16,904 skipped rows.
  A further `blocks.cpp` sweep passed 512 combinations of TX/RX
  limits, triplet support, marking and lease on a crossing edit.
  `liveBudget` and `lostAtClose` retain the saved stall and unlock
  findings as regression tests.
- **Repairs.** The new `refusals` cases reproduced acquisition and
  health loss for invalid control history. Check it before opening
  and against the live generation. `dispatch` caught a partial 55h
  header labeled Stage. Report Copy and identify final data faults
  as Verify. A full-length Partial fixture returned normal success,
  so the contradictory completion case now returns a backend error
  with a full count. Added disputed disarm, second arm replacement
  and a timed-out third copy after two verified copies and two skips.
  Focused CTest passed 2/2 after repair, then both full builds passed.
- **Tooling.** The first CTest run passed but writing JUnit in a private
  Python temporary directory failed with WinError 5. The escalated
  wrapper retry was rejected. Shared the existing test `workspace`
  in [check_promptset.py](../../scripts/check_promptset.py) so host
  and Doxygen fixtures inherit build directory access. Retained
  fresh result checks, negative cases and guarded cleanup.
- **Peer coverage.** Rechecked the [matrix](../peer-api.md) against
  AT21CS11 7c940041 `_writeRange`, 24Cxx 104dd7e3
  `writeEvidenceAndNoReplay` and MB85RC af1aba71 `writeDetailed`.
  Read pins only. Local trees were clean at 2cdf531c, d298f17 and
  d0df5e5 respectively. `progress`, `verification`, `dispatch`
  and `refusals` cover accepted prefixes, protection, uncertain attempts and
  independent readback. No parity disposition changed.

## Next action

AgentCore owns Git writes and the fresh review of 88b00b6 through
the final checkout. The checkpoint and working diff are unsynced.
The protection integration owner must keep explicit preparation
separate and rerun staging, programming and control tests. No SDK
target, bench, physical programming or external interoperability
evidence. Q018 and Q023 remain open.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"18": "737453e06609e3fe42655ca8bf8692ef008db8ce"},
  "reopened": "2026-12-27",
  "evidence": [
    {"reference": "9acbb30 control, scratchpad and power release failure phases", "result": "FAIL"},
    {"reference": "Reviewed stage 18 handoff through 88b00b6 and Release 30/30", "result": "PASS"},
    {"reference": "Checkpoint control-history admission and partial copy header phase regressions", "result": "FAIL"},
    {"reference": "Repaired refusals, dispatch, verification, liveBudget and lostAtClose, both host configurations 31/31", "result": "PASS"},
    {"reference": "Source and consumer probes rebuilt locally, full span and callback sweeps, 512 transport combinations", "result": "PASS"},
    {"reference": "Initial JUnit output denied in private Windows temporary directory", "result": "FAIL"},
    {"reference": "Host registration and Doxygen after workspace fix, offline pack 29 members, client 1/1 and README fragment", "result": "PASS"},
    {"reference": "269 prompt regressions, repository inventory, ledger and whitespace checks", "result": "PASS"},
    {"reference": "MinGW sanitizer link missing libasan and libubsan", "result": "BLOCKED"},
    {"reference": "D052 remote jobs, online CLI, SDK, physical and external evidence", "result": "NOT RUN"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
