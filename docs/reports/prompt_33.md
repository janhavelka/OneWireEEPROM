# Prompt 33 — Implement a reproducible host runner and trace replay

| Field | Value |
| --- | --- |
| Stage | 33 |
| Status | COMPLETE |
| Revision | 0d9d1b17b76b1c94c51e2a0a82503f9c370d38b7 |
| Outputs | `bench-runner` |
| Checks | PASS |

## Evidence

Tested the working diff on the inspected AgentCore checkpoint above.
Its tree equals `72704bd`. There were no later repairs or outstanding
tracked or untracked edits on resume. Rebuilt the console including
the polling, drain, conditional expectation and owner release repairs.
No portable driver, firmware source, grant or physical device changed.

### Inputs and scope

- [26](prompt_26.md) at `612d98c` supplies the exact static selection.
  [Profile.h](../../include/OneWireEEPROM/Profile.h) now also rejects
  unavailable overdrive builds. Match the complete registry, stable IDs,
  route, backend, speed and per-operation intersection before discovery.
- [28](prompt_28.md) at `a7cbc8d` supplies the host harness and stage 25
  callback cases. The later cross-profile tests extend the same
  [Path and cases](../../tests/support/CrossProfileCases.h). The runner
  uses the compiled library with the stage 7 transport. It neither links
  the client into the core nor reimplements silicon commands.
- [30](prompt_30.md) at `217a832` supplies the shared command processor.
  Checked current [protocol](../prompts/CLI_CONTRACT.md), job handling,
  [fixture](../../tests/support/ConsoleFake.h) and replay against the
  original and its follow-up changes. Stages 31–32 add shell bindings,
  including the buffered UART loss repair in the current base.
- Compared read-only Git objects for the [peer source key](../peer-api.md#source-key)
  E `104dd7e3` and M `af1aba71` with clean local checkouts at
  `c5e3f61` and `d0df5e5`. Inspected the pinned HIL runner guards,
  checkpoints, benchmark timeout sweep and soak plans. The independent
  runner adapts those OWE-R014 rows without importing peer code.
- Used the [literal trace](../first-profile-evidence.md#ordinary-edit-at-0027)
  for DS2431 Rev 16 pp. 7–14 and original DS24B33 Rev 6 pp. 8–16.
  The DS2431 register refusal uses Rev 16 Fig. 5 and p. 8, open copy
  protection and 55h at 0085h. The ordinary boundary excludes 0086h
  even with the whole eight-byte register row covered.

### Delivered paths

[hil.py](../../scripts/hil.py) retains the offline handoff and adds the
[documented modes](../bench-runner.md). [validate_plan and changes](../../scripts/hil_plan.py)
freeze timing, geometry, workload, backup, conditional bytes and per-unit
reserves. [execute and Runner](../../scripts/hil_campaign.py) use
[Journal, Native and Live](../../scripts/hil_io.py) for checkpointing and
transport. [correlated and terminal](../../scripts/hil_protocol.py) serve
both Runner.exchange and the [existing replay](../../scripts/check_console_replay.py).
Runner checks the exact admitted operation, complete result, ordered
acquisitions, step and copy evidence, time and counter deltas. Replay
recomputes the campaign against the supplied plan and retained records.
Origin, options, source digest and baseline are bound through finalization.

[CampaignFake](../../tests/support/CampaignFake.h) extends the test owner
behind [console_host](../../tests/console_host.cpp) with single-use,
full-unit private inputs, callback summaries and fault injection.
The owner supplies ticket 19 in synthetic tests. The production protocol
still carries only the ticket and generations. The observer counts the
last read block using the preceding wire mode because the last byte of
the final page returns in Idle. The full-page delta regression covers it.

[Campaign and Parser](../../scripts/test_hil.py) cover both geometries and
all three simulated routes, sweep and recovery, conditional equality,
crossing and restoration, missing and corrupt backups, lost replies after
copy, uncertainty and drift on paused steps. Both direct register requests
return OutOfRange without callbacks. A single-acquisition checksum cannot
supply a soak sample. Flipping the second acquisition through the fake
yields ConflictingReads with exactly two F0 frames and no retry. Separate
scripted byte cases cover handshake, grant, framing and evidence failures.
Seed 3317 drives 512 bounded mutations and truncations with a 16 KiB
frame limit and a 30 s CTest timeout. The campaign test timeout is 120 s.
CMake, run_host_tests, its negative controls, the checkout inventory and
the runner workflow register the suites including sanitizer builds.

### Local verification

Used console Python 3.12.10, MinGW GCC 15.1.0, CMake and CTest 4.0.1.
Logs below are under ignored `build/a33`. Configure each DIR with
`cmake -S . -B DIR -G "MinGW Makefiles" -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=CONFIG`,
point `Python3_EXECUTABLE` at console Python and set `CMAKE_CXX_FLAGS`
to `-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -fno-exceptions -fno-rtti`.
For Debug add `-fanalyzer`. For Trap use Debug with
`-fsanitize=undefined -fsanitize-undefined-trap-on-error` instead of analyzer.
Run `cmake --build DIR --config CONFIG --parallel 2`,
`python scripts/run_host_tests.py DIR -C CONFIG`,
`python scripts/check_console_replay.py DIR/console_host.exe` and
`DIR/rom_crc_example.exe`. Release, Debug and Trap passed 45/45 each,
compiled replay and example in their respective `*-verified.log` files.
After final parser, scheduling and regression changes, rebuilt
`console_host` and `console_tests` and ran
`ctest --test-dir DIR -C CONFIG -R '^(runner|console)(_fuzz)?$' --no-tests=error --output-on-failure`
and the process replay in all three trees. All passed 4/4 plus replay
in `*-final.log`. The console Python invocation
`python scripts/test_hil.py build/a33/Release/console_host.exe` also
passed all 16 campaign tests. The fuzz test is registered separately.
Compiled `tests/console_host.cpp` with the workflow's combined sanitizer
flags to `sanitized-host.obj`. A separate executable link probe could
not find MinGW libasan or libubsan. See `link-probe.log`.
Trap execution does not supply ASan or full UBSan runtime evidence.

`python scripts/check_package.py build/a33/pack --offline` passed with
PlatformIO Core 6.1.19, 72 consumer and eight support members.
Configured `pack/client` in `packed-client` with the same Release
generator, examples and quoted `-DONEWIRE_TEST_EXPECTED_VERSION=0.1.0-dev.1`.
Built and ran `ctest --test-dir build/a33/packed-client -C Release --output-on-failure --no-tests=error`,
1/1 passed with unverified working-copy source. The first client
configure split the version argument, so only the fresh quoted version
check counts. No member list changed. Ran `python scripts/check_doxygen.py`
in an isolated copy of the consumer inputs, Doxyfile and scripts.
Doxygen 1.13.2 passed 15 headers, 835 declarations, links and controls.

`python scripts/test_check_promptset.py` passed the host discovery,
inventory and export controls and 282 metadata cases in `metadata.log`.
The documented page CLI example used `page.json`, `page-run` and
`Release/console_host.exe` under the log directory. Dry run, native
and replay completed. The latter two counted three samples and 3168
logical bytes. Requiring live evidence rejected the replay with exit 2
in `cli.log`. The local workflow parsed with PyYAML 6.0.3.
`checks.log` records passing `python scripts/check_promptset.py` with
and without `--next`, `python scripts/check_repository.py` and
`git diff --check` for the working tree, index and checkpoint plus
separate new-file whitespace checks. The existing `hil.py --plan`
returned 0 and `--check-software` returned the expected 2 with handoff
pending and hardware unauthorized. The repository checker found zero
local reference files to hash. URL-only sources were not revalidated.

## Review

Reread the entire prompt against the integrated changes. Author review
covered peer safeguards, native callback accounting,
journal interruption and independent host checks. Fixed unit skip flag
versus aggregate skipped bytes after the equality test failed. The Debug
analyzer diagnosed a string temporary in fixture input. Reused the
bounded console tokenizer and number parser and rebuilt without suppression.
Renamed a test fixture that masked the host command in the registration
controls. Repeated the full metadata suite. Checked the first failure
path for stale preimages separately from uncertain copies. A stale
result releases the provisional debit only after conclusive evidence
of zero attempts. Missing responses preserve it and prohibit any next step.
The separate AgentCore review remains external. Stage 33 is software.

## Next action

Stage 34 should repeat identity checks with the exact packed revision.
Stages 64–65 can extend the generated positive and refusal handshakes
in `test_handshake_and_framing`. Stages 55 and 66 should reuse the same
plan, clock, parser, evidence and refusal paths for capture correlation
and rehearsal. Programming soak checks are offline admission tests only.
Physical use still needs owner integration, private grants and separately
verified firmware. No device, port, flashing, electrical measurement,
physical assignment or independent interoperability was exercised.

Remote `runner`, `native`, `native-debug`, `sanitizer`, package and
documentation jobs remain unverified under D052. Use the exact pushed
revision when remote verification resumes, including Linux sanitizer
runtimes and online PlatformIO manifest validation. Merge and release
requirements stand. AgentCore owns the pending Git operations.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {
    "28": "a7cbc8d6703ca05e86984bc02a5c8b9e3add1cd8",
    "30": "217a83233e8b99f36f47c6dc468ade7c81d0ea32"
  },
  "reopened": null,
  "evidence": [
    {"reference": "build/a33/Release-verified.log, Debug-verified.log and Trap-verified.log, native suites, console replay and example", "result": "PASS"},
    {"reference": "build/a33/pack.log, packed-client.log and doxygen.log, working-copy archives, client and documentation", "result": "PASS"},
    {"reference": "build/a33/Release-final.log, Debug-final.log, Trap-final.log, cli.log and metadata.log, runner, replay, fuzz and registration checks", "result": "PASS"},
    {"reference": "build/a33/checks.log, final promptset, handoff, repository and whitespace checks", "result": "PASS"},
    {"reference": "build/a33/link-probe.log, MinGW libasan and libubsan unavailable for runtime execution", "result": "BLOCKED"},
    {"reference": "Online PlatformIO CLI and physical measurements excluded from offline work", "result": "NOT RUN"},
    {"reference": "Remote runner, native, native-debug, sanitizer, package, package-windows and doxygen deferred under OWE-D052", "result": "NOT RUN"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
