# Prompt 27 — Provide familiar byte and block memory helpers

| Field | Value |
| --- | --- |
| Stage | 27 |
| Status | COMPLETE |
| Revision | b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f |
| Outputs | `memory-convenience` |
| Checks | PASS |

## Evidence

### Reopened and restored on 2026-12-31

Driver::runRead in src/Memory.cpp retains Compare when unlock invalidates
mismatch details. The full callback sweep covers helper parity, codecs,
crossing edits, skip counts and mutation failures. tests/readme.cpp.in
checks the corrected corroborated scalar and conditional page edit against
the README.

Previous checkpoint 37214efa31c2b66425ec47ebf21103cc80d7caf2 used 26 at
612d98c.

At b4bd0e9 the lead's strict Windows GCC 15.2 Release suite passed 49/49
including `core_client`, `cross_profile`, `readme_examples`. See [shared
verification](prompt_6.md#shared-verification) for Debug and source
equivalence.

At 2f5a577, cross_profile --full passed 94,591 ordinary and 5,574 diagnostic
callback cases with zero failures.

### History at 2026-12-28 (37214ef)

The clean base was `35922d9`. Compared the [stage 26 audit](prompt_26.md)
at `612d98c` with its final review repair. The repair changed
`core_client.cpp` and the handoff documents. Stage 27 retests that client,
the original memory paths and the stage 25 fault table on the working diff.
No alternative prerequisite was used.

Checked the [stage 1 parity inventory](../peer-api.md#memory-and-helpers)
and read the four pinned headers linked in the
[source map](../prompts/SOURCE_MAP.md) from local Git
objects. 24Cxx `104dd7e3` supplies the blocking aliases, range and codec
precedent, and reflected CRC32 parameters. MB85RC `af1aba71` supplies
detailed write and verify results and typed access precedent. The existing
OneWireEEPROM profiles retain their reviewed command, power and readback
requirements. Both sibling checkouts were clean and used read-only.

| Delivered path | Caller and regression |
| --- | --- |
| [MemoryHelpers.h](../../include/OneWireEEPROM/MemoryHelpers.h) and the umbrella header | `checkSingleUnit` forwards to `nextUnit`. `encodeScalar`, `decodeScalar`, `crc32Update` and buffer `crc32` are exercised by `codecs` and the isolated client. |
| [Driver.h](../../include/OneWireEEPROM/Driver.h) and [Memory.cpp](../../src/Memory.cpp) | `readValue` and `readByte` use `runRead`. `verify`, `verifyOnce` and device `crc32` traverse paired full units in `readRange` using `Session::readEvidence`. They compare or checksum only the requested slices. `helperReads` compares the verify traces and checks output publication, bounds and expiry. |
| [Memory.cpp](../../src/Memory.cpp) and [Session.h](../../src/Session.h) | `writeOnce` checks the physical unit before opening. `writeRange` uses `readPreimages` and `readPreimage` before `writeUnit`. The latter merges the optional constant fill into the requested slice. `helperWrites`, `typedEdit` and `helperMutationFailures` check drift, exact storage, both byte orders, protection, skips and retained attempts. |
| [Cross-profile test](../../tests/test_cross_profile.cpp) | `matrix` applies `cross::cases` to the explicit paths and their helpers. The independent traces cover target selection, preimages, staging, triggers, terminal callbacks and detailed results, including the conditional `writeOnce` path. |
| [README](../../README.md), [changelog](../../CHANGELOG.md), [export manifest](../../library.json), [package client](../../tests/package_client/main.cpp) | Document the public contracts, export the new portable header and build the client against the extracted package alone. |

The public typed entries take an explicit `ByteOrder` template argument.
Device CRC32 and compare use `MemoryOp::Corroborate` and its planned scratch.
Verified write aliases return the same `WriteResult` and use the same
per-unit records as the existing writer.

### Checkpoint verification on 2026-12-28

Windows x64, console Python 3.12.10, MinGW GCC 15.1.0, CMake/CTest 4.0.1.
Used explicit C++17 and the strict workflow warnings with exceptions and
RTTI disabled. Used MinGW Makefiles after Ninja stalled during compiler
configuration. Local logs and executables are in ignored `build/stage27/`.

| Check | Result |
| --- | --- |
| `python -B scripts/run_host_tests.py build/stage27/mingw-release` and the bundled ROM example | PASS, 38 suites and the example |
| `cross_profile.exe --full` in `mingw-release`, `debug` and `trap` | PASS, 94,591 callback cases per configuration. Reran the added comparison trace assertions with the full Release and Debug sweeps and the focused trap suite. |
| `python -B scripts/run_host_tests.py build/stage27/debug -C Debug` and the same command with `build/stage27/trap` | PASS, 38 suites each under GCC `-fanalyzer` Debug and runtime-free UBSan trap Debug |
| `python -B scripts/test_check_promptset.py`, `python -B scripts/check_promptset.py --next`, `python -B scripts/check_repository.py`, working and staged `git diff --check` | PASS, 281 metadata and evidence checks, repository inventory and whitespace |
| `python -B build/stage27/api-final/scripts/check_doxygen.py` | PASS with Doxygen 1.13.2, 12 headers, 782 declarations and inventory and documentation negatives |
| `python -B scripts/check_package.py build/stage27/archive-final --offline` | PASS with PlatformIO 6.1.19, 31 matched members. Built the isolated client and example from the extract. CTest 1/1 and the example passed. |
| Combined ASan and UBSan debug flags | PASS compile-only for the memory core and callback suite. BLOCKED at link because MinGW lacks `libasan` and `libubsan`. |
| Online PlatformIO CLI manifest validation | NOT RUN under the offline assignment. |
| Remote `native`, `native-debug`, `sanitizer`, `doxygen` and `package` | NOT RUN under D052. Merge and release gates still apply. |

The Doxygen input tree and isolated library matched all 31 checkpoint
consumer files byte for byte. The archive fingerprints are in
`build/stage27/archive-final/archive-identity.json`. This is a working
diff check. Stage 29 owns the exact-commit archive identity.

### Independent verification on 2026-12-28

The sole commit since `35922d9` was `37214ef`. There were no later,
uncommitted or untracked inputs at review start. Checked the five-file
stage 26 review digest against `35922d9` and the accepted report revision
`612d98c`. Rechecked the pinned sibling headers above. All 31 prior packed
members matched `37214ef`. Only `Driver.h` and `README.md` changed in
the new export.

Tested `37214ef` plus the working diff. The seven changed paths excluding
this report, its index and progress have aggregate SHA-256
`7ddd33eea788bcbc6c2df4f56f84cd2c267f36e50e0ff35f474802428e594761`
(sorted UTF-8 repository paths, each followed by NUL and the binary
SHA-256 of the file). The Git blobs for `Driver.h` and
`test_cross_profile.cpp` are `e5de5bea7d5385e00bc539d778fbd720709fbf61`
and `c14c6b325acc59568d5e09eb0e69672b627a8552`.

Checked the 37 [parity rows](../peer-api.md) assigned wholly or partly to
27 against the pinned revisions. No disposition changed.

| Synchronous scope | Evidence on both original profiles |
| --- | --- |
| Deadlines, extents, storage and zero length | `helperLimits`, `helperReads`, `helperWrites` and `crossingEdit` cover empty ends, spill, overflow, unaligned partitions, unit refusals and disjoint, aligned, exact-fit storage. `one` counts physical dispatches and cleanup against the stage 25 table. |
| Read, verify and CRC32 | `helperReads` checks identical once and range traces, conflicting neighbor versus first mismatch, second-unit request offset 2 and a one-byte verified prefix. All eight interior splits of the nine digits yield CBF43926h. Rejected follow-up, expiry, failed last acquisition and failed unlock preserve output sentinels. |
| Scalar formats | `codecs` checks explicit byte vectors, extrema, bool 02h, floating-point bits and refused long double. `typedEdit` compares 1234h against explicit writes at byte 7 on both parts and byte 31 on DS24B33 in both orders. A second-unit read failure leaves the scalar unchanged. |
| Verified edits, conditions and fill | `helperWrites` changes the final image after passive owner checks. Both drift cases fail before staging. `helperMutationFailures` tests mismatch and loss. `longFill` compares ordinary aliases over 65 bytes from byte 1, reserving 9 rows or 3 pages. The middle unit skips. A last-copy timeout plus failed unlock retains 63 verified bytes, one possible copy and the full uncertain unit starting at 64. |
| Exclusions and integration | Inspected the umbrella and call graph. No implicit current address, verification bypass, D027 or D036 dispatch. [README](../../README.md#ordinary-memory-helpers) covers lifetime and skipped units. [Consumer guidance](../consumer-integration.md), [reuse](../prompts/REUSE.md), [test notes](../../tests/README.md) and [handoffs](../prompts/HANDOFFS.md) identify actual calls and later wrapper checks. |

Used the same host versions as above. Logs below use `B=build/p27-audit`.
For each native directory D under B, used the following commands with
`C=Release` for `release` and `C=Debug` for `debug` and `trap`. F was
`-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -fno-exceptions -fno-rtti`,
adding `-fanalyzer` for debug or `-fsanitize=undefined -fno-sanitize-recover=all -fsanitize-undefined-trap-on-error -fno-omit-frame-pointer` for trap.

~~~powershell
cmake -S . -B $D -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER=g++ -DCMAKE_CXX_STANDARD=17 -DCMAKE_CXX_STANDARD_REQUIRED=ON -DCMAKE_CXX_EXTENSIONS=OFF -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON "-DCMAKE_BUILD_TYPE=$C" "-DCMAKE_CXX_FLAGS=$F" -DONEWIRE_EEPROM_BUILD_TESTS=True
cmake --build $D --parallel 2 --config $C
& "$D/cross_profile.exe"
& "$D/rom_crc_example.exe"
python -B scripts/run_host_tests.py $D -C $C
& "$D/cross_profile.exe" --full
~~~

| Independent check | Result and limit |
| --- | --- |
| Native Release, analyzer Debug and UBSan trap Debug | PASS in each build, ROM example, 38 registered tests, 20,787 smoke and 94,591 full callback cases. See `B/{release,debug,trap}-{smoke,host,full}.log`. The full runs include the final tests. |
| `python -B scripts/check_package.py build/p27-audit/archive --offline` under PlatformIO Core 6.1.19 | PASS, 31 members and both fingerprints matched. Contents SHA-256 `1da8f33b57a34e422572c086b5d86dcaef3385ce33efafed911840d871f7e119` in `B/archive/archive-identity.json`. |
| Same Release configuration with source `B/archive/client`, output `B/packed` and library tests off. `ctest --test-dir build/p27-audit/packed -C Release --no-tests=error --output-on-failure` | PASS 1/1 and extracted ROM example. Recompiled the README example and cross-profile suite with the host fake against extracted headers and library only. PASS 1234h and 94,591 cases in `B/packed-sweep.log`. |
| `python -B build/p27-audit/api/scripts/check_doxygen.py` | PASS 1.13.2, 12 headers, 782 declarations, links, inventory and documentation negatives. Matched extracted inputs, Doxyfile and scripts to the working tree. |
| Strict C++17 with `-g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer` | PASS compile and instrumentation check with `nm -u` for Memory.cpp, test_cross_profile.cpp and package client. Link BLOCKED by missing MinGW libasan and libubsan in `B/asan-link.log`. |
| `python -B scripts/test_check_promptset.py`, `python -B scripts/check_promptset.py` with and without `--next`, `python -B scripts/check_repository.py`, `git diff --check` for the working tree, index and both bases | PASS, 281 metadata and evidence checks, 67 stages, repository inventory and whitespace. URL-only sources unverified offline. |
| Online PlatformIO CLI and remote `native`, `native-debug`, `sanitizer`, `doxygen`, `package` | NOT RUN under offline scope and D052. Merge and release requirements remain in force. |

## Review

2026-12-31. Rechecked the full prompt against the revised inputs and the
cases above. The earlier evidence below remains specific to its original
revision.

### History at 2026-12-28 (37214ef)

Reread the original prompt and traced successful and failed calls through
the shared admission, protocol and cleanup paths. Confirmed no ordinary
shortcut enters preparation or recovery. A reset that exceeds its callback
bound at the start of the final unit quarantines the session and invalidates
source evidence. A failed final acquisition with safe cleanup retains the
first slice. Corrected the expiry and partition fixtures to assert those
contracts and reran the affected tests.

### Independent checkpoint review

Reopened stage 27 on 2026-12-28 after reproducing lost physical ranges
on scalar refusals at `37214ef`. No later stage had consumed the output.
The [stage 26 review](prompt_26.md#independent-checkpoint-review) remains
the prerequisite. This software stage has no D021 audit assignment.

Reread the complete stage 27 prompt and checked the base-to-checkpoint
diff, including public declarations, private traversal, exports, tests
and documentation. With a partition starting at 8 or 32, a two-byte
request at relative offset 3 sent to `writeByte` returned offset 3 and
unknown risk. The plan resolved byte 11 or 35 and the entire row or
page. Unsupported scalar writes lost the same evidence. Built the final
test against the original extracted sources. Only these four assertions
failed (`B/red.log`).

`Driver::writeValue` now calls the passive planner on refusal and retains
the original error. The request stays partition-relative only when the
footprint is unknown. Both typed entries bound temporary bytes by the
largest supported encoding. The repaired probes reported chip addresses,
whole-unit risk and no traffic (`B/probe-after.log`). The successful path
still encodes once and calls `update`. The two-byte failure fixture resets
its trace observer with the fake's event numbering on each new request.

## Next action

Use the refreshed host handoff for stage 28. Hardware qualification remains
open.

### History at 2026-12-28 (37214ef)

Stages 30 and 35 own replaying the verify, mismatch, conflicting neighbor
and conditional preimage cases through the console and owner jobs.
Stage 28 owns external native qualification. Stage 29 owns candidate
packaging. Native evidence uses fake devices. SDK builds, physical
qualification and the dependent audit remain open. AgentCore owns Git
synchronization of this reviewed diff.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {
    "26": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"
  },
  "reopened": null,
  "evidence": [
    {"reference": "b4bd0e9 strict Release host 49/49 including core_client, cross_profile, readme_examples", "result": "PASS"},
    {"reference": "2f5a577 cross_profile --full, 100165 cases on identical C++", "result": "PASS"},
    {"reference": "37214ef archive with final helperWrites tests, four lost physical ranges in B/red.log", "result": "FAIL"},
    {"reference": "Corrected scalar refusals on both profiles in B/probe-after.log and helperWrites", "result": "PASS"},
    {"reference": "B/archive, B/packed-sweep.log, README example and B/docs.log on reviewed inputs", "result": "PASS"},
    {"reference": "B/release-host.log, B/debug-host.log and B/trap-host.log, 38 host tests per build", "result": "PASS"},
    {"reference": "Full cross-profile matrix in Release, Debug and trap, 94591 callback cases each", "result": "PASS"},
    {"reference": "Offline archive, isolated client and Doxygen declaration inventory and negatives", "result": "PASS"},
    {"reference": "Promptset, repository and whitespace checks", "result": "PASS"},
    {"reference": "Combined ASan and UBSan runtime libraries missing on MinGW", "result": "BLOCKED"},
    {"reference": "Online PlatformIO CLI and remote jobs deferred or excluded by offline scope", "result": "NOT RUN"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
