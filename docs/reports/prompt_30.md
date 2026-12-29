# Prompt 30 — Build one bounded CLI for diagnostics and maintenance

| Field | Value |
| --- | --- |
| Stage | 30 |
| Status | COMPLETE |
| Revision | 2ca18b41c0e29414fb6a29caa5978cec815998c1 |
| Outputs | `shared-console` |
| Checks | PASS |

## Evidence

The verified candidate is the working diff on checkpoint `2ca18b4`.
The full stage diff starts at reviewed stage 29 commit `5441421`.
Stage 29 supplies the version and package inputs. Stages 26 and 27
supply the registry and the public read, verify, CRC32 and conditional
write calls. The checkout had no later changes or untracked work at
resume. Local logs are under ignored `build/stage30/`.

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

### Local checks

Windows x86-64, MinGW-w64 GCC 15.1.0, CMake and CTest 4.0.1, and
console CPython 3.12.10. Both native builds use strict ISO C++17 with
conversion and sign-conversion warnings as errors, without exceptions
or RTTI. Debug adds GCC `-fanalyzer`.

| Check | Result and retained evidence in `build/stage30/` |
| --- | --- |
| Checkout Release and analyzer Debug | `cmake --build`, `python scripts/run_host_tests.py` and `python scripts/check_console_replay.py` passed. Each build ran 40 tests, including the console and parser sweep. The Release offline ROM example passed. See `resume-final-release.log` and `resume-final-debug.log`. |
| UBSan trap Debug | `cmake --build`, all 40 host tests and process replay passed with `-fsanitize=undefined -fsanitize-undefined-trap-on-error -fno-sanitize-recover=all`. See `resume-final-trap.log`. |
| Final disabled-mode guard | Rebuilt `console_tests` and `console_host` and reran both registered console tests and process replay in all three configurations. See `resume-mode-release.log`, `resume-mode-debug.log` and `resume-mode-trap.log`. The guard affects only the console targets. The other native results above carry forward. |
| Runtime sanitizers | Separate ASan and UBSan instrumentation compiled the job, console, host and test objects in `resume-asan-objects.log` and `resume-ubsan-objects.log`. The MinGW link logs `asan-final.log` and `ubsan-final.log` show missing `libasan` and `libubsan`. The current toolchain still lacks both libraries. Runtime checks are BLOCKED locally. Run the existing `sanitizer` job when CI verification resumes. |
| Offline package and checkout | `python scripts/check_package.py --offline` with PlatformIO 6.1.19 checked 42 consumer members and eight test-support members. The archive-only client passed 1/1 test, and the extracted console sources passed strict C++17 syntax checks against archive headers. See `resume-mode-pack.log`. Online PlatformIO manifest validation was NOT RUN under the offline scope. Promptset, 282 metadata and resume checks, repository and whitespace checks passed in `resume-metadata.log` and `resume-final-checks.log`. |
| API docs | Retained the [reviewed stage 29 result](prompt_29.md) for 14 public headers and 786 declarations in `build/p29-review/api.log`. The public inputs and Doxygen checker are identical to the inputs at `12335b1`. |

## Review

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
transition. Stage 30 is a software producer. The separate AgentCore
review follows this handoff. No independent review result is claimed here.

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
    {"reference": "build/stage30/resume-final-release.log, resume-final-debug.log and resume-final-trap.log, 40 tests per checkout build and process replay before the final route guard", "result": "PASS"},
    {"reference": "build/stage30/resume-mode-release.log, resume-mode-debug.log and resume-mode-trap.log, console and fuzz tests and replay with the final route guard", "result": "PASS"},
    {"reference": "build/stage30/resume-asan-objects.log and resume-ubsan-objects.log, separate instrumentation compilation", "result": "PASS"},
    {"reference": "build/stage30/resume-mode-pack.log, resume-metadata.log and resume-final-checks.log, offline package, archive-only client and repository checks", "result": "PASS"},
    {"reference": "build/p29-review/api.log and unchanged Doxygen inputs", "result": "PASS"},
    {"reference": "build/stage30/asan-final.log and ubsan-final.log, missing MinGW sanitizer runtimes", "result": "BLOCKED"},
    {"reference": "Online PlatformIO manifest validation, offline execution only", "result": "NOT RUN"},
    {"reference": "Remote native, native-debug, sanitizer, package and package-windows under OWE-D052", "result": "NOT RUN"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
