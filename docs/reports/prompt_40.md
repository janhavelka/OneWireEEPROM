# Prompt 40 — Implement DS2430A EEPROM and application register access

| Field | Value |
| --- | --- |
| Stage | 40 |
| Status | COMPLETE |
| Revision | ab221eea5a40080a7cb396c786ad1683eeaff411 |
| Outputs | `ds2430a` |
| Checks | PASS |

## Evidence

2027-01-01. The revision is the inspected base of this working diff.
All scope rows below use that base pending the lead's commit. Input
[audit-core](prompt_26.md) at b4bd0e9 supplies the original standard-speed
driver, selection, sessions and client. Subsequent changes added ID 8
and checkout-only speed traces. No alternate input. OWE-R014 follows
[the peer inventory](../peer-api.md) for ordinary helpers and separate
irreversible permission. There is no TEDS interpretation or hardware claim.

[ADI DS2430A 19-5236 Rev 3/26](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2430A.pdf)
[source:DS2430A] public edition reviewed online, no fresh file hash.
Pages 1-2, 5-8 (Fig. 6), 11-14 and 16-17 establish family 14h,
standard ROM selection, one-byte addressing and independent scratchpads.
Use the p. 6 preimage rule, not the abbreviated p. 15 example. Page 17
notes 18-19 specify the load and timing origin. Both operations require
500 microamps, 2.8 V minimum and 10 ms from the last A5h bit's rising
edge plus 5 microseconds. The line owner supplies startup settling.
No new physical or endurance evidence.

- D037. `ONEWIRE_EEPROM_PROFILE_DS2430A` selects ID 10, bit 2 in
  `Profile.h`. The two bindings check `clientSelection`. `src/Profile.cpp`
  registers the guarded record from `src/Ds2430a.h`. Inventory, negative
  selection and external component checks live in `scripts/check_package.py`,
  `scripts/test_distribution.py` and `tests/package_client/main.cpp`.
- D034 and D045. In `src/Memory.cpp`, `Driver::write` uses `runWrite`,
  `Session::writeRange`, `readPreimages`, `mergeUnit`, `stageAndCopy` and
  `verifyUnit`. One ordinary change exposes all 32 bytes. Two targeted
  F0 reads precede any skip or merge. Check the entire 0F staging with AA
  before 55 and A5. Two fresh F0 reads verify every neighbor.
- D007 and D008. `include/OneWireEEPROM/Ds2430a.h` supplies the records
  for `Driver::readLock`, `readApplication`, `captureDs2430a` and
  `copyAndLock`. In `src/Ds2430a.cpp`, `Session::readDs2430a` brackets
  both C3 acquisitions and optional ordinary pair with 66/00. Stage 64
  can reuse `captures` in [the public client](../../tests/test_ds2430a.cpp).
  `programApplication` requires a fresh unlocked observation, a one-use
  permit over eight OTP bytes and lock, and continuous owner authority.
  Check 99 staging directly with C3, then send 5A and A5. Only paired
  FC and matching bytes establish success. FF data remains volatile.
- D033. Both paths use `Session::finishPoweredSlot` with no completion
  slots. `verifyKeyedCopy` and `src/Types.cpp` charge a possible copy on
  confirmed mismatch or missing evidence. The owner retains the debit and
  blocks replay across restart. Target checks cannot detect an invisible
  disconnect. See [the guide](../irreversible-operations.md#ds2430a-application-register).
  `edits`, `irreversible`, `faults` and `lockEvidence` exercise the two
  paths with independent literal slot decoding in the test responder.

### Local checks on the working diff

Windows, Python 3.13.12, MinGW GCC 15.2.0, CMake 4.2.1, Ninja 1.13.2.
Each row starts in its own empty directory. Use the listed profile suffixes
with `-DONEWIRE_EEPROM_PROFILE_<suffix>=ON` and the IDs with
`--profile <id>` once per ID. The combined run adds
`-DONEWIRE_EEPROM_OVERDRIVE=ON` for checkout-only traces.

| Directory | Profile suffixes | Replay IDs | Host tests |
| --- | --- | --- | --- |
| default | none | none | 51/51 PASS |
| ds2430a | DS2430A | 10 | 51/51 PASS |
| combined | DS28E07, DS2430A | 8, 10 | 53/53 PASS |
| ds28e07 | DS28E07 | 8 | 52/52 PASS |

```powershell
cmake -S . -B build/$d -G Ninja -DCMAKE_BUILD_TYPE=Release -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON "-DCMAKE_CXX_FLAGS=-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -fno-exceptions -fno-rtti" @options
cmake --build build/$d --parallel 3
python scripts/run_host_tests.py build/$d
python scripts/check_console_replay.py build/$d/console_host.exe @profiles
& "build/$d/rom_crc_example.exe"
```

- PASS. All four console replays and ROM CRC examples.
- PASS. `python scripts/test_check_promptset.py` including CTest discovery,
  package inputs and 282 metadata, evidence and resume checks.
- PASS. Host-only `verify_source_list`, `verify_idf_registration`,
  `check_distribution_text` and `verify_source_guards` in the distribution
  checks. Tested all four selections, external discovery, omitted
  definitions and conflicting metadata. Component checks used a CMake stub.
- PASS. Installed DS2430A alone and combined under local prefixes. Ran
  `packed_client` and the public DS2430A test client from copied sources
  against installed headers and library only. Rejected a conflicting
  CMake consumer and opposite selections at both binds. Both simulated
  writes also passed with slot callbacks alone on the single install.
- FAIL. Both `python scripts/check_repository.py` and
  `python scripts/check_promptset.py` flag only `REPORT_UNEXPECTED` for
  stage 40. The lead reserved progress and index edits for integration.
  Both validators passed on a disposable copy with the two proposed rows.
  The copy has no independent Git database.
- PASS. `git diff --check` and `git diff --cached --check`.
- NOT RUN. WSL, PlatformIO, ESP-IDF, Doxygen and hardware. Remote CI
  deferred by the project. No release, target or independent device claim.

## Review

Reread stage 40 against the working tree. A power-cycle fixture kept the
previous connection in its job after reinitialization. Corrected the
fixture and reran the combined focused test successfully.

An independent diff review found that a shortened saved observation or
copy transcript could still be accepted. Recheck status, origin, counts
for each pair and totals in `Ds2430aRead::status`. Require full staging
and acquisition counts for both keyed attempts in `keyedEvidence`.
The reviewer confirmed the two selected-profile repairs. Also reject
keyed attempt evidence when the profile is disabled. Documented that
`checkGrant` checks the register and lock grant for capture and the
driver checks the second EEPROM grant. Added incomplete transcript,
disabled build and fixed-storage regressions. The focused `ds2430a`
and `status_results` tests passed. Final acceptance remains open.

## Acceptance

A fresh Codex review accepted reads, lock status, application reads and
the simulated programming rows at `29f8e87`. The later joins left its 25
reference cases unchanged.

Lead checks on the joined commit, 2027-01-01, from clean clones. The
commit before `ab221ee` is `0900480`. Only a README link, the spelling
of four empty initializers and the documentation check changed between
them, and the compiled library is identical by default and with all
options.

| Check | Commit | Result |
| --- | --- | --- |
| Windows host suites: default, DS2502, DS28E05 with overdrive, all options | `ab221ee` | PASS, 63, 65, 64 and 69 tests |
| Console replay in the same four builds | `ab221ee` | PASS |
| Repository and promptset checks | `ab221ee` | PASS |
| Doxygen 1.13.2 on the same files | `ab221ee` | PASS |
| Linux AddressSanitizer and UndefinedBehaviorSanitizer, default and all options | `0900480` | PASS |
| Package inspection and package clients | `0900480` | PASS |
| ESP-IDF 6.1.1 builds from the package, ESP32-S3 | `0900480` | PASS |
| ESP-IDF builds for ESP32-S2 and Arduino builds | | NOT RUN |

These are builds and simulations. No board was connected.

## Next action

Hand the standard-speed rows to 44 and the two-region client to 64. No
hardware qualification or independent interoperability evidence. Hosted
CI is deferred under D052.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"26": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"},
  "reopened": null,
  "evidence": [
    {"reference": "Combined strict Windows host ds2430a executable on working diff", "result": "PASS"},
    {"reference": "Four clean strict Windows builds, 207 host tests, four replays and ROM examples", "result": "PASS"},
    {"reference": "External source list, component stub and installed clients including mismatch refusals", "result": "PASS"},
    {"reference": "Promptset regression suite and Git whitespace checks", "result": "PASS"},
    {"reference": "Disposable record integration preview", "result": "PASS"},
    {"reference": "2027-01-01 lead acceptance of the joined commit ab221ee, host and Doxygen checks, sanitizer, package and ESP32-S3 checks of the same library at 0900480", "result": "PASS"}
  ],
  "scope": {
    "40:ds2430a.rev326/read": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "40:ds2430a.rev326/program": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "40:ds2430a.rev326/lock-status": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "40:ds2430a.rev326/application-read": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "40:ds2430a.rev326/capture": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "40:ds2430a.rev326/copy-and-lock": "ab221eea5a40080a7cb396c786ad1683eeaff411"
  },
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
