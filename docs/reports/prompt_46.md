# Prompt 46 — Implement DS28E05 overdrive segment programming

| Field | Value |
| --- | --- |
| Stage | 46 |
| Status | COMPLETE |
| Revision | ab221eea5a40080a7cb396c786ad1683eeaff411 |
| Outputs | `ds28e05` |
| Checks | PASS |

## Evidence

2027-01-01. The revision is the inspected base. Evidence covers the local
Windows diff consuming [45](prompt_45.md) at
`2c77ef9917e35a75dc36f2195a11adfbd123790b`. This is simulated
native work, pending independent acceptance. No physical qualification.

- [Maxim 19-6568 Rev 3, February 2017](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E05.pdf)
  pp. 2-3, 5-11 and 14-15 support the profile, timing, memory map,
  programming and line restrictions. See [usage](../optional-profiles.md)
  for grants, restrictions and operation order.
- `src/Ds28e05.h` and `src/Profile.cpp` register ID 14, mask bit 6
  and a dedicated populated overdrive line. The default-off option
  requires checkout overdrive. `Session::changeSpeed` in `src/Bus.cpp`
  and `validFastEnvelope` in `src/Transport.cpp` share stage 45's
  speed changes and envelope checks. Only the simulated 3.3 V setup
  with continuous power is admitted. No switched handoff bound (Q023).
- `src/Memory.cpp` uses `nextUnit`, `readEvidence`, `writeRange`,
  `stageData` and `stageAndCopy` for alignment, paired preservation,
  attempt accounting, powered final slot and paired verification.
  `Session::stageSegment` in `src/Ds28e05.cpp` checks the parameter
  geometry and echo. Rev 3 pp. 8-9 specify internal parameter checking,
  no separate positive acknowledgement. A released line returning FFh
  cannot establish success. Completion and both readbacks are required.
- `include/OneWireEEPROM/Ds28e05.h` and `Driver::readDs28e05Admin`
  expose the paired administrative view. `checkSegmentControls` and
  `mergeProtection` admit only open page protection and separate final
  copy lock from a verified preimage. Emulation programming and edits
  to user or manufacturer fields remain outside this stage.
- `tests/test_ds28e05.cpp` exercises both binds and disabled calls.
  `Fixture::edit` and `protect` call the public driver against
  `Chip::slot` via `selectedSlot`. `segment`, `admission`, `faults`
  and `controls` cover boundary pairs, mixed populations, Release
  timing, interrupted progress and permanent changes.

### Local checks

CMake 4.2.1, Ninja 1.13.2, GNU C++ 15.2 and Python 3.13.12.
Configure Release with tests and examples enabled and
`-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -fno-exceptions -fno-rtti`.
Run `cmake --build B --parallel 3` and
`python scripts/run_host_tests.py B` for the default, solo with
overdrive and all 19 options with overdrive. Standalone source-list
clients passed for the two enabled selections, including exact ID text
and file inventory. Missing or invalid overdrive and omitted definitions
failed as required.

The combined run exposed two integration faults. The standard GPIO
backend checked the fast-only part against its fixed timing and failed
startup. `Master::begin` now checks participants in its own mode.
The baseline population test required extended passive recovery
for IDs 24 and 28 but both profiles inherited the default.
`src/Gx2431.h` and `src/Gx2505.h` now state that library policy.
`tests/test_gxcas.cpp` checks refusal at the floor before testing a
successful search. This is a separate integration correction for the
lead to review, with no new claim about either data sheet. Six focused
GPIO, population and GX tests passed after repair.

The checkout rejects this unregistered report with `REPORT_UNEXPECTED`
in both repository and promptset checks. The simulated runner reads the
same ledger. An isolated copy with only the proposed progress and index
rows changed passed both checks. A busy host also timed out in the
300-second runner test. No test or timeout was relaxed.

Final clean builds used the isolated copy. The compiled sources and
test scripts match the working diff. The default passed 63/63, DS28E05
with overdrive 64/64 and all 19 with overdrive 68/68. All three native
console replays and ROM examples passed. Nine of ten default object files
matched the base byte for byte. `Memory.cpp.obj` adds the disabled
administrative entry and grew by 850 bytes in this host build.
`python scripts/test_check_promptset.py` passed including 282 metadata
checks. `git diff --check` passed.

## Review

An independent review identified a stale continuation after a successful
direct search. `Bus::search` in `src/Search.cpp` now returns the parked
generation and wire speed. The two-device, capacity-one test passes.
That review stopped after this finding. A fresh reviewer checked geometry,
preservation, search pagination, Release timing and selection. Addressed
both minor findings by correcting the speed documentation and testing the
full edge allowance. The synthetic 100 ns bound requires 16001 us at
1 us resolution. A 16000 us supply is refused before traffic.

### Corrections after joining, 2027-01-01

A further independent review of the joined commit compared addresses,
sequence, protection, supply and timing with Rev 3 and found one fault.
Cancellation after the second trigger left the controller fast, kept the
reservation and withdrew the completed comparison, against the
[write contract](../architecture.md#write-contract).
`Session::finishSession` in `src/Bus.cpp` now parks the controller first
and reports the cancellation afterwards. `cancellation` in
`tests/test_ds28e05.cpp` cancels a two-pair edit at every owner check,
after the second trigger and at the cutoff. Each run releases the bus,
keeps every finished pair verified and lets the next edit continue.
A failed switch or a lost connection after the cancellation still keeps
the reservation. `recovery` covers any other bus failure.
A callback that reports the cancellation with the failed byte also
releases the bus and keeps that byte position.

`limits` and `controls` now test the supply, write-zero, recovery and
fast-only limits and all seven page permissions one by one. Removing any
of these rules or any part of the correction fails a test. The stage 45
trace fixture refuses a line declared for DS28E05, which the library
switches itself.

The lead owns acceptance. Remote CI is deferred. WSL, PlatformIO,
ESP-IDF and Doxygen are NOT RUN for this record.

### Acceptance, 2027-01-01

Two further independent Codex reviews read the joined code against Rev 3.
Both corrections named above came from them and have regression tests. The
second review covered addressing, reads, page controls and cancellation
and was cut short by an automatic filter of the review service, after its
requested tests had passed. The lead finished it by removing each rule and
each part of the corrections in turn. Every removal fails a test.

The [lead checks](prompt_40.md#acceptance) ran on the joined commit
`ab221ee`. Earlier notes above about missing tracker rows and checks
left to the lead describe the state before that commit.

## Next action

Hand off to 54 and 64. Only the simulated 3.3 V line with continuous
power is admitted. No hardware qualification. Hosted CI is deferred
under D052.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"45": "2c77ef9917e35a75dc36f2195a11adfbd123790b"},
  "reopened": null,
  "evidence": [
    {"reference": "2027-01-01 working diff, focused ds28e05 and overdrive on Windows", "result": "PASS"},
    {"reference": "2027-01-01 proposed ledger rows, three clean host suites 63/63, 64/64, 68/68 and three replays", "result": "PASS"},
    {"reference": "Standalone source-list clients for DS28E05 and all options with overdrive", "result": "PASS"},
    {"reference": "2027-01-01 lead acceptance of the joined commit ab221ee, host and Doxygen checks, sanitizer, package and ESP32-S3 checks of the same library at 0900480", "result": "PASS"}
  ],
  "scope": {
    "46:ds28e05.rev3/read": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "46:ds28e05.rev3/controls": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "46:ds28e05.rev3/program": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "46:ds28e05.rev3/protect-page": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "46:ds28e05.rev3/lock-copies": "ab221eea5a40080a7cb396c786ad1683eeaff411"
  },
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
