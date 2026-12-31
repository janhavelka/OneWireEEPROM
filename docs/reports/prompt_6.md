# Prompt 6 — Specify bounded 1-Wire callbacks and deadlines

| Field | Value |
| --- | --- |
| Stage | 6 |
| Status | COMPLETE |
| Revision | b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f |
| Outputs | `transport-contract` |
| Checks | PASS |

## Evidence

### Reopened and restored on 2026-12-31

The borrowed descriptor could expire before finish. In
include/OneWireEEPROM/Transport.h, TransportCall::open now rejects mutable
and const temporaries. tests/test_transport.cpp checks both against named
lvalues. Session uses the stored BusConfig descriptor. Callback counts,
triplets, one-tick refusals, arm conflicts and autonomous release still
pass.

Previous checkpoint 526cc25ca2d3f7717a848d3baf7096d27de19a32 used 5 at
526cc25.

At b4bd0e9 the lead's strict Windows GCC 15.2 Release suite passed 49/49
including `transport_contract`.

### Shared verification

On 2026-12-31 the temporary borrow fix in 39944ce reopened 6 and
its transitive consumers through 29, including 63 before 26.
The stage 5 result types and summarizer are unchanged. No alternative
replaces these inputs. Stages 30-37 were already open.

The lead used Ninja, strict conversion warnings, no exceptions or RTTI
and `python scripts/run_host_tests.py B` in Release. On
`2f5a5778ecb57921241e250fa661ee8a83c345ca`, WSL GCC 13.3 Debug
with nonrecovering ASan and UBSan passed 49/49. Doxygen 1.13.2 passed
15 headers, 837 declarations and negative controls. Only Python bench
logic and tests, its guide and the runner timeout changed through
b4bd0e9. These results cover the identical C++ inputs, not the later
runner changes or subsequent changelog edit. Host simulation only.
Hosted CI deferred under D052.

### History at 2026-12-26 (526cc25)

Reopened 2026-12-26 during the review of stages 13 and 14 at 2c74a01.
Prior acceptance at 37d4639 is retained below.
Session setup could forget an unexplained hold. The copy estimate
could admit conflicting circuit and supply limits.
Revalidated at 526cc25 in the [integrated checks](prompt_14.md#integrated-recheck).
Passed `transport_contract`.

Reopened 2026-12-26 during the review of stages 11 and 12 at a201a2d.
Prior acceptance at ab4c3ab is retained below.
A raw copy plan could omit the autonomous arm and release bounds.
Revalidated at 37d4639 in the [integrated checks](prompt_12.md#integrated-recheck).
Passed `transport_contract`.

Reopened 2026-12-26 during [stage 13](prompt_13.md) at 577b30f.
Previous acceptance at 93f1d90 is retained below.
A transient non-Off assist observation could be lost before unlock.
Revalidated on ab4c3ab in the [clean native and consumer runs](prompt_13.md#checks).
`transport_contract` passed the unexpected assist, matching speed and
checked read regressions with both independent reviews.

### 2026-12-26 · Final local verification

Tested the working diff over `93f1d90` on main. The starting checkout
matched local origin/main and was clean. The full change from `cd2e048`
contains only this stage. The 21 paths excluding this report, index and
progress have SHA-256
`756ed775b0729401662df9e9285164317bbfc894d690e656b6c1fd19aff15d5f`
by the [stage 3 procedure](prompt_3.md#review). The six updated paths
over `93f1d90` are Transport.h, Transport.cpp, test_transport.cpp,
check_doxygen.py, architecture.md and tests/README.md.

Recomputed the earlier digests, matched the saved host and client logs,
checked the earlier Doxygen inputs and verified all 18 archive members
and both fingerprints at `e062ff8`, `3513e40` and `93f1d90`. Rechecked
[stage 5](prompt_5.md) at `74d8a24` and the current Transfer, read and
attempt paths. The additive counters and integration edits below preserve
the producer's behavior. No alternative input. The [stage 3 timing
table](../first-profile-evidence.md#final-slot-and-power) still matches
`3ee065f`. Reopened the pinned sibling sources read-only. Clean local
heads A `5ba8ab7`, E `d298f17` and M `3c8cad6` have the same Bus.h and
Config.h inputs as the [source comparison](#source-and-parity-checks).

On Windows used the [local commands](#local-checks) with GCC 15.1.0,
GNU Make 4.4.1 and CMake/CTest 4.0.1 under `build/p6-accept`.
Used Python 3.12.10 for repository and queue checks and 3.11.5 for
temporary directories. All results below apply to the working diff.

- PASS for Release and Debug in strict-release and strict-debug with
  `-DCMAKE_CXX_STANDARD=17 -DCMAKE_CXX_STANDARD_REQUIRED=ON`, extensions
  off and the workflow flags, including Debug `-fanalyzer`. Confirmed
  `-std=c++17` in the generated flags. All three suites ran in each
  build. Both ROM examples returned family 02. An additional 96 cases
  exercised two calls against one original deadline across wrap, with
  varying tick size, gaps, routing, ownership and a one-tick shortfall.
- PASS for `python -B scripts/check_doxygen.py` on the byte-checked docs
  copy with Doxygen 1.13.2. Six headers, 259 public declarations, private
  inventory, both links and nine negative cases.
- PASS for `python -B scripts/check_package.py build/p6-accept/pack`
  with fresh pack-pio state and the full PlatformIO 6.1.19 CLI. Rechecked
  all 18 members against the checkout. Member fingerprint unchanged,
  contents SHA-256
  `0408c365b8cdf6c8e900ba2e41731d26fb923455470f65af57531b0927ab63b5`.
  Built pack/client in strict-client using the same Release flags and
  examples enabled. CTest passed packed_client 1/1 and the packed ROM
  example returned family 02.
- PASS for `python -B -u scripts/test_check_promptset.py` including the
  host control and eight failures, checkout, archive, production and
  source guards and 269 prompt cases. Two venv runs lost subprocess
  output in different cases. The unchanged suite passed using the
  installed 3.11.5 interpreter directly. The repository, prompt and
  whitespace checks below passed. The queue moved from 6 to 7.
- The optional local sanitizer probe remains BLOCKED. Ninja stalled
  during configuration and MinGW Makefiles confirmed missing libasan
  and libubsan at link time. Repeat the workflow sanitizer commands on
  Linux GCC. Remote native, native-debug, sanitizer, package and doxygen
  are NOT RUN and unverified under D052. Merge and release gates stand.

Automatic approval failed for removing completed local build outputs.
The ignored `build/p6-accept`, `build/p6-power-independent` and
`build/p6-consumer-independent` trees remain outside the package.

### 2026-12-26 · Focused repair at 93f1d90

The strict Release build of `f7f7678877f161268359b5aeb78fa5966823160e`
reproduced eight failed assertions in `searches` and `powerTiming`.
Two additional cases in `tests/test_transport.cpp` reproduced a false
release when the clock reversed at final-slot or disputed arm return
and caught up before completion. The repaired `src/Transport.cpp` has
SHA-256 `e38d657cc13ccc725bad6d2546ad8c0236558c5b857374d97d2ba61fc717e260`.

- `triplet` reserves the second sample, direction and safe exit at the
  first slot's dispatch check. A one-tick shortfall prevents all slots
  in standard and overdrive modes.
- `poweredBit` disarms before dispatch if the arm phase exhausted its
  own allowance, even with unused ordinary commands.
- `poweredBit` records a reversal on either side of the trigger sample.
  `cleanup` still waits for autonomous completion and checks elapsed
  time at return. A reversal invalidates hold evidence, retains the
  lease and latches uncertain assist.

On Windows with GCC 15.1.0, CMake/CTest 4.0.1, Ninja 1.12.1 and Python
3.12.10, both strict C++17 builds passed all three registered host suites
and both ROM examples returned family 02. Used the [local commands](#local-checks)
with generator Ninja, C++ extensions off, the workflow warning flags and
`-fanalyzer` for Debug. Logs are under `build/sync0959` in `repro.log`,
`edge-repro.log`, `release-host.log` and `debug-host.log`. Remote CI remains deferred under
D052. No target or physical tests ran. Acceptance was still open at this checkpoint.

### 2026-12-26 · Acceptance review

Reopened on 3513e40. A one-tick shortfall permitted a software triplet
to start. A reversed clock during a hold let an early completion pass
cleanup and unlock. No downstream stage had started.

### 2026-12-26 · Checkpoint review

Reopened stage 6 on e062ff8 after reproducing a clock reversal during
acquisition and arming that a later owner query masked. The final slot
could run. No downstream stage had started.

The clean checkpoint on main was one commit ahead of local origin/main
with no later changes or untracked inputs. Verified the initial 21-file
digest below, the saved native logs, the packed archive against the
checkout and both fingerprints. The public Doxygen inputs and XML
matched. The saved copy of src/Transport.cpp predated the last changes
and lies outside Doxygen INPUT. Rechecked the stage 5 handoff at 74d8a24,
including `Transfer::status`, `ReadResult::recordChunk`, `recordAttempt`
and their clients. Only the additive byte accounting and integration
edits described below affect those inputs. The stage 3 timing source and
the sibling pins still match. No alternative input.

The repaired working diff over e062ff8 changes Transport.h, Transport.cpp,
test_transport.cpp, tests/README.md, architecture and tooling notes plus
this report and the index. The **full stage** over cd2e048 has SHA-256
`0edfdcae7747d58ea37b90980c1faf436375a8865674d39d72456515a22d19da`
using the same 21 paths and procedure below.

#### Repeated checks on the repaired diff

Used the Windows tool versions and commands under [local checks](#local-checks)
with a new build-p6-resume directory. Python 3.11.5 ran the temporary
directory checks from a fresh venv without pip. Python 3.12.10 ran the
repository and prompt validators.

- PASS for strict C++17 Release and Debug with GCC analysis in separate
  Release-2 and Debug-2 directories. `run_host_tests.py` verified all
  three suites in each build and both ROM examples returned family 02.
- PASS for Doxygen 1.13.2 on the byte-checked docs-2 copy of the
  18 consumer files, Doxyfile and six scripts. Six headers, 258 public
  declarations, private inventory, both links and nine negative cases.
- PASS for the full PlatformIO 6.1.19 CLI in cli-2 with fresh pio-2
  state. All 18 files matched. Member fingerprint unchanged, contents
  SHA-256 `76c0523a97fee49b854f64e19a5924cab1c8af8e7c2fb511f4ee444a5fc9bb57`.
  Built cli-2/client in cli-2-client. CTest passed packed_client 1/1
  and the packed ROM example returned family 02.
- PASS for `python scripts/test_check_promptset.py` including the host,
  checkout, archive, production and source checks and 269 prompt cases.
  The repository and prompt validators and working, cached and whole-stage
  whitespace checks passed. The queue returned to 6 on reopening and
  advanced to 7 on closure.
- Local sanitizer link probe still BLOCKED by missing libasan and
  libubsan. Remote native, native-debug, sanitizer, package and doxygen
  remain NOT RUN and unverified under D052. Merge and release gates stand.

Automatic approval failed for cleanup of the completed builds and
disposable probes. The ignored build-p6-resume, build-p6-master-review
and build-p6-consumer-review directories remain local and outside the
consumer package.

### 2026-12-26 · Initial delivery

AgentCore working diff over cd2e04897172f4ea371e3e53b2ede64673444ebb. The initial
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

2026-12-31. Rechecked the full prompt against the revised inputs and the
cases above. The earlier evidence below remains specific to its original
revision.

### History at 2026-12-26 (526cc25)

### 2026-12-26 · Independent acceptance and retest

Reread the [complete prompt](../prompts/6_transport-contract.md) and
reviewed the full diff from `cd2e048`. Reproduced the eight failing
assertions on `f7f7678` with GCC Release and checked its subsequent
repairs. Two concurrent read-only reviewers independently challenged
`93f1d90` and rechecked the integrated working diff. No findings remain.

- **Master and power**. A stalled trigger-return sample followed by a
  clock catch-up let 10,004 µs pass as 10,005 µs and released the lease.
  Reproduced for the final slot and a contradictory arm. `poweredBit`
  now drains autonomous power and retains uncertain ownership on either
  stalled or reversed timing. `powerTiming` covers both sources across
  wrap. The independent retest passed six early returns, 72 power and
  timing cases and 570 combinations of callback and cleanup evidence.
- **Consumer and deadlines**. After a first sample, a one-tick delay
  allowed a second sample with 11 µs left for 12 µs of work at standard
  speed and 15 µs for 16 µs in overdrive. `triplet` now uses `slot`
  and `prepare` for both reads
  and reserves the remaining slots and exit at every dispatch. `searches`
  checks the sent direction, refusal before each slot and no replay.
  Reproduced reset forwarding an uncertain copy or an image comparison.
  `checked` rejects those contradictions. For the [diagnostic
  comparison](../peer-api.md#lifecycle-transport-and-identity), it now
  carries a known `Reply::index` into `Transfer::index`. `ordinary`,
  `blocks` and `powerFailures` verify rejection, independent signed detail
  and cleanup, and a disputed final slot. The independent retest passed
  399 position and count cases plus the timing and no-replay probes.

### 2026-12-26 · Checkpoint and repair review

Reread the [original prompt](../prompts/6_transport-contract.md).
Two independent read-only reviewers checked e062ff8 against cd2e048.
Reproduced their findings with focused host cases, then repeated the
affected reviews on the working diff, including the final recovery and
borrowed timing changes. Both reviewers passed. No open stage 6 findings.

- The master and power review found that a slot could count toward its
  own hold. `powerTiming` checks 10,005 µs after callback return across
  wrap. One tick less blocks reset and unlock. `contradictoryPower`
  and `powerFailures` retain Possible and await independent completion
  after a disputed disarm or contradictory Uncertain refusal. `estimate`
  now reserves four callbacks for the worst case, 10,021 µs with the
  synthetic row. The overdrive case admits 10,037 µs and uses 10,033 µs
  on success. A one-tick admission shortfall prevents arming.
- `lostReservation` verifies that a conflicting lease during failed
  recovery or release cannot permit a later unlock. `shared` now requires
  standard speed before release even when recovery only confirmed idle.
  `searches` rejects a callback's unsupported absence claim.
- The consumer review found stale failure phases, hidden clock reversals
  and an uncharged owner check during power. `blocks` preserves the
  attempted phase on refusal. `deadlines` and `powerTiming` bracket
  checks with clock samples. `exitTime` reserves speed restoration and
  final checks for both ownership modes. The borrowed slot case now
  reserves 12 µs, with no upstream charge for passive checks. Exact and
  one-tick-short tests covered slots, waits and power in both modes.

### 2026-12-26 · Initial delivery review

Reread the [full prompt](../prompts/6_transport-contract.md) and reviewed
the integrated changes. Two independent concurrent read-only reviewers
checked the working diff over cd2e048. Reproduced the reported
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

Use the refreshed host handoff for stage 7. Hardware qualification remains
open.

### History at 2026-12-26 (526cc25)

Stage 63 maps the same descriptor to pinned master implementations.
The [audit](prompt_13.md) closes the host review only.

### Previous handoff at 93f1d90

[Stage 7](../prompts/7_fake-bus.md) implements the reusable fake and bridge
model against this descriptor. Rerun all three host suites. Bus lifecycle,
byte fallback, participant envelopes, search and powered integration
remain with 8–12. Stage 50 owns the separate pulse interface.
Host evidence only. No target, hardware or interoperability claim.
The reviewed changes remain uncommitted for AgentCore, which owns all
Git writes and synchronization.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"5": "526cc25ca2d3f7717a848d3baf7096d27de19a32"},
  "reopened": null,
  "evidence": [
    {"reference": "b4bd0e9 strict Release host 49/49 including transport_contract", "result": "PASS"},
    {"reference": "Unexplained power and conflicting supply at 2c74a01, combined errors at 36df6c1 and refused recovery at 0b135fe", "result": "FAIL"},
    {"reference": "2026-12-26 integrated retest at 526cc25 including transport_contract", "result": "PASS"},
    {"reference": "Raw copy without a bounded circuit before repair", "result": "FAIL"},
    {"reference": "2026-12-26 integrated retest at 37d4639 including transport_contract", "result": "PASS"},
    {"reference": "2026-12-26 stage 13 clean retest and independent checks at ab4c3ab", "result": "PASS"},
    {"reference": "Final working diff over 93f1d90, independent timing, power, triplet and diagnostic retests", "result": "PASS"},
    {"reference": "Strict C++17 Release and GCC analysis Debug, three host suites each, isolated packed_client and three ROM examples", "result": "PASS"},
    {"reference": "PlatformIO 6.1.19 CLI, 18 files, Doxygen 1.13.2 with 259 declarations, repository and 269 prompt regressions", "result": "PASS"},
    {"reference": "Focused repair over f7f7678, three host suites each in strict Release and GCC analysis Debug", "result": "PASS"},
    {"reference": "Triplet admission and hold reversal on 3513e40", "result": "FAIL"},
    {"reference": "Repaired callback timing, disputed power, speed restoration and reservation regressions over e062ff8", "result": "PASS"},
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
