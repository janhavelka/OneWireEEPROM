# Prompt 22 — Read original DS24B33 memory independently

| Field | Value |
| --- | --- |
| Stage | 22 |
| Status | COMPLETE |
| Revision | b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f |
| Outputs | `ds24b33-read` |
| Checks | PASS |

## Evidence

### Reopened and restored on 2026-12-31

The DS2431 audit and source-loss fix affect the shared read path.
independentImages, incompletePair and staleEvidence recheck the full address
space, crossing 31/32, missing participation and disagreement. All-high data
supplies no erased-value claim.

Previous checkpoint 736bd912f3af620c95f2acd5699c01b262d590e7 used 21 at
c69fa75.

At b4bd0e9 the lead's strict Windows GCC 15.2 Release suite passed 49/49
including `ds24b33_read`. See [shared
verification](prompt_6.md#shared-verification) for Debug and source
equivalence.

### History at 2026-12-27 (736bd91)

2026-12-27. The [assignment](../prompts/22_ds24b33-read.md), sequence,
progress and initial `--next` agreed on stage 22. Clean main and local
origin/main matched the implementation base
`8838910d73eed007944d94ee924e9090ab263b35`. No alternative inputs.
The [independent review](#independent-review-of-736bd91) covers the
checkpoint above and the working diff.

The [stage 21 audit](prompt_21.md) at c69fa75 differs from this base
only in its report and index. Rechecked its five integrated hashes
before editing. The [stage 16 reader](prompt_16.md) at 526cc25 gained
control, staging and write callers and caller storage checks through 21.
The targeted checks, Driver lifecycle, paired evidence and split block
tests still matched 526cc25. Retain the prior DS2431 audit and its
partial product verdict.

### Original source review

Used PyMuPDF 1.27.2.2 offline. Three cached copies of the
[DS24B33 data sheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf)
[source:DS24B33] matched the [stage 3](../first-profile-evidence.md)
SHA-256 `4864c10c7f1d2d251faa78f01a0003981a331ba0d18f5ffb5d3e666a7e07a952`.
Checked 19-5759 Rev 6, September 2024, 24 nonempty pages. History p. 24
adds A at Rev 4 and revises ordering at Rev 6. No live errata check.

- Use the original columns on pp. 2–4 and note 15. Keep the 2 ms
  startup allowance, 65 µs minimum slot and 5 µs minimum standard
  read-low and write-one times. The approved envelope must cover the
  whole load. The legacy voltage thresholds differ on pp. 2–3 and 14.
  Keep Q022 open and use only full-range timing.
- Figs. 5, 7b and 9a, pp. 8, 12–13 and 16 establish the page map,
  low-first addressing, stream limit and selection. D029 leaves
  `erasedByte` unknown. Ones clocked past 01FFh provide no evidence
  about erased cells. No payload CRC, blank verdict or initialization right.
- Checked ADI's [migration note](https://www.analog.com/en/resources/design-notes/transitioning-from-the-ds2433-to-the-ds24b33-4kb-1wirereg-eeprom.html)
  [source:ADI-B33-MIGRATION], archived HTML dated 2026-01-24,
  SHA-256 `f2d077759fb53d8bea41e01fa6056f2816587fe60a077998d1365dbdc0bedc8a`.
  Read Low Time and Recovery Time distinguish DS2433. Good Practice
  for Programming supports whole-page preservation on unreliable links.
  D026 and D034 set the full-page policy and paired counts.

### ds24b33-read handoff

- [Profile.cpp](../../src/Profile.cpp) enables only original DS24B33
  reads for family 23h. `resolveProfile`, `fitsProfile`, `checkWindow`
  and the live startup check remain mandatory. No DS2433, DS24B33A,
  ambiguous identity, DS2431 control access or programming on this profile.
- [Driver::read](../../include/OneWireEEPROM/Driver.h) uses `runRead`,
  `planMemory`, `checkRange`, storage and grant checks and the shared
  [readRange](../../src/Memory.cpp). Each `Session::acquireRead` uses
  `checkTarget`, `selectRom`, `readFrame` and `confirmTarget` under one
  deadline. The DS24B33 branch of `readFrame` checks the current selection
  before retiring its stamp. Only the read continues with the fresh stamp.
  Both parts use the same header and block transfers. `finishSession`
  and health accounting run once. No interrupted read restores staging.
- [Session.h](../../src/Session.h) and Memory.cpp share `readEvidence`
  with `readPreimage` and `verifyUnit`. The latter two serve the existing
  `readPreimages` and `writeUnit` paths. Check the entire expected unit
  before `mergeUnit` preserves neighbors and reports equality. Each
  verification takes a new pair before `recordReadback`. Never use the
  raw read or a staging echo. The DS24B33 tests supply synthetic completion
  metadata to exercise these read helpers only. There is no DS24B33
  staging, trigger or completion implementation in this handoff.
- [FakeBus](../../tests/support/FakeBus.cpp) opts in through
  `Responder::ds24b33`. `Ds24b33Image` holds the nine-bit TA separately
  from the stream counter. `loadPage` replaces volatile bytes and clears
  staging at address receipt and on a page's last byte. The successor
  of page 15 is undocumented, so the model clears the loaded-page
  identity there and returns ones without wrapping the stream.
- Updated [usage](../../README.md#reading-original-ds24b33-bytes),
  [architecture](../architecture.md#ordinary-ds24b33-reads), profile
  contract, scope, requirements, verification, changelog, reuse guide
  and [test provenance](../../tests/README.md#original-ds24b33-ordinary-reads).
  The existing export inventory stays at 30 files.

## Review

2026-12-31. Rechecked the full prompt against the revised inputs and the
cases above. The earlier evidence below remains specific to its original
revision.

### History at 2026-12-27 (736bd91)

Reread the full prompt and integrated diff. Separate source and caller
self-checks covered R003, R004, R008, R009, R011 and R012. This is a
software stage. No delegation or independent verdict claimed.

1. Reconstructed each block acquisition as two 66-callback targeted
   searches around reset, Match `55 23 01 02 03 04 05 06 28`,
   `F0 TA1 TA2` and RX. [read_blocks](../../tests/test_read_blocks.cpp)
   checked 137 callbacks, 14 TX, two RX, one frame and one borrowed
   lease at 31/32 and 7/8. Failed second RX and failed closing search
   earned zero credit for one and two bytes respectively. An ordinary
   failed acquired unlock retained the checked prefix. Lost authority
   or identity invalidated it.
2. [ds24b33_read](../../tests/test_ds24b33_read.cpp) checked literal
   endpoints, 00FFh/0100h, slot order and all 16 pages. `silicon`
   sent 0200h directly to the simulator and observed address zero.
   `refuse` rejected it at the driver with no callbacks. `controls`
   rejected DS2431-specific calls. `interrupted` checked stale selection
   before F0 and loss of old evidence after a short header or data.
3. `allHigh` received 512 FF bytes from a checked raw target, 511 on
   a short count and 512 with zero valid after loss despite peer presence.
   The corroborated image required 32 complete frames, 448 TX and 1024 RX.
   `paired` returned two bytes from 28 TX and 64 RX in one page.
   `invalidPair`, `disagreement` and `incompletePair` refused short,
   misaligned, combined or duplicated images, each of 256 flipped bits,
   stale storage, failed Match and late generation changes. No third read.
   `unitEvidence` distinguished a stale neighbor, equal skip, preservation,
   verified match, consistent mismatch and conflicting verification.
4. Updated the two earlier availability expectations and reran all
   DS2431 tests, including the stage 21 storage, program and protection
   cases. The new suite is in CMake, repository inventory and
   `run_host_tests.py`, with a missing-suite regression.

### Implementation checks

Windows x64, console Python 3.12.10, MinGW GCC 15.1.0, CMake and CTest
4.0.1. Logs in ignored `build/p22` for fresh review. SHA-256 prefixes
for Memory.cpp, Profile.cpp, Session.h and FakeBus.cpp are
`f50693ef326d`, `1ff8524c77f8`, `2d4ff8e0cbb2` and `aad8ee3a4c17`.
The new test and split-block suite match `8e3c73c672f2` and `b88b1a94cef9`.

- PASS for `cmake -G "MinGW Makefiles" -S . -B build/p22/<config> -DCMAKE_CXX_COMPILER=g++ -DCMAKE_CXX_EXTENSIONS=OFF -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=<config>`
  with the [workflow CXX flags](../../.github/workflows/ci.yml) and
  Debug `-fanalyzer`. Ran `cmake --build build/p22/<config> --config <config> --parallel 3`,
  `python -B scripts/run_host_tests.py build/p22/<config> -C <config>`
  and `rom_crc_example.exe` in Release and Debug. Both passed 33/33,
  including active Release failure counters. Focused Release CTest
  passed 7/7 before and after the additional interruption cases.
- PASS for `python -B scripts/check_package.py build/p22/final-pack --offline`
  with PlatformIO 6.1.19. Configured its client with the Release flags,
  tests OFF and examples ON. Built and ran `ctest --test-dir build/p22/final-isolated -C Release --output-on-failure --no-tests=error`
  (1/1) and the packed example. The extra `sweep.cpp` used the packed
  headers and library with Release fake support, `g++ -std=c++17 -O2 -DNDEBUG`
  and the same warning flags. Both modes at every start 0–512, lengths
  0, 1, through the next page's first byte, to end and one beyond, with
  seven-byte blocks. Passed 3,008 nonempty, 1,028 empty and 1,094 refused
  calls, including independent byte, extent, callback and frame counts.
- PASS for `python -B scripts/check_doxygen.py` in a fresh byte-checked
  `api-final` copy after removing an unresolved README fragment link.
  Doxygen 1.13.2 verified 11 headers, 712 declarations, three links and
  nine negative cases. Repacked after the documentation fix.
- The handoff checker rejected a paraphrased objective. Restored the
  exact row and kept implementation details in this report and REUSE.
  PASS for `python -B scripts/test_check_promptset.py` (269 prompt
  cases plus host, export and source regressions), `python -B scripts/check_repository.py`,
  `python -B scripts/check_promptset.py` with and without `--next`,
  `git diff --check` and `git diff --cached --check`.

### Independent review of 736bd91

2026-12-27. The checkpoint has the same tree as `1b3386a`. Reviewed all
28 paths since `8838910`. No later edits, untracked work, unrelated
changes or sensitive additions found at entry. Main was two commits
ahead of local origin/main. The ledger already marked 22 complete.
Stayed on the assigned software review. Rechecked the stage 21 report,
five prerequisite hashes and six implementation hashes above. Repeated
both builds, 33/33 each, and examples before repairs. Four cached
Rev 6 copies and the migration note matched the digests above. Rechecked
the original timing columns, note 15, Figs. 5, 7b and 9a, Read Memory
on p. 13, revision history and the migration guidance offline.

**Finding and repair.** Direct calls to the private helpers exposed
five invalid inputs. With an FF page and a first-frame flip at bit 255,
one byte of overlap let RX two erase the disagreement. Reusing the
comparison buffer for expected or intended data also produced false
agreement. A page at 0200h read page zero twice. An unresolved identity
paired with the original profile could also read. The public driver
already preflighted its inputs. These cases used the internal test
fixture and required no change to valid calls or public API.

[independentImages](../../tests/test_ds24b33_read.cpp) failed on the
checkpoint. [Memory.cpp](../../src/Memory.cpp) now shares `checkBuffers`
between storage admission and `readEvidence`. Both images must be
disjoint from each other and the expected bytes supplied by
`readPreimage` or `verifyUnit`. `acquireRead` checks the resolved
profile and physical range before search, allowing the separate complete
DS2431 control row. All five cases now stop with zero TX, RX and memory
frames. The disjoint control detects the conflict at byte 31 after 64 RX.

**Retest.** Repeated the implementation commands under ignored
`build/p22-audit` using the same tools and flags. The working SHA-256
prefixes for Memory.cpp, Session.h, test_ds24b33_read.cpp and
test_read_blocks.cpp are `0f036b6bac56`, `88b380dd0119`, `6cc9429a7ee5`
and `b83b096a97ba`.

- Release and Debug with GCC analysis passed 33/33 each and both
  examples ran. Focused Release CTest passed 12/12. Extended `allHigh`,
  `incompletePair`, `staleEvidence` and `read_blocks` for loss before
  Match, a missing final triplet, dropped first RX over cached data,
  source loss during cleanup after a failed fourth frame, preflight
  and lost borrowed ownership on both parts.
- Built `probe.cpp` and `episodes.cpp` with the sweep flags and
  `-Iinclude -Isrc -Itests -Itests/support -Lbuild/p22-audit/Release -lfake_bus_support -lOneWireEEPROM`.
  Injected failure and connection change separately at every wire
  callback of a two-byte read at 255. Block and slot paths cost
  136 and 259 callbacks raw, 544 and 1996 corroborated. The first
  probe expectation used the entire remaining request for a transport
  failure. [ReadResult](../../include/OneWireEEPROM/Types.h) specifies
  the first failed slice. With this correction all 5,870 cases passed
  for counts, frames, staging, prefix, failed range and cleanup.
- Both the checkpoint and fresh offline archive matched all 30 members
  and both client files against their respective inputs. The fresh
  isolated client passed 1/1, the packed example ran and the 5,130-call
  sweep reproduced the totals above. Doxygen 1.13.2 passed again on
  37 byte-checked inputs. Repeated repository, prompt regressions,
  ledger with and without `--next`, working, staged and base whitespace
  checks. The progress and handoff rows already describe this scope.

## Next action

Use the refreshed host handoff for stage 23. Hardware qualification remains
open.

### History at 2026-12-27 (736bd91)

AgentCore owns Git writes and synchronization. Recheck the read
helpers and selection lifetime when integrating actual staging and
programming. MinGW could not link the workflow sanitizer configuration
without libasan and libubsan. Repeat with those runtimes. Online
PlatformIO CLI and SPDX validation require the package command without
`--offline` when allowed. Under D052 remote native, native-debug,
sanitizer, package and doxygen remain unverified. Preserve merge and
release gates, Q018, Q022, Q023 and all SDK, physical and independent
interoperability gaps. No hardware access, release or publication.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"21": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"},
  "reopened": null,
  "evidence": [
    {"reference": "b4bd0e9 strict Release host 49/49 including ds24b33_read", "result": "PASS"},
    {"reference": "Reviewed stage 21 inputs and the cached Rev 6 original profile", "result": "PASS"},
    {"reference": "Release and Debug 33/33, examples, focused 7/7 and paired page fault regressions", "result": "PASS"},
    {"reference": "Initial handoff wording mismatch and unresolved Doxygen README fragment", "result": "FAIL"},
    {"reference": "Corrected ledger, repository, prompt regressions, whitespace and Doxygen 1.13.2", "result": "PASS"},
    {"reference": "Offline pack 30 members, isolated client 1/1, example and 5130 simulator sweep calls", "result": "PASS"},
    {"reference": "736bd91 internal paired reads accepted overlapping images, aliased references, 0200h and unresolved identity", "result": "FAIL"},
    {"reference": "Independent retest of five refusals, disjoint control, both 33-test builds, 12 focused tests and examples", "result": "PASS"},
    {"reference": "Initial standalone fault probe expected the full remainder for a failed slice", "result": "FAIL"},
    {"reference": "Corrected 5870 callback cases, fresh offline pack, client, sweep, Doxygen, prompt and repository checks", "result": "PASS"},
    {"reference": "MinGW lacks libasan and libubsan", "result": "BLOCKED"},
    {"reference": "D052 remote jobs, online CLI, SDK, physical and independent interoperability", "result": "NOT RUN"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
