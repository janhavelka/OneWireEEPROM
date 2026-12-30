# Prompt 32 — Build the PlatformIO and Arduino integration

| Field | Value |
| --- | --- |
| Stage | 32 |
| Status | PARTIAL |
| Revision | 54b4dee11164204d30adc24e10684a74fc0c4325 |
| Outputs | `arduino-backend` |
| Checks | NOT RUN |

## Evidence

Reopened 2026-12-30 during independent review at `54b4dee`. The UART
loss repair changes all four shell images. The following candidate
evidence, [CSV](arduino-32.csv) and scope identify the historical
`f402aaa` builds only. No row supplies a handoff for the repaired code
until the [new committed builds](#next-action) pass.

### Original candidate and inputs

On 2026-12-30 the first prompt check selected 32 with CI deferred.
Inspected the clean `main` checkpoint `f402aaa`, its parent `b7162e9`,
the complete change and the local upstream reference. No later changes
or untracked inputs were present on resume. Used the accepted original
profiles and limits from [26](prompt_26.md), package procedure from
[29](prompt_29.md) and command, job and replay contracts from
[30](prompt_30.md). Checked [31](prompt_31.md)'s retained reservation
repair and subsequent test and object inspection changes through
`b7162e9`. Kept the repaired owner and exercised both callers.

The original firmware records use the committed checkpoint. The
follow-up `dc4a095` added host tests and their CMake registration,
structural and package checks, CI, user documentation and evidence. Compared the extracted
candidate and native support files against Git blobs and the two
consumer exports against each other. Only the revision member,
host CMake file, README files, changelog and Arduino guide differ
between that candidate and the original working export. No compiled
target input, board setting, sketch or client changed in that commit.
The original working export reports
`unverified`. These image identities do not transfer to a later commit.

### Implementation and parity

- [PlatformIO environments](../../examples/arduino/platformio.ini)
  select the explicit [adapter](../../backends/esp32/arduino/library.json)
  alongside the portable root. The adapter and IDF each compile their
  own two translation units. The private `backends/esp32/common/Gpio.inc`
  and `Master.inc` match the former IDF implementations byte for byte.
  Both use `OneWireIdf.h`, `gpioPlatform` and `Master::transport`.
  No native IDF entry, extra provider or Arduino dependency enters the
  portable core. The [guide](../arduino.md) shows both local layouts.
- [Basic](../../examples/01_basic_bringup_cli/main.cpp) and
  [multi](../../examples/02_multi_device_cli/main.cpp) call
  `beginShell` and `pollShell` in `examples/common/esp32/ArduinoShell.cpp`.
  The weak `configureArduino` supplies no board. A rejected binding
  stops service. The [Arduino owner](../../examples/common/esp32/ArduinoOwner.h)
  routes backend 2 through the same `Owner::target/current/admit/release`
  and `recoveryLease` as IDF. Each line has its own master, claims,
  generation, drivers and key. The owner serializes requests, clock,
  telemetry and shutdown. It validates pad separation before startup
  and unwinds a failed second bind. A connector sample never starts a
  probe. Debouncing, a new connection generation and live uniqueness
  checks belong to the application.
- [Uart.h](../../examples/common/esp32/Uart.h) shares `service`,
  `heap` and `drain` with IDF. One exclusive UART0 at 115200 after boot,
  at most 64 input bytes, a single bounded drain of up to 256 bytes
  subject to FIFO space and a one-tick yield. Use no competing logging,
  CDC, driver, worker or serial events. Hardware cannot detect a host
  unplug here. An owner with a disconnect signal must discard fragments
  and renew the session. Heap sampling uses internal 8-bit memory.
  All these operations are outside the wire callbacks.
- [Peer dispositions](../peer-api.md) remain unchanged. Compared pinned
  local `platformio.ini` files for AT21CS11 `7c94004`, 24Cxx `104dd7e`
  and MB85RC `af1aba7` and TMP11x `922cc94`'s `scripts/pio.cmd`
  against the [source map](../prompts/SOURCE_MAP.md). Retained explicit
  opt-in selection, inherited shell filters and managed Core precedence.
  No legacy platform or Wire timeouts, staging buffers or hidden close
  transfers apply. GPIO dispatch and cleanup are separately observable.
  No PaulStoffregen/OneWire source is reused. Its conditional injection
  suite does not apply.

### Source and timing review

Used local packages and pinned source objects offline under the project
reference rules. The [pinned platform and Core](../arduino.md) are
pioarduino 55.03.311 and PlatformIO 6.1.19 (Apache-2.0). Both boards'
`versions.txt` identify builder `ee57070`, Arduino `0d7a8614b` and
[IDF 5.5.5](https://github.com/espressif/esp-idf/tree/b774170ff46c393eeb5e495ea37936038d3f4f4f).
Arduino-ESP32 3.3.11 and the framework libraries declare
LGPL-2.1-or-later. IDF uses Apache-2.0 with component-specific terms.
Xtensa GCC 14.2.0+20260121 and esptool 5.3.0 packages declare
GPL-2.0-or-later. SCons package 4.40801.0. No upstream source is
redistributed with the MIT adapter.

Checked installed headers against the pinned IDF objects, excluding
local SDK edits. See the [earlier audit](../master-mapping.md#sdk-source-and-access-record).
The 3.3.11 `cores/esp32/main.cpp` loop task sets the default UART0
pins before setup and calls `serialEventRun` after loop. In
`HardwareSerial.cpp` 88–105 the dispatcher tests weak event handlers
before querying the port. The linked shells have no such handlers
and install no UART driver. Reserve the console pads from startup.
`esp32-hal-cpu.c` 255 and 287 permit clock changes even with PM off.
`esp32-hal-gpio.c` 122–196 uses the peripheral manager. The RMT and
serial HALs can wait for locks. Keep mux ownership and configuration
outside dispatch. Use `esp_cpu.h` 181, Xtensa `portmacro.h` 424–425
and 552, `hal/gpio_ll.h` set/get S3 321/351 and S2 330/360 (both banks)
and `hal/uart_ll.h` S3 359/375 and S2 322/340 for bounded FIFO service.

Both `qio_qspi/include/sdkconfig.h` files and the actual compiler
commands give 240 MHz, 1000 Hz tick, `-Os`, PM off and UART0.
`CONFIG_ARDUINO_RUNNING_CORE` is 1 on S3 and 0 on single-core S2.
The linked loop stack getter returns 16384 bytes, overriding the 8192
SDK default. `CONFIG_ESP_TIMER_INTERRUPT_LEVEL=1`,
`CONFIG_ESP_INTR_IN_IRAM`, `CONFIG_ESP_TIMER_IN_IRAM` and
`CONFIG_RMT_OBJ_CACHE_SAFE` are set. `CONFIG_ARDUINO_ISR_IRAM`,
`CONFIG_GPIO_CTRL_FUNC_IN_IRAM`, `CONFIG_RMT_TX_ISR_CACHE_SAFE` and
`CONFIG_RMT_RX_ISR_CACHE_SAFE` are unset. No wire ISR, RMT channel,
refill, DMA, SDK wait or timer callback. Both log defaults are error
level. The shells require exclusive output and provide no log switch.

1. **Intervals.** Rechecked the [source editions](../first-profile-evidence.md#source-and-applicability)
   and [conformance cases](../master-conformance.md) using retained
   evidence for DS2431 Rev 16 and original DS24B33 Rev 6 pp. 2–4.
   Under the [admission contract](../esp-idf.md#admission), allow at
   most 1 µs total receiver error per interval and 1 µs rise. Reset low
   spans 519–521 µs, presence sampling 69–71 within 67–75, read and
   command one lows 6–8, zero 64–66, read sample 11–13 and slot 84–86.
   At least 17 µs remain after the latest zero and rise for 5–8 µs
   recovery. Require 2 ms startup, 10 µs before reset and 480 µs
   after release. `master_conformance` and `profiles` reject 2 µs read
   lows for both, 2 µs write-one for original B and 500 µs reset with
   a DS28E04-100 at or below 4.5 V (Rev 12/11 p. 3 note 17).
2. **Execution and exit.** `pulse` raises the mask to level 3 around
   `owe_gpio_window` and restores it through ROM. Object relocations,
   the map and linked reachable instructions show IRAM code and literal,
   no calls and only the absolute GPIO block. GPIO and restore addresses
   are `60004000/40001c38` on S3 and `3f404000/4001a8c0` on S2.
   Require internal stack, an advancing cycle counter and fixed CPU
   frequency checked at bind. Exclude flash/cache operations on every
   core, sleep, migration, competing owners and unbounded higher-priority
   service. The 1 µs clock and 1500 µs callback cap include owner checks,
   interrupt backlog and return. Reserve 1100 µs for 12 + 520 + 500 µs
   reset, 150 for each slot or idle check, 10 for lease change or delay
   exit. Add explicit delay and autonomous hold separately. Guard cycle
   polling and fail after 1024 stalled delay polls. A stopped clock,
   late release or unsafe idle cannot authorize new traffic. No queued
   payload survives return. These are conditional bounds. Loaded
   timing and the delayed tick across reset need board evidence.

### Power and cleanup

Under D023, D033 and D051 the only conditional programming rows use
the S3 open-drain master with a separately timed 3.3 V PFET bypass.
`Board::bypass` borrows `safe/reserve/cancel/trigger/drain`. The stage
12 path through `Driver::runWrite`, `TransportCall::poweredBit` and
`Master::arm/finalSlot/disarm/complete` requires autonomous expiry,
the uninterrupted final bit and transition, independent cutoff and
confirmed release even when the caller stalls. Failed disarm, a lost
trigger reply or failed drain preserves uncertainty and bars reuse
until safe. An ordinary GPIO toggle cannot meet that contract.

Replayed [the simulated sequencer](../../tests/test_idf.cpp) with
100 µs arm expiry, 3 µs activation, 5 µs offset, 1 µs rise and 1 µs
timer error. A2+ requires 10000 µs hold, 10007 programmed and 10013
release bound. A1 refuses that capacity and needs 12500, 12507 and
12513 respectively. `bypassInterlock`, `assist`, `powerAdmission`
and `stalledCaller` check no hook, invalid circuit, stale ticket,
stalled caller on either side of the trigger, lost response, failed
cancel and failed drain. The original DS24B33 edit fails with
`PowerUnavailable` with and without the switch. The pulse count stays
at 201 after initialization with no ticket, staging or wear. Its
zero-offset handoff limit is unresolved (OWE-Q023). No continuous
supply, unmarked DS2431 copy, S2 assist or overdrive claim.

### Host verification

Ran Windows console Python 3.12.10, CMake 4.0.1 and MinGW GCC 15.1.
For each of Release and Debug used `D=build/a32/hMODE` and
`FLAGS=-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -fno-exceptions -fno-rtti`,
adding `-fanalyzer` for the whole Debug build. Reproduction with
the corresponding values substituted follows.

~~~text
cmake -G "MinGW Makefiles" -S . -B D -DCMAKE_CXX_COMPILER=g++ -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=MODE -DCMAKE_CXX_FLAGS="FLAGS"
cmake --build D --parallel 2 --target arduino_basic arduino_multi idf_transport
ctest --test-dir D -R "arduino_|idf_transport" --output-on-failure --no-tests=error
cmake --build D --parallel 2
python scripts/run_host_tests.py D -C MODE
D/rom_crc_example.exe
python scripts/check_console_replay.py D/console_host.exe
~~~

Both modes passed 3/3 focused, 43/43 full, CRC example and native
transcript replay. Logs under ignored `build/a32` are `hRelease.log`
and `hDebug.log`. No diagnostic suppression.

- [replay](../../tests/test_arduino.cpp) compiles each actual
  `setup/loop` with the UART model and compares output byte for byte
  to the stage 30 `Console::feed/poll/drain` engine. Checks version,
  missing and populated heap, unavailable telemetry, RX overflow,
  framing and parity loss before LF, short and blocked writes, queue
  pressure, timeout across 32-bit wrap and the loss count on session
  replacement. Zero wire writes in passive service. `sleepTicks` checks
  0, 1, 1000, 1001 and UINT32_MAX µs including rounded maximum 4294968.
- `topology` uses the stage 7 `Wire` model. Two responders on port 0
  take 402 discovery actions. Targeted init leaves the peer offline.
  A second line carries the same page ROM with a different value.
  Backend 1 is refused without a frame. Backend 2 reads 7d and 61
  from their respective ports. A new connection makes the old target
  stale before dispatch. A fault retains only the affected line's key,
  blocks shutdown and permits explicit recovery. The first line keeps
  its health and count. No staging or copy. Conflicting pins and a bad
  second target cover startup refusal and cleanup.
- Reused `registers`, `routing`, `memory`, `detection`, `limits`,
  `shellRead` and `shellRecovery` plus the power cases above for the
  Arduino S3 and S2 register models at 240 MHz PM off and the IDF model
  at 160 MHz PM on. Checked invalid pins, unsupported switch, CPU and
  PM failures, both detector polarities, disabled and failed hints,
  repeated bind, stale descriptor, counter stalls and jumps, released
  output and restored interrupt masks. `memory` validates 716 pulses
  on success and exact cancellation without a valid prefix for all
  four profiles. `fitsCallback` accepts 1032 + 468 µs and rejects one
  more. `quiescent` checks no late activity. The synthetic platform
  can emulate a sequencer independently of the real target restriction.
- Recompiled the changed native IDF callers against the candidate
  with `python build/a32/idf-replay.py` using retained stage 31 compile
  commands with package and output paths replaced. 42/42 objects for
  main, GPIO and master across default and PM builds on S3, S2 and P4
  with 6.0.1 `8c19b15` and 6.1.1 `051e4c4`, plus S31 on 6.1.1 only.
  See `idf-matrix.log`. This checks source compatibility. Stage 31
  retains its own link evidence. No new native IDF image is claimed.

### Packages and builds

With the managed Core console Python ran
`python scripts/check_package.py build/a32/c32 --offline --candidate f402aaaf1c21c7273942d0abbe965c2b1e695811`
on the clean candidate. Repeated with `build/a32/w32` and no candidate
for the working export. Both dirty disposable packs passed exact member
and byte checks. `check_arduino.pack_adapter` packed a separate dirty
seven-file overlay including common sources and license. Its unpacked
members match the candidate. SHA-256 identities for the checkpoint
follow the [packaging procedure](../distribution.md).

| Archive | Members | Contents |
| --- | --- | --- |
| Consumer (72) | `acdf2f5dc93dc6368ee1ef01d21178141b232856554f538eb25e97c488efd551` | `02932cfdc61368ea5f3c6330ae6831dea8bd98c6ad187684351ddf8976938c29` |
| Native support (8) | `a3208eefa4d6a323af0da04239123e4bf7bba12a1215d1cc54de3e855ff4ea7d` | `483b5f0f0d3660f403ce1022dccf1e4a7bdce1ef348df66ffad91a765e1952b7` |
| Arduino overlay (7) | `f84aed88bc5181bb1d2cadd543071ba815d48c605eab0d02b8703b6a12d33c1d` | `20e987710eda0b31798dd96ee7ae3a0c5d355975deed21091f6ed48a67f2dc53` |

Used the isolated Release CMake client, build, install, relocation and
CTest procedure in the distribution guide. Candidate direct 1/1,
installed 1/1, relocated with matching support 2/2. Working direct and
installed each passed 1/1. Mixing an unverified export with test support
failed the identity gate as expected. Logs in `c32/host.log` and
`w32/host.log`. `test_distribution.check_versions` and
`verify_windows_wrapper` passed including nested stale metadata, missing,
wrong and failed probes, fallback, spaces and child exit code. Used
`scripts/pio.cmd` on Windows for actual builds.

Ran [check_arduino.py](../../scripts/check_arduino.py)'s `project`,
`build` and `inspect_board` functions with the candidate package and
offline Core in `build/a32/pio`. Reproduce on a clean candidate with
the checker available using
`python scripts/check_arduino.py PACK OUT --board s3 --candidate SHA`
then `s2` in a fresh OUT. `PACK` is the package checker output.
Each board uses `pio project config --json-output`, two clean
`pio run -e ENV` builds at one path, and
`pio run -e ENV -t compiledb`. Inspected the retained artifacts
with the final checker. The packed project (`m32`) has only the
extracted consumer and separate client or example inputs. The Git
project (`g32`) uses a local `git archive` of the full pinned reference
and its original `unverified` identity. Both select the same
`symlink://` entries. No network Git resolution.

| Board | Archive core | Archive opt-in | Basic | Multi | Git opt-in |
| --- | ---: | ---: | ---: | ---: | ---: |
| esp32-s3-devkitc-1 | 267344 | 274080 | 359712 | 359712 | 274048 |
| esp32-s2-saola-1 | 230320 | 237056 | 328016 | 328016 | 237024 |

All sizes are image bytes. Opt-in adds 6736 bytes to each packed core.
[arduino-32.csv](arduino-32.csv) combines the two boards' packed and Git
CSVs. It records both attempts, allocated section sizes via
`check_idf.size_record`, packed core deltas, stack, SHA-256 of image,
ELF, map, SDK header, dependency lock and INI. Each local environment
retains its logs, effective configuration, compilation database,
objects, symbol and disassembly dumps, SDK files and link artifacts
under `m32` or `g32`. Cross-checked all 20 rows against those files.

All ten pairs differ. The CSV lists every changed zero-based byte
offset per field. Arduino 3.3.11 `chip-debug-report.cpp` line 215
embeds compilation time. The ELF hash in `esp_app_desc_t` at 176–207
changes, followed by the segment XOR at length minus 33 and appended
32-byte SHA-256. Verified these values against the ELF and segment
contents. No other changes. Acceptance of these differences belongs
to 37.

### Capability ledger

At `f402aaa` the two conformance checks and host regressions established
**code path bounded** under the stated board contract. The 20 scope
keys below reached **target linked**. Resolve each setup by its matching
`setup` in the CSV, `origin=archive`, `attempt=1`. Attempt 2 is the
comparison build. Core and opt-in clients are controls only.

- S3 and S2 basic and multi each link standard-speed reads for
  [profile IDs 1–4](../../include/OneWireEEPROM/Profile.h) in order,
  original DS2431 A1, A2+, unmarked and original DS24B33. No automotive
  part, DS24B33A or family-only identification.
- Both S3 images also link the conditional A1 and A2+ programming
  callbacks described above. All four images ship passive, no pins,
  grants, sequencer or maintenance authorization. Board configuration
  can enable observation only in these shells. A dedicated application
  needs its own build, admission, authority and independent review.
- The model uses configuration 1, envelope 7, data 4, optional detect
  5 and synthetic switch 6 in assist tests. The topology test uses
  data 4 and 5 on separate lines. No physical assignments, bench
  admission, measurements, qualification or interoperability.

## Review

Reread [the complete assignment](../prompts/32_arduino-backend.md)
against the checkpoint and working diff. This is the author's software
review. It does not replace the independent audit at 37.

- Compared inherited `build_src_filter` and dependencies with compiler
  paths, complete compile log, object inventory, map loads, symbols
  and selected SDK. No checkout fallback. One entry, one core, one
  opt-in provider or none. Verified `inspect_example` still requires
  the correct weak hook. Rejected extra mains, native IDF entry,
  misplaced GPIO code or data, incorrect PM behavior, interrupt masks,
  flags, unlisted adapter sources and changes outside image metadata.
  Verified that each linked `setup` passes 0 for basic or 1 for multi
  to `beginShell`, even where both images have the same size. Added
  controls for swapped modes and a competing serial event handler.
- PlatformIO could clean outputs on the transition to `compiledb`.
  Preserve each successful tree first. Rebuilt both S2 basic links
  after correcting this. Linear Xtensa disassembly could mistake
  alignment bytes for a flash reference. Re-decode reachable branch
  targets and reject unknown calls or excursions. Retested all records
  and the synthetic unaligned-jump control.
- Early offline esptool reinstall probes lacked cached setuptools.
  Verified the provisioned 5.3.0 source against the original installation
  (121 Python files) and bound the copied environment to the local
  tool. The actual links used the pinned esptool. No download.
  Switched from a stalled Ninja configuration probe to MinGW Makefiles.
  Replaced a string exchange in the replay test that triggered GCC
  analysis, corrected the wrong-backend expectation to `Unsupported`
  and reran both modes. Updated the 41-test runner fixture to require
  all 43 tests, with independent omissions of each Arduino suite.
- Local passes include `python scripts/test_check_arduino.py` (8),
  `python scripts/test_check_idf.py` (9), `python scripts/generate_version.py check`,
  `python scripts/check_doxygen.py` (1.13.2, 15 headers, 835 declarations
  and negative controls), `python scripts/test_check_promptset.py`
  (282), `python scripts/check_promptset.py` with and without `--next`,
  `python scripts/check_repository.py`, `git diff --check` and
  `git diff --cached --check`.
- Registered the board matrix and host checks in
  [ci.yml](../../.github/workflows/ci.yml). Remote `arduino/esp32-s3-devkitc-1`,
  `arduino/esp32-s2-saola-1`, `idf`, `native`, `native-debug`,
  `sanitizer`, `package`, `package-windows` and `doxygen` are NOT RUN
  under D052. Linux ASan/UBSan, online CLI SPDX validation, network
  dependency resolution and cross-host comparison remain unverified.
  Resume the corresponding jobs on the exact pushed candidate when
  CI is restored. Merge and release gates remain in force.

### Independent checkpoint review

Reviewed `b7162e9..54b4dee` and the repair diff on 2026-12-30.
`54b4dee` and `dc4a095` share tree `0bf5bef`. Local `main` was three
commits ahead of the stored upstream ref. No initial working changes,
untracked inputs or unrelated edits. Stage 32 is a software producer.
The independent scopes at 37 remain outstanding.

- Rechecked the consumer handoffs from 26, 29 and 30 through the
  stage 31 recovery changes. Compared both common implementations with
  the IDF sources at `b7162e9` and checked the four peer pins above
  read-only. Reconstructed the `f402aaa` inputs from Git, including the
  308 files in the local reference tree. Verified the three archive
  inventories, payloads and fingerprints, 42 retained IDF object hashes,
  both SDK configurations, actual compiler dependencies and all fields
  in the 20 CSV rows. This reinspection verifies only those artifacts.
- **Buffered receive loss.** With an LF before the affected bytes, the
  first LF cleared the parser error and a later queued command ran.
  `bufferedLoss` in [test_arduino.cpp](../../tests/test_arduino.cpp)
  failed in both shells for each of overflow, framing and parity loss.
  [Uart.h](../../examples/common/esp32/Uart.h) clears the observed bits
  and supplies the affected byte count to
  [Console::receiveLoss](../../examples/common/Console.cpp).
  `Console::feed` counts those bytes but ignores queued delimiters
  across the 64-byte polling boundary. A lone damaged LF still ends its
  line. With a backlog, a fresh LF ends the damaged input. The regression
  requires zero queued replies or heap calls from two buffered commands
  and a split tail, one loss indication, exact RX bytes and one fresh
  command. The existing no-argument native call retains its behavior.
- **Compiler inputs.** Four mutations of the retained S3 framework
  command passed the original checker. Changing the loop core, undefining
  the clock, adding a checkout include or substituting the native IDF entry
  now fails in [providers](../../scripts/check_arduino.py). `dependencies`
  checks the GCC dependency files from both links, the framework startup
  SDK header, package boundaries and one inclusion of each private
  implementation in the matching adapter object. The client must match
  its Git blob. CI retains the C++ dependency files. The new controls
  also reject a swapped include, missing common source and stale client.
- **Pins and clock.** Compared `SOC_GPIO_VALID_GPIO_MASK` and
  `SOC_GPIO_VALID_OUTPUT_GPIO_MASK` in bundled IDF `b774170ff46`,
  S3 `soc_caps.h` lines 187–189 and S2 lines 171–173.
  [IdfRegisters.h](../../tests/support/IdfRegisters.h) now models
  unavailable GPIO22–25 and input-only S2 GPIO46. Disabled fault
  injection no longer simulates a jump at UINT32_MAX.
  [registers](../../tests/test_idf.cpp) checks refusal before locks
  or output, stuck-low refusal with balanced masks and clean absence
  across a cycle counter wrap.

Local review artifacts are under ignored `build/r32`. Used console
Python 3.12.10 and the same pinned tools and Windows wrapper as above.

| Scope | Procedure and result |
| --- | --- |
| Archive controls | `python scripts/check_package.py build/r32/pack --offline --candidate 54b4dee11164204d30adc24e10684a74fc0c4325` passed. Omitting the expected revision rejected the first client configuration. With the SHA and version supplied per [distribution](../distribution.md), direct and installed passed 1/1 each and relocated with support passed 2/2. `check_versions` and `verify_windows_wrapper` passed. |
| Repair package | `python scripts/check_package.py build/r32/final --offline` passed 72 consumer and eight support members. `pack_adapter` verified the separate seven-member overlay. Direct and installed Release clients passed 1/1 each with `0.1.0-dev.1 unverified`. Matching test support still requires a verified SHA and was rejected. The CRC example passed. |
| Shared callers | Rebuilt `app_main` and the three console units from the repair package with the retained stage 31 flags in all 14 SDK configurations. `idf-replay.py` and `idf.log` cover 56/56 compilations. The packed stage 31 UART model with the 1 kHz tick definitions passed its four-frame replay in `final/uart-model/output.log`. No new native IDF link claim. |
| Host | Repeated the strict build commands above in `build/r32/Release` and `Debug` including Debug GCC analysis. The two shells, IDF transport, conformance and profiles passed 5/5, full suites 43/43 each, CRC example and compiled native replay passed in both. See `verified-Release.log` and `verified-Debug.log`. |
| External native client | Used `scripts/prepare_native_client.py` and the workflow's strict flags and `scripts/run_host_tests.py` with `--suite client`. Release and Debug each passed 4/4 in `test-client-Release.log` and `test-client-Debug.log`. |
| Structural checks | `python scripts/test_check_arduino.py` passed 10 groups, `python scripts/test_check_idf.py` passed nine. See `struct-before.log`, `struct-after.log` and `confirmed.log` for the four mutation probes and 20 rechecked records. Parsed both Arduino job entries locally. Remote jobs remain unverified under D052. |
| Documentation | Ran `scripts/check_doxygen.py` in a fresh copy under `build/r32/doc`. Doxygen 1.13.2 passed 15 headers, 835 declarations, links and negative controls. |
| Repository | `python scripts/test_check_promptset.py` passed 282 cases and the host, export and source controls (`prompt-tests.log`). `python scripts/generate_version.py check`, both prompt checks, repository and Git whitespace checks passed. |

**Working firmware.** With `PLATFORMIO_CORE_DIR=build/a32/pio` resolved
to its absolute path, ran its console Python on `build/r32/final-links.py`
and `build/r32/check-working.py`. These used the checker’s `project`,
`build` and `inspect` on the unverified archive for both examples.
Checked all unpacked inputs against the final diff. Both clean attempts
in each environment passed the final structural checks. The eight
rows in `build/r32/working.csv` include the image, ELF, map, configuration
and dependency hashes and each changed byte offset. Only the time,
ELF digest, segment XOR and image digest differed within each pair.
Sizes in bytes were identical across attempts and shells on each board.

| Board | Text | Read-only data | Data | BSS | Image |
| --- | ---: | ---: | ---: | ---: | ---: |
| esp32-s3-devkitc-1 | 271835 | 69876 | 17894 | 47168 | 359728 |
| esp32-s2-saola-1 | 245090 | 65632 | 13182 | 46808 | 328080 |

These binaries embed `unverified`. The repaired console and UART files
are absent from the committed candidate inputs. `verify_candidate`
correctly rejected the changed export at `54b4dee`. Per the
[candidate rule](../prompts/VERIFICATION.md#candidate-archive-identity)
the original image identities cannot close this review.

## Next action

AgentCore owns synchronization and Git writes. At its committed repair
run `python scripts/check_package.py PACK --offline --candidate SHA`
and `python scripts/check_arduino.py PACK OUT --board s3 --candidate SHA`.
Repeat for `s2` with a fresh OUT. Check the packed clients, replace
the historical CSV and scope with the verified candidate rows and update
the review, index and progress together. At 37 repeat the package,
filters, SDK checks, builds and parity review. Apply D050 to every
changed image. Require independent acceptance before 56–57 for standard
speed. Keep overdrive with 65, 54 and 58. Physical campaigns and
their dependent audit remain open. No hardware access was performed.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {
    "26": "612d98c48da7320d881361e37b03f6e1886b83c3",
    "29": "12335b1f7c5add1c364b06b810e20fffc6626962",
    "30": "217a83233e8b99f36f47c6dc468ade7c81d0ea32"
  },
  "reopened": "2026-12-30",
  "evidence": [
    {
      "reference": "build/r32/before.log, bufferedLoss reproduced queued dispatch in both original shells",
      "result": "FAIL"
    },
    {
      "reference": "build/r32/verified-Release.log, verified-Debug.log, final/uart-model/output.log, idf.log and doxygen.log on the repair diff",
      "result": "PASS"
    },
    {
      "reference": "build/r32/final/archive-identity.json, final-links.log, working.csv and working.log, eight unverified shell links with structural checks",
      "result": "PASS"
    },
    {
      "reference": "Committed repair package, full two-board matrix and updated row identities await the AgentCore commit",
      "result": "NOT RUN"
    },
    {
      "reference": "build/a32/hRelease.log and hDebug.log, 43 native tests each and transcript checks",
      "result": "PASS"
    },
    {
      "reference": "build/a32/c32/archive-identity.json, test-support-identity.json, host.log and build/a32/adapter/identity.json",
      "result": "PASS"
    },
    {
      "reference": "build/a32/w32.log, wrapper.log, versions.log and doxy.log",
      "result": "PASS"
    },
    {
      "reference": "build/a32/idf-matrix.log, 42 IDF compatibility objects",
      "result": "PASS"
    },
    {
      "reference": "docs/reports/arduino-32.csv, 20 verified records from build/a32/m32 and g32",
      "result": "PASS"
    },
    {
      "reference": "scripts/test_check_arduino.py and scripts/test_check_idf.py, 10 and 9 groups, build/r32/confirmed.log for the original links",
      "result": "PASS"
    },
    {
      "reference": "scripts/check_repository.py, scripts/check_promptset.py, scripts/test_check_promptset.py and Git whitespace checks",
      "result": "PASS"
    },
    {
      "reference": "OWE-D052 deferred remote jobs including both Arduino boards and Linux sanitizer",
      "result": "NOT RUN"
    },
    {
      "reference": "Online PlatformIO CLI SPDX validation and network Git resolution excluded by offline scope",
      "result": "NOT RUN"
    },
    {
      "reference": "Physical timing, power, read and copy qualification await separate authority and campaigns",
      "result": "NOT RUN"
    }
  ],
  "scope": {
    "32:arduino-s3-basic/ds2431.a1/standard/read": "f402aaaf1c21c7273942d0abbe965c2b1e695811",
    "32:arduino-s3-basic/ds2431.a1/standard/program": "f402aaaf1c21c7273942d0abbe965c2b1e695811",
    "32:arduino-s3-basic/ds2431.a2plus/standard/read": "f402aaaf1c21c7273942d0abbe965c2b1e695811",
    "32:arduino-s3-basic/ds2431.a2plus/standard/program": "f402aaaf1c21c7273942d0abbe965c2b1e695811",
    "32:arduino-s3-basic/ds2431.unmarked/standard/read": "f402aaaf1c21c7273942d0abbe965c2b1e695811",
    "32:arduino-s3-basic/ds24b33/standard/read": "f402aaaf1c21c7273942d0abbe965c2b1e695811",
    "32:arduino-s3-multi/ds2431.a1/standard/read": "f402aaaf1c21c7273942d0abbe965c2b1e695811",
    "32:arduino-s3-multi/ds2431.a1/standard/program": "f402aaaf1c21c7273942d0abbe965c2b1e695811",
    "32:arduino-s3-multi/ds2431.a2plus/standard/read": "f402aaaf1c21c7273942d0abbe965c2b1e695811",
    "32:arduino-s3-multi/ds2431.a2plus/standard/program": "f402aaaf1c21c7273942d0abbe965c2b1e695811",
    "32:arduino-s3-multi/ds2431.unmarked/standard/read": "f402aaaf1c21c7273942d0abbe965c2b1e695811",
    "32:arduino-s3-multi/ds24b33/standard/read": "f402aaaf1c21c7273942d0abbe965c2b1e695811",
    "32:arduino-s2-basic/ds2431.a1/standard/read": "f402aaaf1c21c7273942d0abbe965c2b1e695811",
    "32:arduino-s2-basic/ds2431.a2plus/standard/read": "f402aaaf1c21c7273942d0abbe965c2b1e695811",
    "32:arduino-s2-basic/ds2431.unmarked/standard/read": "f402aaaf1c21c7273942d0abbe965c2b1e695811",
    "32:arduino-s2-basic/ds24b33/standard/read": "f402aaaf1c21c7273942d0abbe965c2b1e695811",
    "32:arduino-s2-multi/ds2431.a1/standard/read": "f402aaaf1c21c7273942d0abbe965c2b1e695811",
    "32:arduino-s2-multi/ds2431.a2plus/standard/read": "f402aaaf1c21c7273942d0abbe965c2b1e695811",
    "32:arduino-s2-multi/ds2431.unmarked/standard/read": "f402aaaf1c21c7273942d0abbe965c2b1e695811",
    "32:arduino-s2-multi/ds24b33/standard/read": "f402aaaf1c21c7273942d0abbe965c2b1e695811"
  },
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
