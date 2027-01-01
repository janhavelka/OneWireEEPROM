# Prompt 51 — Separate DS2432 and DS28E54 memory and authentication capabilities

| Field | Value |
| --- | --- |
| Stage | 51 |
| Status | COMPLETE |
| Revision | ab221eea5a40080a7cb396c786ad1683eeaff411 |
| Outputs | `authenticated-memory` |
| Checks | PASS |

## Evidence

2027-01-01. The revision and scope hashes record the inspected base
plus an uncommitted working diff. [Stage 26](prompt_26.md) supplies
`audit-core` at b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f, an ancestor
of this checkout. No alternative. Compared its `tests/core_client.cpp`
registry and `src/Memory.cpp` paths with the current optional selection,
CRC and block-control extensions. OWE-R014 follows the
[part registry and synchronous API inventory](../peer-api.md) for
24Cxx at 104dd7e3cd680a298f1118130307446060bab8ff. No sibling code
imported.

### Source audit and delivered operations

Public manufacturer PDFs inspected online. The [source register](../references/sources.json)
contains URLs without local PDF hashes. No licensed material used.

- [DS2432 abridged, 219-0003 Rev 9/12](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2432.pdf#page=2)
  [source:DS2432], pp. 1-10 and 13-15. The [catalogue](../device-support.md)
  cites ADI’s family table for 33h, omitted in Fig. 3. `src/Ds2432.h`
  and `fitsDs2432` in `src/Ds2432.cpp` permit exact identification and
  standard ROM checks. The command flow, full map and memory CRC details
  in Figs. 5, 7 and 12 are missing. Even zero-length memory operations
  and passive range planning are unavailable.
- [DS28E54, 19-101573 Rev 2, September 2024](https://www.analog.com/media/en/technical-documentation/data-sheets/ds28e54.pdf#page=3)
  [source:DS28E54], pp. 3–5, 8–13 and 19–28. `src/Ds28e54.h` and
  `fitsDs28e54` in `src/Ds28e54.cpp` require standard timing, including
  the stricter p. 11 rate limit and 2 ms startup. The supplied GPIO
  master cannot meet that rate limit. Its fixed slots still serve
  existing profiles. Both new profiles require an explicit
  `LinePopulation` before access. Qualify the whole line before
  inventory. No family 2Dh flavor probe. Only 0000h–007Fh ordinary
  data, 0080h-0087h inspection and separate user-byte edits are exposed.
- OWE-D031, D034. `Driver::read` uses `checkRange`, `nextUnit`,
  `readRange` and `Session::readEvidence` in `src/Memory.cpp`.
  Even `Read` needs two F0 frames per whole eight-byte row with fresh
  target checks and full physical permission. Discard staging on F0.
  `readControls` uses the same paired acquisition. `Driver::write`
  checks the owner's generation and history, fresh control pair and
  all row preimages before staging. Table 3 governs page permissions.
  No protected refresh, lock or protection changes.
- OWE-D008, D033, D051. `Session::writeRange` uses `readPreimages`,
  `writeUnit`, `stageAndCopy` and `verifyUnit`. Require full aligned
  rows per Tables 8–10 despite wider counter labels and the partial
  copy wording on p. 26. Use the compatible zero-seeded reflected
  CRC-16 convention, inverted low byte first, over 0F, TA1, TA2 and
  transmitted bytes, then AA, TA1, TA2, E/S and returned bytes
  (Figs. 9–10 and Tables 10–12). Require E/S 07h. Copy 55h uses
  those three returned fields and requires AAh before paired readback.
  Budget 1200 µA and 10 ms after authorization, with no switch delay
  granted. The transport requires continuous power at the owner’s
  window floor of at least 2800 mV, stricter than VSPU 1710 mV.
- OWE-D007, Q007. [Irreversible operations](../irreversible-operations.md#ds28e54)
  distinguishes both parts. No security, key, counter, provisioning or
  authenticated route. Missing full DS2432 documentation and DS28E54
  Security User’s Guide, permitted use, operation-specific power evidence
  and independent vectors. No sensitive inputs accepted.
- OWE-D037. [Optional profiles](../optional-profiles.md#optional-ds28e54)
  and [distribution](../distribution.md) cover default-off IDs 22 and 23.
  `Profile.h` supplies mask bits 14 and 15 and `src/Profile.cpp` the
  registry. Pass `clientSelection` to both binds and rebuild all clients.

### Joined review repairs, 2027-01-01

On the diff from `80a7c71`, see [47](prompt_47.md) for the public
layout measurements and [the recovery table](../optional-profiles.md#recovery-on-a-shared-line)
for the shared `fitsRecovery` rule. `tests/test_population.cpp::recoveryLimits`
checks 5,000 and 5,001 ns with two positions and the DS2432 p. 7
slot boundary at 65,359 and 65,360 ns. `refusedControls` in
`tests/test_profiles.cpp` checks the DS28E54 lock range and excludes
it on DS2432, DS28E04 and DS24B33. `programming` checks mandatory
DS28E54 history on `update` as documented in `Driver.h`.

DS28E54 Rev 2 pp. 8-10 and 25-27, Tables 1, 3, 9 and 13 allow
`Driver::editUserBytes`. `src/Ds28e54.h` enables `Profile::userByteEdit`
independently of `pageProvisioning`. `supportsOperation`, `checkScope`,
`checkTransition` and `stageUnit` in `src/Memory.cpp` share the verified
row path. Require a one-shot permit, exactly one row and one copy,
fresh paired controls, an open 0084h and 55h at 0085h. Change only
0086h and/or 0087h, then verify every byte twice. The exact grant
rule applies to DS2431 user edits too.

See [integrated host verification](prompt_47.md#integrated-host-verification)
for the final working diff after independent review.

### OWE-R014 AT21CS11 comparison

Reviewed [the assigned rows](../peer-api.md) against AT21CS11
`7c940041a16d85d68128a1c33f4e931a13fc22d5` via read-only Git objects.
The clean sibling checkout was at `beb82c6`. Compared
`include/AT21CS/AT21CS.h`, `src/AT21CS.cpp`, the bring-up CLI,
tests and irreversible operations guide. No sibling code imported.
Tests below refer to `tests/test_authenticated_memory.cpp` unless noted.

| Peer row | Stage 51 disposition | Host evidence and limit |
| --- | --- | --- |
| 341 readSecurity | Adapt to public DS28E54 control row only. Refuse DS2432 memory. | `reads`, `refusals`, `selection` check paired access, crossings and silent denial. |
| 342 writeSecurityUserPage and writeSecurityUser | Adapt to separate DS28E54 `EditUser`. No DS2432 edit. | `userBytes` checks each span, preserved neighbors and equal skip. `userRefusals` checks grants, locks and factory bytes. |
| 343 readSecurityLockState | Adapt to fresh 0084h evidence only. | `reads` and `userRefusals` exercise paired inspection, both lock codes and disagreement. |
| 344 readRomZoneState | Assigned to other stages. No stage 51 zone API. | `reads` checks the public page permissions only. |
| 345 permanentlyLockSecurity, alreadyApplied and MutationEffect | Refuse permanent changes for both profiles. | `selection`, `reads` and `refusals` prove no dispatch or claim of success. |
| 484 security-locked and read-security | Core permission check only. Optional console integration remains with 64. | `selection`, `reads` and console replay check available operations. No optional CLI lock command claimed. |
| 563 security and rom_and_freeze | Adapt negative and interruption cases. | `refusals`, `userInterruptions` and `faults` separate denied, uncertain, mismatch and cleanup outcomes. |
| 685 irreversible operations guide | [Document both parts](../irreversible-operations.md#ds28e54), disabled permanent actions and no replay. | `userInterruptions` checks wear and row uncertainty. `selection` checks ROM-only refusal. |

### Original host verification on the diff from `ceb1609`

These selections record the original stage build. For replay on the
joined tree put ID 6 before 8 and 9.

Windows GCC 15.2.0, CMake and CTest 4.2.1, Ninja 1.13.2, Python 3.13.12.
[Simulator cases](../../tests/test_authenticated_memory.cpp) use
`FakeBus::port` and `Responder::selectedSlot` with literal scratchpad
vectors from `tests/support/Ds2431Fixture.h`. `selection` tests both
opposite clients, ROM-only masks and bus-silent refusal. `reads`,
`refusals`, `power`, `programming` and `faults` cover cross-row reads,
007Fh overflow, conflict, authority, protected pages, timing, skip,
CRC failure, generation change, lost completion and unsafe release.

Each clean Windows build used the commands below. Substitute `B` with
`build/final-default`, `build/final-DS28E54`, `build/final-DS2432` or
`build/final-all`. Use N = 1 for default and 2 otherwise (1 for the
all-options installed client). FLAGS adds
`-DONEWIRE_EEPROM_PROFILE_<part>=ON` for each selected part.
IDS adds `--profile <id>` per selection. SELECTION appends the same
comma-separated IDs to `standard:1,2,3,4`. PREFIX is absolute B-install.
TRACE adds `-DONEWIRE_EEPROM_OVERDRIVE=ON` only to the all-options
host build. This runs the checkout trace, with standard clients.

~~~text
cmake -S . -B B -G Ninja -DCMAKE_BUILD_TYPE=Release -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON "-DCMAKE_CXX_FLAGS=-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -fno-exceptions -fno-rtti" FLAGS TRACE
cmake --build B --parallel N
python scripts/run_host_tests.py B
python scripts/check_console_replay.py B/console_host.exe IDS
B/rom_crc_example.exe
cmake --install B --prefix PREFIX
cmake -S tests/package_client -B B-client -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=PREFIX -DONEWIRE_TEST_PROVIDER=installed -DONEWIRE_TEST_EXPECTED_SELECTION=SELECTION FLAGS
cmake --build B-client --parallel N
ctest --test-dir B-client --output-on-failure --no-tests=error
~~~

| Selected parts | IDs | Host tests |
| --- | --- | --- |
| Default | none added | 55 passed |
| DS28E54 | 22 | 55 passed |
| DS2432 | 23 | 55 passed |
| DS28E07, DS2433, DS24B33A, DS2430A, DS28EC20, DS28EC20A, TMF0008, TMF0020, TMF0064, DS28E54, DS2432 | 8,9,6,10,11,12,16,17,18,22,23 | 59 passed |

All four replays, ROM examples and installed clients passed. The local
Windows launcher initially failed to find the ROM example using forward
slashes. Retried with its absolute path. During the default client build
the two-job DS2432 build and one-job source-list check overlapped for
about three seconds, potentially exceeding the three-job limit by one.
For each install and each new option ran
`cmake -DONEWIRE_EEPROM_PROFILE_<part>=<opposite> -P <installed-config>`.
All eight failed with the expected part-specific selection conflict.

The all-options `version` response to `1 0 1 version` contained
`[22,0,15,128,8]` and `[23,0,0,128,8]`, null data and no transfers.
Compared the ten default core objects against the pre-edit Release
build. Only Memory.cpp and Profile.cpp differed. `ar t` and `nm -C`
showed no added optional members or symbols.

- On the development diff ran `scripts/test_distribution.py` functions
  `check_distribution_text` and `verify_source_list` for default, each
  new option, both and all eleven, including omitted definitions and
  invalid settings. Passed. The later refresh fix did not touch selection.
- `python scripts/test_check_arduino.py` passed 12 offline tests.
  No target toolchain or connection used.
- Rebuilt all five source-list clients from the final sources with
  `cmake --build B --parallel 1` and
  `ctest --test-dir B --output-on-failure --no-tests=error` in
  `build/source51/source-{default,ds28e54,ds2432,pair,combined}`.
  All passed with the expected selection strings.
- `python scripts/test_check_promptset.py` passed the host discovery,
  omission, package, reference and 282 metadata checks.
- `git diff --check` passed. `python scripts/check_repository.py` and
  `python scripts/check_promptset.py` passed before this report.
  Both initially failed with only `[REPORT_UNEXPECTED] 51` in the working tree.
  The lead reserved progress and index edits. Both commands passed
  structurally on a disposable copy with the two proposed rows.
  The copy has no independent Git history.

## Review

Reread [prompt 51](../prompts/51_authenticated-memory.md). A fresh
read-only reviewer examined the working diff, public sources, build
selection, operation admission and tests. Table 13 precludes refresh
on a write-protected DS28E54 page. The shared control query and
refused lock report had inherited a refresh claim. Both new
`reads` assertions failed on the reviewed code. Added the explicit
`Profile::protectedRefresh` capability to `ControlRead::refreshPossible`
and `Driver::runWrite` in the optional build, enabled for the original DS2431 variants and
DS28E07 (Rev 7 p. 9) including its synthetic fixture. Rebuilt with
`cmake --build build/focus --parallel 2 --target authenticated_memory`.
`build/focus/authenticated_memory.exe` passed. Independent acceptance
of the final diff is pending.

## Acceptance

A fresh Codex review accepted both parts. DS2432 stays limited to ROM
access. Its reset low must stay below 960 us and its total slot at or
below 120 us, both stricter than the sheet needs for a line of its own.

The [lead checks](prompt_40.md#acceptance) ran on the joined commit `ab221ee`.

## Next action

Hand off to 54 and 64. No hardware qualification or independent
interoperability evidence. Hosted CI is deferred under D052.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"26": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"},
  "reopened": null,
  "evidence": [
    {"reference": "Integrated host verification on the diff from 80a7c71, 549 tests across nine selections, nine replays, nine installed and nine source-list clients, four independent client checks", "result": "PASS"},
    {"reference": "Four clean Windows Release builds, 224 host test executions, four replays, ROM examples and installed clients", "result": "PASS"},
    {"reference": "Five nested source-list clients and eight installed conflict checks", "result": "PASS"},
    {"reference": "Disposable repository and promptset checks with the two proposed rows", "result": "PASS"},
    {"reference": "2027-01-01 lead acceptance of the joined commit ab221ee, host and Doxygen checks, sanitizer, package and ESP32-S3 checks of the same library at 0900480", "result": "PASS"}
  ],
  "scope": {
    "51:ds28e54.rev2/read": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "51:ds28e54.rev2/controls": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "51:ds28e54.rev2/edit-user": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "51:ds28e54.rev2/program": "ab221eea5a40080a7cb396c786ad1683eeaff411",
    "51:ds2432.201209/rom": "ab221eea5a40080a7cb396c786ad1683eeaff411"
  },
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
