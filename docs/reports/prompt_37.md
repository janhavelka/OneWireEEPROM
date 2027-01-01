# Prompt 37 — Review Arduino adapter parity and resource lifetimes

| Field | Value |
| --- | --- |
| Stage | 37 |
| Status | COMPLETE |
| Revision | 2c77ef9917e35a75dc36f2195a11adfbd123790b |
| Outputs | `audit-arduino` |
| Checks | PASS |

## Evidence

### Independent review accepted on 2027-01-01

**Partial product verdict.** Accept all 16 standard-speed read rows from
[32](prompt_32.md) on host and image evidence. Reject the four S3
programming rows without [D023](../decisions.md#p1-engineering-decisions)
power measurements. No row permits a bench session.

**A, source and requirements.** Session A accepted the source and its
repairs at `b4bd0e9`. No backend file changed since. To carry this to
the images, compiled both revisions with the recorded 6.1.1 S3 and P4
commands. `Transport`, `Search`, `Crc`, `RomId`, `Types`, `Master` and
`Gpio` objects are identical in loaded code and data. `Bus`, `Driver`,
`Memory` and `Profile` changed for static profile selection, which a
separate reviewer accepted in [42](prompt_42.md) at `fde20b8`.
`Version` holds the revision text.

**B, implementation and consumer.** A fresh session ran the packed `basic`
and `multi` sketches through `beginShell` and `pollShell` with simulated
chips and serial lines, at `fde20b8` and `2c77ef9`.

- `basic` covered a row and `multi` a row, a shared line and an independent
  page, each as soak and observe with 31 replies. Results match the native
  engine apart from identity, ports, heap pool and timing. Neither sent
  a copy command.
- Expecting the other revision at the same version stopped both sketches
  before any pulse, grant or heap call. Serial faults, one second without
  TX room, missing telemetry, a lost grant, a changed connection and a
  failed shutdown gave no false success. All nine maintenance commands
  were refused.
- Arduino 3.3.11 `loop` also calls `yieldIfNecessary` on S2. After 2 s it
  requests up to five more ticks between turns. This delay is outside the
  wire window and adds to the service budget.
- The structural controls refused a second archive member, a wrong
  adapter, a missing `Master`, outside headers and sources, changed pins
  and a cycle window outside IRAM on both boards.

B had no finding in the Arduino adapter or its checks. Its shared findings in
the ESP-IDF check and the runner are in [36](prompt_36.md#independent-review-accepted-on-2027-01-01).

**Images.** A second series from a clean clone and a new archive repeated all
20 links at `2c77ef9`. The [comparison](images-36.csv) assigns every
differing byte to the ELF digest, the checksum, the image digest or the
`__TIME__` text in the core's `chip-debug-report.cpp`. Loaded sections,
segments and symbols are equal. `.debug_str` grew by one byte because
the work folder name is one character longer. Alignment turns this into
eight bytes in the two S3 `basic` ELF files. B recomputed all digests and
repeated the comparison independently.

Later commits change the example console and export two existing driver
checks. Build and compare a new series on the final candidate before
any firmware claim.

### Integrated checks on 2026-12-31

The [Arduino builds](prompt_32.md) cover both shells on both boards.
[Host checks](prompt_30.md) include adapter faults, loss, mapping,
shutdown and structural negatives. The [native swap](prompt_34.md)
does not exercise the two Arduino shells. All 16 reads await review
and all four program rows lack D023 proof. Pre-`fde20b8` native IDF
results below are historical only, as explained in [31](prompt_31.md).

### Earlier retest at b4bd0e9 on 2026-12-31

[Stage 32](prompt_32.md) changed the driven-low and sample checks,
buffered input and lease rollback. `arduino_basic` and `arduino_multi` passed
with `master_conformance`. At `2f5a577` `scripts/test_check_arduino.py` passed
11/11. The 20 entries then retained their old image revisions.
No current read is accepted. All four programming rows still lack
D023 power evidence.

The [lead checks](prompt_30.md#lead-checks) cover Windows Release
49/49 at `b4bd0e9` and sanitizer 49/49 at `2f5a577` on unchanged C++.
The sanitizer run predates the Python runner fixes. CI deferred under
D052. Host evidence only.

### History through the reopening on 2026-12-31

Previous report revision `4b87adcfdf43233e55fdb9d6855ad8477e684726`. Earlier results
apply only to their recorded revisions.

On 2026-12-31 two independent reviews examined
`a8e28f46d5c12f6a69e3a0dfdfc0437b1ded706d`. Both reviewers retested
the first repair at `e3cfe15d4977998650920fa8cb75c9f153ba555f`.
The second repair on `db31d35` was committed as `4b87adc`.
The third repair is the uncommitted diff against that revision.
Full candidate verification remains open.
The [Arduino producer](prompt_32.md)
supplied 20 standard-speed rows at `72a2151`. The [runner](prompt_33.md)
supplied the protocol and replay implementation at `5100174`. Reviewed
the shared [console](prompt_30.md) and subsequent selection and
accounting changes through the base. No alternative input applies.

Resolve each setup against [the producer ledger](arduino-32.csv),
archive attempt 1, with attempt 2 as its comparison. Each row below
covers DS2431 A1, A2+, unmarked and original DS24B33 reads. Programming
applies only to the two DS2431 revisions with S3 producer rows.

| Setup | Historical image prefix | Four reads | A1 and A2+ programming |
| --- | --- | --- | --- |
| arduino-s3-basic | `66bc8ea5` | Pending | Withheld |
| arduino-s3-multi | `d84ee3a6` | Pending | Withheld |
| arduino-s2-basic | `a09c84fe` | Pending | No rows |
| arduino-s2-multi | `6d355e89` | Pending | No rows |

Neither a read candidate nor a host simulation authorizes programming.
The shells start passively and deny maintenance. The four programming
rows lack [D023](../decisions.md#p1-engineering-decisions) evidence for
the board PFET, timed final slot and autonomous cutoff during a stall.
No switched DS24B33, unmarked DS2431, S2 or overdrive programming claim.

### First repair host verification

Used a disposable `git archive` of `a8e28f4` under `build/fix37`,
overlaying only the repair files. Python 3.13.12, CMake 4.2.1, Ninja
and MinGW GCC 15.2.0. No stage 35 changes entered the tests.

- `python scripts/test_check_arduino.py -v` passed 10/10 and
  `python scripts/test_check_idf.py -v` passed 9/9. Called
  `configuration` on both locally installed bundled headers. The
  original headers passed and all four source or interrupt substitutions
  failed with `ARDUINO_CONFIG`. Compared header, dependency lock and INI
  SHA-256 values with all 20 CSV records. Synthetic `providers` inputs
  passed for both boards in core, opt-in, basic and multi modes. All
  48 extra optimization controls failed as expected, six per mode
  and board. These checks do not establish target links.
- Configured `M` as Release and Debug with
  `cmake -G Ninja -S . -B build/$M -DCMAKE_CXX_COMPILER=g++ -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=$M "-DCMAKE_CXX_FLAGS=$F"`.
  Used `F=-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -fno-exceptions -fno-rtti`
  and added `-fanalyzer` for Debug. Ran
  `cmake --build build/$M --parallel 3`,
  `python scripts/run_host_tests.py build/$M -C $M`,
  `python scripts/check_console_replay.py build/$M/console_host.exe`
  and `build/$M/rom_crc_example.exe`. Both modes passed 45/45,
  including master conformance, both Arduino shells, IDF transport,
  29 campaign cases and two runner parser cases. Both process replays
  and ROM examples passed. The first Debug run used the earlier grant
  parser compiled during the header update and failed the same trace
  check as Release. Rebuilt with
  `cmake --build build/Debug --parallel 3 --target console_host`.
  Repeated `python scripts/test_hil.py build/Debug/console_host.exe`
  with and without `--fuzz` before the complete Debug rerun with
  `CTEST_PARALLEL_LEVEL=3`.
- `python scripts/generate_version.py check`, `python scripts/check_promptset.py`
  and `python scripts/check_repository.py` passed before report registration.
  `python scripts/test_check_promptset.py` passed 282 metadata checks
  and its host and inventory controls. The archive skipped the Git
  fixture. Separately checked the proposed report cells, prerequisites,
  producer rows and Git ancestry with `check_report`,
  `check_report_inputs` and `check_scopes` against the local history.

### Second repair verification

Used a fresh archive of `db31d35` with the changes to
`scripts/check_arduino.py`, `scripts/check_idf.py`, their two test
files and `scripts/test_hil.py`. With only the new regressions,
`python scripts/test_check_arduino.py` and `python scripts/test_check_idf.py`
reported 17 and seven missing refusals respectively on Windows.
Three more relative checkout cases failed in
`python scripts/test_check_idf.py Artifacts.test_provider` before
resolving includes against the compilation directory. Rejecting all
response files initially broke the generated IDF flags in
`python scripts/test_check_idf.py Artifacts.test_toolchain_response`.
After repair both suites passed with `-v` (10/10 each). The Arduino
CLI advertised `--jobs` with `--help` and rejected zero with exit 2.
Intercepting `subprocess.run` confirmed `-j 6` on all three PlatformIO
run commands without starting a build.
Compared four Windows argument lists with the optimization macros
from `g++ -x c++ -E -dM -`. All matched, including the directory
ending in a backslash. Three simulated POSIX tokenization cases passed.

Repeated the strict Release configuration above with
`cmake --build build/Release --parallel 5`,
`python scripts/run_host_tests.py build/Release -C Release` and
`python scripts/check_console_replay.py build/Release/console_host.exe`.
All 48 host tests and the replay passed, including 30 campaign and
two runner parser cases. No firmware or runner source changed in
this second repair.

Read the retained `e3cfe15` packed compiler databases in place.
Called `configuration` on both bundled SDK headers, `selection` on
the recorded environments and `providers` with each of the two log
and map pairs. Core (70 commands), opt-in (72), basic (76) and
multi (76) passed on both boards. All 88 in-memory mutations were
refused, covering optimization, response files, macro overrides
and checkout paths. Separately ran `idf_arguments` and `include_paths`
over 1,942 commands from four retained IDF databases. All three
toolchain flag files expanded in each. These historical inputs
check parser compatibility only.

The initial promptset check reported `REPORT_UNEXPECTED` before
registration. After updating the ledger, `python scripts/check_promptset.py`
and its `--next` variant passed for 67 stages with 30 next.
`python scripts/check_repository.py` and
`python scripts/generate_version.py check` passed. Compared the
reopened inputs, scope and history with `db31d35`. The two open
adapter reviews retain all producer keys and accept no rows.
`python scripts/test_check_promptset.py` passed 282 metadata checks,
the CTest controls, inventory and offline references. The disposable
archive skipped the Git object fixture. The ledger checks above ran
in the shared checkout with Git history.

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
20 rows from [32](prompt_32.md) at `2c77ef9`. No previous acceptance
transfers to these images.

### Prior review at b4bd0e9

The requirements reviewer accepted the source at `b4bd0e9`. The
implementation reviewer confirmed adjacent-pin rejection and single
unlock at `2f5a577` but withheld the audit for impossible step timing.
The [runner retests](prompt_33.md#runner-confirmation) passed locally.
The outstanding runner confirmation followed at `a1fab13`.

### Earlier findings through 2026-12-31

Reread the [full assignment](../prompts/37_audit-arduino.md) after
repair. The following scopes and findings refer to the independent
reviews of `a8e28f4`. The follow-up findings cover `e3cfe15`.

**A, source and requirements.** Reviewed Arduino-ESP32 3.3.11,
builder `ee57070`, Arduino `0d7a8614b`, bundled IDF 5.5.5
`b774170ff46`, GPIO timing, interrupt allocation, power and ownership.
Both boards use 240 MHz, 1 kHz ticks and PM off. The review found
S3 IRAM SYSTIMER level 1 and S2 CCOMPARE0. The GPIO window masks
through level 3 and uses direct registers, with no wire ISR or RMT
refill. The derived 519–521 µs reset low and 1032 µs reset callback
fit the reviewed 1500 µs ceiling under the [board constraints](../arduino.md).
Exclude clock changes, sleep, cache operations on all cores and excessive
higher-priority interrupts. Loaded timing remains unmeasured.

**B, implementation and consumers.** Exercised both shell models,
the native engine, runner, package selection, aliases, teardown and
negative cases. The base models covered 43 commands and 38 aliases,
shared and separate lines, wrong ROM, line faults, timeout, stale
connections, heap units, missing telemetry and same-version identity
swaps. Neither reviewer found another lease, recovery or power
admission defect.

**Independent retests A and B.** Both reviewers confirmed the
framing, final loss accounting, reconnect, Windows stdin and line-zero
lifetime repairs on `e3cfe15`. The follow-up findings concern build
evidence. Both scopes subsequently retested the second repair on `4b87adc`.

### Dispositions

- **A1 fixed.** Wrong tick source or interrupt selection passed on each
  board. In `scripts/check_arduino.py`, `inspect_board` calls
  `configuration`, which now checks the pinned support, source and
  timer options and rejects conflicting choices. Added both boards
  to `test_configuration` in `scripts/test_check_arduino.py`.
- **A2 historical failure.** A bad selection at `72a2151` echoed the
  previous ROM and route. The reviewed `Console::dispatch` already
  clears unresolved identifiers and retains the prior selection.
  The `diagnostics` regression passed. No [D050](../prompts/VERIFICATION.md#ci-ownership)
  carry-forward. All four shell images need fresh evidence.
- **A3 addressed.** `main` passes the positive `--jobs` option to
  `build` for both links and compilation database generation. Use
  `--jobs 6` here. The default remains eight.
- **B1 fixed.** A 192-byte authorized fake write followed by CRLF
  reached staging and copy. Both Arduino sketches dispatched an
  oversized scan. In `examples/common/Protocol.cpp`, `LineParser::push`
  now checks capacity before accepting CR. `Console::feed` still drains
  through LF. `frameLimit` in `tests/test_console.cpp` and `replay` in
  `tests/test_arduino.cpp` exercise 192 and 193 bytes before LF with
  both terminators. Rejected writes have zero traffic, stages and
  copies. No caller needs the extra byte. `Runner.exchange` emits LF
  and caps the complete frame at 193 bytes. Both firmware paths feed
  the parser through the common UART service.
- **B2 fixed.** The compiled fake returned complete despite a damaged
  LF at the last heap request in observe and soak (31) and maintenance
  (38). In `scripts/hil_campaign.py`, `Runner.run` now calls
  `check_heap` before the final `snapshot`. Other `diagnostics`
  pairs retain their order. Byte, queue, health, epoch, elapsed time,
  transfer and loss checks remain in force. No added requests or
  changes to frozen steps, reservations or sample budgets.
  `CampaignFake::configure` in `tests/support/CampaignFake.h` injects
  the loss. `test_loss_at_final_heap` in `scripts/test_hil.py` requires
  inconclusive results including replay, with prior samples and debits
  intact. Loss at soak request 22 still stopped at 26. The new
  final heap at 30 was covered by diagnostic 31 in observe and soak.
  The two-step maintenance fixture matched the dry-run steps with
  scratch at 16, restore at 27 and two debits retained. Loss at
  heap 37 stopped at 38. Clean route, conditional restore and
  paused-plan controls passed. The [runner guide](../bench-runner.md)
  records the new order.
  The runner digest prevents reuse of earlier transcripts.
- **B3 fixed.** `providers` missed bare `-O` around `-Os`. IDF already
  rejected a trailing bare option but accepted a quoted one. Both
  checkers initially used `optimization_levels` in `scripts/check_idf.py`.
  Arduino requires exactly one `-Os`. IDF requires effective `-O2`.
  `test_providers` and `test_provider` in the respective checker
  suites reproduced the gaps and passed after the repair.
- **B4 fixed.** The first new handshake disappeared after an owner
  flushed a partially consumed damaged FIFO. `Console::disconnect`
  in `examples/common/Console.cpp` clears the remaining discard count
  alongside the parser. The owner flush obligation is explicit in
  `Console.h`. `bufferedLoss` and `shell` in `tests/test_arduino.cpp`
  and `tests/test_idf.cpp` check fresh sessions and retained counters.
  A stale reconnect cannot clear the discard.
- **B5 fixed.** Windows text conversion turned a doubled CR before LF
  into a valid write. `tests/console_host.cpp` sets binary stdin for
  machine mode and `scripts/check_console_replay.py` sends exact bytes.
  The first full Release rerun failed `test_grant_cannot_replace_borrowed_images`
  with four traces instead of five. Preserving CR exposed a CRLF setup
  line in the private fake channel. Its parser now removes one optional
  CR before LF. The original trace and grant assertions pass unchanged.
- **B6 documented.** Line zero owns the session clock and optional
  telemetry across line shutdown. Preserving that lifetime keeps one
  timebase for both lines. The [Arduino guide](../arduino.md) requires
  the context and callback resources through final console service,
  including after the last unbind. `topology` exercises the retained
  callbacks without a wire operation. The single-line IDF shell keeps
  its existing system clock fallback and stops board telemetry.
- **A1n/B7 fixed locally.** On Windows, POSIX escaping hid the last
  option in `-Iinclude\ -O0`. The shared `compiler_arguments` in
  `scripts/check_idf.py` replaces `optimization_levels`. It uses
  `CommandLineToArgvW` on Windows before normalizing separators and
  `shlex.split` on POSIX. Arduino rejects response files. IDF
  `providers` calls `idf_arguments` to expand the generated
  `toolchain/{asmflags,cflags,cxxflags}` in place. Missing files,
  nested references and other response files fail, including quoted
  ones. The existing bare, quoted, duplicate and tab-separated
  optimization controls remain.
- **B8 fixed locally.** The same argument list now drives flag,
  define, undefine and include checks in each provider. Quoted core
  and clock changes and checkout includes had bypassed Arduino checks.
  IDF now checks undefines and conflicting client options and aliases.
  The second repair used `include_paths`. C2 supersedes that parser.
  Both providers resolve them from the command directory.
  `test_providers` and `test_provider` exercise these refusals.
- **B9 fixed locally.** Arduino `configuration` previously ignored
  `#undef`. It now refuses undefines and duplicate definitions of
  generated CONFIG keys. `test_configuration` covers both headers
  including whitespace variants.
- **A5 covered.** `test_individual_final_loss_counters` changes the
  last diagnostic one field at a time for observation and soak. The
  six byte and loss counters each fail accounting independently.
  A rejected line makes the result inconclusive. The compiled final
  heap and maintenance replay controls remain in place.

### Third repair

On 2026-12-31 both reviewers confirmed the earlier repairs on
`4b87adc`. They judged 30, 33 and 34 acceptable once their named
lead checks pass. Their inputs are unchanged. They withheld 31,
32, 36 and 37 pending the fixes below. The lead reported 48/48
CTest in a clean clone, successful packaging (79 consumer and 12
support members), 282 promptset checks. The ESP-IDF 6.1.1
S3 result is withdrawn because it masked the discovery defect. These results precede this diff.

All 16 Arduino reads and 48 IDF reads remain conditional. The
eight 6.0.1 P4 reads were withheld because that installation lacked
the RISC-V compiler. Keep those rows withheld through retest.
Withhold eight IDF and four Arduino programming rows for missing
D023 evidence. No change to either accepted list.

- **D1 fixed locally.** In `backends/esp32/common/Gpio.inc`,
  `openPins` now preserves the CPU clock failure with a reserved
  `Platform::cleanupRequired` detail when rollback fails. In
  `Master.inc`, `Master::begin` keeps the borrowed board and release
  callback without publishing a transport. Another begin returns
  Busy. Each `end` attempts one release until success. Earlier
  validation and failed acquisition hold no new resources. Active
  shutdown refusals retain ownership. The header and both adapter
  guides specify the lifetime. The register fake counts attempts.
  `failedOpen` in `tests/test_idf.cpp` reproduced the leak through
  `Owner::start` with an 80 MHz clock. All three suites failed before
  repair. They now cover one failed rollback, three additional failed
  releases, clean reuse, no stacked acquisition and zero GPIO writes.
  IDF exercises the PM implementation. Both PM-off Arduino shells
  check the real clock refusal and a simulated retained lock.
- **C1 and C2 fixed locally.** Both `providers` use `reviewed_flags` in
  `scripts/check_idf.py` for the option forms observed in the pinned
  compilation databases. Unknown forms, forwarded options and long
  aliases fail. Generated IDF toolchain files expand before validation.
  The explicit optimization checks remain. `verify_macros` compares
  GCC macro dumps for owned sources with the job settings and checks
  the include trace. The Arduino checker also checks resolved compiler
  dependencies. Three workers run preprocess-only commands with a
  60-second timeout each. Only sources without SDK configuration need
  a supplemental header probe. Long Windows argument lists use a
  private temporary file of validated arguments.
- **C3 and C4 fixed locally.** Arduino `configuration` handles spliced
  lines and block comments before directive checks. IDF
  `configuration` rejects simultaneous active tick sources or timer
  choices while allowing disabled alternatives.
- `scripts/test_check_arduino.py` and `scripts/test_check_idf.py`
  reproduced 10 and 20 missing refusals respectively. The controls
  cover option operands, long and forwarded flags, permitted response
  files, commented undefines and contradictory timers. Both
  `test_effective_macros` cases exercise host GCC and verify no
  dependency or object output.

### Third repair verification

Ran the strict Release and Debug configurations in this checkout
using the first repair flags above, including `-fanalyzer` for Debug.
Used `build/d37Release` and `build/d37Debug` as separate build trees.
`cmake --build build/d37Release --parallel 3` and
`python scripts/run_host_tests.py build/d37Release -C Release`
passed all 48 tests. On both trees repeated
`cmake --build build/d37$M --parallel 3 --target idf_transport arduino_basic arduino_multi`
and `ctest --test-dir build/d37$M -R "^(idf_transport|arduino_basic|arduino_multi)$" --output-on-failure --no-tests=error`.
Both passed 3/3 after the release-count assertions.
`python scripts/test_check_idf.py -v` passed 12/12 and
`python scripts/test_check_arduino.py -v` passed 11/11. The GCC
driver controls verified the effects of the reported aliases and
operands and the checkout include trace caught a direct header
reference without an explicit include path. Extending that test to
a checkout fixture initially passed unexpectedly. Both direct library
and fixture headers now fail the include trace check.

Read the retained compilation databases without changing them.
The 6.0.1 S3 and 6.1.1 S3, S2, P4 and S31 default builds at
`4b87adc` supplied 2,527 commands. The eight `e3cfe15` Arduino
environments supplied 588. Replaced only the retired Arduino cache
prefix in memory with the managed 6.1.19 cache for compiler, SDK and
map paths. The original source and working directories were retained.
Configuration, providers and effective preprocessing passed, as did
Arduino dependency checks for both attempts. The original Windows
command exceeded the process length limit. A temporary GCC response
file solved that limit. The IDF affinity macro uses `0x0` for JSON
zero. These compatibility checks do not link the repaired candidate.

Later on 2026-12-31 a 6.0.1 P4 default database and its previously
missing RISC-V driver became available. Its `rv32imafc` setting was
rejected by the initial option set derived from the other targets.
`test_toolchain_response` reproduced the failure. Added the exact
observed ISA alongside the 6.1.1 P4 form. The configuration, 531
commands, 133 include paths and 16 owned preprocessing jobs passed.
Once the link map arrived, the full provider check also passed on
that retained build. This lifts the toolchain blocker for 36. It does not restore P4 rows.

The native replay also passed with
`python scripts/check_console_replay.py build/d37Release/console_host.exe`.
The single local `python scripts/test_check_promptset.py` run printed
282 passing metadata checks and passed the host and inventory controls,
then exited 1 during temporary directory cleanup with WinError 5.
Removed the leftover fixture separately. The lead should repeat that
command on the final candidate outside the sandbox.

The checkout advanced from `4b87adc` to `784fd99` during verification.
Only CI guidance changed in that commit. The repair files did not
overlap. The repository, version, promptset, next-stage and whitespace
checks passed on the updated checkout. The next stage remains 30.
Foundation checks remain disabled until stage 67 under D052.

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
    "32": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "33": "2c77ef9917e35a75dc36f2195a11adfbd123790b"
  },
  "reopened": null,
  "evidence": [
    {"reference": "2027-01-01 reviewer B, packed basic and multi soaks, revision swaps, faults and lifetime controls at fde20b8 and 2c77ef9, simulated", "result": "PASS"},
    {"reference": "images-36.csv, 20 Arduino pairs at 2c77ef9, no unexplained byte", "result": "PASS"},
    {"reference": "Source review at b4bd0e9 carried by identical transport and backend objects, selection changes reviewed in 42", "result": "PASS"},
    {"reference": "2026-12-31 integrated review at 2c77ef9, Arduino matrix and controlled host adapter suite", "result": "PASS"},
    {"reference": "b4bd0e9 host checks, arduino_basic and arduino_multi, master_conformance and runner regressions", "result": "PASS"},
    {"reference": "Both reviews of 4b87adc and pre-repair regressions D1 and C1-C4", "result": "FAIL"},
    {"reference": "Lead on 4b87adc, clean CTest 48/48, package 79 and 12, promptset 282", "result": "PASS"},
    {"reference": "Third repair on 4b87adc, 48 host tests, three focused targets in both modes, 23 checker tests and retained compiler probes", "result": "PASS"},
    {"reference": "Local test_check_promptset.py after third repair, 282 checks passed then fixture cleanup exited 1 with WinError 5", "result": "FAIL"},
    {"reference": "Independent scopes A and B on a8e28f4 and pre-repair regressions for tick selection, optimization, framing, reconnect and final loss", "result": "FAIL"},
    {"reference": "Local SDK header controls and scripts/test_check_arduino.py and scripts/test_check_idf.py on the repair", "result": "PASS"},
    {"reference": "Windows grant fixture trace count 4 instead of 5 with binary stdin before CRLF setup handling", "result": "FAIL"},
    {"reference": "Strict Release and Debug host suites 45/45 each, fake replay and ROM example on the repair", "result": "PASS"},
    {"reference": "Both independent retests of B1, B2 and B4 through B6 on e3cfe15", "result": "PASS"},
    {"reference": "A1n/B7, B8 and B9 compiler and configuration controls before the second repair", "result": "FAIL"},
    {"reference": "db31d35 plus checker and regression changes, Arduino and IDF controls, Release 48/48, replay and individual final counters", "result": "PASS"},
    {"reference": "At the db31d35 checkpoint, exact packages, SDK links, object and image comparison, Linux sanitizers and independent retests of the second repair", "result": "NOT RUN"},
    {"reference": "D052 deferred remote CI and separate physical qualification", "result": "NOT RUN"}
  ],
  "scope": {
    "32:arduino-s3-basic/ds2431.a1/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s3-basic/ds2431.a1/standard/program": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s3-basic/ds2431.a2plus/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s3-basic/ds2431.a2plus/standard/program": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s3-basic/ds2431.unmarked/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s3-basic/ds24b33/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s3-multi/ds2431.a1/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s3-multi/ds2431.a1/standard/program": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s3-multi/ds2431.a2plus/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s3-multi/ds2431.a2plus/standard/program": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s3-multi/ds2431.unmarked/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s3-multi/ds24b33/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s2-basic/ds2431.a1/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s2-basic/ds2431.a2plus/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s2-basic/ds2431.unmarked/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s2-basic/ds24b33/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s2-multi/ds2431.a1/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s2-multi/ds2431.a2plus/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s2-multi/ds2431.unmarked/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s2-multi/ds24b33/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b"
  },
  "accepted": [
    "32:arduino-s3-basic/ds2431.a1/standard/read",
    "32:arduino-s3-basic/ds2431.a2plus/standard/read",
    "32:arduino-s3-basic/ds2431.unmarked/standard/read",
    "32:arduino-s3-basic/ds24b33/standard/read",
    "32:arduino-s3-multi/ds2431.a1/standard/read",
    "32:arduino-s3-multi/ds2431.a2plus/standard/read",
    "32:arduino-s3-multi/ds2431.unmarked/standard/read",
    "32:arduino-s3-multi/ds24b33/standard/read",
    "32:arduino-s2-basic/ds2431.a1/standard/read",
    "32:arduino-s2-basic/ds2431.a2plus/standard/read",
    "32:arduino-s2-basic/ds2431.unmarked/standard/read",
    "32:arduino-s2-basic/ds24b33/standard/read",
    "32:arduino-s2-multi/ds2431.a1/standard/read",
    "32:arduino-s2-multi/ds2431.a2plus/standard/read",
    "32:arduino-s2-multi/ds2431.unmarked/standard/read",
    "32:arduino-s2-multi/ds24b33/standard/read"
  ],
  "archive": null,
  "ci": {},
  "verdict": "partial"
}
~~~
