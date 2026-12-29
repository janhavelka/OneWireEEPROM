# Prompt 30 — Build one bounded CLI for diagnostics and maintenance

| Field | Value |
| --- | --- |
| Stage | 30 |
| Status | COMPLETE |
| Revision | 5441421f2230e6eee497c376cadcaddf799a5ea6 |
| Outputs | `shared-console` |
| Checks | PASS |

## Evidence

The base is the reviewed stage 29 checkout. The stage 29 revision,
version, static registry and archive checks supply the present inputs.
No stage 30 implementation was present in that checkout. The verified
candidate here is the stage 30 working diff. Local logs are under
ignored `build/stage30/`.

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
output and the retained result untouched.

The shared example sources are included in the developer-selected
consumer archive inventory and stay outside the portable library target
and PlatformIO's automatic source tree.

### Local checks

Windows x86-64, MinGW-w64 GCC 15.1.0, CMake and CTest 4.0.1, and
console CPython 3.12.10. Both native builds use strict ISO C++17 with
conversion and sign-conversion warnings as errors, without exceptions
or RTTI. Debug adds GCC `-fanalyzer`.

| Check | Result and retained evidence in `build/stage30/` |
| --- | --- |
| Checkout Release and analyzer Debug | PASS, 40 registered tests each, including the console and parser sweep. See `release-final-scope.log` and `debug-final-scope.log`. Focused final console, fuzz and replay results are in `release-last.log` and `debug-last.log`. The offline ROM example passed in `release-checked.log`. |
| UBSan trap Debug | PASS for both console tests and process replay, with `-fsanitize=undefined -fsanitize-undefined-trap-on-error -fno-sanitize-recover=all`. See `trap-last.log`. |
| Runtime sanitizers | Separate ASan and UBSan instrumentation compiled the job, console, host and test objects. See `asan-objects-last.log` and `ubsan-objects-last.log`. Runtime links were BLOCKED by missing `libasan` and `libubsan` on this MinGW installation. See `asan-final.log` and `ubsan-final.log`. |
| Offline package and checkout | PASS, 42 consumer members, eight test-support members and the isolated packed client in `ship.log`. The PlatformIO online manifest validation remains unverified. Promptset, 282 metadata and resume checks, repository and whitespace checks passed in `metadata-checked.log` and `checks.log`. |
| API docs | Retained the [reviewed stage 29 result](prompt_29.md) for 14 public headers and 786 declarations. Compared the public inputs and Doxygen checker against `12335b1`. The new example headers lie outside Doxygen's public input scope. |

## Review

Compared the accepted console contract with AT21CS11 `BringupCli.h` at
`7c940041`, MB85RC `CliStyle.h` at `af1aba71` and 24Cxx
`Eeprom24CxxCli.cpp` and `ConsoleOutput.h` at `104dd7e3`. Reused
single-owner polling, one help catalogue and bounded output staging.
Maintenance uses the OneWireEEPROM whole-unit comparison and copy
contract. The native test authorisation is limited to the exact fake
plan. The analyzer exposed diagnostics in the fake's callable wrappers
and test string formatting. Named callbacks and bounded fixture buffers
passed the same warnings-as-errors build. The separate AgentCore review
follows the handoff.

## Next action

Stages 31 and 32 supply routable backend hooks and the actual version
and source identity. Stage 33 drives the frozen protocol from its runner
and adds independent replay and soak checks. Stage 35 reuses `stepJob`
without a terminal. Physical execution, release requirements and exact
remote CI evidence remain open. Remote `native`, `native-debug`,
`sanitizer`, `package` and `package-windows` are NOT RUN under D052.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {
    "27": "37214efa31c2b66425ec47ebf21103cc80d7caf2"
  },
  "reopened": null,
  "evidence": [
    {"reference": "build/stage30/release-final-scope.log and debug-final-scope.log, 40 tests per checkout build", "result": "PASS"},
    {"reference": "build/stage30/release-last.log, debug-last.log and trap-last.log, final console, fuzz and replay", "result": "PASS"},
    {"reference": "build/stage30/asan-objects-last.log and ubsan-objects-last.log, separate instrumentation compilation", "result": "PASS"},
    {"reference": "build/stage30/ship.log, metadata-checked.log and checks.log, packaging and repository checks", "result": "PASS"},
    {"reference": "build/stage30/asan-final.log and ubsan-final.log, missing MinGW sanitizer runtimes", "result": "BLOCKED"},
    {"reference": "Remote native, native-debug, sanitizer, package and package-windows under OWE-D052", "result": "NOT RUN"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
