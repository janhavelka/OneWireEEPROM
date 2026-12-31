# Prompt 45 — Implement bounded overdrive entry and recovery

| Field | Value |
| --- | --- |
| Stage | 45 |
| Status | COMPLETE |
| Revision | 2c77ef9917e35a75dc36f2195a11adfbd123790b |
| Outputs | `overdrive` |
| Checks | PASS |

## Evidence

### Integrated checks on 2026-12-31

Both host traces introduced in `6da58e3` last changed at `1489b7e`.
[Host verification](prompt_30.md) includes the private test alone and
with ID 8. Later component discovery and PlatformIO checks change
neither transition. This adds no target or physical capability.

### Earlier checkpoint at b4bd0e9

2026-12-31. The original checkpoint used b4bd0e9
plus the uncommitted changes described here. Git and shared records belong
to the lead. [26](prompt_26.md) supplied `audit-core` and `profile-selection`.
Compared its handoff with the current tree. The later memory helpers and
distribution guards leave the standard registry and selection rules intact.
No alternative prerequisite. The public driver, compiled parts, console,
installed library and firmware remain standard-only.

The default-off CMake option `ONEWIRE_EEPROM_OVERDRIVE` requires checkout
tests. Only the native `overdrive` executable compiles the existing source
list and fake with `OWE_OVERDRIVE_TRACE`. Its private
[Transition.h](../../tests/overdrive/Transition.h) and
[Transition.cpp](../../tests/overdrive/Transition.cpp) implement
`planTransition` and `Session::transition`. Call with a fresh session and
one immutable reviewed line covering the whole permitted population.
The bus borrows its initial envelope through teardown. Supply the owner's
exact target and original deadline. A scan cannot exclude silent peers.
No memory command, copy, reusable selection or grant results.

- `45:dual-speed` uses a full standard reset, retiring even a previously
  fast peer. Match sends 69h at standard speed then all 64 ROM bits fast.
  A mismatch alone would not clear a prior fast flag. Skip sends 3Ch and
  moves all capable peers, requiring explicit broadcast approval when shared.
  Both paths use fast reset and directed F0h Search, then fast reset and full
  55h Match. Return requires a controller change and full standard reset.
- `45:overdrive-only` uses a dedicated simulated DS28E05 line at 3.3 V.
  Switch before any wire traffic. Use the same fast Search and Match.
  Parking the controller at standard issues no standard reset. Recovery
  on this line uses a fast reset only. The sheet supplies a sample window
  and reset-high time without individual presence edge limits.

The shared [session](../../src/Session.h) uses `openSession`, `resetLine`
and `finishSession` in [Bus.cpp](../../src/Bus.cpp), `checkTarget` and
`selectRom` in [Search.cpp](../../src/Search.cpp), and the checked
`TransportCall::setSpeed` in [Transport.cpp](../../src/Transport.cpp).
The fake advances the master generation on each speed change and quarantine. A stale
cursor cannot cross a round trip. On interruption stop before another
slot and retain the reservation through quarantine. Explicit `Entry::Recover`
requires fresh admission using the retained key. It checks release and
resets under one lease. Reinitialize before further access. A borrower
never unlocks. No change can interrupt staging in this closed operation.

[Timing.h](../../tests/overdrive/Timing.h) extends the worksheet and
waveform intersection in `tests/support/LineWorksheet.h` and `LineTiming.h`.
One live ID covers both speed reviews. Check the synthetic edge clock
separately from microsecond deadlines. Fixture IDs 1–7 below are local
timing data only. Checked ADI public tables and ROM diagrams via the
[datasheet inventory](../device-protocol-reference.md#datasheet-inventory)
and [source register](../references/sources.json) for editions, URLs and
available digests. Web views supplied no independent binary hash.

| ID | Source and pages | Timing evidence |
| --- | --- | --- |
| 1 | DS2431 Rev 16 pp. 2–4, 13–18 | Mixed reset high, 69h and 3Ch, pre-reset recovery and zero fast programming offset |
| 2 | Original DS24B33 Rev 6 pp. 2–4, 14–19 | 640 or 960 µs maximum with 5 or 10 µs preceding recovery, Fig. 9b prior OD flag |
| 3 | DS28E04-100 Dec 2011 pp. 2–3, 24–28 | At or below 4.5 V require 504 µs standard and 53 µs fast minima |
| 4 | DS28E07 Rev 7 pp. 2–4, 17–19 | 3 V minimum, 3 µs fast slot recovery |
| 5 | Original DS28EC20 Rev 10 pp. 3–4, 19–23 | Fast operation restricted to 4–5.25 V table |
| 6 | DS28E54 Rev 2 pp. 3–5, 12, 15–18 | Startup, full-range reset and slot windows |
| 7 | DS28E05 Rev 3 pp. 2–3, 11–14 | Dedicated fast line, Search and Match, 8–10 µs presence sample |

[Tests](../../tests/overdrive/test_overdrive.cpp) use `FakeBus.cpp` and
`FakeBus.h`. `traceEntry` compares each LSB-first slot, search pair and
direction, peer state, lease, counts and clock wrap. `worksheets` and
`resetWindows` exercise uncertainty, 80 and 480 µs, every integer
81–479 µs, mixed supply and conditional windows. `admission`, `cursor`,
`interveningSearch`, `borrowedLease` and `interruptions` cover stale
evidence, rejected Resume, missing presence, timeout and failed return.
`copyAdmission` reuses passive `estimate` with the DS2431 A2+ requirement
and fast origin. Q022 lacks ADI clarification of the DS24B33 legacy
threshold. Q023 lacks the release-to-floor limit for a switched zero
offset. Both shortcuts remain disabled.

### Local checks

Windows, Python 3.13.12, CMake 4.2.1, Ninja 1.13.2, GNU C++ 15.2.0.
Clean Release builds passed 49/49 host tests by default and 50/50 with
overdrive traces enabled. Both offline examples passed. The original
check failures concerned the pending central records below.
The native job in `.github/workflows/ci.yml` exercises both builds.
`scripts/run_host_tests.py` requires the enabled test and
`scripts/check_repository.py` tracks its checkout sources.

Compared the resulting Bus, Search, Transport, Driver and Memory objects
byte for byte against the base sources and private session header built
using `g++ -std=c++17 -Iinclude -O3 -DNDEBUG -fno-exceptions -fno-rtti -c`.
All five matched in both builds. The two static libraries differ only
in archive timestamps.

From the repository root, `python scripts/check_promptset.py --next`
passed before edits. The queue suggested 30. Stage 45 was explicitly
assigned, and the prerequisite revision is an ancestor of the base.
The two clean builds used the commands below. Neither enabled DS28E07.

~~~powershell
cmake -S . -B build/host -G Ninja -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release "-DCMAKE_CXX_FLAGS=-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -fno-exceptions -fno-rtti"
cmake --build build/host --parallel 3
python scripts/run_host_tests.py build/host
.\build\host\rom_crc_example.exe
cmake -S . -B build/fast -G Ninja -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release "-DCMAKE_CXX_FLAGS=-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -fno-exceptions -fno-rtti" -DONEWIRE_EEPROM_OVERDRIVE=ON
cmake --build build/fast --parallel 3
python scripts/run_host_tests.py build/fast
.\build\fast\rom_crc_example.exe
~~~

`cmake -S . -B build/audit/refuse -G Ninja -DONEWIRE_EEPROM_OVERDRIVE=ON`
rejected the option without host tests as intended. `git diff --check`
and `git diff --cached --check` passed. `python scripts/check_repository.py`
and `python scripts/check_promptset.py` each reported only
`REPORT_UNEXPECTED` for 45 in the checkout. The lead reserved the
central records. Both checks passed on an isolated copy under
`build/audit/integrated` with the two rows from `build/audit/record.md`
applied. The copy has no Git metadata. Repeat on the integrated commit.

Remote CI deferred by D052. WSL, PlatformIO, ESP-IDF and Doxygen NOT RUN
by assignment. Neither ESP-IDF GPIO nor Arduino GPIO has a reviewed
fast route. No physical tests, interoperability or qualification.

## Review

Full prompt rechecked on 2026-12-31 against the integrated tree.
The independent recheck accepted both traces at `1489b7e` after
peer consistency, emitted reset duration, subminimum presence and
edge alignment regressions passed. Only `OWE_OVERDRIVE_TRACE` enables
the session, search, transport and fake extensions. Standard calls
retain their original timing and selection rules.

### Prior review at b4bd0e9

Reread the complete stage against the base and working changes. A fresh
read-only reviewer of this diff found three issues. The original DS28EC20
can sample at 2.27 µs but must complete read initiation plus rise by
2 µs. The separate check in `accepts` now rejects a 2 µs low followed by
100 ns rise. Quarantine calls `FakeBus::invalidate` to retire the master
generation even when Skip reaches the devices before a failed speed
callback. `TransportCall::finish` retains the interlock on failed recovery
setup, including a lost selection reply after confirmed release.
The focused suite passed with the boundary, saved cursor and failed
recovery cases, including borrowed ownership and `Bus::recover`. A second
fresh read-only review found no remaining defect in those repairs.

### Integration, 2026-12-31

The lead reviewed the full diff and merged it after a1fab13. Stage 26
was restored at b4bd0e9, the base of this work, with the same handoff.
The input record now names that revision instead of 612d98c. Clean
builds of the merged source passed 49/49 by default and 50/50 with
overdrive traces enabled, with the console replay in both. Acceptance
was pending at that checkpoint.

### Transition retest, 2026-12-31

On a9897ad plus the repair, `Wire::reset` uses the emitted interval.
`resetWindows` observes peers before cleanup, including inverted entry
and exit pulses, silent unknown speed through a short reset and the
DS28E04-100 supply boundary. Review also caught false presence below
48 or 53 µs. `parkedController` verifies that `TransportCall::prepare`
blocks wire callbacks before Direct and after parking. `worksheets`
rejects fractional standard edges on the shared 2.5 MHz sequencer and
accepts aligned edges. The three regressions failed before repair,
passed together and failed separately when each fix was removed in a
scratch build. Strict Release passed 50/50 by default, 51/51 with either
option alone and 52/52 together, plus four console replays. Default Bus,
Search, Transport, Driver and Memory objects matched a9897ad byte for
byte. Both transition scopes remain host simulations.

## Next action

Stage 65 must integrate and retest each profile and backend.
Real overdrive remains disabled.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"26": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"},
  "reopened": null,
  "evidence": [
    {"reference": "2026-12-31 integrated review at 2c77ef9, overdrive alone and combined, 51/51 and 52/52", "result": "PASS"},
    {"reference": "tests/overdrive/test_overdrive.cpp focused native traces", "result": "PASS"},
    {"reference": "Clean strict Release host 49/49 and fast 50/50, offline examples", "result": "PASS"},
    {"reference": "2026-12-31 transition regressions, four host suites and console replays, default object comparison, repository and promptset checks", "result": "PASS"},
    {"reference": "Isolated repository and promptset checks with proposed records", "result": "PASS"},
    {"reference": "1489b7e independent transition recheck", "result": "PASS"}
  ],
  "scope": {
    "45:dual-speed": "1489b7e056a2c6da98d9359e665a7495bdb7b139",
    "45:overdrive-only": "1489b7e056a2c6da98d9359e665a7495bdb7b139"
  },
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
