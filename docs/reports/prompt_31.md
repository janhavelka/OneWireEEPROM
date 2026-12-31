# Prompt 31 — Implement a borrowed ESP-IDF transport and example

| Field | Value |
| --- | --- |
| Stage | 31 |
| Status | COMPLETE |
| Revision | 2c77ef9917e35a75dc36f2195a11adfbd123790b |
| Outputs | `idf-backend` |
| Checks | PASS |

## Evidence

### Integrated checks on 2026-12-31

The SDK requirements pass resolved two root CMake includes against
the launch directory. Starting inside the library masked the failure
at `f7ce398`, `39944ce` and `b4bd0e9`, including S3. Discard all
pre-fix IDF matrices and CSVs as consumer evidence. At `fde20b8`
the component anchors paths to its list file and the checker starts
outside the library.

`scripts/check_idf.py` tested the packed candidate
`fde20b89178c012c05b583103718d0aa09af58c9`.
Both 6.0.1 and 6.1.1 passed S3, S2 and P4 including 6.0.1 P4 linking.
6.1.1 also passed S31, absent in 6.0.1. All 14 default/PM example
pairs reproduced their digest. Direct and opt-in passed everywhere,
shared, omitted and custom also on S3. The 48 links include provider
and placement checks. The next commit changed checks and records only.
The generated revision still changes the image. No D050 comparison
establishes image equivalence to `2c77ef9`.

The [48 link records](idf-31.csv) use Espressif GCC 15.2.0
(`esp-15.2.0_20251204`, Xtensa S2/S3, RISC-V P4/S31), SDK pins
`8c19b15` and `051e4c4`, 1 kHz ticks and 16,384-byte main stacks.
Each setup maps to its two example records. The same passive board
contract and IDs 1-4 apply to 56 read and eight S3 program routes.
These are linked routes only. Opt-in minus direct sizes in bytes follow.

| SDK | SoC | Text | Read-only | Data | BSS | Image |
| --- | --- | --- | --- | --- | --- | --- |
| 6.0.1 | P4 | 6840 | 264 | 0 | 0 | 7104 |
| 6.0.1 | S2 | 5748 | 336 | 32 | 0 | 5984 |
| 6.0.1 | S3 | 5644 | 336 | 0 | 0 | 5968 |
| 6.1.1 | P4 | 6810 | 264 | 0 | 0 | 7072 |
| 6.1.1 | S2 | 5744 | 336 | 48 | 0 | 6128 |
| 6.1.1 | S3 | 5644 | 336 | 0 | 0 | 5984 |
| 6.1.1 | S31 | 6724 | 272 | 0 | 0 | 6992 |

### Earlier checkpoint at b4bd0e9

Historical CSV references below refer to the ledger at `b4bd0e9`.

### Retest on 2026-12-31

The ESP-IDF shell consumes the revised stage 30 job release hook.
The shared `Gpio.inc` now checks the driven pad before release and
guards sample completion. `tests/test_idf.cpp` exercises `pinSelection`,
`padFaults` and `shellRecovery`. Host checks passed including master
conformance and the offline IDF checker tests (13/13 at `2f5a577`).

The [lead checks](prompt_30.md#lead-checks) cover Windows Release
49/49 at `b4bd0e9` and sanitizer 49/49 at `2f5a577` on unchanged C++.
The sanitizer run predates the Python runner fixes. CI deferred under
D052. Host evidence only.

### History through the reopening on 2026-12-31

Previous report revision `e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7`. Earlier results
apply only to their recorded revisions.

**Reopened 2026-12-31.** The example uses the changed stage 30 parser and disconnect path.
The IDF compiler checks also missed Windows path boundaries, response
files and quoted option overrides. The prior 64 rows remain historical.
The [reopening update](#reopening-update-on-2026-12-31) covers the
later findings at `4b87adc`. The original results remain historical.

### Committed recovery repair

2026-12-30. Reviewed `7f6d12c..e7cdbd7` on clean `main` at cached
`origin/main`. The stage 31 requirements from `c07d530` include the
[ESP deduction regression](#esp-transport-regression). The committed
repair changes the shell and its guide. The portable sources match
`10701de` and the backend matches `4aace81`. Local paths in this section
are relative to ignored `build/v31`. No physical or remote checks ran.

- Console Python 3.12.10 and PlatformIO Core 6.1.19 passed
  `python scripts/check_package.py build/v31/pack --offline --candidate e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7`.
  The 57 consumer and eight support member fingerprints match the
  [earlier inventory](#local-verification). The respective contents
  SHA-256 values are
  `ecb892c1c48b2053fc57ba277c4972dea5ae3936efacfeb8453dded21f99824b`
  and `1dda3cfd3eb88f970ded7b160be9d66a8174708c63d4e4034c62c92b14d9cb72`.
  Checked both extracts against Git. Direct, composed with fake and
  relocated with fake passed 1/1, 2/2 and 2/2, plus the packed ROM
  example (`packed.log`, `installed.log`). Verified both earlier
  distribution fixtures and the repack against these bytes apart from
  their own revision members. Retained the 69 checks from
  `build/a31/fixtures.log` (`fixtures.log`).
- Ran the [compiler comparison](#esp-transport-regression) on all seven
  supported SDK and target pairs. With C++17 the actual `7f6d12c`
  translation unit failed at the untyped maximum in all 14 cases.
  The checkout and extracted `e7cdbd7` sources passed all 14 with the
  same Espressif GCC 15.2.0 drivers (`repro.log`). Verified the only
  source change is the typed maximum and rechecked the corrected digest.
  Repeated with the candidate direct clients' generated IDF flags and
  response files. The same 14 failures at line 566 and 14 corrected
  objects were observed (`flags-s3.log`, `flags-s2.log`, `flags-p4.log`,
  `flags-s31.log`). The corresponding native tests exercise the
  stopped clock, full reset and byte durations and one-tick shortfalls.
- Repeated the [native commands](#local-verification) with CMake 4.0.1,
  MinGW Makefiles and GCC 15.1.0, four workers for the checkout and two
  for the independent client. Release and Debug (with `-fanalyzer` in Debug) each
  passed 41/41, ROM and process replay. The Release sweep passed 94,591
  ordinary and 5,574 diagnostic cases. Independent builds passed 4/4
  each (`Release.log`, `Debug.log`, `independent.log`). Compared both
  checkpoint snapshots with Git and reran `transport_contract` and
  `idf_transport`, 2/2 at each (`retained.log`). Doxygen 1.13.2 passed
  15 headers, 835 declarations, links and negative controls (`doxy.log`).
- After adding `bypassInterlock`, rebuilt `idf_transport` and repeated
  both 41-test suites. The two transport tests, console, fuzz,
  master conformance and profiles also passed 6/6 in a Debug build
  with `-fsanitize=undefined -fsanitize-undefined-trap-on-error`
  (`retest.log`). The trap build passed console replay (`trap.log`).
  MinGW still could not link the address and undefined runtime probes
  (`address-probe.log`, `undefined-probe.log`). The Linux sanitizer
  job remains unverified.
- Checked the private ZIP against `build/README.txt` and all 5,589
  manifest entries. Verified its packages, all 192 archived hashes,
  sizes, 14 repeat pairs, seven direct objects, 37 GPIO objects and
  ELFs, and the separate seven `9edb9e9` direct builds
  (`validate.log`, `review.log`, `providers.log`). The earlier CSV is
  available with `git show e7cdbd7:docs/reports/idf-31.csv`.

### Candidate links at e7cdbd7

The [48 build records](idf-31.csv) identify this candidate. All seven
[SDK and target pairs](#esp-transport-regression) passed. There are
18 S3 links, 12 each for S2 and P4 and six S31 links. SDK 6.0.1 lacks
S31. All 14 default and PM example pairs reproduced the same
`sdkconfig`, ELF and firmware hashes within each pair. The repaired
images all differ from the historical examples. Both maps are recorded
for every pair. The [size deltas](#sdk-builds) for the separate direct
and opt-in applications stayed the same.

To repeat a pair with its local SDK environment, run
`python scripts/check_idf.py build/v31/pack OUT --sdk VERSION --target TARGET --candidate e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7`
with a new output directory. The local `build/v31/matrix.py` ran the
same `verify_sdk`, candidate validation, `build_app` and `inspect`
functions in parallel using the SDK console Python, CMake 4.0.3 and
Ninja 1.12.1. A sandboxed Ninja probe stalled. The approved local
retry passed, and the builds ran offline outside the sandbox with
component management disabled and only the `app` build target.

See `build/v31/matrix.log` and the fresh `build/v<SDK><target><suffix>`
trees, for example `v611s3d`, `v611s3d2`, `v611s3p`, `v611s3p2` and
`v611s3direct`. The [SDK settings and naming](#sdk-builds) apply with
`v` replacing `k`. Rechecked the project and consumer copies, compiler
inputs, providers, generated configuration, object and linked symbols,
GPIO disassembly, sizes and all 192 hashes with the revised checker
(`build/v31/reinspect`, `ledger-run.log`, `ledger-final.log`). Each
direct build retains the real `Transport.cpp` object and `transport.txt`.

The final comparison checked the CSV and report against every build
directory, including the seven size deltas, 56 read rows and eight
conditional S3 program rows. `python scripts/test_check_promptset.py`
passed 282 regressions and the host, inventory and offline controls.
`python scripts/check_promptset.py` with and without `--next` passed
all 67 stages. `python scripts/check_repository.py` passed 2,879 local
link targets and three JSON files. No remote URLs were checked.
`git diff --check` passed for the working tree, index and full diff
from `7f6d12c`. See `build/v31/regressions.log` and `final.log`.

### Independent checkpoint review at 19bb234

2026-12-29. Reviewed `7f6d12c..19bb234` on clean `main`, one local
commit ahead of cached `origin/main`. Rechecked the merged `c07d530`
criteria and the `954776b` and `19bb234` checkpoints. No unrelated
edits or untracked sources. Reopened stage 31 after a simulated read
fault left the console unable to recover its own reservation. All 64
scope rows then described the earlier images only. Candidate links for
the repaired example were pending. No downstream review had started.

The evidence for this checkpoint is under ignored `build/a31`.
The diff against `19bb234` added an optional
console recovery hook, the ESP-IDF owner binding and shutdown guard,
provider and interrupt checks, regression tests, guide and records.

- `python scripts/check_package.py build/a31/pack --offline --candidate 19bb23410ff6f02f208df5af60e402743b639390`
  passed with console Python 3.12.10 and PlatformIO 6.1.19 before
  editing. Consumer and support contents SHA-256 were respectively
  `8af27b574b077d0d0d053cfd3ab092cb27c27cced67d75eff453251231ce4dc5`
  and `bd204bde76cd2a9e9f0c3ac8257625645a4c24e3211b1fd3fcb873e0369fb2c4`.
  The 57 and eight member fingerprints match [the earlier records](#local-verification).
  Direct, composed with fake and relocated with fake passed 1/1,
  2/2 and 2/2 (`packed.log`, `installed.log`).
- Verified the private ZIP digest against `build/README.txt` and all
  5,589 manifest entries. Both archived extracts match the candidate
  except for the revision members. Recomputed all 192 CSV hashes,
  sizes and 14 repeat pairs. Rechecked the seven SDK and target pairs,
  the 56 read and eight program rows, and all 48 source and map records.
  Reinspected the seven archived core objects, 37 GPIO objects and
  linked ELFs, and the seven separate `9edb9e9` direct builds and their
  image identities (`validate.log`, `providers.log`, `recheck-gpio.log`).
- Repeated the [compiler comparison](#esp-transport-regression) on
  `19bb234` and again with the working diff. Each pass used the checkout
  and corresponding unpacked package on all seven pairs. Each flag set
  produced 14 original deduction errors and 14 corrected objects
  (`repro.log`, `idf_flags.log` and the matching `post/` logs). The
  generated IDF flags and response files came from the retained direct
  builds. The core bytes match `10701de` throughout.
- Checked both retained source snapshots against Git and repeated
  `ctest -R "^(idf_transport|transport_contract)$"`, 2/2 on each
  (`retained.log`). Before and after the repair, the strict native
  commands [below](#local-verification) passed 41/41 in Release and
  Debug with GCC 15.1.0 analysis, ROM example and console replay.
  Each Release sweep passed 94,591 ordinary and 5,574 diagnostic cases
  (`Release.log`, `Debug.log` and `post/` equivalents).
- `python scripts/check_package.py build/a31/work --offline` passed
  for the repaired files. The archive has a null candidate and embeds
  `unverified`. Direct, composed and relocated clients each passed 1/1
  without the fake. Pairing this working copy with the fake failed as
  required by the identity guard (`post/packed.log`). The independent
  consumer checks are in `retained.log` and `post/installed.log`.
  The packed UART model passed four frames including unavailable heap,
  stalled output and lost input. Doxygen 1.13.2 passed 15 headers,
  835 declarations and negative controls (`post/uart.log`, `post/doxy.log`).

### Previous checkpoint at 9edb9e9

2026-12-29. Reviewed from `7f6d12c` through checkpoints `10701de`,
`4aace81` and `954776b`. The only subsequent change at clean
`main` / cached `origin/main` was the expanded prompt from `c07d530`.
`9edb9e96b3d82ff840e6bcc796683b5e41458b6b` identifies that checkout
and package. The artifact checks, tests and documentation landed in
`19bb234`. AgentCore owns Git writes and synchronization.

The 48 build records and all 64 capability rows at that checkpoint used
**`4aace81c24657ba0acb4dc36d63e54da86534d73`**. No backend image,
review or measurement was transferred to a later revision. Historical
`build/k*` and `build/p31` paths below refer to the private archive
listed in `build/README.txt`. Earlier unverified builds and the null
candidate in `build/p31/e` supply no image identity.

### ESP transport regression

The original [command](../../src/Transport.cpp#L566) at
`7f6d12cc2bf8db0d82a8481890545d3e8dbc18c2` passed `1u` and the
`std::uint32_t` result of `minimumWireUs` to `std::max`. GCC rejected
line 566 with `no matching function for call to 'max(unsigned int, uint32_t)'`
and deduced conflicting types `unsigned int` and `long unsigned int`.
The only source difference is the explicit `std::max<std::uint32_t>(1, …)`
introduced in `10701de`. The one-microsecond floor and the full rounded
duration reach `clockStatus`. The corrected file has SHA-256
`b5761c804ef2b3719c1bc75677707db3fbf47e1861c062b99309ef880e4db450`.

Each row below covers the real translation unit with checkout and
unpacked package headers. Each compiler is Espressif GCC 15.2.0
(`esp-15.2.0_20251204`) from the matching SDK. Each pair used the same
compiler and options for both sources.

| Target | Compiler driver | SDKs | Original | Corrected |
| --- | --- | --- | --- | --- |
| ESP32-S3 | `xtensa-esp32s3-elf-g++` | 6.0.1, 6.1.1 | deduction error | PASS |
| ESP32-S2 | `xtensa-esp32s2-elf-g++` | 6.0.1, 6.1.1 | deduction error | PASS |
| ESP32-P4 | `riscv32-esp-elf-g++` | 6.0.1, 6.1.1 | deduction error | PASS |
| ESP32-S31 | `riscv32-esp-elf-g++` | 6.1.1 only | deduction error | PASS |

Save the bytes from `git show 7f6d12c:src/Transport.cpp` in a separate
build directory. For each root compile it first, then that root's
`src/Transport.cpp`, with `-std=c++17 -O2 -fno-exceptions -fno-rtti -IROOT/include -IROOT/src -c`
and separate output objects. Repeated with the direct client's generated
`compile_commands.json` flags, including its target response file,
specs and `-std=gnu++26`. Selected the matching include root and added
its private `src` for the detached source. Both passes gave 14 expected
failures and 14 successes apiece. See `build/r31/repro2.log`,
`idf-flags.log` and per-case command and diagnostic logs under `build/r31`.

[check_idf.py](../../scripts/check_idf.py) requires exactly one packaged
`Transport.cpp` in the direct build. `inspect_transport` checks the target
architecture and global definition of `TransportCall::command` in the
object with `objdump -ftC`. The minimal client can discard this code at
link time. Each job retains `transport.txt`. The [controls](../../scripts/test_check_idf.py)
reject a missing compile input, wrong architecture and missing, local or
unrelated functions.

### Resume checks at 9edb9e9

New outputs are under ignored `build/r31`. Retained the earlier
independent client and distribution fixture results for unchanged inputs.

- `python scripts/check_package.py build/r31/pack --offline --candidate 9edb9e96b3d82ff840e6bcc796683b5e41458b6b`
  passed with PlatformIO 6.1.19. Against the [previous extracts](#local-verification)
  only the generated source and test-support revision fields changed.
  Member fingerprints match. The new contents SHA-256 values are
  `8d7ee5480d054b74b61a60ada966772c426c7824fb0c856b5ba25edc061acbdf`
  for the 57 consumer files and
  `74560e3f710a31ef911641e89addb4583e4103c8fe9cd315d1507b0aca47ce4c`
  for the eight support files.
- The private ZIP matched the SHA-256 in its README. `validate.py`
  checked all 5,589 manifest hashes, both tarballs, extracted sources,
  configuration, providers, sizes, all 192 CSV hashes and 14 repeat pairs
  (`archive.log`). `review.py` reapplied the checker to the seven direct
  transport objects and 37 GPIO objects and ELFs, including interrupt
  masks, PM and cycle windows (`review.log`). Rechecked SDK pins and
  submodules, the SDK locators below, the RMT digest and the seven job
  combinations against the 56 read and eight S3 program routes.
- `python build/r31/direct.py` ran `verify_sdk`, candidate checks,
  `build_app` and `inspect` on all seven direct clients with MinGW
  Makefiles. Fresh trees regenerated the missing compiler response files.
  All linked with one core and no backend. Repeated inspection with the
  new checker. See `direct.log`, `inspect.log`, `compare.log` and
  `<SDK><target>/record.json` (e.g. `611p4`). Configuration hashes and
  every size matched the corresponding direct rows. The new images
  embed the full `9edb9e9` revision and have distinct digests.
- Rebuilt the read tests at `10701de` and the assist tests at `4aace81`
  from separate Git snapshots. `ctest -R "^(transport_contract|idf_transport)$"`
  passed 2/2 on each (`checkpoints.log`). At `9edb9e9` repeated the
  native commands below using four build workers. Release and Debug with
  GCC analysis each passed 41/41, ROM and process replay. The Release
  sweep passed 94,591 ordinary and 5,574 diagnostic cases
  (`Release.log`, `Debug.log`). `qualifiedCallbacks` exercises the full
  825 µs reset and 600 µs byte bounds and one-tick shortfalls.
- Direct, composed and relocated packed clients passed 1/1, 2/2 and
  2/2 respectively, including the separate fake and packed ROM example
  (`packed.log`, `installed.log`). The retained UART model passed four
  frames against the new package (`uart.log`). Doxygen 1.13.2 passed
  15 headers, 835 declarations and negative controls (`doxy.log`).
  MinGW still lacks both sanitizer runtimes (`address-probe.log`,
  `undefined-probe.log`).
- `python scripts/test_check_idf.py` passed seven groups. For each real
  direct dump, selecting the other architecture or removing the command
  name failed with `IDF_ISA` or `IDF_SYMBOL`, respectively. Repeated the
  repository, promptset and whitespace checks below, also checking from
  `954776b`. All 67 stages, 282 regressions, inventory and host controls,
  2,867 local link targets and three JSON files passed (`regressions.log`,
  `final.log`). Remote URLs were outside the offline check.

### Inputs and checkpoints

- [26](prompt_26.md) supplied the standard profiles. Rechecked
  `fitsProfile`, `Driver::bind` and the profile tests. Subsequent memory
  helpers and versioning preserve that timing gate. An explicit
  `std::max<std::uint32_t>` in [Transport.cpp](../../src/Transport.cpp)
  resolves the target typedef mismatch in minimum wire time.
- [29](prompt_29.md) supplied `prepare_client`, package member checks,
  CMake lists and [consumer](../../tests/package_client/main.cpp).
  Retained the console additions from [30](prompt_30.md) including
  the review fixes between `217a832` and `7f6d12c` to route revalidation,
  grant checks, polling and release. The example uses these current hooks.
- The first checkpoint's `build/p31/read.log` records linking only.
  `probe.log` lists six translation units. Repeated the actual search
  and read tests and replaced syntax-only evidence with application builds.
  The second checkpoint moved the secondary console option out of S2,
  disabled the GPIO ROM path on P4/S31, bounded cycle polls and rejected
  invalid pads, late admission and unproved handoffs.
- [Master.cpp](../../backends/esp32/idf/Master.cpp) supplies the borrowed
  callbacks. [Gpio.cpp](../../backends/esp32/idf/Gpio.cpp) implements the
  SDK boundary. [Owner.h](../../examples/esp_idf/main/Owner.h) binds the
  bus, driver, live policy and lease. [main.cpp](../../examples/esp_idf/main/main.cpp)
  feeds the shared engine and drains complete or partial output to the
  available UART FIFO. The [packed guide](../esp-idf.md) covers setup.

### Source and bound checks

The local SDK trees match [6.0.1](https://github.com/espressif/esp-idf/tree/8c19b156084a0753687347cca1f5355782893533)
and [6.1.1](https://github.com/espressif/esp-idf/tree/051e4c4eb20346e043cdd47bc388fde75ff8af63).
Checked tracked state, submodule pins, `docs/en/api-guides/build-system.rst`
component requirements and the [stage 63 mapping](../master-mapping.md).
Compared AT21CS11 `7c940041` ESP32 transport and ELF checks using read-only
Git objects. Its local checkout was at `2cdf531`. No managed components.

| Boundary | Evidence and admission |
| --- | --- |
| Lease and PM | Serialized owner, no mutex or queue. In both pins `esp_pm/pm_locks.c` acquire/release (96/122 and 97/123) use a spinlock and enter `esp_pm_impl_switch_mode`. Keep both outside wire calls. Require an exclusive handle and bounded setup under owner control. Check actual CPU frequency at bind via `esp_hw_support/esp_clk.c:81`. Retain resources on failed teardown. |
| Wire | `esp_cpu.h` lines 181/187 and `esp_hal_gpio/<target>/include/hal/gpio_ll.h` set/get pairs S3 310/340 and 324/354, S2 319/349 and 332/362, P4 386/420 and 401/435, S31 481/515. Preload scalar arguments. Require internal stack, an advancing counter, exclusion of flash/cache activity on all cores and bounded higher-priority service. The Xtensa port masks through level 3. RISC-V `port.c` 485/498 and 487/500 use the CLIC threshold for `RVHAL_EXCM_LEVEL - 1` (3) and restore the old level. No ISR allocation, RMT refill, upstream contention, kernel wait or DMA. |
| Deadline | A 1 µs owner clock, 1500 µs per callback plus explicit delay or power time. Reset uses 12 + 520 + 500 µs with a 1100 µs reservation. An 85 µs bit uses 150 µs. Reserve the balance for prechecks, pending interrupts, owner service and return. A 1 kHz scheduler tick can be deferred across reset. It never schedules a wire edge. No clock progress for 1024 delay polls or exhausted cycle guards fails closed. GPIO is released before returning. Only scalar bits enter the platform. |
| Console | UART LL bounded read/write loops on S3 361/377 and 456/472, S2 329/347 and 410/428, P4 700/716 and 843/859, S31 845/861 in 6.1.1. Up to 64 input bytes per iteration. Heap sampling, console work and a one-tick yield run outside wire callbacks. |

Retained the checkpoint and [63](prompt_63.md) inspections of
[DS2431 Rev 16 and original DS24B33 Rev 6](../first-profile-evidence.md#source-and-applicability)
pp. 2–4. The registered digests and limits are unchanged. The resume
used those records offline, without new PDF downloads.
DS28E04-100 Rev 12/11 p. 3 note 17 supplies the 4.5 V boundary.
The [master comparison](../master-conformance.md) records the primary
locators. The RMT 1.1.2 source matches [63](prompt_63.md)'s SHA-256.
Lines 49, 102, 140–145, 261–265 and 473–501 give the refused 500 µs
reset and 2 µs read and write-one lows. Lines 407, 432, 453, 522 and
540 also take an indefinite mutex. No such path is selected.

Replayed [stage 13](../../tests/test_master_conformance.cpp) and
[profile gates](../../tests/test_profiles.cpp). Each original part
needs at least 5 µs read low. A 2 µs write-one fits DS2431 alone and
fails original DS24B33, including a mixed line. At up to 4.5 V even
a silent DS28E04-100 requires at least 504 µs reset. The tests reject
500 µs before dispatch. DS28E04-100 has no selected device profile.

For at most 1 µs combined receiver error, the GPIO low ranges in µs
are 519–521 for reset, 64–66 for zero and 6–8 for one and read.
Presence samples at 69–71 fit even 67–75. Read samples at 11–13
follow the latest low plus 1 µs rise. At least 84 µs per bit leaves
at least 17 µs after the latest zero and rise. Require reviewed
population recovery of 5–8 µs, at least 10 before reset and 480
after release. These are conditional bounds. The shipped board hook
provides no such guarantee and enables no traffic.

### Assist checkpoint

The S3-only [Bypass](../../backends/esp32/idf/include/OneWireIdf.h)
borrows a board sequencer. `TransportCall::poweredBit` owns admission
and cleanup. The timer test uses a 100 µs expiring ticket, 3 µs
activation, 1 µs latest rise and 1 µs timer error. For A2+ the
10007 µs programmed interval covers the 5 µs offset plus 10000 µs,
rise and early cutoff. The 10013 µs release bound also covers late
cutoff and recovery. No host instruction is needed to shut off.
`powerAdmission` rejects that interval for A1, then exercises 12507 µs
with a 12513 µs release bound. Both cases use a 3.3 V synthetic supply
with 3000 µA capacity, a 300 Ω pull-up, a 150 mΩ switch and no peer
load. At 800 µA the modeled switch loss is 0.12 mV. The positive
activation delay is within the 5 µs offset. A missing assist or the
original B zero-offset handoff limit (D051) precludes staging. The
public DS24B33 write test checks zero additional slots and zero wear
in both refusals. No external circuit, PFET timing, loaded voltage
or programming route has board evidence.

### Local verification

Windows x64, console Python 3.12.10, PlatformIO Core 6.1.19.
`python scripts/check_package.py build/k --offline --candidate 4aace81c24657ba0acb4dc36d63e54da86534d73`
passed before edits. The following SHA-256 values cover sorted unpacked
members and bytes. The SDK checker rechecks both extracts against Git.
Adding one LF to a separate copy of the extracted `Gpio.cpp` while
retaining the candidate identity produced `SOURCE_INPUT` before
configuration, as expected in `build/k/candidate-byte.log`.
Stage 31 leaves the structured archive field null under the index rules.

| Archive | Members | Names SHA-256 | Contents SHA-256 |
| --- | ---: | --- | --- |
| Consumer | 57 | `ca762ce70db0cc248c8c9e0921eb6718fb1468dfd85d0ba246b131ae1a5aadf2` | `658cab3d6a6ecd3fabdebfc22c327b4aa92c7358bb1009943f4e4b81458063a3` |
| Test support | 8 | `a3208eefa4d6a323af0da04239123e4bf7bba12a1215d1cc54de3e855ff4ea7d` | `a3c687196f3e308e727c8d7cbdc19a035dda5795eb2cd54427353a05b912aff6` |

The following checks at `4aace81` and its checkpoint diff used the
repository root and `K=build/k`. Paths refer to the archived records.

| Check | Result and location |
| --- | --- |
| CMake 4.0.1, MinGW Makefiles, GCC 15.1.0, Release | `host.log` records configure, build and `ctest -C Release --output-on-failure --no-tests=error` with expected revision set. Source client 1/1 and packed ROM example passed. Installed, relocated, composed client plus extracted fake 2/2 passed. Compared both revision fixtures and repack under `build/p31/fixtures-e` with the current exports and their own revision members. Retained the 69 checks in `fixtures-e.log`, including Windows wrapper and IDF registration controls. |
| Native and replay | Configured tests and examples with the [native CI flags](../../.github/workflows/ci.yml), `cmake --build K/native --parallel 4`, `python scripts/run_host_tests.py K/native`, ROM example and `python scripts/check_console_replay.py K/native/console_host.exe`. Release 41/41, ROM and process replay passed. `K/native/cross_profile.exe --full` passed 94591 ordinary and 5574 diagnostic cases in `host.log`. |
| Debug and analysis | Repeated with `K/analyse`, `--parallel 2` and `-C Debug`. GCC `-fanalyzer` and warnings as errors passed across the core, examples and native tests including the GPIO model. All 41 tests and console replay passed in `debug-tests.log`. |
| Independent portable client | `python scripts/prepare_native_client.py K/independent`, separate Release and Debug builds with the same CI flags, `python scripts/run_host_tests.py K/independent-MODE --suite client -C MODE`. Both 4/4 passed including dependencies, public slots and full fault sweep in `independent.log`. |
| Packed shell | `python build/k/uart-model/run.py` ran the packed `app_main` with a finite simulated UART0, RTOS tick, clock and heap. Four machine replies in `K/uart-model/output.log` verified identity, unavailable and populated internal heap, 13-byte TX writes after a stall, one timeout and one discarded frame at LF. No device I/O. |
| Public docs | Ran `scripts/check_doxygen.py` via `python build/p31/doxy.py kd` on a fresh copy of the exact 57 source inputs and Doxyfile. Doxygen 1.13.2 passed 15 headers, 835 declarations, links, inventory and missing-documentation controls in `doxy.log`. |
| Structural controls | `python scripts/test_check_idf.py` passed six groups covering providers, effective configuration, example entry points, Xtensa and RISC-V masks and sections, escaped references, PM and sizes. The unverified extract failed with `IDF_CANDIDATE`, and S31 under 6.0.1 with `IDF_TARGET`, as required. PyYAML 6.0.3 confirmed seven workflow combinations, both SDK commits and the candidate handoff. |
| Sanitizers | `python build/p31/instrument.py` compiled the master, GPIO model, transport and IDF test with each sanitizer. Runtime **BLOCKED** locally. The empty program link probes in `instrument.log` failed for missing `libasan` and `libubsan` in MinGW. Repeat the Linux sanitizer job when CI resumes. |

`python scripts/test_check_promptset.py` passed 282 metadata and resume
checks plus inventory, host discovery and offline reference controls.
`python scripts/check_repository.py` passed 2862 local link targets
and three JSON files. It checked no offline source files or remote URLs.
`python scripts/check_promptset.py` passed all 67 stages with and
without `--next`. Git whitespace checks passed for the working tree
(`git diff --check`), index (`--cached`) and full diff from `7f6d12c`.

### SDK builds

The following MinGW Makefiles results describe the original `4aace81`
candidate. The [committed recovery repair](#committed-recovery-repair)
uses fresh Ninja build directories.

Used the matching SDK console Python, CMake 4.0.3, MinGW Makefiles and
Espressif GCC 15.2.0 (`esp-15.2.0_20251204`). The SDK pins above bind
the component and submodule revisions. For each supported pair use
`python scripts/check_idf.py PACK OUT --sdk VERSION --target TARGET --candidate SHA --generator "MinGW Makefiles"`
with fresh outputs. The local drivers `build/p31/k.py` and
`build/p31/ka.py` parallelize the same `build_app` and `inspect`
calls, then compare repeats. The first S3 group used ccache with
no hits. Used separate clean directories for every application.
Ninja stalled in a Windows sandbox compiler probe. The outside-sandbox
retry request failed. The Windows builds used the documented alternative.

Each `build/k<SDK><target><suffix>` retains the log, generated config,
compile database, symbols, applicable GPIO disassembly, ELF, link map,
image and `record.json`. Use e.g. `k611s3d` for the default, `p` for
PM, `d2` and `p2` for repeats. Other suffixes match the client mode.
The [build records](idf-31.csv) use the same SDK and target abbreviations.
Every row uses project version 0.1.0-dev.1, reproducible build, CPU MHz
as recorded, 1000 Hz tick, 16384-byte main stack, performance optimization
and no library task. P4 uses the 400 MHz configuration for revision 3
or later. Default and PM builds have distinct configurations.
Registry selection is standard 1,2,3,4 where selected. S31 is absent
from the 6.0.1 SDK. No substitute job counts for that pair.

The direct, shared and absent consumers use stage 29's extracted client
sources. The opt-in mode adds `idf`. The custom `board_memory` component
consumes both shipped lists with `ONEWIRE_EEPROM_OVERDRIVE=0`.
Checked the selected providers in compilation, archive membership in the
map and linked entry points. IDF warns that the nested shell compiles
the three common units and includes their directory under the core
component tree. The inputs confirm one copy in `main` and none in core.
Windows RISC-V uses the PIE 2.2 objdump for these defaults. The checker
also reads the ELF ISA. The measure uses allocated code, read-only and
initialized contents, and zero-fill BSS, excluding reserved, dummy,
alignment and no-init ranges. Image bytes come from the application bin.

All 48 application links and structural checks passed. S3 accounts
for 18, S2 and P4 for 12 each and S31 for six on 6.1.1. Each of the
14 example configurations produced identical `sdkconfig`, ELF and
application binary hashes across two clean builds. The CSV keeps both
map identities. Recomputed all 192 hashes and checked the 48 lengths
against the files. See `K/run.log`, `K/structural.log` and the per-pair
`check*.log` files. The final global symbol checks also ran on the
completed S3 and S2 outputs in `recheck601.log` and `recheck611.log`.

Each delta below is opt-in minus direct in bytes with identical
`sdkconfig`. These values were reproduced at `e7cdbd7`. The image
includes format and alignment overhead.

| SDK | Target | Direct image | Opt-in image | Δ text | Δ rodata | Δ data | Δ BSS | Δ image |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 6.0.1 | S3 | 188720 | 194496 | 5428 | 352 | 0 | 0 | 5776 |
| 6.0.1 | S2 | 161968 | 167760 | 5556 | 352 | 32 | 0 | 5792 |
| 6.0.1 | P4 | 203920 | 210784 | 6596 | 264 | 0 | 0 | 6864 |
| 6.1.1 | S3 | 192880 | 198656 | 5428 | 352 | 0 | 0 | 5776 |
| 6.1.1 | S2 | 165616 | 171568 | 5552 | 344 | 48 | 0 | 5952 |
| 6.1.1 | P4 | 211504 | 218352 | 6570 | 264 | 0 | 0 | 6848 |
| 6.1.1 | S31 | 202960 | 209728 | 6496 | 264 | 0 | 0 | 6768 |

### Capability ledger

The 64 historical entries used `e7cdbd7` for both
transitions. The callback review and host cases above establish **code
path bounded** under the board contract. The two `example` records with
the matching `setup` in [idf-31.csv](idf-31.csv) establish **target
linked** for that SDK, SoC, CPU setting, PM option and exact image.
The separate clients check component selection only. No entry has bench
admission, measurements or qualification.

- All 14 setups link four standard-speed read routes each. The suffixes
  `ds2431.a1`, `ds2431.a2plus`, `ds2431.unmarked` and `ds24b33` select
  [profile IDs 1–4](../../include/OneWireEEPROM/Profile.h) respectively.
  A1 denotes the marking on an original DS2431. The automotive part,
  DS24B33A and unresolved family matches are excluded.
- The four S3 setups also link the `program` callbacks for A1 and A2+
  with the separate intervals above. These eight entries cover the
  conditional switched hook through `Driver::runWrite`,
  `TransportCall::poweredBit` and `Master::arm/finalSlot/complete/disarm`.
  No programming via an ordinary supply, unmarked part, original B or
  other SoC is claimed. Overdrive is excluded.
- Each target is the distributed passive application with weak
  `configureBoard`, no assigned pins, grant or sequencer. The host
  `Fixture` uses configuration 1, envelope 7, data 4, detection disabled
  (5 in hint tests), 2 ms startup, 1 µs error and rise bounds and 5 µs
  recovery. Only the assist model adds sequencer pin 6 and the synthetic
  3.3 V circuit above. These numbers do not select pads on a real board.
  An application binding or circuit change needs its own build and review.

## Review

Full prompt rechecked on 2026-12-31 against the integrated tree.
The earlier pad and rollback fixes passed the current host suite.
The ledger matches the link records and the lead
recomputed all hashes successfully.

### Prior review at b4bd0e9

The requirements reviewer accepted the source at `b4bd0e9`. The
implementation reviewer verified one stale-loan release at `2f5a577`.
The earlier stub could hide access to the adjacent pin. Independent
pad state and access counts at `1e67389` exposed that substitution.
Historical scope covers 64 rows. No image carries forward yet.

### Earlier findings through 2026-12-31

### Reopening update on 2026-12-31

Both reviewers retested `4b87adc`. This stage remains open.
D1 lost cleanup ownership when both CPU frequency validation and PM
rollback failed. The shared master now retains only the release
obligation. C1, C2 and C4 exposed compiler option and tick selection
gaps. The new checks parse the SDK options, query the compiler on each
owned unit and reject conflicting enabled timer selections.
See [stage 37](prompt_37.md#third-repair) for the local repair,
retests and limits. Both scopes must confirm the new candidate.

### Independent review of e7cdbd7

Rechecked the [prompt](../prompts/31_idf-backend.md), prerequisite
revisions, [SDK, timing and power evidence](#source-and-bound-checks),
and [feature inventory](../peer-api.md). Both SDK trees and submodule
pins passed `verify_sdk`. Rechecked the PM, cycle, GPIO, IRQ mask and
UART paths at the cited locators, and the RMT 1.1.2 source against the
[stage 63 digest](prompt_63.md). Used the recorded datasheet editions
and limits offline. The native tests rechecked both original parts,
the short RMT slots and the conditional DS28E04-100 reset refusal.

Reproduced the reservation fault in the packed `19bb234` shell and
repeated the same eight requests with the packed `e7cdbd7` shell.
After the injected memory reset failure and result retrieval, recovery
and shutdown changed from Busy to Ok. The failed read stayed a failure.
The `shellRecovery` test also covered failed idle, a short release budget
and a foreign lease. The packed UART model passed four frames with
unavailable and valid heap data, TX stall and RX loss
(`build/v31/case.log`, `before.log`, `after.log`, `uart.log`).

The new [bypassInterlock](../../tests/test_idf.cpp) case charges 400 µs
for the board safety check. [Master::pulse](../../backends/esp32/idf/Master.cpp)
admits the 1100 µs reset reservation at 1500 µs and refuses it with
either the callback cap or the remaining deadline one tick short.
The same case refuses a shared switch and detector pin, then verifies
that a lost cutoff indication blocks reset and unlock until a positive
check and idle recovery. All observations used the host model.

I challenged [check_idf.py](../../scripts/check_idf.py) with copies
of real compiler, map and object output. The checkpoint accepted a
missing consumer source, an extra archive containing `Transport.cpp.o`,
an Xtensa mask moved after the window and an early RISC-V restore.
It also passed a stale client source to a simulated CMake invocation.

- `client_project` checks the stage 29 copies and IDF project files
  before configuration, including reuse of an existing directory.
  `providers` verifies the entry point, consumer, applicable adapter and
  mode definitions. It also checks for unexpected `.o` members alongside
  the IDF `.obj` members.
- `inspect_gpio` checks that the Xtensa pulse section raises the interrupt
  level before the window reference and requires a single matching
  restore on both architectures. This structural check complements the
  register model and source review. It does not measure interrupt latency.
- `python scripts/test_check_idf.py` passed nine groups. The altered
  inputs now fail with the expected diagnostics. See `build/v31/controls.log`,
  `challenge-before.log`, `challenge-after.log` and `payload.log`.
  The working changes affect verification and records only. All shipped
  inputs remain at `e7cdbd7`.

### Independent review of 19bb234 and the working diff

The [software prompt](../prompts/31_idf-backend.md) consumes 26, 29
and 30. Checked their handoffs against the revisions in the record,
the shared paths below and the installed SDK sources. Rechecked both
pins, the RMT source digest, GPIO and UART register access, clock and
interrupt paths, and the profile refusal cases. Stage 36 still needs
both independent audit scopes.

- In the old packed shell a fault on the first memory reset left the
  job key held. After taking the result, `recover` tried the Bus key,
  failed with Busy and sent no slots. Shutdown dropped the driver claim
  before the Bus refused teardown. See `build/a31/before.log`.
  [Console::dispatch](../../examples/common/Console.cpp) now offers the
  owner an optional lease hook only for authorized explicit recovery.
  [Owner::recoveryLease](../../examples/esp_idf/main/Owner.h) supplies
  only its own retained key, checks the release budget and uses the
  newly admitted deadline. The existing `Driver::recover` still handles
  idle, reset and targeted search in one session. The job release result
  remains distinct. `Owner::stop` preserves the claim while reserved.
  The same packed transcript passed recovery and shutdown with one idle
  check and 201 search actions (`after.log`, `case.log`).
  [shellRecovery](../../tests/test_idf.cpp) also checks a failed idle
  retry, a one-tick budget shortfall and a foreign reservation. Stage
  30 callers without the hook keep the original recovery path.
- [providers](../../scripts/check_idf.py) previously collapsed distinct
  archives with identical filenames and accepted a missing transport
  member. The corrected check matches loaded paths and each selected
  member and rejects stray providers even in an absent client.
  Moving the mask restore to an unrelated function also passed the
  earlier `inspect_gpio` on both architectures. It now checks the
  window caller and the following restore together. Seven
  [artifact test groups](../../scripts/test_check_idf.py) passed, as
  did the archived objects and maps above.

### Earlier author review

Reread the complete [stage prompt](../prompts/31_idf-backend.md).
Reviewed source and timing first, then callers, failure paths and
compiled artifacts. These are author checks on the two checkpoints
and the working diff. Independent backend review belongs to 36.

Rechecked OWE-R014 connector and recovery rows in [peer-api](../peer-api.md).
The [native fixture](../../tests/test_idf.cpp) checks disabled, failed,
absent and present detection, both polarities, conflicting pads,
explicit probe, recovery with retained ownership and no I²C clocks.
The passive shell no longer exposes an unset clock. The register
model exercises PM failure and mask restoration even when the cycle
counter stops. The sequencer tests expiry, failed disarm, lost reply,
mandatory cleanup after timeout and failed release.

The resumed review traced `Console::feed`, `findCommand`,
`Console::poll`, `stepJob` and `emitResult` in the shared sources.
`shellRead` verifies two complete acquisitions, authority withdrawal
before the first unit, and release of the borrowed lease on both paths.
`memory` checks all three original DS2431 declarations and DS24B33
through `Driver::read`, including cancellation mid-byte. `registers`
checks sample and end cycles, a missed sample deadline and counter stops
at the waits. `limits` expires the budget on acquisition and during a
reset and delay. It checks failed idle recovery, cancellation and
release after the last synchronous access. The artifact review found
that names alone could survive a missing call. Added relocation checks
for masking, window entry and PM calls, checked RISC-V mask placement,
and required the weak board hook and global search, driver, powered bit
and shared console entry points. A local lambda no longer satisfies
the powered bit check. Excluded non-BSS reservations from the size check.

Remote checks **NOT RUN** under OWE-D052 include `native`,
`native-debug`, `sanitizer`, `doxygen`, `package`, `package-windows`
and all seven `idf/<sdk>/<target>` jobs. The online PlatformIO CLI
SPDX check and Linux/Windows package comparison remain unverified.
Merge and release gates still apply.

## Next action

Stage 36 independently rebuilds and reviews these exact images.
Repeat D050 comparison before transferring any review to a new build.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {
    "26": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f",
    "29": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "30": "2c77ef9917e35a75dc36f2195a11adfbd123790b"
  },
  "reopened": null,
  "evidence": [
    {"reference": "2026-12-31 integrated review at 2c77ef9, fde20b8 check_idf outside checkout, 48 links", "result": "PASS"},
    {"reference": "2026-12-31 image ledger and repeat comparison", "result": "PASS"},
    {"reference": "b4bd0e9 host checks, idf_transport and master_conformance, 2f5a577 test_check_idf.py 13/13", "result": "PASS"},
    {"reference": "2026-12-31 open at b4bd0e9. IDF candidate matrix, maps and image comparisons", "result": "BLOCKED"},
    {"reference": "2026-12-31 review of 4b87adc, shared setup rollback and compiler evidence in stage 37", "result": "FAIL"},
    {"reference": "Stage 37 third repair, shared host regressions and retained compiler probes on the diff from 4b87adc", "result": "PASS"},
    {"reference": "2026-12-31 reopening under stage 37, repeat the checks in Next action", "result": "NOT RUN"},
    {"reference": "build/v31/repro.log and flags-s3.log, flags-s2.log, flags-p4.log, flags-s31.log, original ESP errors and corrected e7cdbd7 checkout and package objects", "result": "PASS"},
    {"reference": "docs/reports/idf-31.csv and build/v31/matrix.log, ledger-run.log and ledger-final.log, 48 e7cdbd7 links and 14 reproducible example pairs", "result": "PASS"},
    {"reference": "build/v31/controls.log, challenge-after.log, payload.log, history.log, retest.log and trap.log, artifact controls and interlock regression", "result": "PASS"},
    {"reference": "build/v31/regressions.log and final.log, published rows, promptset, repository and whitespace checks", "result": "PASS"},
    {"reference": "build/v31/pack identities, packed.log, installed.log, fixtures.log and retained.log, e7cdbd7 archives, paired clients and checkpoints", "result": "PASS"},
    {"reference": "build/v31/Release.log, Debug.log, independent.log, case.log, uart.log and doxy.log, e7cdbd7 host, shell, recovery and documentation", "result": "PASS"},
    {"reference": "build/v31/validate.log, review.log and providers.log, archived artifacts and retained direct links", "result": "PASS"},
    {"reference": "build/a31/validate.log, providers.log and recheck-gpio.log, private manifest, archived matrix, retained direct builds and scope", "result": "PASS"},
    {"reference": "build/a31/repro.log, idf_flags.log and post equivalents, original and corrected translation units on seven SDK and target pairs", "result": "PASS"},
    {"reference": "build/a31/case.log, before.log, after.log and post/Release.log and post/Debug.log, retained lease, host, analysis and replay checks", "result": "PASS"},
    {"reference": "build/r31/repro2.log and idf-flags.log, original ESP deduction error and corrected checkout and package on seven SDK and target pairs", "result": "PASS"},
    {"reference": "build/r31/inspect.log and compare.log, seven core-only links and TransportCall::command objects at 9edb9e9", "result": "PASS"},
    {"reference": "build/r31/archive.log and review.log, private archive and 4aace81 object, ELF, package and ledger checks", "result": "PASS"},
    {"reference": "build/r31/checkpoints.log, Release.log, Debug.log, installed.log, uart.log and doxy.log, native and packed retests", "result": "PASS"},
    {"reference": "build/k/host.log, host-final.log and debug-tests.log, 41 native cases per build, full sweep and replay", "result": "PASS"},
    {"reference": "build/k/archive-identity.json, test-support-identity.json, packed clients, independent.log and uart-model/output.log", "result": "PASS"},
    {"reference": "build/k/doxy.log, final-idf-tests.log and final-regressions.log, API and negative controls", "result": "PASS"},
    {"reference": "e7cdbd7:docs/reports/idf-31.csv and build/k/structural.log, 48 historical 4aace81 links and 14 clean repeat pairs", "result": "PASS"},
    {"reference": "Hosted jobs under OWE-D052, sanitizer execution, online CLI and cross-platform package comparison", "result": "NOT RUN"},
    {"reference": "Loaded timing, board admission and programming qualification remain with the physical stages", "result": "NOT RUN"}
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
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
