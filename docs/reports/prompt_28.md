# Prompt 28 — Exercise public API and fault handling from an external client

| Field | Value |
| --- | --- |
| Stage | 28 |
| Status | COMPLETE |
| Revision | f045556d510eba4a29ec113e68a0e1bf23d1db15 |
| Outputs | `native-qualification` |
| Checks | PASS |

## Evidence

Tested the checkpoint above with the working-tree stage 28 repairs. The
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

### Local results

Windows x86-64, MinGW-w64 GCC 15.1.0, CMake and CTest 4.0.1, MinGW
Makefiles and console CPython 3.12.10. Strict builds use ISO C++17,
`-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror
-fno-exceptions -fno-rtti`.

| Check | Result and retained evidence |
| --- | --- |
| External strict Release | PASS, 5 of 5 including coexistence, `B/outside-release.log`. |
| External Debug with `-fanalyzer` | PASS, 4 of 4, `B/outside-debug.log`. |
| External nonrecovering UBSan traps | PASS, 4 of 4 with `-fsanitize=undefined -fsanitize-undefined-trap-on-error -fno-sanitize-recover=all -fno-omit-frame-pointer`, `B/outside-trap.log`. |
| ASan compile-only coverage | PASS for the portable archive, fixture, all headers and all three client translation units, `B/address-objects.log`. |
| Runtime ASan, UBSan and combined runtime | BLOCKED locally. CMake's compiler link probe could not find `libasan` or `libubsan` in the installed MinGW toolchain. See `B/final-address-final.log`, `B/final-undefined-final.log` and `B/final-combined-final.log`. |
| Checkout Release and GCC analyzer Debug | PASS, 38 of 38 per build plus the offline ROM example, `B/checkout-r-final.log` and `B/checkout-d-final.log`. |
| CRC reference control | PASS, changing one expected DS2431 Write Scratchpad CRC byte from 49h to 48h in a separate client caused the wire-byte assertion to fail and exit 1. Restoring it and rebuilding passed. See `B/negative.log`, `B/negative-assertions.log` and `B/restored-control.log`. |
| Offline packer and isolated pack client | PASS, PlatformIO 6.1.19 checked 31 members. Packed client and example passed. CLI manifest validation was excluded by offline mode, `B/package.log`. |
| Doxygen 1.13.2 | Retained the stage 27 pass for 12 headers, 782 declarations, links and negative controls. Its inputs and checker are unchanged. See `build/stage27/doxygen-final.log`. |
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
entry headers together and links all three libraries. No peer was built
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

### Reproduce

Prepare a fresh client. Omit the peer option and its CMake switch when the
pinned revisions are unavailable.

~~~sh
python scripts/prepare_native_client.py build/native-28/client --peers ..
cmake -S build/native-28/client -B build/native-28/release -DCMAKE_BUILD_TYPE=Release -DONEWIRE_EEPROM_NATIVE_PEERS=ON -DCMAKE_CXX_FLAGS="-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -fno-exceptions -fno-rtti"
cmake --build build/native-28/release --parallel 2
ctest --test-dir build/native-28/release --output-on-failure --no-tests=error
~~~

On this host use `-G "MinGW Makefiles" -DCMAKE_CXX_COMPILER=g++`. Use a
fresh Debug directory with `-fanalyzer`, or separate Debug directories
with the sanitizer flags in the [workflow](../../.github/workflows/ci.yml).

## Review

Reread the stage prompt and reviewed the producer contracts and the
checkpoint-to-working-tree diff. The interrupted smoke log predated the
triplet preference fix. Fresh tests checked preference separately from
the observed direction. Fixed malformed shell continuations and allowed
the exact libstdc++ checked-access assertion symbol seen in Debug.
Retested the final local candidate. Stage 28 is software. AgentCore's
separate reviewer has the integrated diff and the local evidence.

## Next action

Stage 29 owns candidate archive identity and separate fake packaging.
Stages 30 and 35 reuse the external tests when exercising console and
owner jobs. Remote `native`, `native-debug` and `sanitizer` are NOT RUN
under D052. Runtime sanitizer jobs need a host with both runtimes, such
as the configured Linux runner when CI verification resumes. Merge and
release gates, embedded target builds, physical qualification and the
dependent hardware audit remain open.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {
    "26": "612d98c48da7320d881361e37b03f6e1886b83c3",
    "27": "37214efa31c2b66425ec47ebf21103cc80d7caf2"
  },
  "reopened": null,
  "evidence": [
    {"reference": "B/outside-release.log and B/outside-debug.log, isolated registered full suites", "result": "PASS"},
    {"reference": "B/outside-trap.log, isolated nonrecovering UBSan trap build and full suite", "result": "PASS"},
    {"reference": "B/address-objects.log, ASan compile-only coverage", "result": "PASS"},
    {"reference": "B/checkout-r-final.log and B/checkout-d-final.log, 38 tests per configuration", "result": "PASS"},
    {"reference": "B/negative.log and B/restored-control.log, corrupted and restored CRC reference", "result": "PASS"},
    {"reference": "B/resources.log and B/stack-paths.log, host allocation and direct-call stack", "result": "PASS"},
    {"reference": "B/package.log, B/final-checks.log and retained stage 27 Doxygen checks", "result": "PASS"},
    {"reference": "Local MinGW runtime sanitizer configurations, missing libasan and libubsan", "result": "BLOCKED"},
    {"reference": "Remote native, native-debug and sanitizer jobs, deferred under OWE-D052", "result": "NOT RUN"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
