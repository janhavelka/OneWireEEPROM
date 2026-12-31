# Prompt 30 — Build one bounded CLI for diagnostics and maintenance

| Field | Value |
| --- | --- |
| Stage | 30 |
| Status | COMPLETE |
| Revision | 2c77ef9917e35a75dc36f2195a11adfbd123790b |
| Outputs | `shared-console` |
| Checks | PASS |

## Evidence

### Integrated checks on 2026-12-31

The lead's strict Windows GNU Release CTest runs at `2c77ef9` passed
50/50 default, 51/51 each with ID 8 or the overdrive test alone and
52/52 together. All four console replays and both SDK checker suites
passed. Ubuntu GCC 13.3 ASan/UBSan at `1489b7e` passed default and
combined runs, 4/4 client cases per sanitizer, replay and the full
94,591 ordinary and 5,574 diagnostic sweep. Doxygen 1.13.2 passed
15 headers and 839 declarations there. Later changes affect component
discovery, checks and records, leaving those native sources, tests
and documented declarations unchanged. CI deferred under D052.

The parser, job, fuzz and replay cases above the original checkpoint
were rerun with the original profiles. The optional build also checks
ID 8. The [packed handshake](prompt_34.md) exercised both independent
fixtures with fresh matching and crossed expectations.

### Earlier retest at b4bd0e9 on 2026-12-31

The stage 37 framing and reconnect repairs now run with `b279844` and
`2f5a577`. In `examples/common`, `Console::feed` and poll honor a complete
stop, pause or exhausted sequence before another automatic step under
reply pressure. UART service defers polling for buffered input.
`Job::start` returns `JobAdmission` with separate primary and `JobRelease`
evidence. The console retains failed rollback and avoids a second unlock.
See `stopBeforeDispatch`, `blockedControls` and `admissionRollback` in
`tests/test_console.cpp`.

### Lead checks

On `b4bd0e9` the lead's strict Windows GCC 15.2 Release host run
passed 49/49 plus `scripts/check_console_replay.py`. At
`2f5a5778ecb57921241e250fa661ee8a83c345ca`, WSL GCC 13.3 Debug
ASan and UBSan passed 49/49 and replay. Doxygen 1.13.2 passed
15 headers, 837 declarations and negative controls. The final delta
changed only Python runner code and tests, its guide and CTest timeout.
The C++ evidence carries across. Only the Windows run includes the
latest runner changes. No hardware evidence. Hosted native, native-debug,
sanitizer, runner, doxygen, package, package-windows, idf and arduino
jobs remain NOT RUN under D052.

The local `scripts/test_distribution.py` verify_console check used the
[extracted pair](prompt_29.md) at b4bd0e9 with GCC 15.2 Release.
Both client tests passed. The matching simulated campaign replayed.
Expecting 2f5a577 at the same version stopped at the version handshake
without bus access. This used one archive pair and two expectations.

### History through the reopening on 2026-12-31

Previous report revision `217a83233e8b99f36f47c6dc468ade7c81d0ea32`. Earlier results
apply only to their recorded revisions.

**Reopened 2026-12-31.** The stage 37 regressions invalidated the frame length, reconnect and
Windows replay evidence. The repairs at `e3cfe15` changed the shared
parser, input retirement and fake host byte handling.
The prior results below describe the earlier revision. See the
[stage 37 dispositions](prompt_37.md#dispositions).

The reviewed tree is checkpoint `217a832` plus the uncommitted repairs
below. The full diff starts at stage 29 commit `5441421` and includes
both `2ca18b4` and `217a832`. AgentCore owns Git writes.
Stage 29 supplies the version and package inputs. Stages 26 and 27
supply the registry and the public read, verify, CRC32 and conditional
write calls. The checkout had no later changes or untracked work at
resume. Review logs are under ignored `build/p30-audit/`. The producer's
earlier logs remain under `build/stage30/`.

| Artifact | Contract and caller |
| --- | --- |
| [Job.h](../../examples/common/Job.h) and [Job.cpp](../../examples/common/Job.cpp) | `Job::start` preflights the whole immutable unit list and sums the synchronous work and cadence against the original deadline. The owner retains one borrowed lease. `stepJob` rechecks the owner and executes one `readOnce`, `verifyOnce` or conditional `writeOnce`. No parser or output is needed. The parser-free regression and stage 35 owner use this path. |
| [Console.cpp](../../examples/common/Console.cpp) and [Protocol.cpp](../../examples/common/Protocol.cpp) | `findCommand` supplies canonical names, aliases, arity, risk and dispatch. `emitResult` emits correlated terminal JSON with selection, acquisition, mutation and cleanup evidence. The shell retains a terminal job until a matching take. The [frozen protocol](../prompts/CLI_CONTRACT.md#protocol-1-grammar) is the stage 33 input. |
| [console_host.cpp](../../tests/console_host.cpp) and [ConsoleFake.h](../../tests/support/ConsoleFake.h) | The host shell uses two simulated masters, three responders, bounded output and synthetic boot/build identities. Startup binds without programming. A finite, exact-ID fixture authorization can be declared before replay. Firmware shells own hardware and actual identity binding in stages 31–32. |
| [test_console.cpp](../../tests/test_console.cpp) and [check_console_replay.py](../../scripts/check_console_replay.py) | Checkout CTest requires `console` and `console_fuzz`. The process replay checks the real executable. Native, native-debug and sanitizer CI all run the registered tests and transcript check. |

The read-only suite covers passive counters, console loss, heap
availability, inventory, two ROMs on one wire, a removed responder and
an independent wire. It checks control queries, bounded stress and
watch, printable searches across units, range CRC32 and whole ordinary
memory CRC32 over corroborated chunks. A short transfer keeps the
checksum unavailable. The parser sweep uses xorshift32 seed 17F0AB23h
and 2,048 inputs of up to 260 bytes plus framing.

The owner supplies an immutable backup, exact per-unit expected bytes
and a finite reservation for each maintenance plan. Positive fixture
cases include typed encodings in both orders, fill, verified updates,
equal skips, mixed operations and a seeded pattern. The negative cases
reject confirmation and every unauthorised alias. The drift cases change
a neighbor between steps and before a separately authorised restore
while retaining the same ROM and generations. Two matching reads still
refuse the edit before skip or staging. The backup and preceding outcome
survive. A lost copy completion stops dispatch, and TX backpressure
cannot interrupt a hold. Wrong-ID result retrieval leaves the caller's
output and the retained result untouched. Machine replies use
chip-relative failure ranges and count only complete sweeps. Mixed
verify/read jobs count verified bytes independently of output storage.
The read/write suite exercises a disjoint tail and rejects a grant that
omits it before the first transaction. The seeded benchmark uses separate
write and verify passes over two units. Process replay exercises the
maintenance demos with the same exact fixture authority, and checks
busy admission, wrong-ID retrieval and refusal after the authority is used.

The shared example sources are included in the developer-selected
consumer archive inventory and stay outside the portable library target
and PlatformIO's automatic source tree.

### Local verification

Used Windows x86-64, MinGW-w64 GCC 15.1.0, CMake and CTest 4.0.1,
console CPython 3.12.10 and PlatformIO Core 6.1.19. Earlier
`build/stage30/resume-final-*.log` and `resume-mode-*.log` describe the
producer checkout. The following results under `build/p30-audit/`
supersede them for the repaired code.

For each of `release`, `debug` and `trap`, set `DIR` to the corresponding
build directory. Use `Release` for the first configuration and `Debug`
for both others. Set `FLAGS` to
`-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -fno-exceptions -fno-rtti`.
Append `-fanalyzer` for `debug`. Append
`-fsanitize=undefined -fsanitize-undefined-trap-on-error -fno-sanitize-recover=all -fno-omit-frame-pointer`
for `trap`.

~~~sh
cmake -S . -B DIR -G "MinGW Makefiles" -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_CXX_STANDARD=17 -DCMAKE_CXX_EXTENSIONS=OFF -DCMAKE_BUILD_TYPE=CONFIG "-DCMAKE_CXX_FLAGS=FLAGS"
cmake --build DIR --config CONFIG --parallel 2
python scripts/run_host_tests.py DIR -C CONFIG
python scripts/check_console_replay.py DIR/console_host.exe
~~~

| Check | Result and evidence |
| --- | --- |
| Native builds | `release.log`, `debug.log`, `trap.log` each passed 40/40 tests and compiled replay. `build/p30-audit/release/rom_crc_example.exe` passed. Analyzer coverage includes the core, fake, console, host and tests. |
| Final owner check | After the last fake unlock and drift regressions and the `Job.h` contract comment, rebuilt `console_tests` and `console_host` in all three trees. Ran `ctest --test-dir DIR -C CONFIG -R '^console' --output-on-failure --no-tests=error` and the same replay. All passed in `final-release.log`, `final-debug.log` and `final-trap.log`. No other executable uses those inputs. |
| Separate instrumentation | `address.log` and `undefined.log` show six objects each compiled with `g++ -std=c++17 FLAGS -g -fsanitize=NAME -fno-sanitize-recover=all -fno-omit-frame-pointer -Iinclude -Iexamples/common -Itests/support -c`. Both links remain BLOCKED locally by missing MinGW `libasan` and `libubsan`. Runtime coverage needs the registered Linux sanitizer job when CI resumes. |
| Offline archives | PlatformIO console Python ran `scripts/check_package.py OUT --offline` outside the checkout with a fresh destination. `final-pack.log` records 42 consumer and eight support members, the isolated Release client from `OUT/client` (1/1 test) and strict syntax checks on the three extracted example sources. `final-isolated.log` records compiled host replay, console tests and `--fuzz` against the extracted example, library and fake with only the four fixture and replay inputs copied separately. This working-copy check leaves source identity unverified. Online manifest validation was NOT RUN. |
| Documentation and metadata | `python scripts/check_doxygen.py` passed in a fresh copy of the 50 inputs with Doxygen 1.13.2, 14 public headers and 786 declarations in `final-api.log`. `python scripts/test_check_promptset.py` passed 282 regressions including required console test registration in `metadata.log`. `checks.log` records the plan, repository and whitespace checks. |

## Review

Full prompt rechecked on 2026-12-31 against the integrated tree.
The two earlier reviews of backpressure, stale loans and rollback
still apply to unchanged Job and Console sources. The compiled runner
checks at 34 close the identity gap. Stage 33 owns capture validation.

### Prior review at b4bd0e9

The requirements reviewer accepted `b4bd0e9`. The implementation reviewer
retested the rollback finding at `2f5a577`. Failed admission caused no
staging or copy, one unlock and isolation on retained ownership. The
full queue permitted the positive control and stopped the seven
interrupted cases without a copy.

### Earlier findings through 2026-12-31

Compared the accepted console contract with AT21CS11 `BringupCli.h` at
`7c940041`, MB85RC `CliStyle.h` at `af1aba71` and 24Cxx
`Eeprom24CxxCli.cpp` and `ConsoleOutput.h` at `104dd7e3`. Reused
single-owner polling, one help catalogue and bounded output staging.
Maintenance uses the OneWireEEPROM whole-unit comparison and copy
contract. The native test authorisation is limited to the exact fake
plan. The analyzer exposed diagnostics in the fake's callable wrappers
and test string formatting. Named callbacks and bounded fixture buffers
passed the same warnings-as-errors build. During resume, a short-read
regression showed that the next selftest must explicitly reinitialize the
driver after the injected protocol fault. The test now verifies that
transition.

### Independent checkpoint review

Reread stage 30, the console contract, the stage 26 and 27 handoffs and
the [peer command matrix](../peer-api.md#console-and-example-matrix).
Checked the peer files at the revisions above read-only. Traced
`Job::start` through `planMemory`, `Driver::checkAccess` and
`checkStorage` to the single-unit calls in `src/Memory.cpp` and the
original callers in `tests/core_client.cpp` and `tests/test_cross_profile.cpp`.
The portable implementation is unchanged. This is a software producer
review. The subsequent audit stages retain their independent scopes.

- `before-tests.log` records failing regressions on the checkpoint.
  Switching a paused fake to an unsupported speed still allowed an edit.
  `Console::advance` now rechecks the listed route, target, operating
  window and generations for both manual and automatic polling.
  `stepJob` also rechecks the remaining budget after the owner callback.
  `pausedAuthority` covers the mode change and sequence exhaustion.
  `parserFree` rejects a read output overlapping a later comparison
  before lease acquisition. Admission checks every step's immutable
  inputs against mutable storage and control history against the chip.
- `before.txt` records a missing terminal record for a slow watch,
  false success from an empty `last`, missing selftest health and elapsed
  transfer totals changing during passive polling. The simulator advances
  to the next eligible step and drains the whole record. Late starts
  preserve minimum spacing. `last` identifies the original sequence
  or reports unavailable. An old session's undelivered data is discarded.
  The fake accumulates callback time and counts the final authorization
  slot as a completed TX byte. `diagnostics`, `pacing`, `limitsAndRecovery`
  and process replay cover these paths, transfer saturation, target
  recovery, the active byte cap and JSON round trips of all byte values.
- Added passive `diag` and owner plan `preview`, decoded configured ROM
  fields and timing. `approvedDemos` checks that previews consume no
  authority or traffic. `deniedPlan` tests insufficient reservations and
  an inconsistent repeat expectation. `acquisitionFailures` checks an
  unconfirmed raw prefix and conflicting neighbors. A complete image
  with failed release yields no CRC in `pressureAndShortRead`.
  The additional `unlock-before.log` regression reproduced a replacement
  during the owner's final unlock. `ConsoleFake::release` now validates
  identity, authority and master state at that boundary. The terminal
  record retains the old connection, reports stale binding and omits the CRC.
  `interruptedFill` retains 63 verified bytes, eight skipped bytes,
  seven confirmed copies and an uncertain final unit at offset 64.
  It reports the original timeout separately from the owner's failed
  unlock. Four injected-fault callbacks triggered GCC analyzer warnings
  in lambda conversion. Named functions passed without suppressions.

## Next action

Keep the shared job and framing regressions in both SDK shell replays.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {
    "27": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"
  },
  "reopened": null,
  "evidence": [
    {"reference": "2026-12-31 integrated review at 2c77ef9, console replay and compiled fixture swaps", "result": "PASS"},
    {"reference": "b4bd0e9 verify_console matching replay and rejection of 2f5a577 at the handshake", "result": "PASS"},
    {"reference": "b4bd0e9 host checks, console, console_fuzz and check_console_replay.py", "result": "PASS"},
    {"reference": "2026-12-31 open at b4bd0e9. Independent same-version fixture pair", "result": "BLOCKED"},
    {"reference": "2026-12-31 reopening under stage 37, repeat the checks in Next action", "result": "NOT RUN"},
    {"reference": "build/p30-audit/release.log, debug.log and trap.log, 40 host tests and process replay per build", "result": "PASS"},
    {"reference": "build/p30-audit/final-release.log, final-debug.log and final-trap.log, console and fuzz tests and compiled replay after final owner checks", "result": "PASS"},
    {"reference": "build/p30-audit/final-pack.log and final-isolated.log, offline archives, isolated client and extracted console with fake support", "result": "PASS"},
    {"reference": "build/p30-audit/final-api.log, metadata.log and checks.log, documentation, plan, repository and whitespace", "result": "PASS"},
    {"reference": "build/p30-audit/address.log and undefined.log, separate instrumentation compilation", "result": "PASS"},
    {"reference": "build/p30-audit/address.log and undefined.log, missing MinGW libasan and libubsan runtimes", "result": "BLOCKED"},
    {"reference": "Online PlatformIO manifest validation, offline execution only", "result": "NOT RUN"},
    {"reference": "Remote native, native-debug, sanitizer, package and package-windows under OWE-D052", "result": "NOT RUN"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
