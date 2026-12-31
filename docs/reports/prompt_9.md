# Prompt 9 — Implement reset, presence and ordered bit transfers

| Field | Value |
| --- | --- |
| Stage | 9 |
| Status | COMPLETE |
| Revision | b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f |
| Outputs | `reset-slots` |
| Checks | PASS |

## Evidence

### Reopened and restored on 2026-12-31

Session admission now consumes the rechecked ownership path.
electricalLimits, resetLimits and highInterval cover mixed-line margins and
recovery. wireOrder and prefixFaults retain LSB order and interrupted
counts.

Previous checkpoint 526cc25ca2d3f7717a848d3baf7096d27de19a32 used 8 at
526cc25.

At b4bd0e9 the lead's strict Windows GCC 15.2 Release suite passed 49/49
including `timing`, `reset`, `transfers`. See [shared
verification](prompt_6.md#shared-verification) for Debug and source
equivalence.

### History at 2026-12-26 (526cc25)

Reopened 2026-12-26 during the review of stages 13 and 14 at 2c74a01.
Prior acceptance at 37d4639 is retained below.
Recheck the declared pull-up and the effective final low.
Revalidated at 526cc25 in the [integrated checks](prompt_14.md#integrated-recheck).
Passed `worksheet`, `timing`, `reset`, `transfers`.

Reopened 2026-12-26 during the review of stages 11 and 12 at a201a2d.
Prior acceptance at 0a71cd1 is retained below.
The copy worksheet could omit charging current and wrap the other loads.
Revalidated at 37d4639 in the [integrated checks](prompt_12.md#integrated-recheck).
Passed `worksheet`, `timing`, `reset`, `transfers`.

Reopened 2026-12-26 during the review of stages 9 and 10 at 7935aca.
Prior acceptance at ab4c3ab is retained below.
Owner approval could conceal a participant limit violation. The
host worksheet now checks the expanded electrical ranges.
Revalidated at 0a71cd1 in the [integrated checks](prompt_10.md#integrated-recheck).
Passed `worksheet`, `timing`, `reset`, `transfers`.

Reopened 2026-12-26 during [stage 13](prompt_13.md) at 577b30f.
Previous acceptance at 3c2147e is retained below.
The worksheet understated the required sample margin and the transport
could accept idle-high time that overlapped a sampled zero.
Revalidated on ab4c3ab in the [clean native and consumer runs](prompt_13.md#checks).
`worksheet`, `timing`, `reset`, `transfers` and `master_conformance` passed.
Sample admission now includes the largest receiver margin. A final
zero limits the possible idle on single slots and exact blocks.

Started 2026-12-26 on clean main at 3b43063, synchronized
with origin/main. The [stage 8](prompt_8.md) implementation, tests and
packed client match dd59cb3. Only the checkpoint files changed afterwards.
No alternative input. Rechecked the [timing evidence](../first-profile-evidence.md#electrical-boundaries)
and the [source inventory](../device-protocol-reference.md).

First checkpoint at 557987c.
[LineWorksheet.h](../../tests/support/LineWorksheet.h) and
[LineTiming.h](../../tests/support/LineTiming.h) validate engineering
inputs before handing off [LineEnvelope](../../include/OneWireEEPROM/Transport.h).
`deriveEnvelope` checks the [test rows](../../tests/support/TestLine.h)
and calls `LineEnvelope::valid` in src/Transport.cpp. Added the matching
owner, dispatch and reply fields for the session integration.
Strict Release and analysis Debug with GCC 15.1.0, CMake 4.0.1 and Ninja 1.12.1 passed
8/8 including worksheet, timing and the original lifecycle suite.
The ROM example reported family 02 with a valid CRC. Python 3.12.10
passed repository, promptset and 269 regression cases. PlatformIO 6.1.19
matched all 21 archive members and the isolated client and example
passed. Doxygen 1.13.2 passed seven headers and 325 declarations.

### Source and reuse checks

Read ADI's published tables and checked the local PDFs with PyMuPDF
1.27.2.2 and SHA-256 against the [register](../references/sources.json).
DS2431 Rev 16 pp. 2–3, 16–18 and DS24B33 Rev 6 pp. 2–4, 14, 18–19
match the stage 3 editions and hashes. Inspected Figures 10 and 11.
Recorded the DS28E04-100 Rev 12/11 hash and checked pp. 3, 27–28,
Figures 15–16. These establish timing conditions, including the
presence fall and the rise before final idle. Keep Q015 and Q022
closed to traffic. No source copies or private evidence shipped.

Compared the [peer rows](../peer-api.md#lifecycle-transport-and-identity)
to AT21CS11 Transport.h at 7c94004 and the 24Cxx and MB85RC Config.h
files at 104dd7e and af1aba7. They match clean local 5ba8ab7, d298f17
and 3c8cad6 respectively. Kept terminal counts and explicit failure
causes. Dallas presence is separate from target identification.
Updated the internal names in the parity matrix without changing the
dispositions. No sibling timing or I²C recovery clocks adopted.

### Integrated reset-slots handoff

The integration at 3c2147e delivers the stage 9 portions of
R002, R003, R008 and R012. See the [wire contract](../architecture.md#qualified-wire-operations).

- [WorksheetOwner](../../tests/support/LineTiming.h) retains the
  reviewed sheet, waveform and one immutable result per generation.
  `validateWorksheet` covers the entire declared load. `deriveEnvelope`
  admits every applicable voltage and recovery row with expanded errors.
  The host [worksheet](../../tests/test_worksheet.cpp) and
  [timing](../../tests/test_timing.cpp) suites check stale review,
  silent peers, independent pull-up and recovery limits, startup,
  639 versus 640 ± 1 µs, 4.5 V, loaded rise, mixed populations and
  unsupported modes. The named device rows remain test data.
- [Session](../../src/Session.h) owns `resetLine`, `speed` and
  `transferBlock` in [Bus.cpp](../../src/Bus.cpp). `Bus::recover`
  confirms release and uses one reset under the original lease. A
  successful absent reset permits recovery but bars a following command.
  [reset](../../tests/test_reset.cpp) and [session_lifecycle](../../tests/test_session.cpp)
  cover the 480 µs endpoint, unknown speed, early return, failed reset,
  interrupted slot, reentry, borrowed ownership and retained quarantine.
- [TransportCall](../../src/Transport.cpp) shares `prepare`, `slot`,
  `command`, `block` and `finish`. `transferSlots` assembles bytes LSB
  first, checks the remaining slots and exit budget at every bit and
  counts each complete byte once. `transferBlock` chooses acceleration
  only before dispatch. [transfers](../../tests/test_transfers.cpp)
  checks the AN27 [RomId](../../include/OneWireEEPROM/RomId.h), Match
  frame, 136 bit failures and 17 short block prefixes on the
  [timed fake](../../tests/support/FakeBus.cpp). Discard failed RX
  storage even when physical counts are nonzero.
- The [host entry point](../../scripts/run_host_tests.py) requires all
  four new suites through CMake in the existing jobs. Updated checkout,
  registration and public document checks. No change to the 21 shipped
  paths or consumer dependencies.

### Local verification on Windows, 2026-12-26

Used the versions above, GCC C++17 without extensions, and the
[workflow](../../.github/workflows/ci.yml) flags including warnings
as errors, no exceptions and no RTTI. Repeated the checks on clean
3c2147e under ignored `build/p9/accepted`.

- Configured Ninja Release and Debug with tests and examples enabled.
  Added `-fanalyzer` for Debug. Ran `cmake --build <dir> --parallel 3`,
  `python -B scripts/run_host_tests.py <dir> -C <config>` and the ROM
  example. Both passed 10/10 and reported family 02 with a valid CRC.
- `python -B scripts/check_package.py <fresh-dir>/package` passed the
  CLI pack. Compared all 21 extracted paths and bytes directly with
  Git objects at 3c2147e. Configured and built the isolated
  client with strict Release flags and examples. CTest with
  `--output-on-failure --no-tests=error` passed 1/1 and its ROM example
  passed. `python -B scripts/check_doxygen.py` in a fresh input copy
  passed seven headers, 327 declarations, both links and nine negatives.
- Ran `python -B scripts/check_repository.py`, `scripts/check_promptset.py --next`,
  `scripts/test_check_promptset.py` and Git working and staged whitespace
  checks. Passed host registration, package, checkout and source guards
  and 269 prompt cases.
- Local sanitizer configuration BLOCKED. MinGW cannot link libasan
  or libubsan. Repeat the workflow sanitizer commands on Linux with
  both runtimes. Remote native, native-debug, sanitizer, package and
  doxygen jobs NOT RUN under D052.

## Review

2026-12-31. Rechecked the full prompt against the revised inputs and the
cases above. The earlier evidence below remains specific to its original
revision.

### History at 2026-12-26 (526cc25)

### Independent recheck on 2026-12-26

Reviewed the full [prompt](../prompts/9_reset-slots.md), 3b43063 through
69776ef and subsequent changes through 52ece8d. Parallel source and
transport reviews checked reset timing, waveform admission, slot order,
partial counts and cleanup. The original host suites passed, but the
new `electricalLimits` cases reproduced acceptance outside participant
limits when the owner's approved range was wider.

[ElectricalLimits](../../tests/support/LineWorksheet.h) now carries the
expanded supply, sink, pull-up and temperature ranges into `accepts` for
each participant, including silent peers. Checked the p. 2 tables in
DS2431 Rev 16 [source:DS2431], DS24B33 Rev 6 [source:DS24B33] and
DS28E04-100 Rev 12/11 [source:DS28E04-100]. The test rows retain separate
load approval. [Timing tests](../../tests/test_timing.cpp) also reject
61 µs slots and 1 µs recovery on the DS24B33 at 4.5 V under a standard
speed label. No worksheet fields moved into the portable core.

Both independent retests exposed `copyLine` rounding 2,200,001 mΩ down
to 2,200 Ω. Reproduced the failure and rounded both interval ends
outward in [TestLine.h](../../tests/support/TestLine.h). The source
review passed nine values per profile including UINT32_MAX. The
consumer review passed 40 cases with and without a peer. Both
verified blobs 019890f and 30e39ec and reported no remaining gaps.

### Earlier review

Reread the [full prompt](../prompts/9_reset-slots.md) against the base
through the integrated diff. Independent read-only reviewers worked
concurrently on 557987c plus the implementation and regression tests.

- The first integrated reset test expected an extra quarantine event.
  Stuck busy already latches Uncertain. `failedReset` now checks that
  state and the absence of another callback.
- Both reviewers reproduced invalid envelope acceptance by the raw
  checked path and early unlock on implausibly short failed callbacks.
  Reproduced before repair in [qualifiedCallbacks](../../tests/test_transport.cpp).
  Moved admission to `routeTiming` and verified live APU in `open`.
  `minimumWireUs` now checks elapsed time against measured reset,
  recovery, complete prefixes and final bit low, even on failure.
  Preserve the original cause, quarantine and retain the lease on
  contradictory time evidence.
- The timing review found missing sample margins, order-dependent
  duplicate participant rows and a short single-part reset-high bound.
  Added regressions for all three and corrected the intersection.
  The independent retest matched 162,360 combinations of population,
  supply, preceding recovery, uncertainty and reset or presence timing,
  plus 36 final-slot boundaries.
- The session review found the overlapping 15–75 and 60–300 µs
  presence pulses, inconsistent samples on interrupted callbacks and
  lost block counts. Reproduced and fixed with the latest release bound,
  terminal sample checks and explicit prefix faults. The independent
  retest included 32 owner and clock-wrap cases under both lease modes.
  A follow-up exposed missing write-low accounting on a failed three-slot
  triplet and a malformed TX overcount. Reproduced both in
  `qualifiedCallbacks`. Use the shortest possible direction write on
  lost samples and clamp the index to the requested buffer. All 22 slot,
  block and triplet probes plus the overcount retest passed on
  src/Transport.cpp blob ce00d85. Original stage 6–8 clients still pass.

## Next action

Use the refreshed host handoff for stage 10. Hardware qualification remains
open.

### History at 2026-12-26 (526cc25)

Stage 14 supplies the exact profiles. Stage 55 owns physical timing.
The [audit](prompt_13.md) closes the host review only.

### Previous handoff at 3c2147e

[Stage 10](../prompts/10_rom-search.md) can use `Session::resetLine`
and `transferBlock` in one open session. Extend the guarded slot and
`TransportCall::triplet` paths for search. Keep bare transport fixtures
out of bus operations. [Stage 14](../prompts/14_exact-profiles.md)
supplies profile limits in the same `LineEnvelope` type.
[Stage 55](../prompts/55_bench-protocol.md) can reuse the host worksheet
for owner qualification. No target, hardware or interoperability result.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"8": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"},
  "reopened": null,
  "evidence": [
    {"reference": "b4bd0e9 strict Release host 49/49 including timing, reset, transfers", "result": "PASS"},
    {"reference": "2026-12-26 integrated retest at 526cc25 including worksheet timing reset transfers", "result": "PASS"},
    {"reference": "Wrapped peer and board load in copyLine before repair", "result": "FAIL"},
    {"reference": "2026-12-26 integrated retest at 37d4639 including worksheet timing reset transfers", "result": "PASS"},
    {"reference": "Participant limits and fractional resistance before fixes", "result": "FAIL"},
    {"reference": "2026-12-26 integrated retest at 0a71cd1 including worksheet timing reset transfers", "result": "PASS"},
    {"reference": "2026-12-26 stage 13 clean retest and independent checks at ab4c3ab", "result": "PASS"},
    {"reference": "Stage 8 implementation compared to dd59cb3", "result": "PASS"},
    {"reference": "Electrical worksheet and timing checkpoint 557987c", "result": "PASS"},
    {"reference": "Initial reset trace and independent timing and callback counterexamples", "result": "FAIL"},
    {"reference": "Repaired route, pulse, release and terminal count cases with independent retests", "result": "PASS"},
    {"reference": "Release and analysis Debug, 10 host suites each and ROM examples", "result": "PASS"},
    {"reference": "PlatformIO, packed client, public API and repository checks", "result": "PASS"},
    {"reference": "MinGW sanitizer link requires libasan and libubsan", "result": "BLOCKED"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
