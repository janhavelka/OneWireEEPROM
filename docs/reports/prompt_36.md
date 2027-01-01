# Prompt 36 — Review ESP-IDF callback timing and shutdown

| Field | Value |
| --- | --- |
| Stage | 36 |
| Status | COMPLETE |
| Revision | 2c77ef9917e35a75dc36f2195a11adfbd123790b |
| Outputs | `audit-idf` |
| Checks | PASS |

## Evidence

### Independent review accepted on 2027-01-01

**Partial product verdict.** Accept all 56 standard-speed read rows from
[31](prompt_31.md) on host and image evidence. Reject all eight programming
rows. The [D023](../decisions.md#p1-engineering-decisions) board PFET,
timed final slot, independent hold clock and autonomous cutoff have no
measurement. No row permits a bench session. Grants stay with
[the owner](../verification.md#bench-authorization).

**A, source and requirements.** Session A accepted the source and its
repairs at `b4bd0e9`. No backend file changed since. To carry this to
the images, compiled both revisions with the recorded 6.1.1 S3 and P4
commands. `Transport`, `Search`, `Crc`, `RomId`, `Types`, `Master` and
`Gpio` objects are identical in loaded code and data. `Bus`, `Driver`,
`Memory` and `Profile` changed for static profile selection, which a
separate reviewer accepted in [42](prompt_42.md) at `fde20b8`.
`Version` holds the revision text.

**B, implementation and consumer.** A fresh session derived its checks from
the packed archives at `fde20b8` and `2c77ef9`. All target inputs, fake
chips and serial lines were simulated. `app_main` ran the packed adapter,
console and one core on the host.

- Soak and observe plans on a row and a shared line gave 31 replies each,
  31 calls each to `findCommand` and `emitResult`, six heap samples and
  no copy command. Fields match the native engine apart from identity,
  ports, heap pool and timing.
- Expecting the other revision at the same version stopped after the
  first `version` exchange with no pulse, grant or heap call, in both
  directions. Overflow, framing and parity errors, one second without
  TX room, missing telemetry or heap, a cut reply, a lost grant,
  a changed connection and a failed shutdown gave no false success.
- Recomputed the callback, delay, tick and lease bounds below for 160,
  240, 320 and 400 MHz. SDK locks and the system timer have no numeric
  bound in their sources. Keep them outside wire windows under the
  [integration conditions](../esp-idf.md).

**Findings, all in build evidence and fixed.** `scripts/check_idf.py`
accepted a changed library header outside the package, a console source
or archive from another directory (`abd3823`), then a library header under
`config`, generated sources of another build or target, a direct object
and a second archive with a path prefix (`118efe9`). A missing heap sample
stopped the runner with `TypeError` instead of a reason (`abd3823`). Each
has a regression test and an accepted retest. The fixed check passed
125 retained builds (structure) and 27 complete builds (headers).
No supplied image used a wrong input.

**Images.** A second series from a clean clone, a new archive and new build
folders repeated all 48 builds at `2c77ef9`. The [comparison](images-36.csv)
assigns every differing byte to the revision text, the ELF digest,
the checksum or the image digest. Loaded sections, segments and symbols
are equal. Only debug paths differ in the two S3 `custom` maps. Under
[D050](../prompts/VERIFICATION.md#ci-ownership) the `2c77ef9` package with
only the `fde20b8` revision header reproduced ELF, map, image and
configuration of the default example on all seven SDK and target pairs.
B recomputed all digests and repeated the comparison independently.

Later commits change the example console and export two existing driver
checks. Build and compare a new series on the final candidate before
any firmware claim.

### Integrated checks on 2026-12-31

The SDK requirements pass resolved two root CMake includes against
the launch directory. Starting inside the library masked the failure
at `f7ce398`, `39944ce` and `b4bd0e9`, including S3. Discard all
pre-fix IDF matrices and CSVs as consumer evidence. At `fde20b8`
the component anchors paths to its list file and the checker starts
outside the library. See [31](prompt_31.md) for the replacement runs.

The replacement matrix covers all seven SDK/target pairs including
6.0.1 P4. [Host checks](prompt_30.md) include transport, mapping,
loss, shutdown and structural negatives. The [native swap](prompt_34.md)
uses `console_host.cpp`. It cannot establish the IDF shell handshake.
All 56 reads await review and all eight program rows lack D023 proof.

### Earlier retest at b4bd0e9 on 2026-12-31

[Stage 31](prompt_31.md) changed the driven-low and sample checks,
buffered input and lease rollback. `idf_transport` passed
with `master_conformance`. At `2f5a577` `scripts/test_check_idf.py` passed
13/13. The 64 entries then retained their old image revisions.
No current read is accepted. All eight programming rows still lack
D023 power evidence.

The [lead checks](prompt_30.md#lead-checks) cover Windows Release
49/49 at `b4bd0e9` and sanitizer 49/49 at `2f5a577` on unchanged C++.
The sanitizer run predates the Python runner fixes. CI deferred under
D052. Host evidence only.

### History through the reopening on 2026-12-31

Previous report revision `68a4f6dea2de2a3fa356a451a81044b0b33535c0`. Earlier results
apply only to their recorded revisions.

**Reopened 2026-12-31.** The changed stage 31 firmware and compiler checks and stage 33 final
exchange invalidate the IDF audit. The 56 read acceptances at `68a4f6d`
are historical, recorded in the ledger at `a8e28f4`. All 64 reviewed
keys remain in scope. No current rows are accepted.
The [reopening update](#reopening-update-on-2026-12-31) covers the
later findings at `4b87adc`. The original results remain historical.

On 2026-12-31 the `audit-idf` review covered all 64 rows inherited
from [31](prompt_31.md). The two interrupted work checkpoints through
`665eb92` have the tree of `a302880`. Kept each producer key and
revision. The recheck used the corrected firmware candidate `68a4f6d`
and the host runner at `c9c24b4`. Compared the extracted trees byte
for byte. The only changes between these packages were the generated
`SourceRevision.h` and `TestSupportIdentity.cmake`. The host change
also checks the preselection connector field. The [build ledger](idf-36.csv)
identifies the exact images inspected here. It supersedes the earlier
local trials for this review.

### Superseded assessment before the discovery fix

| SDK | Targets | CPU MHz in target order | Default and PM builds | Accepted read rows | Program rows withheld |
| --- | --- | --- | --- | --- | --- |
| 6.0.1 | S3, S2, P4 | 160, 160, 400 | 6 | 24 | 4 |
| 6.1.1 | S3, S2, P4, S31 | 160, 160, 400, 320 | 8 | 32 | 4 |

For each `idf<SDK digits>-<target>-<default or pm>` setup in the
ledger, the review previously considered the conditional standard-speed read path
for DS2431 A1, A2+, unmarked and original DS24B33. Require the exact
owner, line, timing and population bounds below. The weak
`configureBoard` returns false. The distributed binary assigns no
pins and performs no 1-Wire traffic. Acceptance is limited to the
source, controlled host behavior and target link. Only measured
hardware can establish loaded timing and electrical performance.
6.0.1 has no S31 row. No overdrive, other target, B33A or optional
profile is covered.

Only S3 supplied programming candidates, for A1 and A2+ on each SDK
and PM setting. None passed the physical gate. All eight stay out of
`accepted`. No read result grants a programming trial in 57 or 58.

### Build and package checks

Used the [CI matrix](../../.github/workflows/ci.yml) and the component
and configuration checks in [check_idf.py](../../scripts/check_idf.py).
With Python 3.12.10 and PlatformIO Core 6.1.19 ran
`python scripts/check_package.py build/z36/pack --offline --candidate
68a4f6dea2de2a3fa356a451a81044b0b33535c0`. The 72 consumer and eight
support members matched the candidate. Their unpacked content digests
were `aa23c7261a406e55b1cbee5b26f25411c36ce4b93c7f6f83cb14538c80c98898`
and `a7feb020d83de66a773704d3c587cebe08cb50942777843ec4257edfa4f0dab6`.
The A/B generator and `scripts/test_distribution.py --candidate-pack`
passed both identity comparisons, local component registration and
conflicting-provider refusals. Additional isolated direct, composed and
relocated builds passed. The extra three maps and 14 fixture maps selected
one provider and the ten intended core objects each.

The offline build harness under ignored `build/z36` invoked
`verify_sdk`, `check_extracted_candidate`, `build_app` and `inspect`
on fresh directories. Both SDK installations matched their pins and
submodule checks. Used the SDK Python environments, component manager
disabled, CMake 4.0.3, Ninja 1.12.1, Espressif GCC 15.2.0
(20251204), `cmake -G Ninja` with separate SDK configurations and
`cmake --build DIR --target app --parallel 4`. No target execution.
`matrix.log`, `collect.log` and `controls.log` record the checks.

- Built the example twice per setup, 28 builds. All 14 pairs reproduced
  SDK configuration, ELF and application bytes. Re-read all 192 file
  hashes including maps. Configuration hashes matched [31](idf-31.csv).
  The image carries the reviewed revision where the core is linked.
- Built the independent [client](../../tests/idf_client/CMakeLists.txt)
  direct and GPIO opt-in on each of seven SDK/target pairs. Repeated
  shared, absent and custom component arrangements on both S3 pins.
  All 20 source inventories, effective optimization flags, archive
  providers, symbols and omitted-component checks passed. The direct
  transport object had the expected architecture and command entry.
- Rechecked the copies of the final objects and maps. Eleven independent
  negative checks per setup caught misplaced object and linked window,
  external data, mismatched PM calls, ISR registration, a nested call,
  missing cycle read, missing interrupt restore, missing `emitResult`,
  wrong affinity and trailing `-O0`. All 154 refusals matched their
  diagnostic IDs after passing the unmodified controls. Nine
  `scripts/test_check_idf.py` cases passed, including timer selection
  and effective optimization. Seven newly tested violations had
  escaped the earlier checker. The ten Arduino checker tests passed
  without starting the Arduino review.

### Wire, deadlines and occupancy

Rechecked the [master mapping](../master-mapping.md#two-conformance-gates)
against [DS2431 Rev 16 and DS24B33 Rev 6](../first-profile-evidence.md#source-and-applicability),
electrical tables pp. 2–4 and slot figures pp. 16–18 and 18–19
respectively. Repeated `master_conformance`, `profiles`, `power_timer`,
`power` and `idf_transport` against the same implementation. The
clocked GPIO path in [Master.inc](../../backends/esp32/common/Master.inc)
and [Gpio.inc](../../backends/esp32/common/Gpio.inc) uses explicit
edges like AN126 Tables 1–2 and Fig. 1. The stage 63 RMT 1.1.2
comparison still fails the shared 5 µs read-low minimum at 2 µs and
the original B write-one limit. A 500 µs reset misses the 504 µs
mixed-line case at or below 4.5 V. UART is the console only. No
bridge, RMT channel, queue, wire ISR, refill path or DMA owns a byte.

Require at least 2 ms startup, at most 1 µs total receiver error,
at most 1 µs rise and 5–8 µs reviewed recovery. A reset low of
519–521 µs fits 480–640. The 69–71 µs presence sample after release
fits even the tighter 67–75 window. The idle guard and release
intervals provide at least 10 and 480 µs respectively. Zero low
64–66 fits 60–120. Write-one and read low 6–8 fit the shared 5–15
range. Sampling at 11–13 follows 8 + 1 and precedes 15. Slots
84–86 exceed 65. At worst 84 − 66 − 1 leaves 17 µs. Reject a
mismatched configuration, envelope or incompatible population before
traffic. A connector input can be disabled or fail independently.
Neither polarity, a hint nor reset presence identifies a ROM.

The masked reset nominally costs 12 + 520 + 500 = 1032 µs, a bit
85 µs. Reserve 1100 and 150 µs respectively within 1500 per callback,
leaving at most 400 or 1350 for checks, preemption, pending interrupts
and return. Lease updates or delay exit need a 10 µs allowance.
Use the smaller remaining and per-call budget. Add each explicit
delay and any powered interval separately. A stopped clock trips the
1024-poll progress guard in `wait`. The cycle loop has a finite poll
guard and releases GPIO even on overrun. A stopped or interrupted
counter invalidates the elapsed-time guarantee. Do not bind under
those conditions.

One search takes 1 + 8 + 3 × 64 = 201 callbacks and Match ROM
takes 73. Including both target checks, a command and two address
bytes, one acquisition takes 499 + 8n for n bytes. Two acquisitions
cost at most 1,692,000 µs at 8 bytes and 2,268,000 at 32. Sixteen
such steps reserve 27,072,000 or 36,288,000 µs plus 3,000 for one
outer acquire/release pair. Add application gaps, any other operations
and polling separately. This is serialized line occupancy under the
owner contract. There is no upstream bus wait. The owner must bound
admission and service. No task tick schedules a wire edge.

### SDK and resource review

Source locators below use [6.0.1](https://github.com/espressif/esp-idf/tree/8c19b156084a0753687347cca1f5355782893533/components)
then [6.1.1](https://github.com/espressif/esp-idf/tree/051e4c4eb20346e043cdd47bc388fde75ff8af63/components),
relative to `components`. See the [integration conditions](../esp-idf.md).

- Checked `esp_hw_support/include/esp_cpu.h` 181/187,
  `esp_hw_support/esp_clk.c` 72–83 and the target GPIO LL pairs
  in [31](prompt_31.md#source-and-bound-checks). The linked
  `owe_gpio_window` is in IRAM with local data or GPIO registers,
  internal stack required, cycle reads, no callees and checked
  Xtensa literals. Rechecked the port mask and adjacent restore
  against `FreeRTOS-Kernel/portable/xtensa/include/freertos/portmacro.h`
  537–548 and `riscv/port.c` 485/487. Budget for unmasked priority
  service and a delayed 1 kHz tick. Require CPU0 ownership, fixed
  clock and exclusion of migration, sleep and all-core cache or flash
  activity during traffic. IRAM placement alone cannot bound these.
- `esp_pm/pm_locks.c` 96/122 and 97/123, and `pm_impl.c` 561,
  658–669 and 541, 638–649 use spinlocks and frequency switching.
  There is no portable upper time bound on a contested switch.
  Use an exclusive maximum-frequency lock over the binding when PM
  is enabled. Keep bounded setup and teardown outside wire callbacks.
  The slot engine has no dependency on the RMT ISR or cache options in
  `esp_driver_rmt/Kconfig` 31, 41 and 50.
- [UART service](../../examples/common/esp32/Uart.h) reads at most
  64 bytes per turn and writes only FIFO capacity. LL read/write
  pairs are S3 361/377 and 456/472, S2 329/347 and 410/428,
  P4 700/716 and 843/859, S31 845/861. Heap walks and locks in
  `heap/heap_caps.c` 384/388 require bounded access outside wire
  windows. Internal 8-bit free, sum of per-heap minima and largest
  block are bytes. Ceiling conversion of 1000 µs yields one tick
  at 1 through 1000 Hz, nominally 1 s through 1 ms. Only 1000 Hz
  passed configuration. S2 uses CCOUNT timer 0, the other targets
  SYSTIMER level 1. The cooperative delay supplies no deadline.

## Review

Two independent scopes accepted this stage on 2027-01-01. See
[the accepted review](#independent-review-accepted-on-2027-01-01) for
scopes, findings and retests. The entries below are earlier reviews.

Full prompt rechecked on 2026-12-31 against the integrated tree.
The source reviewer accepted the deadline and rollback repairs at
`b4bd0e9`. The independent implementation reviewer found that impossible
callback and step totals could still pass and framing errors could lose
reply bytes. After `a1fab13` tightened capture and replay and retained
bounded native evidence, that reviewer accepted the runner for 33-37.
No subsequent runner source changed.

Source review covered pad sampling, shutdown and power limits.
Consumer review confirmed adjacent-pin refusal and single release.
The lead matrix is one build series. Independent image rechecks and
shell-specific compiled swaps are still missing. The scope now copies all
64 rows from [31](prompt_31.md) at `fde20b8`. No previous acceptance
transfers to these images.

### Prior review at b4bd0e9

The requirements reviewer accepted the source at `b4bd0e9`. The
implementation reviewer confirmed adjacent-pin rejection and single
unlock at `2f5a577` but withheld the audit for impossible step timing.
The [runner retests](prompt_33.md#runner-confirmation) passed locally.
The outstanding runner confirmation followed at `a1fab13`.

### Earlier findings through 2026-12-31

### Reopening update on 2026-12-31

Both reviewers retested `4b87adc`. This stage remains open.
Both scopes withheld acceptance after D1 and C1, C2 and C4. The
lead's 6.1.1 S3 result did not test external discovery and is withdrawn.
At review time the 6.0.1 installation lacked the P4 RISC-V compiler.
Of the 56 historical reads, 48 are conditional and eight 6.0.1 P4
reads remain withheld. All eight programming rows lack D023 evidence.

Later on 2026-12-31 the 6.0.1 P4 compiler became available. Its
preprocessor passed on all 16 owned sources in the new default
database. Resume as PARTIAL pending the complete repaired matrix
and both retests. No acceptance has been restored.
See [stage 37](prompt_37.md#third-repair) for the local repair,
retests and limits. Both scopes must confirm the new candidate.

### Earlier review

Independent source and consumer reviews ran concurrently on the
interrupted tree. They traced the master, clock, SDK and power
contract separately from the packed caller, console and recovery
paths. Reproduced the useful distinction between a correctly closed
bus and a still-running UART. The original host model continued to
call the retired owner clock six times in three idle turns, then
reached retired telemetry. `82c52cf` gated service time and telemetry
on binding. A second review and replay found two remaining clock
calls from refused `discover` and `probe`. `ad53756` also routed
the job clock to the system timer. A further independent pass found a
cached connector hint after failed teardown. Reproduced three stale
replies. `68a4f6d` gates `diag`, `settings` and `status` on current
selection. Fresh source and caller checks agreed, then reproduced the
separate startup validation gap fixed in [34](prompt_34.md).

The registered `retiredBoard` case selects a simulated ROM and
drives both shutdown outcomes through the command parser.
`shellRecovery` retains the binding while recovery owns the lease.
After unbind neither outcome permits route use or retired callbacks.
Platform cleanup failure leaves the master and lock with the owner,
who must resolve the failure and retry `master.end()`. A second
console shutdown is refused. No restart or deferred buffer access.
The packed `app_main` replay in `lifetime_all.log` kept the clock
count at 141 and made zero telemetry calls after shutdown in both
cases, including refused observations.

### Controlled shell and power tests

The offline harness linked packed `app_main`, the shared protocol,
fake line and simulated FIFO. Compared with the native engine and
instrumented `findCommand` and `emitResult`. In `replay-final.log`
each row, page and shared route gave 31 frames per soak and observe
run, with three completed soak samples. Checked measured counter
deltas after accounting for identity, pool, timing and route
differences. Both generated `0.1.0-dev.1` revisions `0269e16` and
`96b2fc9` passed their matching runs. Swapping them or substituting
either for the candidate stopped at `version` with zero pulses,
permissions and heap calls. The revision was checked separately in
the actual target binaries.

The diagnostic comparison covered 18 frames, counter epochs and
loss. Checked `internal8` values 4099/3077/1021, an empty pool,
missing telemetry, incomplete replies, missing finalization, missing
acquisition and conflicting reads. Each unusable run stopped. FIFO
overflow, framing and parity errors with a backlog, a stalled
transmitter, 13-byte drains, an absent ROM with a responding peer
and revoked authority gave no false success. The disabled board had
no ports. A simulated read grant never enabled a mutation.

[Transport tests](../../tests/test_idf.cpp) exercise short budgets,
cancel, late response, locked peers, missing power confirmation,
failed drain and stalled caller. A failed idle check quarantines the
lease. No disconnect, end or peer can seize an admitted hold. The
S3 model uses an expiring ticket, separate trigger and autonomous
cutoff. A2+ uses a 10007 µs hold and 10013 µs release bound. A1
rejects that interval and requires 12507 and 12513 respectively.
The original B zero-offset case and a missing assist refuse staging.
No physical PFET, final slot, independent hold clock, loaded voltage
or autonomous release during stall was verified. The product verdict
is partial. MinGW GCC 15.1.0 and CMake 4.0.1 passed the 45 host
tests in Release, Debug with GCC analysis and Debug with undefined
behavior traps. Linux runtime sanitizer checks remain open.

## Next action

Measure the D023 programming power path before any programming row.
Repeat the image series and comparison on the final candidate.
Use the accepted read rows in [56](../prompts/56_hil-observation.md) only
with an owner grant.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {
    "31": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "33": "2c77ef9917e35a75dc36f2195a11adfbd123790b"
  },
  "reopened": null,
  "evidence": [
    {"reference": "2027-01-01 reviewer B, packed app_main soaks, revision swaps, faults and lifetime controls at fde20b8 and 2c77ef9, simulated", "result": "PASS"},
    {"reference": "images-36.csv, 48 ESP-IDF pairs fde20b8 against 2c77ef9, no unexplained byte", "result": "PASS"},
    {"reference": "D050 default builds with the fde20b8 revision header on seven SDK and target pairs", "result": "PASS"},
    {"reference": "scripts/check_idf.py findings fixed at abd3823 and 118efe9, test_check_idf 13 tests, 125 structure and 27 header replays", "result": "PASS"},
    {"reference": "Source review at b4bd0e9 carried by identical transport and backend objects, selection changes reviewed in 42", "result": "PASS"},
    {"reference": "2026-12-31 integrated review at 2c77ef9, fde20b8 IDF matrix and current native transport tests", "result": "PASS"},
    {"reference": "b4bd0e9 host checks, idf_transport, master_conformance and runner regressions", "result": "PASS"},
    {"reference": "2026-12-31 subsequent 6.0.1 P4 compiler probe, 16 owned macro dumps", "result": "PASS"},
    {"reference": "2026-12-31 review of 4b87adc, shared setup rollback and compiler evidence in stage 37", "result": "FAIL"},
    {"reference": "Stage 37 third repair, shared host regressions and retained compiler probes on the diff from 4b87adc", "result": "PASS"},
    {"reference": "Local package at 665eb92 and offline consumer extraction with PlatformIO 6.1.19", "result": "PASS"},
    {"reference": "Interrupted tree at 665eb92 and follow-up on 82c52cf, retired owner clocks and telemetry. Failed teardown hint reproduced at ad53756", "result": "FAIL"},
    {"reference": "Concurrent source and consumer passes, diagnostic follow-up and dispositions in Review", "result": "PASS"},
    {"reference": "build/z36/pack.log, distribution.log and packed34.log, offline archives and isolated consumers at 68a4f6d", "result": "PASS"},
    {"reference": "build/z36/replay-final.log and lifetime_all.log, controlled app_main on 68a4f6d and host runner c9c24b4", "result": "PASS"},
    {"reference": "idf-36.csv, build/z36/matrix.log, collect.log and controls.log. 48 target builds, 14 repeat pairs and 154 negative controls", "result": "PASS"},
    {"reference": "build/z36/host-final-release.log, host-analysis.log and host-trap.log, 45 host checks per configuration", "result": "PASS"},
    {"reference": "Physical PFET, timing under load, autonomous cutoff and final slot for programming", "result": "BLOCKED"},
    {"reference": "Hosted checks deferred under OWE-D052 and live operation", "result": "NOT RUN"}
  ],
  "scope": {
    "31:idf601-s3-default/ds2431.a1/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s3-default/ds2431.a1/standard/program": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s3-default/ds2431.a2plus/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s3-default/ds2431.a2plus/standard/program": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s3-default/ds2431.unmarked/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s3-default/ds24b33/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s3-pm/ds2431.a1/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s3-pm/ds2431.a1/standard/program": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s3-pm/ds2431.a2plus/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s3-pm/ds2431.a2plus/standard/program": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s3-pm/ds2431.unmarked/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s3-pm/ds24b33/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s2-default/ds2431.a1/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s2-default/ds2431.a2plus/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s2-default/ds2431.unmarked/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s2-default/ds24b33/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s2-pm/ds2431.a1/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s2-pm/ds2431.a2plus/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s2-pm/ds2431.unmarked/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s2-pm/ds24b33/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-p4-default/ds2431.a1/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-p4-default/ds2431.a2plus/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-p4-default/ds2431.unmarked/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-p4-default/ds24b33/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-p4-pm/ds2431.a1/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-p4-pm/ds2431.a2plus/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-p4-pm/ds2431.unmarked/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-p4-pm/ds24b33/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s3-default/ds2431.a1/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s3-default/ds2431.a1/standard/program": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s3-default/ds2431.a2plus/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s3-default/ds2431.a2plus/standard/program": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s3-default/ds2431.unmarked/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s3-default/ds24b33/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s3-pm/ds2431.a1/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s3-pm/ds2431.a1/standard/program": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s3-pm/ds2431.a2plus/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s3-pm/ds2431.a2plus/standard/program": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s3-pm/ds2431.unmarked/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s3-pm/ds24b33/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s2-default/ds2431.a1/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s2-default/ds2431.a2plus/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s2-default/ds2431.unmarked/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s2-default/ds24b33/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s2-pm/ds2431.a1/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s2-pm/ds2431.a2plus/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s2-pm/ds2431.unmarked/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s2-pm/ds24b33/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-p4-default/ds2431.a1/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-p4-default/ds2431.a2plus/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-p4-default/ds2431.unmarked/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-p4-default/ds24b33/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-p4-pm/ds2431.a1/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-p4-pm/ds2431.a2plus/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-p4-pm/ds2431.unmarked/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-p4-pm/ds24b33/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s31-default/ds2431.a1/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s31-default/ds2431.a2plus/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s31-default/ds2431.unmarked/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s31-default/ds24b33/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s31-pm/ds2431.a1/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s31-pm/ds2431.a2plus/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s31-pm/ds2431.unmarked/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s31-pm/ds24b33/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9"
  },
  "accepted": [
    "31:idf601-s3-default/ds2431.a1/standard/read",
    "31:idf601-s3-default/ds2431.a2plus/standard/read",
    "31:idf601-s3-default/ds2431.unmarked/standard/read",
    "31:idf601-s3-default/ds24b33/standard/read",
    "31:idf601-s3-pm/ds2431.a1/standard/read",
    "31:idf601-s3-pm/ds2431.a2plus/standard/read",
    "31:idf601-s3-pm/ds2431.unmarked/standard/read",
    "31:idf601-s3-pm/ds24b33/standard/read",
    "31:idf601-s2-default/ds2431.a1/standard/read",
    "31:idf601-s2-default/ds2431.a2plus/standard/read",
    "31:idf601-s2-default/ds2431.unmarked/standard/read",
    "31:idf601-s2-default/ds24b33/standard/read",
    "31:idf601-s2-pm/ds2431.a1/standard/read",
    "31:idf601-s2-pm/ds2431.a2plus/standard/read",
    "31:idf601-s2-pm/ds2431.unmarked/standard/read",
    "31:idf601-s2-pm/ds24b33/standard/read",
    "31:idf601-p4-default/ds2431.a1/standard/read",
    "31:idf601-p4-default/ds2431.a2plus/standard/read",
    "31:idf601-p4-default/ds2431.unmarked/standard/read",
    "31:idf601-p4-default/ds24b33/standard/read",
    "31:idf601-p4-pm/ds2431.a1/standard/read",
    "31:idf601-p4-pm/ds2431.a2plus/standard/read",
    "31:idf601-p4-pm/ds2431.unmarked/standard/read",
    "31:idf601-p4-pm/ds24b33/standard/read",
    "31:idf611-s3-default/ds2431.a1/standard/read",
    "31:idf611-s3-default/ds2431.a2plus/standard/read",
    "31:idf611-s3-default/ds2431.unmarked/standard/read",
    "31:idf611-s3-default/ds24b33/standard/read",
    "31:idf611-s3-pm/ds2431.a1/standard/read",
    "31:idf611-s3-pm/ds2431.a2plus/standard/read",
    "31:idf611-s3-pm/ds2431.unmarked/standard/read",
    "31:idf611-s3-pm/ds24b33/standard/read",
    "31:idf611-s2-default/ds2431.a1/standard/read",
    "31:idf611-s2-default/ds2431.a2plus/standard/read",
    "31:idf611-s2-default/ds2431.unmarked/standard/read",
    "31:idf611-s2-default/ds24b33/standard/read",
    "31:idf611-s2-pm/ds2431.a1/standard/read",
    "31:idf611-s2-pm/ds2431.a2plus/standard/read",
    "31:idf611-s2-pm/ds2431.unmarked/standard/read",
    "31:idf611-s2-pm/ds24b33/standard/read",
    "31:idf611-p4-default/ds2431.a1/standard/read",
    "31:idf611-p4-default/ds2431.a2plus/standard/read",
    "31:idf611-p4-default/ds2431.unmarked/standard/read",
    "31:idf611-p4-default/ds24b33/standard/read",
    "31:idf611-p4-pm/ds2431.a1/standard/read",
    "31:idf611-p4-pm/ds2431.a2plus/standard/read",
    "31:idf611-p4-pm/ds2431.unmarked/standard/read",
    "31:idf611-p4-pm/ds24b33/standard/read",
    "31:idf611-s31-default/ds2431.a1/standard/read",
    "31:idf611-s31-default/ds2431.a2plus/standard/read",
    "31:idf611-s31-default/ds2431.unmarked/standard/read",
    "31:idf611-s31-default/ds24b33/standard/read",
    "31:idf611-s31-pm/ds2431.a1/standard/read",
    "31:idf611-s31-pm/ds2431.a2plus/standard/read",
    "31:idf611-s31-pm/ds2431.unmarked/standard/read",
    "31:idf611-s31-pm/ds24b33/standard/read"
  ],
  "archive": null,
  "ci": {},
  "verdict": "partial"
}
~~~
