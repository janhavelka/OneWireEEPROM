# Prompt 47 — Handle DS28E04-100 address inputs and isolate PIO commands

| Field | Value |
| --- | --- |
| Stage | 47 |
| Status | PARTIAL |
| Revision | ceb16093eb847d11614c7653e0aed5eb5815a4de |
| Outputs | `ds28e04-100` |
| Checks | BLOCKED |

## Evidence

2027-01-01. The revision is the inspected base. Scope rows identify
the uncommitted diff for the standard-speed Maxim DS28E04-100 on the
synthetic native transport. [Audit 26](prompt_26.md) supplied the core
at `b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f`. Reviewed the subsequent
optional registry, grant and scratchpad extensions at this base.
No hardware, qualification, SDK or independent interoperability claim.

### Source and admission

[Maxim 19-6134 Rev 12/11](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E04-100.pdf)
[source:DS28E04-100], 37 pages, manufacturer PDF read online. The
[registered hash](../references/sources.json) is prior evidence. No
fresh digest or local copy. The text extraction omitted diagrams on
pp. 17–19. The command descriptions on pp. 20–24, register definitions
on pp. 9–11 and CRC rules on p. 30 supply the PIO framing independently.

- pp. 2–4 and 27–29. Require the reviewed timing and load envelope,
  including the 504 µs reset and 67 µs presence-sample minima through
  4.5 V. Use 480 and 64 µs minima only above that voltage. Keep the
  2 ms library startup policy. Multiple declared devices require extended
  recovery or active pull-up. Require the owner's peer load at actual
  address wiring because the table gives IL with open address inputs.
- Under OWE-D033 require the actual power declaration on each edit.
  Parasite copies use 1000 µA, 2800 mV or the higher operating floor,
  10 ms starting 5 µs after the final E/S rising edge. VCC copies require
  separate owner proof of VCC equal to VPUP under load and conservatively
  retain the full IO margin (p. 13). The owner maintains authorization
  and generation evidence through cleanup. A sample cannot prove supply
  continuity. No pulse without independent VCC continuity for its whole
  duration, up to 1000 ms, including after the call returns.
- pp. 6, 23–24 and 30. The fixed high bit of the address byte is zero.
  Only A0–A6 become ones in the local CRC copy. Check the original
  ROM against a predeclared device and independent wiring evidence.
  No family fallback or change to `romCrcValid`.

### Delivered operations

- `src/Profile.cpp`, `src/Ds28e04.h` and `include/OneWireEEPROM/Profile.h`
  register ID 13, bit 5, through the default-off DS28E04 option and
  both existing `clientSelection` checks. The build, package, client,
  native runner and trace tables include the selection. No fast-mode
  implementation. See [the user guide](../optional-profiles.md#optional-ds28e04-100).
- **discovery, target**. `Bus::bind` checks the borrowed `ExternalRom`
  list in the DS28E04 `LinePart` before inventory. `Session::searchPass`, `checkTarget` and
  `selectRom` in `src/Search.cpp` retain the raw bits. A changed observed
  address or missing directed ordinary target retires the claim.
- **read, controls, program**. Figs. 5, 8 and 9-1 through 9-3, pp. 7–8,
  12–16, 20 and 30. `Driver::read`, `readPageControls` and `write` share
  `Session::readEvidence` in `src/Memory.cpp`. Raw F0 is separate.
  Corroborate each page and the full register page twice. The profile's
  protection block size drives `nextUnit` and `protectionScope`.
  `readPreimages` and `checkPageControls` refuse closed pages before any
  staging. `stageUnit` verifies both inverted CRCs, TA, E/S and all 32
  bytes. `stageAndCopy` requires powered authorization and AAh completion.
  `verifyUnit` pairs fresh F0 readbacks. No extended read, protected
  refresh, permanent protection change or emulated write route. The
  nonvolatile controls are inspection and ordinary-edit gates only.
- **conditional, settings, activity, samples**. The dedicated API in
  `include/OneWireEEPROM/Ds28e04.h` and `src/Ds28e04.cpp` uses
  `Driver::estimatePio` and `Driver::pio` under one original job.
  Directed ECh checks one previously declared target. PORL set or
  unread leaves that response unfiltered. F5 frames cover the opcode
  only on the first frame and restart the CRC at every 32 samples.
  Neither live activity nor PIO CRCs supply EEPROM evidence.
- **write-outputs, pulse, reset-activity**. Require both affected
  channels for 5Ah and C3h and coverage of the selected pulse
  channels. A5h is available only through Pulse. Pair VCCP reads before
  and after, check confirmation and keep a possible effect on failure.
  Verify written levels against the output latches independently of the
  live pin sample.
- **write-mask, write-polarity, write-control, clear-porl**. Compare
  paired settings before and after each separate CCh write. Explicitly
  permit POR evidence loss on any write to 0225h. ClearPorl preserves
  CT and PLS. Conditional discovery never writes a register.

### Checks

Windows, Python 3.13.12, CMake 4.2.1, Ninja 1.13.2, MinGW GCC 15.2.0.
Set TEMP and TMP to the checkout's `build/tmp`. For each D and option
list use the following commands at the root.

~~~sh
cmake -G Ninja -S . -B D -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Release "-DCMAKE_CXX_FLAGS=-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -fno-exceptions -fno-rtti" -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON OPTIONS
cmake --build D --parallel 3
python scripts/run_host_tests.py D
python scripts/check_console_replay.py D/console_host.exe PROFILES
./D/rom_crc_example.exe
~~~

For each listed part append `-DONEWIRE_EEPROM_PROFILE_<part>=ON` to
OPTIONS. For each numeric ID append `--profile <id>` to PROFILES in
order. These results predate the join. For replay on the joined tree
put ID 6 before 8 and 9. Only the combined build adds `-DONEWIRE_EEPROM_OVERDRIVE=ON`.

| D | Parts | IDs | Host tests | Replay and example |
| --- | --- | --- | --- | --- |
| build/verified-default | none | none | 55/55 | PASS |
| build/final-e04 | DS28E04 | 13 | 55/55 | PASS |
| build/final-all | DS28E07 DS2433 DS24B33A DS2430A DS28EC20 DS28EC20A DS28E04 TMF0008 TMF0020 TMF0064 | 8 9 6 10 11 12 13 16 17 18 | 59/59 | PASS |

The clean default rerun supersedes the earlier build that overlapped
the mixed-power correction. The last mixed-only test addition compiles
only with DS28E04 and DS28EC20A together.

Local handoff harness `python build/audit/external.py build/ext-final`
passed four CTest clients and 29 expected rejections. It uses
`scripts/test_distribution.py` and `scripts/check_package.py` for the
member check, source guards and compile inventories. Both the package
client and an outside source-list consumer ran with DS28E04 alone
and combined. Invalid selection and omitted definitions were rejected.
`python -B scripts/test_check_arduino.py ArduinoChecks.test_providers`
passed on the synthetic provider fixture.

`python scripts/check_promptset.py --next` passed before editing.
The general queue suggests 40. The assigned stage depends only on 26.
`python scripts/check_repository.py` and `python scripts/check_promptset.py`
passed before adding this report. Both report `[REPORT_UNEXPECTED] 47`
in the handoff because the lead owns the two shared ledger edits.
In an isolated copy with only those proposed rows applied, both pass
(`python build/audit/check_handoff.py`). This copy has no Git history.
Verified the audit ancestor separately against the base.
`python scripts/test_check_promptset.py` passed the host runner,
package and source fixtures and 282 metadata, evidence and resume checks.
`git diff --check` and `git diff --cached --check` passed.

NOT RUN by assignment — WSL builds, sanitizers and analysis, PlatformIO
packing, ESP-IDF, Doxygen and hardware. Remote CI deferred under OWE-D052.
No archive identity or evidence from an unverified source revision.

## Review

Reread stage 47 and reviewed the working diff. A fresh read-only
review found a directed probe accepting a changed address of 7Fh
while leaving the old claim active. Reproduced and applied the same
serial comparison to directed passes as to inventory. Extended admission
to reject minimum unassisted recovery for two declared devices and
missing peer current. Reproduced loss of presence between ordinary and
conditional searches incorrectly leaving the binding online. Retire
the claim on a missing reset presence. Only a genuine conditional miss
with intact ownership and cleanup leaves health unchanged. Follow-up
review identified double counting of available current on mixed lines.
The reviewer rechecked the original correction. In the joined tree
`linePower` sums the entire population once using the owner's per-position
load bound for wired address pins. The mixed test checks a 20 µA peer
and a 30 µA peer against 30 and 50 µA budgets, a 1 µA source shortfall
and minimum recovery with one external declaration and one EC peer.

`tests/test_ds28e04.cpp` uses the existing `selectedSlot` simulator and
a separate ECh predicate. `registry` checks both opposite-selection
binds and disabled calls. `addresses` sweeps all 128 raw Match frames,
corrupted fixed bits, ordinary bad CRC and changed wiring. `memory` and
`edits` cover control and page conflicts, grants, power shortfall, both
staging CRCs and uncertain copies. `samples` checks independent DC 46 and
40 61 vectors and a failed second frame. `outputs` and `conditional`
cover channel refusal, VCC loss, PORL attribution, presence loss and
rejected readback. The shared provenance rule in `src/Driver.cpp`
remains with its assigned integration owner.

## Next action

The lead owns Git, the progress and index entries, changelog and
acceptance on the integrated revision. Repeat native, package and
documentation checks there. Client integration remains with 64,
overdrive with 65 and the extension review with 54.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"26": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"},
  "reopened": null,
  "evidence": [
    {"reference": "2027-01-01 clean default rerun 55/55, four external clients and 29 expected rejections", "result": "PASS"},
    {"reference": "2027-01-01 working diff, DS28E04 alone 55/55 and combined with trace 59/59, console and example", "result": "PASS"},
    {"reference": "Independent lead acceptance and shared ledger integration pending", "result": "BLOCKED"}
  ],
  "scope": {
    "47:ds28e04-100.rev1211/discovery": "ceb16093eb847d11614c7653e0aed5eb5815a4de",
    "47:ds28e04-100.rev1211/target": "ceb16093eb847d11614c7653e0aed5eb5815a4de",
    "47:ds28e04-100.rev1211/read": "ceb16093eb847d11614c7653e0aed5eb5815a4de",
    "47:ds28e04-100.rev1211/controls": "ceb16093eb847d11614c7653e0aed5eb5815a4de",
    "47:ds28e04-100.rev1211/program-parasite": "ceb16093eb847d11614c7653e0aed5eb5815a4de",
    "47:ds28e04-100.rev1211/program-vcc": "ceb16093eb847d11614c7653e0aed5eb5815a4de",
    "47:ds28e04-100.rev1211/conditional": "ceb16093eb847d11614c7653e0aed5eb5815a4de",
    "47:ds28e04-100.rev1211/settings": "ceb16093eb847d11614c7653e0aed5eb5815a4de",
    "47:ds28e04-100.rev1211/activity": "ceb16093eb847d11614c7653e0aed5eb5815a4de",
    "47:ds28e04-100.rev1211/samples": "ceb16093eb847d11614c7653e0aed5eb5815a4de",
    "47:ds28e04-100.rev1211/write-outputs": "ceb16093eb847d11614c7653e0aed5eb5815a4de",
    "47:ds28e04-100.rev1211/pulse": "ceb16093eb847d11614c7653e0aed5eb5815a4de",
    "47:ds28e04-100.rev1211/reset-activity": "ceb16093eb847d11614c7653e0aed5eb5815a4de",
    "47:ds28e04-100.rev1211/write-mask": "ceb16093eb847d11614c7653e0aed5eb5815a4de",
    "47:ds28e04-100.rev1211/write-polarity": "ceb16093eb847d11614c7653e0aed5eb5815a4de",
    "47:ds28e04-100.rev1211/write-control": "ceb16093eb847d11614c7653e0aed5eb5815a4de",
    "47:ds28e04-100.rev1211/clear-porl": "ceb16093eb847d11614c7653e0aed5eb5815a4de"
  },
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
