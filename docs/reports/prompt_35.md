# Prompt 35 — Document the reviewed memory interface for firmware and TEDS

| Field | Value |
| --- | --- |
| Stage | 35 |
| Status | PARTIAL |
| Revision | a8e28f46d5c12f6a69e3a0dfdfc0437b1ded706d |
| Outputs | `consumer-handoff` |
| Checks | BLOCKED |

## Evidence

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
granting reuse. The
FieldCore comparison `cd9b2a1` was unavailable locally. Keep composition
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
reviewed the integrated paths. Fresh session review remains outstanding.
The report checker initially interpreted a sibling prompt range as
local stage IDs. Named the external inputs individually and rechecked.

## Next action

The lead commits the stage 35 files only. Run phase c on the integrated
change. In phase d use PlatformIO Core 6.1.19 and fresh directories outside
the checkout. Run `python scripts/check_package.py P --candidate SHA`
and `python scripts/test_distribution.py X --candidate-pack P --pio-cache CACHE --pio-worktree`
with the full candidate SHA and pinned Native and SCons cache. Follow
the [isolated procedure](../distribution.md) and record both sorted
member and unpacked content fingerprints for each archive. Retest any
changed inputs. The stage stays open until acceptance.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"34": "c9c24b4861249d452a976ad922e1c0d1f83110e1"},
  "reopened": null,
  "evidence": [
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
    {"reference": "Committed candidate and fresh review", "result": "NOT RUN"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
