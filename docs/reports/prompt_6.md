# Prompt 6 — Specify bounded 1-Wire callbacks and deadlines

| Field | Value |
| --- | --- |
| Stage | 6 |
| Status | COMPLETE |
| Revision | cd2e04897172f4ea371e3e53b2ede64673444ebb |
| Outputs | `transport-contract` |
| Checks | PASS |

## Evidence

2026-12-26. AgentCore working diff over the revision above. The initial
tree was clean on main at the local origin/main. No previous stage 6
report or alternative input. Before this change the [stage 5](prompt_5.md)
code, tests and packed client matched the accepted revision. The
[timing evidence](../first-profile-evidence.md#final-slot-and-power)
is unchanged from 3ee065f. The 21 changed files excluding this report,
the index and progress have combined SHA-256
`30b59d1e7c963a6f3c6c973f8f4d171b3f6f8faff81b8a9c6ca59d606e213f84`
using the sorted path, NUL and raw digest procedure in [stage 3](prompt_3.md#review).

### Source and parity checks

Inspected the [source map](../prompts/SOURCE_MAP.md) objects read-only.
AT21CS11 7c94004 and 24Cxx 104dd7e matched their clean HEAD and
local origin/main. MB85RC Config.h matched af1aba7 at cd95ada.
Checked the [matrix](../peer-api.md#lifecycle-transport-and-identity)
including the backend and tool rows. No disposition changed.

- A Bus.h, README ownership and Transport.h informed the borrowed
  lifetime, noncopyable call, phase and timing checks. E Config.h,
  BlockingMemory.h and M Config.h informed callback limits and physical
  counts. `ordinary`, `blocks` and `deadlines` exercise a finite shared
  budget, separate reset samples and the absence of implicit retries.
  There is no I²C address, ACK polling or generic special transfer.
- E IdfTransportHelpers and WireTransportHelpers and M IdfI2cTransport
  and I2cTransport distinguish submitted prefixes, discards and timeout
  restoration. `powerFailures` preserves signed detail, possible dispatch
  and separate cleanup. Actual SDK mapping, temporary settings and
  quiescence proofs remain with 31–32 and 36–37. The A/M timing guards
  inform the direct clock and delay checks in scripts/check_repository.py.
- The [stage 3](../first-profile-evidence.md#final-slot-and-power)
  DS2431 Rev 16 and original DS24B33 Rev 6 page 4 boundaries supply
  the synthetic 10,005 and 5,000 µs cases. D051 still excludes switched
  zero-offset copies. [Master conformance](../prompts/ENGINEERING.md#master-conformance)
  supplies the triplet choices and GPIO, RMT, UART, DS2482-100/800,
  DS2484 and DS2480B capability comparisons. These ordinary descriptor
  shapes grant no device, backend or pulse capability.

### Delivered paths

- [Transport.h](../../include/OneWireEEPROM/Transport.h) and
  [Transport.cpp](../../src/Transport.cpp) provide `Transport`,
  `TransportPlan`, `estimate` and `TransportCall`. `open` uses the passive
  estimate, validates live authority and reserves or borrows the exact
  route. `budget` applies `remaining` to the original job and complete
  call. `checkpoint` samples the owner and backend. The backend keeps
  the single live `MasterState`. Its `invalidate` retains the reservation.
  `finish` unlocks only acquired, safely released ownership.
- `checked` validates phase, count, sample and effect together.
  `readBlock` and `writeBlock` use `block` and the new `Transfer::addBytes`
  in Types.h and Types.cpp. `ReadResult::recordChunk` shares the same
  saturating counters. The existing `status_results` client still checks
  overflow and partial reads. `triplet` uses `slot` only when acceleration
  was absent before dispatch. `poweredBit` reserves one final bit and
  uses `cleanup` to disarm or await the autonomous interval. Feed
  `effect()` to `UnitResult::recordAttempt`. Only later profile evidence
  can refine Possible to Confirmed.
- [transport_contract](../../tests/test_transport.cpp) covers the paths
  above, including `descriptors`, `bounds`, `searches`, `shared`,
  `electrical` and `contradictoryPower`. Updated CMake, the umbrella,
  library.json, the isolated client, export and checkout inventories,
  Doxygen declarations, host runner and regression fixtures. Documented
  the [callback contract](../architecture.md#checked-callbacks) and
  updated README, changelog, requirements, verification and tooling
  guides and test provenance.

### Local checks

Windows, Git 2.52.0.windows.1, GCC 15.1.0, GNU Make 4.4.1,
CMake and CTest 4.0.1. Used Python 3.12.10 for repository and prompt
checks and 3.11.5 for temporary directory users. Windows denied the
3.12 host runner and packer access to their own temporary directories.
Outside-sandbox retries were unavailable. Ninja stalled during compiler
identification. Fresh MinGW Makefiles builds and Python 3.11.5
completed the unchanged checks inside the workspace.

- PASS `python scripts/check_promptset.py --next`, initially 6 and
  7 after closure,
  `python scripts/check_promptset.py`, `python scripts/check_repository.py`,
  `git diff --check` and `git diff --cached --check`. Checked untracked
  file whitespace and LF separately. `python scripts/test_check_promptset.py`
  passed the host runner control and eight failures, checkout, package,
  production, timing and source guards and 269 prompt cases.
- PASS for each `MODE` of Release and Debug, using the corresponding
  [workflow flags](../../.github/workflows/ci.yml) for `FLAGS`, including
  `-fanalyzer` for Debug and no RTTI or exceptions in either. Both ran
  `crc_and_rom`, `status_results` and `transport_contract` (3/3).
  Both examples reported valid ROM, family 02.

~~~sh
cmake -S . -B build-p6/makeMODE -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER=g++ -DCMAKE_CXX_EXTENSIONS=OFF -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=MODE -DCMAKE_CXX_FLAGS="FLAGS"
cmake --build build-p6/makeMODE --config MODE --parallel 2
python scripts/run_host_tests.py build-p6/makeMODE -C MODE
./build-p6/makeMODE/rom_crc_example
~~~

- PASS `python -B scripts/check_doxygen.py` with Doxygen 1.13.2 on
  a fresh byte-checked input copy under build-p6/docs4. Six headers,
  258 public declarations, private XML inventory, both links and nine
  negative cases. Named function pointer types resolved the initial
  inline declaration warnings. Checked private XML fields separately
  after Doxygen emitted them despite EXTRACT_PRIVATE being off.
- PASS `python scripts/check_package.py build-p6/cli6` including the full
  PlatformIO Core 6.1.19 CLI. Used a 3.11.5 venv without pip with the
  installed packer's site-packages on PYTHONPATH and a fresh project-local
  PLATFORMIO_CORE_DIR. All 18 members matched byte for byte. Ran the
  [isolated client procedure](../prompts/VERIFICATION.md#plan-documentation-and-package-inventory)
  with source build-p6/cli6/client and output build-p6/cli6-client,
  the same strict Release flags, generator and examples enabled.
  CTest passed packed_client 1/1 and the packed example reported family
  02. Working diff member and contents SHA-256 respectively
  `395c1068d22947c5f6344eb9ceb99f43a8f374df5d083f1be0328ffc0b8fd416`
  and `208eec5ac4421ec7f7e5fca0561d6ec9b30e09e9d5ac6a76b202f422d5c9a260`.
  This supplies no committed candidate identity.
- Local sanitizer configuration BLOCKED at the compiler link probe.
  MinGW lacks libasan and libubsan. Repeat the workflow sanitizer Debug
  flags and host runner on a supported Linux GCC installation. Remote
  native, native-debug, sanitizer, package and doxygen jobs NOT RUN
  under D052. Exact-commit merge and release requirements remain open.

The ignored build-p6 directory remains local. Windows denied access
to the failed 3.12 runner's temporary directory. Approval requests for
removing the scoped build output failed. No build products enter the
handoff or the consumer export.

## Review

Reread the [full prompt](../prompts/6_transport-contract.md) and reviewed
the integrated changes. Two independent concurrent read-only reviewers
checked the working diff on the base above. Reproduced the reported
failures, added regression cases and repeated the affected reviews.

- **Master, triplet and power**. Contradictory arm evidence could skip
  the hold. A lost lease could prompt disarm or quarantine of a different
  owner. Use one post-arm snapshot and require the same unused arm.
  A well-formed Protocol refusal now proves non-dispatch just like a
  timeout with positive Unsent evidence. Impossible or late release
  reports quarantine the resource. A blocked reset preserves the
  original cleanup-only error. The reviewer rechecked the suite,
  70 lease and wrap variants, 12 cleanup timings, four post-arm snapshots
  and four overdrive budgets. No remaining findings.
- **Consumer, deadlines and integration**. Prechecks were counted
  twice and the final owner check could escape the budget. A later
  sample could hide a clock reversal. Charge checks once, measure
  through cleanup and validate each elapsed interval. Both reviewers
  found that an idle bridge reset prevented recovery. Reserve before
  recovery and recheck the full master state before selection. Require
  both overdrive transitions and reserve the return before arming.
  A 10,033 µs synthetic call passes. One tick less prevents arming.
  The independent retest passed 360 additional ordinary calls including
  wrap, tick rounding, borrowed and acquired ownership. No remaining
  findings. Stage 5 behavior and earlier evidence remain valid.

## Next action

[Stage 7](../prompts/7_fake-bus.md) implements the reusable fake and bridge
model against this descriptor. Rerun all three host suites. Bus lifecycle,
byte fallback, participant envelopes, search and powered integration
remain with 8–12. Stage 50 owns the separate pulse interface.
Host evidence only. No target, hardware or interoperability claim.
AgentCore owns all Git writes and synchronization.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"5": "74d8a24cde59d0a74abea4b8a2983235ae666fb6"},
  "reopened": null,
  "evidence": [
    {"reference": "Stage 5 inputs, stage 3 windows and pinned parity sources", "result": "PASS"},
    {"reference": "Strict Release and GCC analysis Debug, three native suites and ROM example", "result": "PASS"},
    {"reference": "PlatformIO 6.1.19 CLI, 18 members, isolated client and packed example", "result": "PASS"},
    {"reference": "Doxygen 1.13.2, 258 declarations, private inventory and warning regressions", "result": "PASS"},
    {"reference": "Repository, whitespace, host runner and 269 prompt regressions", "result": "PASS"},
    {"reference": "Independent power and consumer reviews with focused repair retests", "result": "PASS"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
