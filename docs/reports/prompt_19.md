# Prompt 19 — Program and verify DS2431 data across rows

| Field | Value |
| --- | --- |
| Stage | 19 |
| Status | COMPLETE |
| Revision | b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f |
| Outputs | `ds2431-program` |
| Checks | PASS |

## Evidence

### Reopened and restored on 2026-12-31

Rechecked the revised simulator and source-loss accounting. boundarySweep,
progress, completionEvidence and lostAtClose cover equal skips, unread rows,
partial progress and uncertain copies. Confirmed work survives unlock
failure without false health credit.

Previous checkpoint 894abf46d7b08bec05cbd0dff19ee3ea64010bf4 used 18 at
737453e.

At b4bd0e9 the lead's strict Windows GCC 15.2 Release suite passed 49/49
including `ds2431_program`. See [shared
verification](prompt_6.md#shared-verification) for Debug and source
equivalence.

### History at 2026-12-27 (894abf4)

### Independent checkpoint review

Reopened 2026-12-27 at 9acbb30 for incorrect control comparison,
scratchpad and power release failure phases. The same revision accepted
a reused arm ID on a later row. No completed consumer depended on it.

Resumed at 894abf4 on main on 2026-12-27. The checkout had three local
commits since 88b00b6, no later changes and no untracked work.
`--next` selected 19. Reviewed all 31 changed paths and the preceding
14-path [stage 18](prompt_18.md) diff from 8de5e9d, including the
737453e review fixes in 88b00b6. Recomputed the recorded hashes of
the stage 17 correction, stage 18 handoff and 9acbb30 implementation.
The stage 3 traces, stage 12 timing tests and stage 16 read tests
matched the reviewed inputs at entry. Rechecked the [source](#original-inputs)
offline against two digest-matched copies, including Figs. 7a–b,
notes 19–21, the AAh example on p. 22 and revision history.

Tested 894abf4 plus the working diff. The core is unchanged from
that commit. SHA-256 prefixes for Memory.cpp and Transport.cpp are
`a93e96cb28ee` and `2c67e84da96c`. The diff expands
[ds2431_program](../../tests/test_ds2431_program.cpp) (`ac9344bc0003`),
clarifies the synthetic timer fixture in test_power.cpp, updates
[test coverage](../../tests/README.md#ds2431-ordinary-writes) and
documents result coordinates in Driver.h, Types.h and the README.
No new package members or prerequisite changes.

### Earlier implementation at 9acbb30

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

Tested c8d3962 plus the working diff. At 9acbb30 the SHA-256 prefixes for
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
Python 3.12.10. The independent review repeated the commands below
under `build/a19`, with the final pack, client and byte-checked Doxygen
copy under `build/a19/final`. The original run used `build/resume19`.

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

2026-12-31. Rechecked the full prompt against the revised inputs and the
cases above. The earlier evidence below remains specific to its original
revision.

### History at 2026-12-27 (894abf4)

### Independent review at 894abf4 and working diff

Reread the [full assignment](../prompts/19_ds2431-program.md) and
checked selection, budgets, authorization, readback and result accounting
through cleanup. This is a software stage. The following checks are one
independent review, including reruns of earlier local probes.

- Compiled the 9acbb30 core and headers with the 894abf4 simulator and
  programming suite. Reproduced the wrong phases and an extra dispatch
  with a previously consumed arm ID. The checkpoint maps failures to
  Compare, Stage and Cleanup while preserving a prior Copy failure.
  `TransportCall::poweredBit` checks earlier IDs in spent preimage
  storage and disarms a repeat. The phase cases and 1,080 arm trials
  passed, including nonadjacent repeats, all 16 rows, guarded unaligned
  scratch, both supply modes, markings and leases.
- Extended `dispatch` with a zero-count successful final callback.
  `failedRelease` now combines trigger and release failures with the
  actual verified authorization. The trace shows safe timer expiry,
  separate primary and cleanup causes, one uncertain eight-byte row
  and no completion read. After a lost release the simulated master
  blocks a probe. Explicit recovery retains the key and never replays
  or credits the row. `refusals` distinguishes known chip coordinates
  from an unresolved partition-relative request without traffic.
- Rebuilt the probes below, `build/review19/{arms,phases}.cpp` and
  the stage 18 source and consumer probes against the fresh libraries
  with `g++ -std=c++17 -O2 -Iinclude -Isrc -Itests -Itests/support <probe.cpp> -Lbuild/a19/Release -lfake_bus_support -lOneWireEEPROM -o <probe.exe>`.
  Stage 18 rejected all 335 malformed frames with valid CRCs.
  Its 8,256 spans, 5,820 callback interruptions, 256 transport variants,
  nine boundary cases and eight token checks passed. Stage 19 passed
  both span sweeps, 512 completion probes, 512 transport combinations, 15,420 and
  9,270 overlapping fault trials, deadline and unlock checks.
  The pinned peer paths and matrix below still apply.
- Focused Release CTest passed 3/3 for power, staging and programming.
  Final Release and Debug each passed 31/31. Both examples, offline
  pack, isolated client and example, README fragment, Doxygen and
  checker regressions passed. MinGW still lacks both sanitizer
  runtimes. No open finding in the assigned host scope.

### Earlier implementation review

Reread the [full assignment](../prompts/19_ds2431-program.md) and
checked the integrated changes in two self-review passes. This is
a software stage. No independent verdict was available from the
interrupted session. Rebuilt its local probes against the repaired
Release libraries with `g++ -std=c++17 -O2`. These are local reruns,
with overlapping coverage.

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

Use the refreshed host handoff for stage 20. Hardware qualification remains
open.

### History at 2026-12-27 (894abf4)

AgentCore owns Git writes and synchronization. The three commits
ahead of local origin/main and this working diff are unsynced.
The protection integration owner must keep explicit preparation
separate and rerun staging, programming and control tests. No SDK
target, bench, physical programming or external interoperability
evidence. Q018 and Q023 remain open.

CMake clean targets succeeded. Automatic approval review rejected
removal of the disposable builds with “approval request failed”.
The remaining review outputs under `build/a19` are ignored.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"18": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"},
  "reopened": null,
  "evidence": [
    {"reference": "b4bd0e9 strict Release host 49/49 including ds2431_program", "result": "PASS"},
    {"reference": "9acbb30 control, scratchpad and power release failure phases and repeated arm ID", "result": "FAIL"},
    {"reference": "894abf4 plus reviewed diff, phase regressions, 1080 arm trials, failedRelease and partition refusals", "result": "PASS"},
    {"reference": "Fresh stage 18 and 19 sweeps, Release and Debug 31/31 each, offline pack and client, Doxygen and local checks", "result": "PASS"},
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
