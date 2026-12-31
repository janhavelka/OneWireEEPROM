# Prompt 16 — Read ordinary DS2431 memory with exact bounds

| Field | Value |
| --- | --- |
| Stage | 16 |
| Status | COMPLETE |
| Revision | b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f |
| Outputs | `ds2431-read` |
| Checks | PASS |

## Evidence

### Reopened and restored on 2026-12-31

Rechecked source continuity after the health fix. paired, disagreement,
lostClosingSearch and borrowed distinguish received bytes from validated
prefixes across offset 7. A lost target or stale buffer earns no
corroboration.

Previous checkpoint 526cc25ca2d3f7717a848d3baf7096d27de19a32 used 15 at
526cc25.

At b4bd0e9 the lead's strict Windows GCC 15.2 Release suite passed 49/49
including `ds2431_read`, `ds2431_evidence`, `read_blocks`. See [shared
verification](prompt_6.md#shared-verification) for Debug and source
equivalence.

### History at 2026-12-26 (526cc25)

Reopened 2026-12-26 during the review of stages 13 and 14 at 2c74a01.
Prior acceptance at 37d4639 is retained below.
An explicit binding or authority loss at unlock could retain read credit.
Revalidated at 526cc25 in the [integrated checks](prompt_14.md#integrated-recheck).
Passed `ds2431_read`, `ds2431_evidence`, `read_blocks`.

Reopened 2026-12-26 during the review of stages 11 and 12 at a201a2d.
Prior acceptance at 0a71cd1 is retained below.
Read traces depend on the fake distinguishing search from reselection.
Revalidated at 37d4639 in the [integrated checks](prompt_12.md#integrated-recheck).
Passed `ds2431_read`, `ds2431_evidence`, `read_blocks`.

Reopened 2026-12-26 during the review of stages 9 and 10 at 7935aca.
Prior acceptance at 7b7a050 is retained below.
Each read uses the shared target check before and after the frame.
Revalidated at 0a71cd1 in the [integrated checks](prompt_10.md#integrated-recheck).
Passed `ds2431_read`, `ds2431_evidence`, `read_blocks`.

Started on clean synchronized main at 52ece8d. Opened the
[stage 15 prompt](../prompts/15_driver-lifecycle.md), [report](prompt_15.md),
Driver.cpp and test_driver_health.cpp at be277f1. Only closure documentation
changed since the producer. No alternative inputs.

### ds2431-read handoff

The [stage 3 traces](../first-profile-evidence.md) and
[protocol reference](../device-protocol-reference.md) use the
[DS2431 data sheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=7)
[source:DS2431], 19-4675 Rev 16, May 2021. Rechecked the published
text against Fig. 5 on p. 7, Fig. 7b and Read Memory on pp. 11–12,
pp. 21–22 and revision history through p. 27. The stage 3 file has
SHA-256 `17faab651646bde679172e60068bcfe7b4471cda3bcb4e0f59b1bb5cb2141e98`.
No new binary comparison or electrical measurements.

- [OneWireEEPROM.h](../../include/OneWireEEPROM/OneWireEEPROM.h) exposes
  Bus, Driver, Config, Status, ReadResult and the new
  [ReadBuffer and MemoryRead](../../include/OneWireEEPROM/Memory.h).
  [Driver::read](../../include/OneWireEEPROM/Driver.h) is synchronous.
  The caller owns the source, authority, disjoint destination and scratch,
  lease policy and microsecond deadline. See the [usage example](../../README.md#reading-ds2431-ordinary-bytes).
- [Profile.cpp](../../src/Profile.cpp) enables ordinary reads for original
  DS2431 A1, A2+ and established originals with unknown marking. D031
  bars ambiguous 2Dh, even for one byte. Inventory, DS24B33 planning
  and separate control planning remain available. No writes or controls
  run. Factory contents are undefined. Under D029 even matching FF bytes
  leave erasedByte unknown, with no initialization rights or D027 history.
- [Memory.cpp](../../src/Memory.cpp) uses planMemory, checkRange,
  nextUnit and the existing storage and grant checks. Share checkBinding
  with [Driver.cpp](../../src/Driver.cpp). Live checks start under the
  opening deadline before acquisition. One [Session](../../src/Session.h)
  holds the initialized master generation and target through finishSession
  and accounts once through track. [Bus.cpp](../../src/Bus.cpp),
  [Search.cpp](../../src/Search.cpp) and [Transport.cpp](../../src/Transport.cpp)
  retain standard reset, full Match, ordered slots, live checkpoints
  and separate cleanup. No additional poll outside a callback budget.
- readRange uses acquireRead directly or twice through readEvidence.
  Each acquisition runs checkTarget, selectRom, readFrame via
  transferSelected and transferBlock, then confirmTarget. TX is
  Search F0h, Match 55h plus eight ROM bytes, F0h TA1 TA2 and closing
  Search F0h, all low bit first. The three resets and search triplets
  are separate from the 14 transmitted bytes. There is no payload CRC.
  Raw data cannot support a skip, preservation or change.
- One contiguous raw request uses one frame across block, row and
  page boundaries. Corroboration needs authority over every full row,
  16 scratch bytes and two independently addressed frames per row.
  Compare all eight bytes, then copy only the requested slice. A
  conflicting row stops with ConflictingReads and a row-relative
  comparison index. Never retry or vote. Counts include failed frames.
  Valid prefix and failed ranges use caller bytes. Unknown origin
  withholds credit for the incomplete acquisition. Cleanup failure
  alone retains a checked prefix for diagnostics. Publish no failed call.

### Traces and peer checks

[Test provenance](../../tests/README.md#ds2431-ordinary-reads) maps
the three new public-header clients to the source. The opt-in ReadImage
in [FakeBus](../../tests/support/FakeBus.cpp) responds only after Match.
Expectations use literal commands and independent callback counts.

| Test | Result |
| --- | --- |
| [ds2431_read](../../tests/test_ds2431_read.cpp) | PASS at 0, 127, 31/32, full image and partition crossings. Empty at 128 succeeds silently. Reject overflow, invalid storage, controls, unsupported profiles and missing authority. Removal before or during data with a responding peer can yield 128 received and zero valid. Raw bit corruption can pass. |
| [read_blocks](../../tests/test_read_blocks.cpp) | PASS for bytes 7–8 under one loan. Two searches, one Match, one header and two one-byte receives cost 137 ordinary callbacks. Failing RX two credits zero of one received. Closing search failure credits zero of two. A failed acquired unlock reports two checked bytes, fails the call and requires recovery. |
| [ds2431_evidence](../../tests/test_ds2431_evidence.cpp) | PASS for two requested bytes at 34, extent 32–39, 28 TX, 16 RX and two valid. Deny a seven-byte grant. All 64 second-frame flips stop before the available matching third response. Partial, missing, stale and cancelled responses fail. All-FF image uses 32 acquisitions and 256 RX. |

Rechecked the [peer rows](../peer-api.md) and [source pins](../prompts/SOURCE_MAP.md)
read-only. Local sibling trees were clean. No sibling code or dependency
was added.

| Pin and local tip | Adaptation and test |
| --- | --- |
| AT21CS11 7c940041 / 5ba8ab7c | readEeprom and reads_identity_speed informed ds2431_read range and profile refusals. Keep standard Dallas slots and ROM checks. Speed extensions belong to 45. |
| 24Cxx 104dd7e3 / d298f17 | EEPROM24Cxx and BlockingMemory read plus synchronousReadContracts informed empty-at-end and split reads. read_blocks requires full acquisition evidence before credit. No current address or I²C rules. |
| MB85RC af1aba71 / 3c8cad6 | read and TypedMemory readBytes informed explicit storage and bounds. ds2431_evidence distinguishes disagreement between acquisitions from verifyDetailed comparison against expected bytes. Public verification belongs to 27. |

### Local checks

Tested the stage 16 diff over 52ece8d in a separate source copy under
`build/p16/scoped` to exclude concurrent cursor and timing edits.
Also ran both configurations in the shared workspace. Repeated both
native builds, documentation, package, client and repository checks
on a fresh Git export of 7b7a050 in `build/p16/accepted`. Compared all
29 extracted files byte for byte with that Git tree and compiled the
README fragment with the archive headers using `g++ -std=c++17 -fsyntax-only`.
Windows x64,
Python 3.12.10, GCC 15.1.0, CMake 4.0.1 and Ninja 1.12.1.

- PASS in Release and Debug, 28/28 each including the 25 earlier
  suites and standalone CRC clients. Used
  `cmake -G Ninja -S . -B <dir> -DCMAKE_CXX_COMPILER=g++ -DCMAKE_CXX_EXTENSIONS=OFF -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=<config>`
  with [strict workflow warnings](../../.github/workflows/ci.yml),
  `-fno-exceptions -fno-rtti` and Debug `-fanalyzer`. Ran
  `cmake --build <dir> --parallel 3`,
  `python -B scripts/run_host_tests.py <dir> -C <config>` and the ROM example.
- PASS for `python -B scripts/check_package.py <dir>/package` with
  PlatformIO 6.1.19. Same 29 shipped paths. Isolated Release client
  1/1 via `ctest --test-dir <dir>/packed -C Release --output-on-failure --no-tests=error`
  and packed example passed. PASS for `python -B scripts/check_doxygen.py`
  in a fresh input copy, Doxygen 1.13.2, 11 headers, 637 declarations,
  both links and nine negative fixtures.
- PASS for `python -B scripts/check_promptset.py --next`,
  `python -B scripts/check_repository.py`, `git diff --check` and
  `git diff --cached --check`. The updated
  `python -B scripts/test_check_promptset.py` passed registration
  including missing-suite negatives, export and source checks, and
  269 prompt, evidence and resume cases.
- BLOCKED locally for ASan and UBSan. MinGW lacks libasan and libubsan
  at `build/p16/sanitizer`. No local WSL. Rerun the workflow sanitizer
  configuration with those runtimes on Linux. Remote CI NOT RUN under
  D052. No SDK, physical or interoperability evidence.

## Review

2026-12-31. Rechecked the full prompt against the revised inputs and the
cases above. The earlier evidence below remains specific to its original
revision.

### History at 2026-12-26 (526cc25)

Reread the [full prompt](../prompts/16_ds2431-read.md) against the
integrated changes. Separate contributors worked on the fake, raw
client and paired client. Two fresh reviewers independently examined
wire ownership and budgets, and caller evidence and silicon boundaries.

| Reproduced issue | Fix and regression |
| --- | --- |
| The first split estimate budgeted 16 slots instead of two RX callbacks | Count the F0 block ceiling once per frame. read_blocks now passes both loan and acquired limits. Existing unsplit and slot-only tests pass. |
| Dropping the first response into a different buffer could reuse prior contents | Initialize the first image and complement it into the second before reception. staleFirst and staleBuffer reject the dropped and partial fixtures. |
| A prior error or cancellation masked source loss at unlock | Latch loss independently through cleanup and evaluate identity and authority before cancellation. staleAfterFailure preserves the first cause and counts while clearing all credit. |
| A missing reservation just before unlock left the prefix intact | Distinguish broken ownership from ordinary release failure. lostReservation and cleanup exercise both outcomes. |

Disposable wire checks passed 13 focused suites, 2,688 timing cases,
48,664 single-fault cases and 18 terminal ownership checks on retest.
The client review passed ten focused suites and 28,995 cases, including
all 2,176 previously failing combinations in the 7,616-case fault matrix.
The implementation requires truthful callbacks and current owner records.
A backend returning fabricated matching data, repeated identical faults
or a disconnect missed by both probes and owner can evade detection.
No remaining software blocker identified for this stage.

## Next action

Use the refreshed host handoff for stage 17. Hardware qualification remains
open.

### History at 2026-12-26 (526cc25)

[Stage 17](../prompts/17_ds2431-controls.md) owns the separate control
row 0080h–0087h. Reuse Session::readEvidence, with two disjoint images,
under the caller’s single reservation. Keep ordinary bounds intact and
rerun these three clients. Stages 19–20 own preservation and verification.
At [22](../prompts/22_ds24b33-read.md) repeat the borrowed one-byte block
and closing-search failures across 31/32 for the original DS24B33.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"15": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"},
  "reopened": null,
  "evidence": [
    {"reference": "b4bd0e9 strict Release host 49/49 including ds2431_read, ds2431_evidence, read_blocks", "result": "PASS"},
    {"reference": "Source loss at unlock at 2c74a01 and malformed source-loss replies at 36df6c1", "result": "FAIL"},
    {"reference": "2026-12-26 integrated retest at 526cc25 including ds2431_read ds2431_evidence read_blocks", "result": "PASS"},
    {"reference": "2026-12-26 integrated retest at 37d4639 including ds2431_read ds2431_evidence read_blocks", "result": "PASS"},
    {"reference": "2026-12-26 integrated retest at 0a71cd1 including ds2431_read ds2431_evidence read_blocks", "result": "PASS"},
    {"reference": "Input verification at 52ece8d", "result": "PASS"},
    {"reference": "Initial split estimate, stale image and late loss regressions", "result": "FAIL"},
    {"reference": "Native, package, Git byte comparison, API and repository checks at 7b7a050", "result": "PASS"},
    {"reference": "Independent wire and client retests after fixes", "result": "PASS"},
    {"reference": "Missing MinGW libasan and libubsan", "result": "BLOCKED"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
