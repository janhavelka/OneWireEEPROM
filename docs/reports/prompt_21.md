# Prompt 21 — Audit DS2431 data and protection boundaries

| Field | Value |
| --- | --- |
| Stage | 21 |
| Status | COMPLETE |
| Revision | b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f |
| Outputs | `audit-ds2431` |
| Checks | PASS |

## Evidence

### Reopened and restored 2026-12-31

Changes to transport lifetime, source health, scratchpad assumptions
and control comparison invalidated the review of 14-20.
Rechecked the full prompt against the refreshed inputs. Prior checkpoint
`c69fa750439b16d80b1d6ebf558ef96391b0c13c` consumed 14 at 526cc25, 15 at
526cc25, 16 at 526cc25, 17 at 6e43aa6, 18 at 737453e, 19 at 894abf4, 20 at
11b4def.

Lead checks passed on b4bd0e9 (Windows GCC 15.2 strict Release, 49/49).
At 2f5a577, WSL GCC 13.3 Debug ASan and UBSan with
`-fno-sanitize-recover=all` passed 49/49 and `cross_profile --full`
(94,591 ordinary and 5,574 diagnostic cases, zero failures).
`scripts/check_doxygen.py` passed with 1.13.2, 15 headers, 837
declarations and negative controls. These results carry forward because
only Python bench tooling, its tests and guide and a CTest timeout
changed through b4bd0e9. All device results are simulated.

### Earlier evidence (2026-12-27, c69fa75)

2026-12-27. The [assignment](../prompts/21_audit-ds2431.md), sequence,
reports and initial `--next` agreed on 21. AgentCore saved the ten-file
diff over `04e1f979ad8315ef3ace4410fbeb1fc77a314956` in `ee43741`.
On resume, main and local origin/main matched that checkpoint, with no
later edits or untracked work. The ledger already showed 21 complete.
Rechecked only the assigned audit. No alternative input.
The audit is complete for native software. Product verdict **partial**.

### Inputs and scope

Rechecked each producer against its report revision and the subsequent
review edits. The stage 3 DS2431 [tables](../first-profile-evidence.md)
and [profile contract](../device-profile-contract.md) supply the reference
frames and authorization rules. The cached [manufacturer data sheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf)
[source:DS2431] matched 19-4675 Rev 16, May 2021, 27 nonempty pages,
SHA-256 `17faab651646bde679172e60068bcfe7b4471cda3bcb4e0f59b1bb5cb2141e98`.
Checked the history on pp. 26–27, including prior FFh programming and
the electrical table update. Used PyMuPDF 1.27.2.2 offline. No live errata check.

| Producer | Integrated evidence checked |
| --- | --- |
| [14](prompt_14.md), [15](prompt_15.md), [16](prompt_16.md) at 526cc25 | [Profile.cpp](../../src/Profile.cpp) now enables ordinary programming for original A1 and A2+ only. Planning and storage gained provisioning checks. [Driver.cpp](../../src/Driver.cpp), driver tests and three read suites matched the input before this audit. Reran profiles, units, memory, lifecycle and read cases against all later changes. |
| [17](prompt_17.md) through 8de5e9d | Recomputed the three reported hashes including Memory.cpp `23177e77`. `inspectionEvidence` still refuses a default control result. `aliases` checks identity and owner history. |
| [18](prompt_18.md) through 88b00b6 | Memory.cpp, Session.h and staging tests matched `549cd226`, `d44d2627`, `643e138e`. Rechecked `preflightBounds`, `malformed` and `lifetime` after copy integration. |
| [19](prompt_19.md) through 9fd1373 | Memory.cpp, Transport.cpp and program tests matched `a93e96cb28ee`, `2c67e84da96c`, `ac9344bc0003`. Rechecked ordinary calls through the extracted [fixture](../../tests/support/Ds2431Fixture.h) and shared write path. |
| [20](prompt_20.md) through 04e1f97 | All five reported hashes matched, including Memory.cpp `39725ac7f3dd`. Rechecked exact grants, live authorization through dispatch and unlock, `liveRevision` and [lock order](../irreversible-operations.md). |

### Trace reconstruction

Rev 16 Figs. 5–7, pp. 7–12, 13–16 and 19–22. With the two stage 3
responders, each acquisition has a targeted F0h search with all 64
triplets, fresh reset and Match `55 2D 01 02 03 04 05 06 57`,
`F0 TA1 00`, data without CRC and a closing targeted search. Each search
starts with reset. Use a new acquisition for each half of a pair.
D034 requires the full control pair and all preimage pairs before staging.

A changed row adds one targeted search, then three reset and Match
sequences. Send `0F TA1 00` and eight intended bytes, read the write CRC,
send `AA` after reselection and receive `TA1 00 07`, eight staged bytes
and the read CRC. Each CRC starts at zero with its memory opcode, excludes
ROM framing and uses its own data. Checked inverted low-byte-first results
by polynomial division with 18005h on wire-order bits. The final Match
precedes `55 TA1 00`, seven low-first slots of 07h and a powered zero.
No intervening search or read. Require safe release and AAh before
reset and paired full-row verification.

The table gives simulated totals. CRC columns list write/read pairs in
wire order. A block-mode acquisition costs 136 callbacks and 14 TX bytes.
A staged copy through completion adds 91 callbacks, 44 TX and 16 RX.
An acquired lease adds acquire, select and unlock exactly once. Borrowed
calls retain the lease. Matched all 24 traces across both lease modes and
both markings, including the counts below.

| Operation and changed bytes | F0 frames | TX / RX | Copies | TA1 and CRC bytes |
| --- | ---: | ---: | ---: | --- |
| 001Fh + 2, replace 07h and 00h with 9Ah and 6Bh | 10 | 228 / 112 | 2 | 18 `884C/FB6E`, 20 `8F6B/A83C` |
| Equal ordinary FFh page 0020h | 10 | 140 / 80 | 0 | No staging |
| D027 preparation, same FFh page | 18 | 428 / 208 | 4 | 20 `8F05/A852`, 28 `0EEF/8232`, 30 `8E90/FC92`, 38 `0F7A/D6F2` |
| Activate page 1, change only 0081h to AAh | 6 | 128 / 112 | 1 | 80 `A065/83B2` |
| Emulated edit of 003Fh to 21h | 6 | 128 / 64 | 1 | 38 `8F22/56AA` |
| Final 55h lock at 0084h after page 2 protection, mask 04h | 4 | 100 / 48 | 1 | 80 `99B7/BA60` |

The crossing starts with two rows of 00h through 07h. Only two caller
bytes change in the 16-byte exposure. Activation separately authorizes
0080h–0087h and the permission change to 0020h–003Fh. Two fresh 32-byte
reads precede staging `FF AA FF FF FF 55 12 34`. Factory 0085h and user
bytes survive. Final lock covers copies to 0080h–008Fh and protected
refresh. No command addresses 0088h–008Fh. `oneWay` checks the device
AND rule and rejects any requested bit increase before staging.

Rev 16 pp. 2–4 notes 19–21 place the programming origin 5 µs after
the last E/S rise at standard speed. From release of the final low,
budget 1 µs latest rise, 5 µs tREHMAX, 12500 µs A1 or 10000 µs A2+
and 1 µs timer error. Observed arm durations 12507 and 10007 µs.
Recovery of 5001 ns adds 6 µs separately before completion slots.
Compared [interval](../../src/Transport.cpp), [finishPoweredSlot](../../src/Bus.cpp),
the [simulated cutoff](../../tests/support/FakeBus.cpp) and the separate
[transport trace](../../tests/test_transport.cpp). These are synthetic times.

## Review

### Independent review, 2026-12-31

Both D021 scopes examined fef1e23 through 39944ce and rechecked
2f5a577. Source and requirements accepted through b4bd0e9.
Implementation and consumer accepted at 2f5a577 for this scope.
The pending bench recheck does not affect this decision.

The source reviewer rejected missing failed-row evidence and a test
assumption about short replies. After 1e67389, independent conflicting,
short and stale register probes reported the failed eight bytes at 128
with zero staging or wear. In src/Memory.cpp, Session::readPreimages
keeps ordinary data separate. The consumer reviewer accepted the public
failure distinctions and preparation accounting on both passes.
The ds2431_protection cases registerReadFailure and staleRegister and
the alternate scratchpad tail in ds2431_scratchpad passed. PF suffices
for refusal. Q018 remains open.

The renewed host sweep includes boundarySweep, scratchpadBits, paired
preimage and participation failures, four charged preparation rows,
separate activation, one-way edits, final lock and interrupted copies.
Retain the Rev 16 trace derivation below for the unchanged wire protocol.

### Earlier review (2026-12-27)

Two independent read-only D021 sessions started concurrently on clean
04e1f97 without shared conclusions. Both inspected actual sources,
ran strict Release 32/32 and the ROM example, then reviewed and retested
the five changed code and test files in fresh builds. Reread the full
prompt and reconciled the findings against the integrated diff.

- **Source and requirements.** PASS. Independently reconstructed search,
  both CRCs with the normal 8005h polynomial, authorizations, release and
  verification. Repeated the six operations in 256-event windows.
  The lead rebuilt the trace check and independently matched all CRCs
  and totals. The reviewer also passed 96 whole-page drift or disagreement
  cases, 16 damaged histories, eight stale or insufficient grants and
  four preparation timeouts. No source discrepancy.
- **Implementation and consumer.** Found an ordinary destination could
  overwrite the request or grant ROM. Reproduced 16/16 combinations on
  the base and failed the new `immutableSource` regression. Although the
  caller owes disjoint storage, this was inconsistent with control reads.
  [Memory.cpp](../../src/Memory.cpp) now checks the request in
  `checkStorage` even during passive storage validation and passes the grant from
  `Driver::runRead`. `readControls` retains the separate check for optional
  owner history. [ReadBuffer](../../include/OneWireEEPROM/Memory.h)
  documents the boundary. All 32 destination and scratch overlaps were
  refused without traffic, followed by 16 valid reads. The reviewer
  repeated 1,024 mixed row masks, 192 authorization and identity refusals
  and 18,510 crossing faults including 5,500 uncertain results. PASS.
  No valid caller contract or prior acceptance claim changed.

### Integrated regression evidence

SHA-256 prefixes of Memory.cpp and Memory.h were `482416d1b3be` and
`2d1f54eb7097`. The updated [read](../../tests/test_ds2431_read.cpp),
[program](../../tests/test_ds2431_program.cpp) and
[protection](../../tests/test_ds2431_protection.cpp) suites matched
`a4272c541494`, `21bf746f652e` and `d13c0cbb218b`. All remain in
the existing host runner. See [test provenance](../../tests/README.md)
and [verification](../verification.md).

- `boundarySweep` tested raw, corroborated and ordinary write calls
  at every offset and length 0–129. Each operation had 8,385 valid
  spans including 129 empty spans, and 8,515 refusals. The 51,776
  changed rows matched independent byte images, exact grants, wear,
  verification counts and control sentinels. `scratchpadBits` stopped
  all 120 single-bit changes before Copy, including CRC-consistent
  TA, E/S and echo damage.
- `Driver::read` and `readControls` share `readRange` and
  `Session::acquireRead`. D031 ambiguity allows inventory alone.
  Under D029, `allHigh` earned 128 bytes from 32 targeted frames with
  unknown erased value. `disappearance` and `lostClosingSearch` denied
  credit despite peer presence. `preimageFaults` rejected a transient
  difference before staging. Neither matching FFh nor an equal ordinary
  skip earned preparation history.
- `Driver::write` and dedicated entries share `runWrite`, `writeRange`,
  `readPreimages` and `writeUnit`. Only provisioning passes `Provision`.
  `stageUnit`, `takeStagedRow`, `copyRow`, `checkGrant` and
  `recordAttempt` preserve one authorization and wear charge per trigger.
  `readEvidence` verifies every neighbor. `finishSession`, `track` and
  [summarizeWrite](../../src/Types.cpp) separate cleanup, health and progress.
  `continuity` rejected each missing row, changed epoch and short grant.
  In `interrupted`, timeout at zero-based row i left 8(i+1) accepted,
  8i completed and verified, i confirmed and one possible copy with
  a full eight-byte uncertainty. No activation followed. `completionEvidence`
  kept uncertainty even after a later matching read.
- Compared clean sibling pins read-only against the [API matrix](../peer-api.md).
  AT21CS11 7c940041 and 24Cxx 104dd7e3 headers matched local tips
  2cdf531c and d298f17. Used MB85RC af1aba71 for `writeDetailed`
  and status comparison because d0df5e5 differs. Retain synchronous
  `bind`, `initialize`, `begin`, passive value `getSettings`, explicit
  permanent names and D032 status with phase, index and cleanup detail.
  No API freeze or parity change.

### Local checks

Windows x64, console Python 3.12.10, MinGW GCC 15.1.0, CMake and CTest
4.0.1. Logs under ignored `build/p21`, `build/p21-source` and
`build/p21-consumer` retained for fresh review.

- PASS for Release and Debug with `cmake -G "MinGW Makefiles" -S . -B build/p21/<config> -DCMAKE_CXX_COMPILER=g++ -DCMAKE_CXX_EXTENSIONS=OFF -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=<config>`
  and the [workflow flags](../../.github/workflows/ci.yml) including
  `-fanalyzer` in Debug. Ran `cmake --build build/p21/<config> --config <config> --parallel 3`,
  `python -B scripts/run_host_tests.py build/p21/<config> -C <config>`
  (32/32 each) and both `rom_crc_example.exe` builds. Release checks
  use active failure counters. Focused post-fix CTest passed 6/6.
  Standalone traces and caller probes used `g++ -std=c++17 -O2 -DNDEBUG`,
  workflow warnings and `-Iinclude -Itests -Itests/support -Lbuild/p21/Release -lfake_bus_support -lOneWireEEPROM`.
- PASS for `python -B scripts/check_package.py build/p21/pack --offline`
  with PlatformIO 6.1.19, all 30 members. Initial client configuration
  mistakenly enabled checkout tests absent from the archive. Reconfigured
  `pack/client` in fresh `isolated` with Release flags and examples only.
  Built and ran `ctest --test-dir build/p21/isolated -C Release --output-on-failure --no-tests=error`
  (1/1) and the packed example. Recompared all 30 members and both
  client inputs against the final working files. No export change.
- PASS for `python -B scripts/check_doxygen.py` in a fresh byte-checked
  `api` copy. Doxygen 1.13.2 verified 11 headers, 712 declarations,
  three links and nine negative fixtures.
- PASS for `python -B scripts/test_check_promptset.py` (269 prompt
  regressions, host registration, export and source checks),
  `python -B scripts/check_repository.py`, `python -B scripts/check_promptset.py`
  with and without `--next`, `git diff --check` and `git diff --cached --check`.

### Checkpoint verification

Rechecked the reports and input revisions for 14–20, including the
14 recorded file hashes for 17–20. Both cached DS2431 copies matched
the registered digest. The D021 source snapshot matched the audit base
apart from line endings in `.gitattributes`. The five integrated hashes
above matched the source review manifest. Both independent Release
rechecks logged 32/32. Retained both verdicts for the unchanged code.

Repeated the local commands above under ignored `build/p21-resume` on
`ee43741`. Fresh Release and Debug passed 32/32 each and both examples
ran. Rebuilt `trace.cpp`, `cases.cpp` and `history.cpp` from
`build/p21-source`, plus `recheck/caller.cpp` and `crossing.cpp` from
`build/p21-consumer`, against the fresh Release libraries. All counts
above reproduced. The 24 traces matched both saved logs and an independent
Python check of the CRC pairs, byte counts and callback totals.

An additional host check (`identity.cpp`) passed 160 D031 refusals.
Used both markings and both leases with unknown identity, zero provenance,
DS28E07 or the separate automotive part. Tested raw, corroborated and
control reads, ordinary edits and all six provisioning calls. Even with
prior preparation for activation, each refused call made zero callbacks,
changed no bytes and earned no progress or wear.

The two retained offline packs and isolated client sources matched the
checkout byte for byte. A fresh offline pack, isolated client (1/1),
packed example and Doxygen checks passed again. Repeated the prompt
regressions, repository, ledger, `--next` and whitespace checks including
`git diff --check 04e1f97` after updating this report and its index.
The progress and handoff rows already matched the reviewed scope.

### Independent audit of c69fa75

2026-12-27. Reread the assignment and all ten paths since `04e1f97`.
Only the report and index changed after `ee43741`. No later edits,
untracked inputs or unrelated changes at entry. Verified the seven
producer revisions, 14 producer hashes, both Rev 16 copies, sibling
pins and D021 inputs. The two review builds overlapped on each pass.
The integrated code and tests still match the five reviewed hashes.

Repeated the local builds and probes above in `build/p21-audit`.
Linking the original Memory.cpp from the checked source snapshot
reproduced 16 ROM overwrites and the `immutableSource` failure.
The integrated library refused all 32 overlaps and completed all 16
disjoint reads. Both builds passed 32/32. The 24 traces matched fresh CRC
division and callback counts. The history, crossing and D031 cases
reproduced the reported totals. Rechecked four offline archives and
their client inputs, including the fresh pack. The isolated test,
examples and Doxygen passed.

An extra host probe (`pages.cpp`, same standalone flags) used
`Device` from the protection suite for all four pages, both markings,
both leases and block or slot transfers. All 32 sequences charged four
preparation copies with one equal row, denied wrong-page history,
activated the intended page and cleared bits at page offsets 15–16.
Requesting a bit increase at offset 16 prevented staging either row. Final lock
followed page protection and blocked a user edit. Checked all data
and controls after each change. The first probe incorrectly expected
a borrowed lease on the upstream transport. The corrected probe
verified a free upstream transport and the original lease on the
master only for borrowed calls.

## Next action

Keep these cases with both profiles and the portable API audit.
Remote jobs remain deferred under D052. Target qualification, physical
evidence and interoperability remain separate.

### Earlier handoff (2026-12-27)

AgentCore owns Git writes and synchronization. At entry `main` was one
commit ahead of local `origin/main`. The reviewed working diff updates
this report and its index only. Keep the span, identity,
staging and protection regressions with the shared paths. MinGW could
not link the workflow sanitizer probe without libasan and libubsan.
Repeat with those runtimes. Online PlatformIO CLI and SPDX validation
remain unverified. Run the package command without `--offline` when allowed.
Remote native, native-debug, sanitizer, package and doxygen unverified
under D052. Merge and release gates remain in force. Q018 and Q023,
physical evidence, target builds and independent interoperability remain
open. No hardware access, release or publication.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {
    "14": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f",
    "15": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f",
    "16": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f",
    "17": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f",
    "18": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f",
    "19": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f",
    "20": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"
  },
  "reopened": null,
  "evidence": [
    {"reference": "DS2431 failed register record and short-frame assumption at 39944ce", "result": "FAIL"},
    {"reference": "2f5a577 independent follow-ups and lead checks, registerReadFailure, staleRegister, PF variants, boundarySweep and protection retested", "result": "PASS"},
    {"reference": "b4bd0e9 source confirmation and Windows strict Release 49/49", "result": "PASS"},
    {"reference": "Original ordinary read overwrote input ROM in 16 caller cases and failed immutableSource", "result": "FAIL"},
    {"reference": "D021 source and consumer rechecks on five edited files, 24 traces, 32 overlap refusals and 18510 faults", "result": "PASS"},
    {"reference": "Release and Debug 32/32, 50700 boundary calls, 120 bit changes and D027 history and timeout cases", "result": "PASS"},
    {"reference": "Incorrectly requested checkout tests from isolated archive during initial CMake configuration", "result": "FAIL"},
    {"reference": "Offline pack 30 members, fresh isolated client 1/1, examples and Doxygen", "result": "PASS"},
    {"reference": "ee43741 recheck of both D021 scopes, 24 traces, 160 D031 refusals and both 32-test builds", "result": "PASS"},
    {"reference": "Initial page probe checked the upstream lease instead of the master reservation", "result": "FAIL"},
    {"reference": "c69fa75 independent base reproduction, integrated retests and 32 all-page protection sequences with corrected lease checks", "result": "PASS"},
    {"reference": "Host registration, prompt regressions, repository, ledger and whitespace checks", "result": "PASS"},
    {"reference": "MinGW sanitizer configuration lacks libasan and libubsan", "result": "BLOCKED"},
    {"reference": "D052 remote jobs, online CLI, SDK, physical and independent interoperability", "result": "NOT RUN"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": "partial"
}
~~~
