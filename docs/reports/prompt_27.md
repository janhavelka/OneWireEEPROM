# Prompt 27 — Provide familiar byte and block memory helpers

| Field | Value |
| --- | --- |
| Stage | 27 |
| Status | COMPLETE |
| Revision | 35922d9233e9b9bcf8a1301be18a0054ce4f30a5 |
| Outputs | `memory-convenience` |
| Checks | PASS |

## Evidence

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

### Local verification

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

The Doxygen input tree and isolated library matched all 31 current
consumer files byte for byte. The archive fingerprints are in
`build/stage27/archive-final/archive-identity.json`. This is a working
diff check. Stage 29 owns the exact-commit archive identity.

## Review

Reread the original prompt and traced successful and failed calls through
the shared admission, protocol and cleanup paths. Confirmed no ordinary
shortcut enters preparation or recovery. A reset that exceeds its callback
bound at the start of the final unit quarantines the session and invalidates
source evidence. A failed final acquisition with safe cleanup retains the
first slice. Corrected the expiry and partition fixtures to assert those
contracts and reran the affected tests.

The AgentCore reviewer will audit the full diff. This software stage has no
D021 independent audit assignment.

## Next action

Stages 30 and 35 own replaying the verify, mismatch, conflicting neighbor
and conditional preimage cases through the console and owner jobs.
Stage 28 consumes this API for its own audit. Native evidence uses fake
devices. SDK builds and physical qualification remain open.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {
    "26": "612d98c48da7320d881361e37b03f6e1886b83c3"
  },
  "reopened": null,
  "evidence": [
    {"reference": "Strict Release, GCC analysis Debug and UBSan trap Debug host suites", "result": "PASS"},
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
