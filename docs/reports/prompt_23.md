# Prompt 23 — Verify DS24B33 scratchpad ranges and copy prerequisites

| Field | Value |
| --- | --- |
| Stage | 23 |
| Status | COMPLETE |
| Revision | b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f |
| Outputs | `ds24b33-scratchpad` |
| Checks | PASS |

## Evidence

### Reopened and restored on 2026-12-31

The refreshed page reader and fake feed staging. protocolLengths and
readSlots distinguish offsets 30 and 31 and exclude a read CRC.
damagedFrames and missingEvidence reject short authorization and missing
neighbors before copy.

Previous checkpoint d689829097a1196865ff37ee425f0d17407d3367 used 22 at
736bd91.

At b4bd0e9 the lead's strict Windows GCC 15.2 Release suite passed 49/49
including `ds24b33_scratchpad`. See [shared
verification](prompt_6.md#shared-verification) for Debug and source
equivalence.

### History at 2026-12-27 (d689829)

2026-12-27. The assignment, sequence and initial `--next` agreed on
stage 23. Clean `main` and local `origin/main` matched the implementation
base `3085b322077fffb498471c98f0ff61a98af99f34`. No alternative input.
The [independent review](#independent-review-of-d689829) covers the
checkpoint above plus the working diff.

Rechecked the [stage 22 handoff](prompt_22.md) and its independent repair
in the current tree. The base matched the report's four hashes for
Memory.cpp, Session.h, test_ds24b33_read.cpp and test_read_blocks.cpp.
The stage 21 audit revision differs from stage 22's base only in review
records. The [stage 18 staging report](prompt_18.md) and existing
`ds2431_scratchpad` and `ds2431_program` callers establish the shared
path. Retain the previous audits for unchanged scopes.

### Source and protocol

The offline ADI copy is 19-5759 Rev 6, September 2024, 24 pages, SHA-256
`4864c10c7f1d2d251faa78f01a0003981a331ba0d18f5ffb5d3e666a7e07a952`,
matching [stage 3](prompt_3.md). Checked Fig. 6, Figs. 7a–b, the memory
commands on pp. 9–13, CRC generation on p. 20 and the traces on p. 22
with PyMuPDF 1.27.2.2. Checked the stage 3 literal vectors, the
[read side-effect reference](../device-protocol-reference.md#cross-device-details-that-require-explicit-handling)
and the raw accumulator convention in [Crc.h](../../include/OneWireEEPROM/Crc.h).
[ADI DS24B33 Rev 6](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=9) [source:DS24B33]

Silicon can copy from T[4:0] through E[4:0] inclusive, up to 32 bytes
within one page. End offset 31 supplies the inverted low-first write
CRC even when the start is 31. Its coverage is 0Fh, supplied TA and
payload. Read Scratchpad reports stored TA, E/S and data from the start
offset to 31, then idle ones. F0h can replace the address and staged
data. D026 chooses whole-page staging for ordinary edits.

### ds24b33-scratchpad handoff

- [Memory.cpp](../../src/Memory.cpp) and [Session.h](../../src/Session.h)
  provide `preparePages`, `stagePage` and `takeStagedPage` inside
  `Session`. The staging-only path uses the existing edit estimate
  and scope check. `readPreimages` and `readPreimage` acquire two
  independent images of each full page before any staging. `nextUnit`
  and `mergeUnit` retain the neighbors around each caller slice.
  Public `Driver::write` still refuses the original DS24B33.
- The page `stageUnit` overload shares `writeScratchpad` and
  `readScratchpadHeader` with DS2431. It requires the complete aligned
  page, mandatory write CRC, unmasked TA, E/S 1Fh and a full data echo.
  The only transaction after write CRC is reset, full Match and AAh.
  `takeStagedPage` consumes the private token under the same live
  reservation with no wire dispatch. F0, expired or lost ownership,
  selection loss and intervening traffic prevent its use.
- [FakeBus.cpp](../../tests/support/FakeBus.cpp) and
  [FakeBus.h](../../tests/support/FakeBus.h) model byte-aligned staging,
  partial-byte PF, the supplied-address write CRC, masked TA and the
  CRC-free Read Scratchpad tail for the original part. The
  [new suite](../../tests/test_ds24b33_scratchpad.cpp) is registered with
  CMake, the host runner and checkout inventory. The export list has
  30 members.

Checkpoint SHA-256 prefixes for Memory.cpp, Session.h, FakeBus.cpp,
FakeBus.h and test_ds24b33_scratchpad.cpp are `3465d26749cb`,
`412f75a53a2f`, `ef8051c8bc71`, `2bc115932319` and `0a013a84bb82`.

## Review

2026-12-31. Rechecked the full prompt against the revised inputs and the
cases above. The earlier evidence below remains specific to its original
revision.

### History at 2026-12-27 (d689829)

The initial implementation review covered the full prompt and integrated
hunks in separate source and caller passes.

- `protocolLengths` checks offsets 30 and 31, including the CRC for
  one byte at 31, incomplete-byte PF, stale tails, masked TA and the
  absence of a read CRC. It also checks that none of the short transfers
  can obtain a page token.
- `edits` stages 52 pages across 36 requests, covering every starting
  offset, a page crossing at 00FFh/0100h, the final byte and the whole
  image. It checks full pages, neighbor preservation, both preimages,
  exact command counts and the literal 9C 6F write CRC. `readSlots`
  clocks exactly 280 Read Scratchpad slots with no subsequent CRC read.
- `preflight` refuses ambiguous 23h with zero memory traffic and
  checks every preserved neighbor, a crossing with a short grant,
  second-preimage disagreement on either page and the public write
  gate. `damagedFrames` tries all 73 short fragment counts and 296
  single-bit changes in the write CRC, raw TA/E/S and echoed page.
  `lifetime` checks single consumption, intervening F0 and reset,
  source or authority loss, finish and wrong-page use. Every fixture
  asserts zero Copy commands and unchanged simulated EEPROM.
- Checked shared staging success and failures through session cleanup
  via `ds2431_scratchpad`, `crc_and_rom`, `ds2431_program` and
  `ds2431_protection`. The two DS2431 CRC domains and control checks
  retain their previous behavior. Reran the stage 22 read and split
  block regressions in both configurations.

### Local verification

Windows x64, console Python 3.12.10, MinGW GCC 15.1.0, CMake and CTest
4.0.1. Logs in ignored `build/p23` are available for the fresh review.

- PASS for `cmake -G "MinGW Makefiles" -S . -B build/p23/<config> -DCMAKE_CXX_COMPILER=g++ -DCMAKE_CXX_EXTENSIONS=OFF -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=<config>`
  with the [workflow CXX flags](../../.github/workflows/ci.yml),
  including Debug `-fanalyzer`. Built with
  `cmake --build build/p23/<config> --config <config> --parallel 3`.
  `python -B scripts/run_host_tests.py build/p23/<config> -C <config>`
  passed 34/34 in Release and Debug, including active Release failure
  counters. Both `rom_crc_example.exe` builds ran. Initial focused
  CTest for DS24B33 staging, DS2431 staging and CRC vectors passed 3/3.
- PASS for `python -B scripts/check_package.py build/p23/pack --offline`
  using PlatformIO 6.1.19. Configured the extracted client with the
  Release flags, tests OFF and examples ON. Built with
  `cmake --build build/p23/client --config Release --parallel 2` and
  ran `ctest --test-dir build/p23/client -C Release --output-on-failure --no-tests=error`
  (1/1) and the packed ROM example.
- PASS for `python -B build/p23/api/scripts/check_doxygen.py` in a
  fresh byte-checked 37-file copy. Corrected the copy setup to include
  the script imports after the first attempts failed before generation.
  Doxygen 1.13.2 verified 11 headers, 712 declarations, three links and
  nine negative cases.
- BLOCKED for the workflow sanitizer configuration. Local MinGW
  lacks `libasan` and `libubsan`; CMake's compiler link check failed.
  This reproduces the stage 22 toolchain limitation. Repeat with those
  runtimes when available.
- PASS for `python -B scripts/test_check_promptset.py` (269 prompt
  cases plus host registration, export and source regressions),
  `python -B scripts/check_repository.py`, `python -B scripts/check_promptset.py`
  with and without `--next`, `git diff --check` and
  `git diff --cached --check`. The stage 23 handoff description
  already matches the delivered scope.

### Independent review of d689829

2026-12-27. Reviewed the 16 paths since `3085b32` and the repairs below.
No later, untracked, unrelated or sensitive additions at entry. Main was
one commit ahead of local origin/main. The ledger already marked 23
complete. The fresh AgentCore review stayed on the assigned software
stage. Rechecked the six stage 22 hashes at `736bd91`, the four repaired
hashes at `3085b32`, the five checkpoint hashes above, all 30 archived
and extracted members, both client files and 37 documentation inputs.
Rechecked the cached Rev 6 digest, Figs. 6 and 7a–b, pp. 9–13, 20, 22
and revision history on p. 24 offline. No live errata check.

**Finding and fix.** The original focused suites passed 3/3. With the
new `Fault::OmitRx`, a backend clocked the whole block and reported
success but left one output byte untouched. Zero initialization let
`takeStagedPage` succeed for either missing byte of a `00 00` write
CRC, TA2 or the last echo byte when zero was expected. The shared
DS2431 path accepted missing TA1 or a missing zero neighbor. Reproduced
all six against the checkpoint core. No copy was issued.

In [Memory.cpp](../../src/Memory.cpp), `receiveScratchpadCrc` seeds
both bytes with the raw CRC before checking the inverted reply.
`readScratchpadHeader` starts with invalid fields. `verifyScratchpad`
uses the same `primeComparison` as `readEvidence` to initialize each
echo byte to the opposite of the intended bits. Only DS2431 passes
the running Read Scratchpad CRC. DS24B33 `stageUnit` uses the admitted
profile and [stage 14](prompt_14.md) `scratchpadFrame` for range,
ending offset and CRC availability. It requires a full unit. No
public API or wire traffic changed. A backend replaying apparently
valid data remains outside the evidence these checks can establish.

**Retest.** Reread the prompt and traced both callers through failure,
single use and cleanup. The working SHA-256 prefixes for Memory.cpp,
Session.h, FakeBus.cpp, FakeBus.h, test_ds24b33_scratchpad.cpp and
test_ds2431_scratchpad.cpp are `113580e034c9`, `d5543ee236f5`,
`c4d2422fac59`, `56bad6755888`, `93a479ca5ee8` and `10c4f049aeed`.
Repeated the local commands above under ignored `build/p23-review`
with the same tools and flags.

- PASS for focused Release CTest 3/3, Release and Debug with GCC
  analysis 34/34 each and both examples. `missingEvidence` and DS2431
  `malformed` now refuse all six omissions. The intact zero CRC passes.
  `edits` now checks 55 pages in 37 requests with distinct preimages
  and a three-page crossing. `damagedFrames` covers each short count
  with both a partial transfer and a short success report. Added
  insufficient copy allowance, cancellation, an extra two idle bytes
  and expiry down to the cleanup reserve.
- PASS for a separate simulator `sweep.cpp` built with
  `g++ -std=c++17 -O2 -DNDEBUG`, Release warning flags,
  `-Iinclude -Isrc -Itests -Itests/support -Lbuild/p23-review/Release -lfake_bus_support -lOneWireEEPROM`.
  Checked all 8,448 nonempty within-page spans, the 512 CRC replies
  by left-shifting polynomial 8005h, raw TA/E/S, data, stale tail and
  idle slots. Tested 112 combinations of block limits and triplet
  support at 00FFh/0100h. Failure, cancellation, withdrawn assurance,
  replacement and revocation at each of 348 callbacks stopped all
  1,740 cases without authorization or copy.
- PASS for a fresh offline pack, 30 byte-matched members, isolated
  client 1/1, packed example and Doxygen on 37 checked inputs.
  The sanitizer configure probe again failed to link both runtimes.
- PASS for the prompt regressions, repository inventory, ledger with
  and without `--next`, working and staged whitespace and
  `git diff 3085b32 --check`. The stage 23 progress and handoff rows
  already reflect this scope. No subsequent stage started.

## Next action

Use the refreshed host handoff for stage 24. Hardware qualification remains
open.

### History at 2026-12-27 (d689829)

AgentCore owns Git writes and synchronization of the reviewed diff.
Stage 24 owns integration with actual copy dispatch, completion and
full-page verification. Retest the staging cases when connecting that
path. Under D052 the remote native, native-debug, sanitizer, package
and doxygen jobs remain unverified. Online PlatformIO CLI and SPDX
validation, SDK, physical and independent interoperability evidence,
and Q018, Q022 and Q023 remain open. Preserve merge and release gates.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"22": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"},
  "reopened": null,
  "evidence": [
    {"reference": "b4bd0e9 strict Release host 49/49 including ds24b33_scratchpad", "result": "PASS"},
    {"reference": "Original DS24B33 Rev 6 source, current stage 22 input and integrated source/caller review", "result": "PASS"},
    {"reference": "Literal scratchpad vectors, slot counts, page grants and merges, faults and token lifetime", "result": "PASS"},
    {"reference": "Release and Debug 34/34, examples and focused DS24B33 and DS2431 staging and CRC tests", "result": "PASS"},
    {"reference": "Offline pack 30 members, isolated client 1/1 and packed example", "result": "PASS"},
    {"reference": "Doxygen 1.13.2 API inventory and nine negative cases", "result": "PASS"},
    {"reference": "Prompt regressions, repository inventory, ledger and whitespace", "result": "PASS"},
    {"reference": "d689829 accepted six omitted zero bytes in DS24B33 and DS2431 scratchpad responses", "result": "FAIL"},
    {"reference": "Repaired omission cases and intact zero CRC, full span and callback sweep, focused 3/3 and both 34/34 suites", "result": "PASS"},
    {"reference": "Fresh offline archive, isolated client, examples, API documentation, repository and prompt checks", "result": "PASS"},
    {"reference": "MinGW sanitizer configuration lacks libasan and libubsan", "result": "BLOCKED"},
    {"reference": "D052 remote jobs, online CLI, SDK, physical and independent interoperability", "result": "NOT RUN"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
