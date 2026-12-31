# Prompt 35 — Document the reviewed memory interface for firmware and TEDS

| Field | Value |
| --- | --- |
| Stage | 35 |
| Status | COMPLETE |
| Revision | 2c77ef9917e35a75dc36f2195a11adfbd123790b |
| Outputs | `consumer-handoff` |
| Checks | PASS |

## Evidence

### Integrated checks on 2026-12-31

PlatformIO 6.1.19, `python scripts/check_package.py P --offline --candidate SHA`
at the report revision, 82 consumer files (identity below) and 12 native
support files. Support SHA-256 in member and content order follows.

- `34489cb8ff1a9e43a1b4370fbf4fcc84c40c9c2dc9298135abb27f11154b2441`
- `061f08d3cf5159a801cb0a722985c456f00e63d21d41aaa9b1866d229f677638`

The lead ran `scripts/test_distribution.py OUT --candidate-pack P --pio-cache CORE --pio-worktree`.
The candidate and same-version fixtures passed. Online CLI manifest
validation and hosted jobs remain outside this offline result (D052).

Phase d closed against [34](prompt_34.md). The lead's `verify_owner`
ran the standalone client without support, then the composed owner
suites on both original geometries with matching support and the
checkout hidden. It rejected an older pair at the same version. Provider, relocation and map checks passed.

### Earlier checkpoint at b4bd0e9

### Phase d comparison on 2026-12-31

The earlier comparison records remain the source and license baseline. The
candidate retains the public C++17 owner and shared parser-free job.
The phase c table below gives the earlier fault expectations.
The lead's simulated retest covers these prompt requirements.

| Requirement | Passing host evidence |
| --- | --- |
| Read-only capture and scheduling | `owner_read` exercises `sourceRules`, `direct`, `rawFault`, `captures`, `sharedLine` and `windows` for cross-unit counts, changed sources, paired `captures`, quarantine and bounded dispatch. |
| Polling and delivery | `owner_maintenance` exercises `scheduling`, `verifyEvidence`, `lateResult`, `pendingRead` and `powerFailures` for one-unit progress, stale delivery, remote filtering, holds and cleanup. |
| Ordered maintenance | `footprints` and `checkFrames` distinguish three changed-unit pairs from two for a skip and trace temporary 0, 2, 3 and final 0. `refusals` and `rowStops` challenge authority, drift and validation. |
| Restart and reconciliation | `restarts`, `lostPending`, `missingCompletion`, `lostClose`, `movedTarget` and `closure` retain unresolved charges without replay. `owner_recovery` tests `persistence` and `secondInterruption` for DS24B33 recovery under D036. |

`c4f9a88` moved maintenance types into their own namespace and added
`tests/owner_headers.cpp`. In `examples/owner/Maintenance.cpp`, `Owner::admit`
validates temporary bytes before the pending save and `Owner::page`
rechecks readback. `temporaryValidation` separates zero-copy rejection
from post-copy failure. `pageBudget` distinguishes 512 from 544 bytes.
`2f5a577` includes approvals, rollback, validation and reconciliation in
time bounds. `serviceBounds`, `reviewBounds`, `lateApproval` and `rejectedRecords`
exercise exact budgets and journal ownership. `admissionRollback` in all
three suites checks release separately from the primary cause.

Local Ninja Release builds (GCC 15.2) used the extracted candidate
with examples enabled, expected SHA `b4bd0e9`
and version 0.1.0-dev.1. Direct without support passed packed_client
1/1. Composed with matching support passed 5/5 including the fake
client and packed owner read, maintenance and recovery suites.
These focused builds leave the full verify_owner inventory, link map
and older-pair controls open.

### Candidate archives

The lead ran `python scripts/check_package.py P --offline --candidate SHA`
with PlatformIO 6.1.19 on clean Windows `b4bd0e9`. SHA-256 identities
from the two generated records follow.

| Archive | Sorted members | Unpacked contents |
| --- | --- | --- |
| Consumer (79) | `dae8968a5811a733c9b7c44b2652ed51d40b4b6dfb9bab6c0fd2a06e5d53902d` | `4985a0dc57810b82ae22c87d0c636e93926838977855198ee25919dc284a4807` |
| Native support (12) | `34489cb8ff1a9e43a1b4370fbf4fcc84c40c9c2dc9298135abb27f11154b2441` | `173793f1cf24bbdf71b6561b81a20048b83c9d0fe15549f288b50c9e3fffdba5` |

CLI manifest validation was NOT RUN. The distribution result is
pending, so the structured archive stays open.

The [lead checks](prompt_30.md#lead-checks) cover Windows Release
49/49 at `b4bd0e9` and sanitizer 49/49 at `2f5a577` on unchanged C++.
The sanitizer run predates the Python runner fixes. CI deferred under
D052. Host evidence only.

### History through the reopening on 2026-12-31

Previous report revision `a8e28f46d5c12f6a69e3a0dfdfc0437b1ded706d`. Earlier results
apply only to their recorded revisions.

2026-12-31. Phase b working changes over the base above. The
[software audit](prompt_34.md) at `c9c24b4` differs from the base only
in stage records. No alternative input. The first checkpoint linked
the shared [job](../../examples/common/Job.cpp) and fake to the owner.

### Consumer comparison

Reviewed the [comparison pins](../prompts/SOURCE_MAP.md#consumer-comparison)
using read-only Git objects. No tags in the local driver checkout. No
reviewed product or adapter pin established. No sibling code or private
inputs are included. Clean sibling observations on 2026-12-31 follow.

| Source and local HEAD | Comparison and boundary |
| --- | --- |
| [TEDS](https://github.com/janhavelka/TEDS/tree/b4ef8dcf364088f1d353530f66a6d3352cd159ad), MIT, `22229b1` | `ReadSource.h` and `src/ReadSource.cpp` unchanged from the pin. The 40/42 plans have evolved. Match synchronous context, offset, destination and source checks, preserving RX even on failure. TEDS owns the real adapter, validation, grouping, checksum and blank decisions. |
| [24Cxx](https://github.com/janhavelka/24Cxx/tree/104dd7e3cd680a298f1118130307446060bab8ff), MIT, `c5e3f61` | Adapt the request family in `EEPROM24Cxx.cpp` and bounded polling in `BlockingMemory.cpp`. Retain one deadline from admission, one synchronous physical unit per positive poll and a single terminal take. |
| [MB85RC](https://github.com/janhavelka/MB85RC/tree/af1aba71d72eb39742d0beac8a0cc5ed73a462d9), MIT, `d0df5e5` | Adapt the ID and verification gate of `MB85RC::resumeVerifiedWrite`. Reconciliation cannot promote an uncertain copy to verified or start another write. No change to [R014 dispositions](../peer-api.md). |
| SensorCore comparison `fe49b57`, local `cd451eb` | Sensor identity readiness and inputs `143`, `144`, `145` require a reviewed driver tag, a fitted read-only owner, then an adapter pinned to the same provider. Provisioning still needs the [layout decision](../consumer-integration.md#sensorcore), enrollment, power and physical evidence. |
| MachineCore comparison `0ecb0a1`, local `7e6d041` | Mainboard-local ports own their binding and schedule. Remote-only clients check copied generations at a controlled boundary. No local fallback. |

The two firmware trees have newer planning documents than their
comparison pins. Their local heads retain separate adoption gates and
local or remote ownership. Neither comparison has a root license
granting reuse. Phase c located the FieldCore comparison `cd9b2a1`
under the node checkout. Its `config/build_profiles.json` is unchanged
at local `bf606456` and supplies no driver pin. No root license found.
Keep composition
with its manifest owner. No product qualification, independent reader,
electrical measurements or authority to access hardware. Protocol evidence
remains [DS2431 Rev 16 and original DS24B33 Rev 6](../first-profile-evidence.md#source-and-applicability).
The [stage 26 review](prompt_26.md) supplies the raw count contract.
The fake implementation is unchanged since `612d98c`. The current
`core_client` includes the later raw failure cases. The
[stage 30 job](prompt_30.md) includes the admission repairs reviewed
at 34. No portable code or console behavior changed in this scope.

### Handoff

- [Port](../../examples/owner/Port.h) keeps live device, route, master and
  content checks with the owner. [Reader](../../examples/owner/Reader.cpp)
  uses `Driver::readOnce` or `read` for direct access. `capture` calls
  `readSnapshot` twice, records physical counts and publishes only after
  release, settling and rechecking all sources. See the [mapping](../consumer-integration.md#callback-mapping).
  [owner_read](../../tests/owner_read.cpp) extends the slot client's
  `rawFailure` and `secondAcquisition` cases to block transfers, two ROMs
  and independent complete captures.
- [Owner](../../examples/owner/Maintenance.cpp) calls `nextUnit` then
  `Job::start` with a verified-backup admission hook. `Owner::before`
  reserves each potential debit and checks D034 via `verifyOnce`.
  [stepJob](../../examples/common/Job.cpp) supplies the same immutable
  bytes to conditional `writeOnce`. The outer owner retains the lease
  until outcome storage and validation finish. The job still caps all
  step lengths together at 512 bytes, including repeated pages.
- [owner_maintenance](../../tests/owner_maintenance.cpp) checks
  `footprints`, `refusals`, `powerFailures`, `scheduling` and
  `cleanupAndControls`. Original page 0 is four rows or one D026 page.
  A changed unit takes three data pairs and an equal skip takes two,
  independent of controls, full preflight, page and final checks.
  The multi-page trace covers temporary 0, 2, 3 and final 0. No lock or
  marker writes. The in-memory store simulates atomic acknowledged
  snapshots. Restart cases rebuild from stored data and device bytes.
  `reconcile` requires a new owner decision and keeps uncertain effects open.
- [recoverInterrupted](../../examples/owner/Recovery.cpp) uses
  `Driver::recoverPage` with a separate durable appendix and authority
  for each request. [owner_recovery](../../tests/owner_recovery.cpp)
  retains the original debit through mismatch, lost persistence and
  second interruption. No restart resumes a recovery sequence.
- [OwnerFake](../../tests/support/OwnerFake.h) shares the existing
  fake transport, clock and synthetic line. The consumer exports seven
  owner files. The separate native support package adds the fixture and
  three tests. [verify_owner](../../scripts/test_distribution.py) checks
  standalone compilation, composition with matching support, actual test
  execution, provider maps and an older same-version pair in the existing
  package jobs. See the [distribution guide](../distribution.md).

### Local verification

Windows x64, Python 3.13.12, MinGW GCC 15.2.0, CMake and CTest 4.2.1.
The runner owns Git writes. Concurrent unrelated edits appeared after
the initial clean status. For isolated tests used a local copy of
`git archive --format=tar a8e28f4` with just the stage paths overlaid
in ignored `build/owe35b/tree`. No sibling inputs entered the builds.
The commands below use that directory for Release and the checkout
for the focused analyzer rebuild. The common flags F are
`-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -fno-exceptions -fno-rtti`.

~~~sh
cmake -G "MinGW Makefiles" -S . -B ../clean -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release "-DCMAKE_CXX_FLAGS=F"
cmake --build ../clean --parallel 2
python -B scripts/run_host_tests.py ../clean -C Release
../clean/rom_crc_example.exe
python -B scripts/check_console_replay.py ../clean/console_host.exe
~~~

The copied package control used `copy_members` for `CLIENT_FILES`,
`CONSUMER_FILES` and `SUPPORT_FILES` with the generated identities
set to 40 ones or 40 twos at version 0.1.0-dev.1. Called
`verify_owner(base/'owner', base/'b', base/'a', version, '2'*40)`
and `verify_clients(base, '1'*40, '2'*40, version)` from
`scripts/test_distribution.py`. The two trees live outside the copied
source root. Synthetic controls supply no archive identity.

Release passed all 48 required tests, the ROM example and compiled
console replay. The 25 paths excluding the report, index and progress
matched the isolated overlay byte for byte. Sorted UTF-8 paths, each
followed by NUL and its binary content SHA-256, hash together to
`0832b4bf27807f4b1e83d032e8712f2cdfe5ae564bb3a20f4656e4d6e14de88b`.

Both Debug builds passed all three owner tests. Use the configure
command above with Debug, F plus `-fanalyzer` for `build/owe35b/analysis`,
or F plus `-fsanitize=undefined -fsanitize-undefined-trap-on-error -fno-sanitize-recover=all -fno-omit-frame-pointer`
for `../trap` from the isolated copy. For each directory D ran
`cmake --build D --target owner_read owner_maintenance owner_recovery --parallel 2`
and `ctest --test-dir D -C Debug -R '^owner_' --output-on-failure --no-tests=error`.
Trap checks supply no Linux runtime sanitizer result.

The copied owner example passed standalone 1/1 and composed 5/5.
The same-version older identity failed configuration as required.
Checked 79 consumer and 12 support paths separately.
Direct and composed clients passed 1/1 each, matching support 2/2,
disabled overdrive, original and relocated installs, absent, stable
and exact-version clients 1/1 each. Rejected mixed support, multiple
providers, wrong versions and selection, enabled overdrive and fallback
to the checkout. The lead still needs to regenerate the candidate pair.

Passed `python -B scripts/check_repository.py`,
`python -B scripts/check_promptset.py` with and without `--next`,
`python -B scripts/generate_version.py check`, `git diff --check`
and `git diff --cached --check`. Both runs of
`python -B scripts/test_check_promptset.py` printed PASS for registration,
inventory, production controls and 282 cases but exited 1 in fixture
cleanup at `shutil.rmtree` with Windows error 5 on the disposable
`docs/prompts` directory. Removed both verified disposable trees and
the stage build tree using PowerShell. Repeat the checker outside this
sandbox for a clean exit.

During the second run the shared branch advanced to
`e3cfe15d4977998650920fa8cb75c9f153ba555f`. Its 17 changed files
do not overlap the stage paths. The working checkout then reported
`REPORT_UNEXPECTED` while a concurrent report had no ledger entry.
Left that work to its owner. The earlier archive controls apply only
to the isolated stage changes over `a8e28f4`.

Repeated the isolated Release procedure over `git archive --format=tar e3cfe15`
in `build/owe35final/tree` with `cmake --build ../clean --parallel 6`.
The 25 paths matched the same hash. All 48 tests, the ROM example,
console replay, repository checks and prompt selection passed there.

The pinned Doxygen check stopped at `[DOC_VERSION] expected 1.13.2, got 1.15.0`.
Rerun `python -B scripts/check_doxygen.py` with 1.13.2 and empty
`build/doxygen`. PlatformIO, network-dependent checks, WSL sanitizers,
SDK builds and hardware NOT RUN in this sandbox. Remote native,
native-debug, sanitizer, doxygen, package and package-windows NOT RUN
under D052. No remote dispatch or polling.

## Review

Full prompt rechecked on 2026-12-31 against the integrated tree.
The source review at `b4bd0e9` and the implementation review through
`a1fab13` closed the timing, rollback and lost diagnostic findings.
See [33](prompt_33.md) for the runner retests.

The full prompt comparison retains the source and license limits above.
The external owner binds the route and generations without TEDS or an SDK.
The phase d cases above cover read-only two-pass publication, all three
budgets, per-unit polling, stale local and remote results, temporary and
final page validation, durable restart and zero-copy reconciliation.
D036 retains both possible debits and refuses a third attempt. The
timing and journal fixes passed again with the extracted owner.

### Prior review at b4bd0e9

The requirements reviewer accepted the source at `b4bd0e9`. The
implementation reviewer at `2f5a577` confirmed the former timing
overruns now refuse, unallocated refusals preserve the prior journal,
and allocated refusals record their own cause. These checks cover
the repaired example. Phase d acceptance still needs a current 34
verdict and the remaining distribution controls.

### Earlier findings through 2026-12-31

The initial `footprints` test found a DS2431 final page 0 expectation
pointing at the first temporary row for all four rows. The existing
`Job::start` repeat check refused the plan before traffic. Corrected
the offset in `Owner::append` and repeated both geometries successfully.

The first combined restart test exceeded the Windows stack with many
simultaneous two-master fixtures. Split independent cases into separate
functions. The power test now injects activation evidence loss at power
completion, where the fixture reports it. The late drift test changes
storage at the driver's first F0 opcode, before the DS24B33 model loads
the addressed page. Injecting later missed that load and failed the
two-consistent-samples test. Confirmed
zero skips and stages on that unit and preserved earlier debits.
Reread the [full assignment](../prompts/35_consumer-handoff.md) and
reviewed the integrated paths at the first checkpoint.
The report checker initially interpreted a sibling prompt range as
local stage IDs. Named the external inputs individually and rechecked.

### Phase c independent review

On 2026-12-31 reviewed `db31d35a435764ac07ec773309d79aa9a08849b1`
against `e3cfe15d4977998650920fa8cb75c9f153ba555f`. The table retains
the phase b base shared with the index. The clean export selected 35.
The concurrent Arduino review reopened the
[software audit](prompt_34.md) for console and runner evidence.
Retain the prior input and reopen the handoff pending that review.
The portable sources, public headers, fake bus, slot client and
`examples/common/Job.*` were unchanged from `c9c24b4` through this commit.

Reread the complete prompt, comparison pins and integrated changes.
The external example links only `console_job` and the public core.
`Job::start` preflights every unit and `stepJob` executes the same
read, verify and conditional edit paths used by `Console` and the
`parserFree` regression. The seven owner files separate raw capture,
durable polling and D036. Maintenance is the largest part, but its
additional checks cover different times and responsibilities. No second
scheduler, wire protocol, format parser or SDK dependency was needed.

A separate maintenance and restart review found four gaps. Nine local
probes failed before repair. A lost pending acknowledgment allowed ID
reuse after reconciliation. `Owner::begin` now consumes manual and
automatic sequences on any pending save attempt. A newly pending record
could allow a read during polling or delivery. `live` and `progress`
now refuse it. The simulated store also accepted changed temporary
bytes and released admission on a lost close acknowledgment.
`Disk::samePlan` checks the immutable request, binding and ordered
extents on permission and append. A lost close reply keeps the live
gate closed until the store proves closure. A fresh review of the
repairs found no blocking regression. Expanded fixture counters to
`MaxJobUnits` after that review identified a 17-slot limit.

| Prompt cases and observations | Mutations rejected by the host tests |
| --- | --- |
| `sourceRules`, `direct`, `rawFault`, `unlockFailure` | Early owner callback, wrong offset, crossing via `readOnce`, accepted mutation, false prefix or participation, dropped RX or cleanup, short, excess, idle-high and cancellation treated as success. Origin 3 plus 4 or 28 gives 7/8 or 31/32. A failed last chunk leaves the prior image untouched. |
| `captures`, `sharedLine` | Invented erased byte or integrity, skipped full comparison, missing final source check, accepting pending maintenance, failed restoration or lost quarantine. A stable one-byte change stops after 8 or 32 raw callbacks. Two ROMs use one lease. |
| `windows`, `scheduling`, `pendingRead`, `lateResult`, `verifyEvidence` | Ignored dispatch, line, CPU, upstream, power, storage, gap or deadline, wrong data offset, cross-port delivery, stale ID, ROM, connection or configuration, repeated take and early dispatch. Four 136-command frames plus two borrowed checks each, three outer callbacks, owner and settling require 11,100,164 µs. The trace includes upstream contention. Remote filtering adds zero traffic. |
| `footprints`, `checkFrames` | Missing or additional pair, wrong control sequence, extra verification after change or skip, stale final 0 and wrong order. For page bases 0, 64, 96, 0 add 0/8/16/24 on DS2431 or just 0 on DS24B33. Offsets 31, 70, 97, 31 change. Each full capture takes 32 frames. Each page check adds eight or two. DS2431 adds one initial control pair and three per step at 128. Data pairs count two before copy and one after a change. Moving the owner pair after the copy preserved totals but failed the driver boundary check. |
| `refusals`, `rowStops`, `changedPlan`, `damagedBackup` | Disabled markers or blank gate, omitted initial or per-unit permission, missing post-save check, ignored drift or D045 expectation, accepted changed plan, wrong temporary payload with either parity, valid parity alone, external rejection or neighbor drift at any page. Earlier verified bytes and debits survive. |
| `powerFailures`, `cleanupAndControls`, `restarts`, `lostPending`, `lostClose`, `missingCompletion` | Lost hold, activation, lock, cancellation, timeout or release diagnostics, save/ack failures ignored and wrong charges. A durable unsent result costs zero. An unreturned reservation costs one even with zero fake copies. A saved outcome with a lost reply permits fresh review. Missing completion stays pending even on an exact match. |
| `original`, `closure`, `movedTarget` | Ignored stale loaded ID, changed route, missing authority, unreadable index, partial read, unresolved effects or external rejection. A torn image must return uncertain and cannot close. Both exact outcomes require fresh review with zero staging. |
| Recovery `success`, `persistence`, `boundaries`, `secondInterruption` | Missing preimage, mismatched request, omitted result or reservation acknowledgment, lost second outcome or continuation with an existing appendix. Original debit plus at most two further copies, including loss of the fifth save or its reply after normal or interrupted completion. No third recovery copy. |

### Phase c checks

Used `git archive --format=tar --output=build/review35.tar db31d35`
and `tar -xf build/review35.tar -C build/review35`. Used the phase b
Windows tools and flags F above with Ninja. Overlaid only the reviewed
owner changes after the baseline. From that export ran

~~~sh
cmake -G Ninja -S . -B build/native -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release "-DCMAKE_CXX_FLAGS=F"
cmake --build build/native --parallel 4
python -B scripts/run_host_tests.py build/native -C Release
./build/native/rom_crc_example.exe
python -B scripts/check_console_replay.py build/native/console_host.exe
~~~

Release passed 48/48 before and after repair. Example and replay passed.
Repeated the phase b Debug owner checks with Ninja in `build/analysis`
and `build/trap`, 3/3 each. All new tests run through existing suites.
Disposable mutations replaced one expression or call at a time in the
export, compiled with `g++ -std=c++17 -DNDEBUG -fno-exceptions -fno-rtti`
and linked ahead of the Release archives. Of 145 source variants,
143 failed the owner tests as expected. Three unchanged controls passed.
Rechecked the surviving port,
ROM, moved-target and torn-closure mutations after adding assertions.
The owner also checks cancellation itself, so the shared job cancellation
mutation failed in `console_tests`. Hold cancellation reached confirmed
copy evidence, so a mutation conditional on possible copies alone had no
effect. Changing the confirmed path failed `powerFailures`.
Two additional probes kept total reads constant by moving the owner
comparison after dispatch. The address and phase checks caught both.
All 36 separate fixture changes failed their checks after adding the
missing outcome-reply case. Unmodified controls passed.

For isolated controls used Python tar archives of `CONSUMER_FILES`,
`verify_archive`, `write_support_archive` and `verify_owner` with the
two synthetic revisions above. The first directory name shared the
export's prefix and triggered the checkout guard. Repeated in disjoint
paths under `build/isolated35`. Standalone 1/1 and composed 5/5 passed,
including both originals, exact compile inventory, dependency and
provider checks. Rejected the older pair. `verify_clients` passed the
stage 29 composition, install, selection and fallback controls. Repacked
both synthetic pairs in `build/isolated35final` and repeated the owner
checks after the last test addition. No candidate identity follows.
The checkout initially reported `REPORT_UNEXPECTED` for concurrent
work. After the prerequisite reopened, `python scripts/check_promptset.py --next`
passed and selected 30. The promptset, inventory and checker were
unchanged by this review. Their long regression suite was not repeated.
PlatformIO candidate packs, pinned Doxygen, Linux sanitizers, SDKs,
hardware and deferred CI remain outside these results.

## Next action

Firmware and TEDS owners still need reviewed pins, layout agreement
and product tests. The simulated owner grants no provisioning authority.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"34": "2c77ef9917e35a75dc36f2195a11adfbd123790b"},
  "reopened": null,
  "evidence": [
    {"reference": "2026-12-31 integrated review at 2c77ef9, candidate verify_owner and phase d fault matrix", "result": "PASS"},
    {"reference": "b4bd0e9 extracted examples direct 1/1 and composed 5/5 with support", "result": "PASS"},
    {"reference": "b4bd0e9 host checks, owner_read, owner_maintenance including owner_headers.cpp, owner_recovery and offline archive identities", "result": "PASS"},
    {"reference": "2026-12-31 open at b4bd0e9. Phase d acceptance, current stage 34 and full distribution controls", "result": "BLOCKED"},
    {"reference": "DS2431 repeated row expectation at first checkpoint", "result": "FAIL"},
    {"reference": "Corrected owner offsets and both footprint traces", "result": "PASS"},
    {"reference": "Oversized Windows restart test stack and power and drift fixture timing", "result": "FAIL"},
    {"reference": "Isolated Release 48 tests, example and replay, three owner tests under GCC analysis and traps", "result": "PASS"},
    {"reference": "Copied synthetic owner pair with identity and link controls", "result": "PASS"},
    {"reference": "Copied stage 29 client matrix, provider, install and selection controls", "result": "PASS"},
    {"reference": "Sibling prompt range diagnostics and two prompt regression cleanup failures", "result": "FAIL"},
    {"reference": "Corrected sibling references, repository, version, prompt selection and whitespace", "result": "PASS"},
    {"reference": "Concurrent unregistered report in the shared checkout", "result": "FAIL"},
    {"reference": "Isolated e3cfe15 with stage changes, 48 tests, ROM example, replay and repository checks", "result": "PASS"},
    {"reference": "Doxygen version guard expected 1.13.2, found 1.15.0", "result": "BLOCKED"},
    {"reference": "Phase c lost ID, pending read and simulated store counterexamples at db31d35", "result": "FAIL"},
    {"reference": "Phase c repaired owner, independent recheck, mutations and Release and Debug suites", "result": "PASS"},
    {"reference": "Phase c synthetic extracted clients and older revision rejection", "result": "PASS"},
    {"reference": "Reopened software audit and candidate acceptance", "result": "BLOCKED"}
  ],
  "scope": {},
  "archive": {
    "members_sha256": "5a1fd8ba647c56466a3409692f3a767396f9b0db98d025af051422a9a119a1c1",
    "contents_sha256": "809ae975a5433d9e6f5ce581303e5579a188ad59f28260d12688953b5a16f5e5",
    "candidate": "2c77ef9917e35a75dc36f2195a11adfbd123790b"
  },
  "ci": {},
  "verdict": null
}
~~~
