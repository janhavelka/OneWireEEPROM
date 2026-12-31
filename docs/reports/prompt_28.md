# Prompt 28 — Exercise public API and fault handling from an external client

| Field | Value |
| --- | --- |
| Stage | 28 |
| Status | COMPLETE |
| Revision | b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f |
| Outputs | `native-qualification` |
| Checks | PASS |

## Evidence

### Reopened and restored on 2026-12-31

The public overload, compare results and new simulator behavior changed the
copied client inputs. tests/native_client/CMakeLists.txt still compiles
headers alone and together, links the fixture separately and runs
native_dependencies, native_slots and native_faults --full. The unchanged
CRC negative control and workspace contract are documented below.

Previous checkpoint a7cbc8d6703ca05e86984bc02a5c8b9e3add1cd8 used 26 at
612d98c, 27 at 37214ef.

At b4bd0e9 the lead's strict Windows GCC 15.2 Release suite passed 49/49
including `core_client`, `cross_profile`. See [shared
verification](prompt_6.md#shared-verification) for Debug and source
equivalence.

At 2f5a577, cross_profile --full passed 94,591 ordinary and 5,574 diagnostic
callback cases with zero failures.

The independent client passed 4/4 separately under ASan and UBSan on
2f5a577. Locally on b4bd0e9, scripts/prepare_native_client.py and the
workflow strict Ninja Release build passed scripts/run_host_tests.py B
--suite client (4/4, GCC 15.2).

The same client passed 4/4 with the workflow Debug flags including
`-fanalyzer`. Both runs include the full fault sweep. A separate strict
Release build with `--peers` and ONEWIRE_EEPROM_NATIVE_PEERS=ON passed
`ctest -R native_peers` (1/1) using copied AT21CS11 7c94004 and
24Cxx 104dd7e. No sibling checkout was built. The earlier object sizes
and stack estimates describe their original toolchain only. No layout
fields or caller workspace requirements changed in the repair.

### History at 2026-12-28 (a7cbc8d)

Tested `f045556` with the repairs committed in `a7cbc8d`. The
full stage diff starts at reviewed stage 27 commit `436b816`. Its scalar
refusals retain the planned chip coordinates, and its CRC split and fill
regressions still run through the external client. The stage production
sources and public interface are identical to that reviewed base.
Here, `B` denotes the ignored local directory `build/stage28`.
`B/tested-inputs.txt` verifies 44 inputs byte-for-byte against the copied
client. The input record SHA-256 is
`0f1e2a6c8e708abdf802f8c81963ad2c471ae099dba510f0622cf2d94e87764a`.

### Delivered artifacts

- [prepare_native_client.py](../../scripts/prepare_native_client.py) copies the
  reviewed portable inventory, stage 26 [slot client](../../tests/core_client.cpp)
  and the stage 7 fixture into a disposable client directory. The
  [client build](../../tests/native_client/CMakeLists.txt) links
  `OneWireEEPROM::OneWireEEPROM` and keeps the fixture in its own archive.
  Compile inputs contain only the copied public and fixture include paths.
  All 12 public headers compile alone and together. `native_minimal`
  links the portable target alone. `native_dependencies` checks the
  entire archive for external references. The Release audit found no
  allocator, scheduler, CLI, SDK or test framework dependency.
- [CrossProfileCases.h](../../tests/support/CrossProfileCases.h) and
  [test_cross_profile.cpp](../../tests/test_cross_profile.cpp) extend the
  stage 25 callback table. `diagnostics` checks inventory, `checkTarget`,
  begin, initialize, probe, both recoveries and DS2431 control inspection.
  `matrix` exercises the explicit and convenience paths through
  `Driver::runRead` and `Driver::runWrite`. The table checks callback
  counts, order, bytes, errors and cleanup. The expected bytes follow the
  [first-profile evidence](../first-profile-evidence.md#ordinary-edit-at-0027)
  for DS2431 Rev 16 and original DS24B33 Rev 6.
- The [CI workflow](../../.github/workflows/ci.yml) registers the full
  isolated suite in strict Release, GCC analyzer Debug, and separate
  nonrecovering ASan and UBSan configurations under the existing
  sanitizer job. The checkout retains the full combined-sanitizer sweep.

### Checkpoint results on 2026-12-28

Windows x86-64, MinGW-w64 GCC 15.1.0, CMake and CTest 4.0.1, MinGW
Makefiles and console CPython 3.12.10. Strict builds use ISO C++17,
`-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror
-fno-exceptions -fno-rtti`.

| Check | Result and retained evidence |
| --- | --- |
| External strict Release | PASS, 5 of 5 in `B/outside-release.log`. The original coexistence assertion missed a link gap described below. |
| External Debug with `-fanalyzer` | PASS, 4 of 4, `B/outside-debug.log`. |
| External nonrecovering UBSan traps | PASS, 4 of 4 with `-fsanitize=undefined -fsanitize-undefined-trap-on-error -fno-sanitize-recover=all -fno-omit-frame-pointer`, `B/outside-trap.log`. |
| ASan compile-only coverage | PASS for the portable archive, fixture, all headers and all three client translation units, `B/address-objects.log`. |
| Runtime ASan, UBSan and combined runtime | BLOCKED locally. CMake's compiler link probe could not find `libasan` or `libubsan` in the installed MinGW toolchain. See `B/final-address-final.log`, `B/final-undefined-final.log` and `B/final-combined-final.log`. |
| Checkout Release and GCC analyzer Debug | PASS, 38 of 38 per build plus the offline ROM example, `B/checkout-r-final.log` and `B/checkout-d-final.log`. |
| CRC reference control | PASS, changing one expected DS2431 Write Scratchpad CRC byte from 49h to 48h in a separate client caused the wire-byte assertion to fail and exit 1. Restoring it and rebuilding passed. See `B/negative.log`, `B/negative-assertions.log` and `B/restored-control.log`. |
| Offline packer and isolated pack client | PASS, PlatformIO 6.1.19 checked 31 members. Packed client and example passed. CLI manifest validation was excluded by offline mode, `B/package.log`. |
| Doxygen 1.13.2 | Original stage 27 log in `build/stage27/doxygen-final.log` predates the final scalar edits. Stage 27 retested those inputs in `build/p27-audit/docs.log`. The independent run below covers current inputs. |
| Workflow registration and repository checks | PASS, parsed the workflow and checked the three external CMake invocations. Promptset, regression, repository and whitespace results are in `B/final-checks.log`. |

Each runnable external configuration passed 94,591 ordinary and 5,574
diagnostic callback cases. All three builds used a standalone source copy
outside the checkout. `B/outside-inputs.log` matches it to the retained
client including the peer sources. `shortBlock` credits
one received byte in the second block, preserves the first protocol error
across a failed unlock and publishes a zero valid prefix. The slot client
counts clock, owner and master queries to verify passive planning and
snapshots make no callbacks. `replacementAndReuse` replaces one responder
and reinitializes the surviving claim. It interleaves a second master and
checks copied result evidence after overwriting and destroying the shared
caller workspace. `executor` and `timing` reject competing work on the
reserved bus during powered copy while permitting independently admitted
work on a second master.

The coexistence build uses only copied source from AT21CS11
`7c940041a16d85d68128a1c33f4e931a13fc22d5` and 24Cxx
`104dd7e3cd680a298f1118130307446060bab8ff`. It includes all three public
entry headers together. See the link correction below. No peer was built
in its checkout.

### Host resource evidence

The registry exposes DS2431 A1, A2+ and unmarked originals and original
DS24B33 at standard speed. The mixed matrix uses A2+ and DS24B33. The
slot client also checks A1 and read-only admission for the unmarked part.

The public-header `sizeof` probe in `B/resource_sizes.cpp` gives 384 B per
`Bus` and 248 B per device (216 B `Driver` plus 32 B `ClaimSlot`). A
two-device bus therefore reserves 880 B for these objects if allocated
statically. The Release archive objects report zero bytes in `.data`
and `.bss`. See `B/resources.log`. Owner and transport backend state
and caller scratch and results are additional.

| D046 comparison | DS2431 A2+ | DS24B33 |
| --- | ---: | ---: |
| One-byte raw read in `helperReads`, destination only | 0 B scratch | 0 B scratch |
| One-byte corroborated read in `replacementAndReuse` | 16 B scratch | 64 B scratch |
| One-byte conditional edit in `conditional` | 37 B scratch | 101 B scratch |
| Two-byte conditional edit across a unit boundary | 45 B scratch | 133 B scratch |

The conditional slot tests succeed with exact planned capacity and
reject one byte less before wire traffic. A single conditional edit
also uses one 136 B `UnitResult` at alignment 8 and a separate immutable
expected unit for the conditional comparison. The cross-boundary edit
uses two records. No small read needs a whole-device image.

GCC Release `-O3 -DNDEBUG -fstack-usage -fcallgraph-info=su` gives
direct-call stack estimates of 2,928 B for `Bus::search`, 4,784 B for
`Driver::read`, 5,200 B for `readByte`, 5,136 B for `readControls`
and 7,168 B for the largest `Driver::write` overload. The `update`
path adds 288 B. These are sums along the longest emitted portable
call paths. They exclude caller frames, indirect callbacks, library
runtime and interrupt stacks. See `B/stack_paths.py` and
`B/stack-paths.log`. Recompute for each embedded ABI, backend and toolchain.

### Independent verification on 2026-12-28

Reviewed `436b816..a7cbc8d`, including `f045556` and the final diagnostic
and workflow repairs. No later changes or untracked inputs were present.
Verified the five-file [26](prompt_26.md) and seven-file
[27](prompt_27.md) review digests against `35922d9` and `436b816`
respectively. The original 44-file record above matched the checkpoint
and its external copy. Checked source, CMake, archive and fixture inputs
before rerunning the affected suites.

Here `A` is ignored `build/p28-review`. The seven working changes against
`a7cbc8d` outside this report, its index and progress have aggregate SHA-256
`a1fba886570e0e84b50f9ef2afda535ee6385fa95178849e22b39e65d62352a3`
(sorted UTF-8 repository paths, each followed by NUL and the binary file
SHA-256). The new external tree matched all 44 checkout and 25 pinned
peer files byte for byte. The SHA-256 of their sorted compact JSON map
from relative paths to lowercase hex digests is
`a1c596513349e94cdc3d6ebd884dce37c26aeca2cfce8479b8871100991e77a9`.
See `A/external-files.json`. Both sibling worktrees were clean, at
`2cdf531` and `d298f17`. The reviewed revisions above supplied the files.

| Check on the reviewed diff | Local evidence on the same host toolchain |
| --- | --- |
| Strict Release, GCC analyzer Debug, UBSan trap Debug | PASS 4/4 per standalone build and 5/5 with the peers in Release. Each passed 94,591 ordinary and 5,574 diagnostic cases. See `A/{solo,peers,analyzer,ubsan}-test.log` and their CTest logs. Inspected include lists, 12 separate headers and combined header, link inputs and flags. |
| Checkout Release and analyzer Debug | PASS 38/38 and ROM example each. The default sweep ran 20,787 ordinary and 1,398 diagnostic cases. See `A/checkout-{r,d}-test.log`. |
| Negative controls | PASS. Changing only 49h to 48h in the first DS2431 write CRC byte gave exit 1 and 13,297 failures at the wire-byte comparison. Restoring it passed the full sweep. Adding one object importing `malloc` or `puts` to separate copies of the clean archive failed `native_dependencies` by symbol. See `A/{damaged,restored,dependency-malloc,dependency-puts}.log`. |
| Resources | PASS. Recompiled the size probe and checked all 195 stack records across nine portable GCC graphs against the matching `.su` files. Direct-call estimates and static sizes above reproduced, including zero data and BSS in all nine objects. See `A/resources.log` and `A/stack.log`. |
| Sanitizers | PASS compile-only for separate ASan and UBSan across both archives, all headers and all three client units. Checked instrumentation with `nm -u` and the portable archive with `audit_symbols.cmake`. Runtime linking BLOCKED for address, undefined and combined configurations by absent MinGW libasan and libubsan. See `A/checked-probe-*.log`. Trap execution passed independently. |
| Consumer checks | PASS. PlatformIO 6.1.19 via `python -B scripts/check_package.py build/p28-review/package --offline` matched all 31 files. Isolated Release client 1/1 and ROM example passed. Doxygen 1.13.2 via `python -B build/p28-review/api/scripts/check_doxygen.py` passed 12 headers, 782 declarations, links and negative controls on copied inputs. See `A/package.log` and `A/docs.log`. |
| Workflow and repository | PASS for local YAML parsing and shell token checks of the three independent steps and four configurations. Windows prevented Git Bash initialization and the approval retry failed, so `bash -n` remains unverified. `python -B scripts/test_check_promptset.py` passed the host runner controls and 281 metadata checks. Reran `python -B scripts/check_promptset.py` with and without `--next`, `python -B scripts/check_repository.py` and whitespace checks for working, staged and both base diffs. |

### Reproduce

From the checkout, set `CLIENT` to a fresh directory outside it. Omit
`--peers ..` and the peers CMake switch for standalone builds, then use
`--suite client`. The runner checks actual CTest execution.

~~~sh
python -B scripts/prepare_native_client.py "$CLIENT" --peers ..
cmake -S "$CLIENT" -B build/native-28/release -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Release -DONEWIRE_EEPROM_NATIVE_PEERS=ON -DCMAKE_CXX_FLAGS="-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -fno-exceptions -fno-rtti"
cmake --build build/native-28/release --parallel 2
python -B scripts/run_host_tests.py build/native-28/release --suite peers
~~~

On this host add `-G "MinGW Makefiles" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON`.
Append the stack flags above for resource estimates. Use fresh Debug
directories and `-C Debug` with `-fanalyzer`, the trap flags above or the
separate runtime flags in the [workflow](../../.github/workflows/ci.yml).
For the checkout use source `.` with `-DONEWIRE_EEPROM_BUILD_TESTS=ON
-DONEWIRE_EEPROM_BUILD_EXAMPLES=ON`, omit the suite option and run
`rom_crc_example` from the build directory.

## Review

2026-12-31. Rechecked the full prompt against the revised inputs and the
cases above. The earlier evidence below remains specific to its original
revision.

### History at 2026-12-28 (a7cbc8d)

Reread the stage prompt and reviewed the producer contracts and the
checkpoint-to-working-tree diff. The interrupted smoke log predated the
triplet preference fix. Fresh tests checked preference separately from
the observed direction. Fixed malformed shell continuations and allowed
the exact libstdc++ checked-access assertion symbol seen in Debug.
Retested the checkpoint. Stage 28 is software with no D021 audit assignment.

### Independent review

Reopened stage 28 on 2026-12-28. The Release peer client still linked
without 24Cxx, and CTest reported success with the external fault sweep
disabled. No downstream stage had consumed the output.

- Reread the complete prompt, [verification guide](../verification.md),
  [host tests](../../tests/README.md), workflow and first-profile vectors.
  Checked [peer parity](../peer-api.md) for the public-only client,
  helpers, native test discovery, forbidden dependencies and sanitizers.
- The old inline 24Cxx query contributed no external symbol. Re-linking
  without that library still exited zero. [coexistence.cpp](../../tests/native_client/coexistence.cpp)
  now calls `settingsSnapshot()`. Omitting **any** of the three libraries
  fails to link. The final executable contains code from all three.
  Git also converted 12 AT21CS11 files to CRLF on archive creation. The
  copy step now sets line-ending options only for those read-only Git
  invocations. The two checkouts remain untouched.
- [run_host_tests.py](../../scripts/run_host_tests.py) now checks the
  independent suites' fresh JUnit output in CI. The disabled fault
  fixture that CTest accepted fails with `HOST_SKIPPED`. Missing faults,
  dependencies and peers fail with `HOST_REQUIRED`. The original checkout
  mode still requires all 38 suites.
- `one` and `diagnostics` share `checkTraffic` for the injected event,
  callback prefix and TX/RX counts. Diagnostic assertions now distinguish
  completed inventory passes, retained reservations, unlock and quarantine.
  `replacementAndReuse` verifies the original survivor ROM, passive callback
  counters, guard bytes, one-short refusal and read and write snapshots
  after caller storage is destroyed. The powered-copy competition and
  short-block cleanup checks still pass on both profiles.

## Next action

Retain the external comparisons for the console and owner audits.

### History at 2026-12-28 (a7cbc8d)

Stage 29 owns candidate archive identity and separate fake packaging.
Stages 30 and 35 reuse the external tests when exercising console and
owner jobs. Remote `native`, `native-debug`, `sanitizer`, `package` and
`doxygen` are NOT RUN under D052. Online PlatformIO CLI validation is
unverified. Runtime sanitizer jobs need a host with both runtimes, such
as the configured Linux runner when CI verification resumes. Merge and
release gates, embedded target builds, physical qualification and the
dependent hardware audit remain open. AgentCore owns Git synchronization.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {
    "26": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f",
    "27": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"
  },
  "reopened": null,
  "evidence": [
    {"reference": "b4bd0e9 external Release 4/4 and 2f5a577 ASan and UBSan clients 4/4 each", "result": "PASS"},
    {"reference": "2f5a577 cross_profile --full, 100165 cases on identical C++", "result": "PASS"},
    {"reference": "b4bd0e9 external analyzer Debug 4/4 and pinned native_peers 1/1", "result": "PASS"},
    {"reference": "a7cbc8d linked without 24Cxx, accepted disabled external faults and converted 12 peer files", "result": "FAIL"},
    {"reference": "A/peers.log, link omission controls, A/external-files.json and A/disabled.log on repaired paths", "result": "PASS"},
    {"reference": "A/solo, peers, analyzer and ubsan, 94591 ordinary and 5574 diagnostic cases in each build", "result": "PASS"},
    {"reference": "A/checkout-r-test.log and A/checkout-d-test.log, A/metadata.log, A/docs.log and A/package.log", "result": "PASS"},
    {"reference": "A/damaged.log, A/restored.log, forbidden imports, A/resources.log and A/stack.log", "result": "PASS"},
    {"reference": "Separate MinGW ASan and UBSan objects and symbol checks", "result": "PASS"},
    {"reference": "Git Bash syntax-only invocation unavailable in the Windows sandbox", "result": "BLOCKED"},
    {"reference": "B/outside-release.log and B/outside-debug.log, isolated registered full suites", "result": "PASS"},
    {"reference": "B/outside-trap.log, isolated nonrecovering UBSan trap build and full suite", "result": "PASS"},
    {"reference": "B/address-objects.log, ASan compile-only coverage", "result": "PASS"},
    {"reference": "B/checkout-r-final.log and B/checkout-d-final.log, 38 tests per configuration", "result": "PASS"},
    {"reference": "B/negative.log and B/restored-control.log, corrupted and restored CRC reference", "result": "PASS"},
    {"reference": "B/resources.log and B/stack-paths.log, host allocation and direct-call stack", "result": "PASS"},
    {"reference": "B/package.log, B/final-checks.log and retained stage 27 Doxygen checks", "result": "PASS"},
    {"reference": "Local MinGW runtime sanitizer configurations, missing libasan and libubsan", "result": "BLOCKED"},
    {"reference": "Remote native, native-debug, sanitizer, package and doxygen under D052 and online CLI validation", "result": "NOT RUN"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
