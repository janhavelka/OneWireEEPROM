# Prompt 48 — Add TI TMF0008, TMF0020 and TMF0064 FRAM profiles

| Field | Value |
| --- | --- |
| Stage | 48 |
| Status | COMPLETE |
| Revision | ab221eea5a40080a7cb396c786ad1683eeaff411 |
| Outputs | `tmf-fram` |
| Checks | PASS |

## Evidence

2027-01-01. Uncommitted working diff on the inspected base above. The
scope SHAs denote this base pending integration. [26](prompt_26.md)
supplies `audit-core`. Its revision passed `git merge-base --is-ancestor` against
HEAD. No alternative selected. The current tree adds helpers,
packaging and DS28E07 to that path. Compared the MB85RC synchronous
range and result conventions via the [stage 1 inventory](../peer-api.md)
at af1aba71d72eb39742d0beac8a0cc5ed73a462d9. No sibling code imported.

### Source audit

Public TI editions inspected online. [Source register](../references/sources.json)
contains URLs only. No local PDF digest. The following rows denote
standard-speed host reads and control inspection only.

| Source | ID and family | Data and blocks | Defined F0 status windows |
| --- | --- | --- | --- |
| [TMF0008 SLVSIV3, July 2025](https://www.ti.com/lit/ds/symlink/tmf0008.pdf) [source:TI-TMF0008] | 16, 23h | 960 bytes, 7 x 128 and 64 | 03C0h–03D2h |
| [TMF0020 SLVSJQ4, May 2026](https://www.ti.com/lit/ds/symlink/tmf0020.pdf) [source:TI-TMF0020] | 17, 43h | 2560 bytes, 10 x 256 | 1FA0h–1FA9h and 1FC0h–1FC4h |
| [TMF0064 SLVSJQ6A, June 2026](https://www.ti.com/lit/ds/symlink/tmf0064.pdf) [source:TI-TMF0064] | 18, C3h | 8096 bytes, 31 x 256 and 160 | 1FA0h–1FC4h |

- D031, D037. Each part's `src/TmfNNNN.h` and corresponding source
  supply its profile and map from pp. 8–12, Tables 6-1 and 6-2.
  `src/TmfProfile.h` shares timing and command facts with the test registry.
  Use `ProfileId::Tmf0008`, `Tmf0020` or `Tmf0064` from provenance.
  Each has its own default-off option and bit in `clientSelection`.
  [Build and read instructions](../optional-profiles.md#optional-ti-sdq-fram)
  cover both binds. Rebuild all users for appended fields.
- D033. Each pp. 4–6, 26–27. `fitsTmf` in `src/Tmf.cpp` checks the
  standard reset and slot limits and `LineEnvelope::population`. Require a
  passive 500 Ω pull-up within 1%, cable at most 1.7 nF, no added SDQ
  capacitor and separately established startup. The 10 ms policy floor
  uses nominal tSTARTUP. Missing presence stops the check. Q015 excludes
  the >5 ms hard reset even in isolated recovery until TI specifies
  duration, release, presence and peer limits. `checkWindow` admits
  -10 to 85 °C and just one p. 5 voltage band. No overdrive route.
- D034. `Driver::read` in `src/Memory.cpp` uses `checkRange`,
  `nextUnit`, `readRange` and `Session::readEvidence`. Each data page
  starts a fresh A5, TA1, TA2 command. Check the inverted CRC-16 of
  those three bytes and all 32 data bytes, then stop. See pp. 15–21,
  especially the first pass on p. 21. Use the existing zero-seeded
  reflected 8005h calculation and low byte first as the wire convention.
  Two independent F0 observations cover each requested status byte.
  Section 6.3.2 distinguishes block controls, block and register locks,
  factory lock and ID. TMF0008 adds six user bytes. Q014 excludes
  partial-page A5, reserved addresses and aliasing. The two larger
  sheets name 1FC4h in prose and test 1FC6h in the diagrams. Never
  address 1FC5h or the TMF0020 gap at 0A00h–1F9Fh.
- D007, D033. TI supplies idle current only. No guaranteed programming
  load or strong pull-up specification supports a production copy.
  Production edits and all protection mutations stay disabled.
  `tests/synthetic/Tmf.h` gives only the native test registry a
  hypothetical 100 µA load. The 1 ms maximum tPROG is specified by
  design and not production tested (p. 6).
- D008, D034. For synthetic edits `footprint` reports full page risk,
  separate `BlockScope` and block controls. `checkScope` requires coverage
  of the planned blocks and the exact separate lock byte. `checkTmfControls`
  reads the control and lock spans twice before any preimage. 55h prevents changes, AAh selects emulation
  and a 55h or AAh block lock prevents protected refresh. No refresh.
  `Driver::runWrite` and `Session::writeRange` reuse `readPreimages`,
  `writeUnit`, `stageAndCopy`, `recordAttempt` and `verifyUnit`.
  Following each flow on pp. 15–19, require the 0F write CRC by policy,
  verify AA scratchpad TA, E/S, data and CRC, then send 55 copy with
  the returned tuple. No intervening memory reads. The powered slot
  reserves the idle hold before alternating completion, a second AA
  scratchpad check with E/S 9Fh and a full A5 readback.

### Host checks

Windows GNU 15.2, CMake 4.2.1, Ninja, Python 3.13.12. The
[real registry test](../../tests/test_tmf.cpp) covers selection,
admission, bounds, last pages and F0 disagreement. The
[synthetic test](../../tests/test_tmf_synthetic.cpp) checks cross-block
preflight, stale staging, direct responder disturbance, hold, CRC, TA,
authority loss, interrupted copy and readback. The bit responder in
`tests/support/TmfFixture.h` uses the shared FakeBus ROM and power path.

Each build used a new directory `build/f48-N` with N equal to
`default`, `0008`, `0020`, `0064` or `all`. In the commands below,
OPTIONS means no optional profile, the corresponding single
`-DONEWIRE_EEPROM_PROFILE_TMFNNNN=ON`, or all three. IDS means one
`--profile ID` per selected part in table order.

~~~text
cmake -S . -B DIR -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_CXX_FLAGS=-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -fno-exceptions -fno-rtti" OPTIONS
cmake --build DIR --parallel 3
python scripts/run_host_tests.py DIR
python scripts/check_console_replay.py DIR/console_host.exe IDS
DIR/rom_crc_example.exe
cmake --install DIR --prefix PREFIX
cmake -S tests/package_client -B CLIENT -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=PREFIX -DONEWIRE_TEST_PROVIDER=installed -DONEWIRE_TEST_EXPECTED_SELECTION=SELECTION OPTIONS
cmake --build CLIENT --parallel 3
ctest --test-dir CLIENT --output-on-failure --no-tests=error
~~~

SELECTION starts with `standard:1,2,3,4` and appends the requested IDs.
The default suite passed 51/51. TMF0008, TMF0020, TMF0064 and all
three together each passed 52/52. All five console replays and installed
clients passed. Each client had a separate prefix and build. Supplying
the opposite setting for each TI option to each installed config with
`cmake -D... -P` rejected all 15 conflicts. The local wrapper failed to
launch the ROM example using a relative forward-slash path on Windows.
All five examples passed separately with resolved paths.

- `python scripts/test_check_promptset.py` passed the host discovery,
  checkout, export, package and offline fixtures plus 282 metadata,
  evidence and resume checks. `ar t` and `nm -C` on all five archives
  showed only the requested maps. The default archive has its original
  ten objects and no TI symbols. No byte-for-byte ABI claim.
- Source inventory checks used `verify_source_list` and
  `verify_idf_registration` from `scripts/test_distribution.py` on
  the development diff. Six source-list clients and four missing-flag
  rejections passed. Component discovery used host stubs. The
  `check_distribution_text` and `verify_source_guards` checks passed,
  using a disposable copy for mutations. `python -B scripts/test_check_arduino.py`
  passed 12 offline checker tests. No SDK or archive build.
- `git diff --check` passed. `python scripts/check_repository.py` and
  `python scripts/check_promptset.py` originally failed with `REPORT_UNEXPECTED`
  for 48 before the shared rows were added. Both passed in a disposable
  copy with the proposed entries and again in the joined working tree.

## Review

Reread prompt 48 against this diff. A fresh independent read-only review
of sources, registry, build and test changes found two issues. With no
TI option `LineEnvelope::valid` now rejects declared TI populations
before inventory. `selection` tests this via `Bus::bind`. The host-runner
fixture required `tmf`, checked its omission and counted 51 baseline
tests at that revision. No review finding authorizes hardware operation.

The first mixed host run failed in `idf_transport`, `arduino_basic` and
`arduino_multi`. GPIO admission assumed that every compiled part was
on the DS route. `backends/esp32/common/Master.inc` keeps the supplied
board limited to non-TI populations. `tests/test_idf.cpp` confirms DS
startup and TI exclusion. The three focused tests and the mixed
54-test suite with DS28E07, all TI options and the checkout trace
passed after the fix. That trace does not enable TI overdrive.

## Acceptance

Fresh Codex reviews found faults in the shared electrical rule rather
than in the three TI profiles (see [43](prompt_43.md#acceptance)). The
final reviews accepted the corrected rule and found the TI recovery
limits unchanged.

The [lead checks](prompt_40.md#acceptance) ran on the joined commit `ab221ee`.

## Next action

Hand off to 54 and 64. Fast mode stays with 65. No hardware
qualification or independent interoperability evidence. Hosted CI is
deferred under D052.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"26": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"},
  "reopened": null,
  "evidence": [
    {"reference": "Clean Windows default and four TI Release builds, 259 host tests, five replays, ROM examples and installed clients", "result": "PASS"},
    {"reference": "Windows mixed registry and trace suite, 54 tests on the development diff", "result": "PASS"},
    {"reference": "Disposable repository and promptset checks with the two proposed rows", "result": "PASS"},
    {"reference": "2027-01-01 lead acceptance of the joined commit ab221ee, host and Doxygen checks, sanitizer, package and ESP32-S3 checks of the same library at 0900480", "result": "PASS"}
  ],
  "scope": {
    "48:tmf0008.slvsiv3/read": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "48:tmf0008.slvsiv3/controls": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "48:tmf0020.slvsjq4/read": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "48:tmf0020.slvsjq4/controls": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "48:tmf0064.slvsjq6a/read": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "48:tmf0064.slvsjq6a/controls": "ab221eea5a40080a7cb396c786ad1683eeaff411"
  },
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
