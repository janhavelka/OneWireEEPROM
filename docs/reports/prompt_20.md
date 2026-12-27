# Prompt 20 — Isolate DS2431 permanent protection operations

| Field | Value |
| --- | --- |
| Stage | 20 |
| Status | COMPLETE |
| Revision | 9fd1373594c27058ff8ba85b9cc6f9dfd9e239a9 |
| Outputs | `ds2431-protection` |
| Checks | PASS |

## Evidence

2026-12-27. Clean main matched the local origin/main at 9fd1373.
AgentCore owns synchronization and Git writes. Tested scope is this
base plus the working diff. No alternative input.

The [stage 19 handoff](prompt_19.md) covers 894abf4 and the review
edits saved in 9fd1373. Memory.cpp, Transport.cpp and the program suite
matched SHA-256 prefixes a93e96cb28ee, 2c67e84da96c and ac9344bc0003
before editing. Checked the diff from 8de5e9d including the completed
[stage 18 review](prompt_18.md) through 88b00b6 and the subsequent
copy and timing changes. Its preflight and expiry tests are present.
The [stage 3 traces](../first-profile-evidence.md) are unchanged.
Rechecked [control inspection](prompt_17.md) including the 8de5e9d fix.
Recomputed the 88b00b6 Memory.cpp, Session.h and staging suite hashes
with prefixes 549cd226, d44d2627 and 643e138e. The earlier review was
already complete. The initial `--next` and sequence identified stage 20.

### Sources and handoff

The local [DS2431 data sheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=7)
[source:DS2431] matched 19-4675 Rev 16, May 2021, 27 pages, SHA-256
`17faab651646bde679172e60068bcfe7b4471cda3bcb4e0f59b1bb5cb2141e98`.
Checked the revision history, pp. 3–4 notes 19–21, Figs. 5–7,
pp. 7–12 and 19–22 offline. Rev 11 added the prior FFh programming
requirement. Rev 16 updates the electrical table. Preserve factory
0085h and frozen settings. Never issue a memory operation on 0088h–008Fh.

The `ds2431-protection` artifacts cover simulated, standard-speed original
DS2431 A1 and A2+ only. SHA-256 prefixes below identify working files.

- [Driver.h](../../include/OneWireEEPROM/Driver.h) and
  [Memory.h](../../include/OneWireEEPROM/Memory.h) expose
  `permanentlyProtectPage`, `prepareEmulation`,
  `permanentlyActivateEmulation`, `editEmulated`, `editUserBytes`
  and `permanentlyLockCopies`. Each needs a fresh noncopyable
  `ProtectionPermit`. Page, activation and final lock requests require
  separate confirmation. The final lock covers 0080h–008Fh and the
  exact approved protected-page refresh mask. Refresh and high-voltage
  programming remain unavailable.
- [Memory.cpp](../../src/Memory.cpp) (`472acd7bbae9`) extends
  `planMemory` and uses `Driver::runWrite` for one admission, session,
  cleanup and health update. Only dedicated calls supply `Provision`.
  [Session.h](../../src/Session.h) shares `readPreimages`, `writeRange`,
  `writeUnit`, `stageUnit` and `copyRow`. After paired `readEvidence`,
  `decodeControls` and `checkTransition` check the full control row.
  Register edits merge only the requested field. Emulated edits check
  every desired bit before staging. Preparation never skips equal rows.
  `checkGrant`, `finishPoweredSlot`, AAh completion, paired readback
  and closing source checks apply to every copy. [Types.cpp](../../src/Types.cpp)
  records each distinct attempt kind through `recordAttempt` and
  preserves physical uncertainty separately from caller progress.
- D027 uses the owner revision shared across writers. A successful
  `PreparedPage` binds ordered copies and actual FFh readbacks to
  source, page, controls and master generation. `checkPreparation`
  also requires the new nonzero generation in the
  [planning fixture](../../tests/test_memory_access.cpp). Live admission
  matches the master and revision. Activation of an open page adds
  two fresh full-page reads. Already-active observations earn no
  preparation credit. Firmware must invalidate the counter before
  any possible intervening mutation and retain unresolved attempts
  durably. The driver cannot detect an owner that hides a change.
- [FakeBus.cpp](../../tests/support/FakeBus.cpp) (`97b427874c80`) models
  the two CRC domains, fixed fields, AND and copy blocking. The new
  [suite](../../tests/test_ds2431_protection.cpp) (`52375fdf7fb6`) shares
  [Ds2431Fixture.h](../../tests/support/Ds2431Fixture.h) with the
  ordinary tests. Reconstructing the original source across the
  fixture extraction matched 9fd1373 byte for byte.
- The [user guide](../irreversible-operations.md) (`6f529988eb96`)
  is linked from README, included in Doxygen and exported in
  library.json and the independent archive list. The [test notes](../../tests/README.md)
  and [reuse guide](../prompts/REUSE.md) describe the shared paths.

### Local verification

Windows x64, console Python 3.12.10, MinGW GCC 15.1.0, CMake and
CTest 4.0.1. Local evidence under ignored `build/p20` for fresh review.

- PASS for strict Release and Debug, 32/32 each, including active
  Release assertions and GCC `-fanalyzer` in Debug. Configured with
  `cmake -G "MinGW Makefiles" -S . -B build/p20/<config> -DCMAKE_CXX_COMPILER=g++ -DCMAKE_CXX_EXTENSIONS=OFF -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=<config>`
  and the [workflow CMAKE_CXX_FLAGS](../../.github/workflows/ci.yml).
  Ran `cmake --build build/p20/<config> --config <config> --parallel 4`,
  `python -B scripts/run_host_tests.py build/p20/<config> -C <config>`
  and `build/p20/<config>/rom_crc_example.exe` for both. See
  `Release-tests.log` and `Debug-tests.log`.
- PASS for `python -B scripts/check_package.py build/p20/pack-final --offline`
  with PlatformIO 6.1.19. All 30 members matched. Configured only
  `pack-final/client` in `pack-final-client` with the Release flags and
  examples, built with `--parallel 3`, ran
  `ctest --test-dir build/p20/pack-final-client -C Release --output-on-failure --no-tests=error`
  (1/1) and the packed ROM example. The isolated client checks a
  protection refusal without a known profile.
- PASS for `python -B scripts/check_doxygen.py` in the fresh
  `docs-final` copy. Doxygen 1.13.2 verified 11 headers, 712 declarations,
  three links and nine negative fixtures. Recompared all inputs to
  both the packed client and API checks after editing the guide.
- PASS for `python -B scripts/test_check_promptset.py` including
  269 ledger cases, host registration and missing-suite refusal,
  inventory, exports, source checks and three safety guidance fixtures.
  Checked `python -B scripts/check_promptset.py` with and without
  `--next`, `python -B scripts/check_repository.py`, `git diff --check`,
  `git diff --cached --check` and `git diff 8de5e9d --check`.
- BLOCKED locally for the workflow sanitizer configuration. The
  MinGW compiler probe cannot link `-lasan` or `-lubsan`. Repeat
  the sanitizer job with both runtimes. Online PlatformIO CLI and
  SPDX validation NOT RUN in offline scope. Repeat without `--offline`
  when permitted. Remote native, native-debug, sanitizer, package
  and doxygen NOT RUN under D052. Merge and release gates still apply.

## Review

Reread the [full prompt](../prompts/20_ds2431-protection.md) and reviewed
the working diff in two self-review passes. This is the software delivery
phase. No independent review is claimed.

- **Source and behavior.** `preparation` matched all five CRC pairs
  in stage 3 vector D, 18 acquisitions and 428 TX / 208 RX bytes for
  four equal copies, then six reads and one separately approved register
  copy. `continuity`, `interrupted` and `otherWriter` refused stale,
  reordered, interrupted and missing history. A second simulated Driver
  changed byte 63 and wrote FFh back without a master generation change.
  The shared revision stopped activation before traffic. `oneWay` also
  sent A5h over 07h directly to the fake and observed 05h.
- **Admission and cleanup.** The first focused run passed staging and
  programming but rejected a pointer with zero payload capacity in
  `memory_access`. Permit that existing representation and select fixed
  codes independently of the payload pointer. Focused CTest then passed
  5/5. `admission`, `settings`, `isolation` and `faults` cover control
  conflicts, finalized settings, ambiguous identity, ordinary entry
  isolation, lost completion after mutation, early power release,
  conflicting verification, explicit recovery and refusal to replay.
  Both full builds passed after the final tests.
- **Additional local probe.** Built `build/p20/sweep.cpp` with
  `g++ -std=c++17 -O2 -DNDEBUG`, workflow warnings,
  `-Iinclude -Itests -Itests/support -Lbuild/p20/Release -lfake_bus_support -lOneWireEEPROM`.
  At byte 127 all 65,536 old/desired pairs agreed with independent
  bit checks. 6,305 cases cleared one or more bits in one copy,
  256 skipped and 58,975 were denied. All 1,024 page-control and 256 factory
  patterns also passed.
- **Parity.** Read [AT21CS11 at 7c940041](../prompts/SOURCE_MAP.md#tooling-and-project-files)
  from the clean sibling at 2cdf531c. The pinned header, guide and
  checker match that checkout. Compared `writeSecurityUser`,
  `permanentlyLockSecurity`, `permanentlyEnableRomZone` and
  `permanentlyFreezeRomZones`. Retained separate named effects, final
  configuration approval and distinct already-applied and uncertain
  outcomes. The DS2431 has no independent Security-user lock command.
  Its factory byte and final copy lock govern user edits.
  `check_safety_guidance` rejects missing API and guide warnings and
  a mandatory detect-pin substitution. No [parity](../peer-api.md)
  disposition changed.

## Next action

Leave the uncommitted diff for AgentCore synchronization and fresh
review against 9fd1373. Recheck the integrated activation and ordinary
paths together. No bench access, target build, physical qualification,
independent interoperability or release evidence. Q018 and Q023 remain open.
Automatic approval review rejected cleanup of the three superseded
copies in `build/p20` (`api`, `pack`, `pack-client`) with “approval request
failed”. They remain ignored. Use `docs-final` and `pack-final` for review.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"19": "894abf46d7b08bec05cbd0dff19ee3ea64010bf4"},
  "reopened": null,
  "evidence": [
    {"reference": "Initial memory_access zero-byte payload pointer regression", "result": "FAIL"},
    {"reference": "Corrected storage admission, focused CTest 5/5 and full Release and Debug 32/32 each", "result": "PASS"},
    {"reference": "Stage 3 vector D, otherWriter, interrupted, faults and 65536 emulated byte pairs", "result": "PASS"},
    {"reference": "Offline pack 30 members, isolated client and examples, Doxygen and guidance fixtures", "result": "PASS"},
    {"reference": "Host registration, 269 prompt regressions, repository, ledger and whitespace checks", "result": "PASS"},
    {"reference": "MinGW sanitizer link probe missing libasan and libubsan", "result": "BLOCKED"},
    {"reference": "D052 remote jobs, online CLI, SDK, physical and independent interoperability evidence", "result": "NOT RUN"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
