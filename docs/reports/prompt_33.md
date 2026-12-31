# Prompt 33 — Implement a reproducible host runner and trace replay

| Field | Value |
| --- | --- |
| Stage | 33 |
| Status | COMPLETE |
| Revision | 2c77ef9917e35a75dc36f2195a11adfbd123790b |
| Outputs | `bench-runner` |
| Checks | PASS |

## Evidence

### Integrated checks on 2026-12-31

Fresh native campaigns and compiled identity swaps passed at
`2c77ef9` with the [host suites](prompt_30.md) and [fixture pair](prompt_34.md).
`scripts/test_hil.py` and runner fuzz cover both geometries, paired
acquisition, register refusal, lost replies, durable charges and
replay. Regenerate transcripts after runner changes. No port was used.

### Earlier retest at b4bd0e9 on 2026-12-31

`b279844` and `f283a6f` bound permission, reservation, submission and
closure by the original deadlines. Capture and replay check command
and host intervals, preserve failed exchanges and keep debits pending
until durable resolution. Old journals fail runner identity.
`b4bd0e9` adds per-step wire minima in `scripts/hil_campaign.py`, saves
bounded native responses on decode failure in `scripts/hil_io.py` and
rejects rollback fields on a zero-callback range refusal.

The [lead checks](prompt_30.md#lead-checks) cover Windows Release
49/49 at `b4bd0e9` and sanitizer 49/49 at `2f5a577` on unchanged C++.
The sanitizer run predates the Python runner fixes. CI deferred under
D052. Host evidence only.

The local `scripts/test_distribution.py` verify_console check used the
[extracted pair](prompt_29.md) at b4bd0e9 with GCC 15.2 Release.
Both client tests passed. The matching simulated campaign replayed.
Expecting 2f5a577 at the same version stopped at the version handshake
without bus access. This used one archive pair and two expectations.

### History through the reopening on 2026-12-31

Previous report revision `5100174a5af054fa447e8fb16d9a91f833258346`. Earlier results
apply only to their recorded revisions.

**Reopened 2026-12-31.** The last heap exchange could escape loss accounting. The runner at
`e3cfe15` changed the final request order and the replay digest. Earlier
transcripts cannot verify this runner.
The prior results below describe the earlier revision. See the
[stage 37 dispositions](prompt_37.md#dispositions).

The [independent review](#independent-checkpoint-review) tested
`5100174` plus the uncommitted changes to the four `scripts/hil_*.py`
modules, `scripts/test_hil.py`, `tests/support/CampaignFake.h`, the
runner guide and stage records. The original implementation used
`0d9d1b17b76b1c94c51e2a0a82503f9c370d38b7`, which has the same tree
as `72704bd`. The console includes the polling, drain, conditional
expectation and owner release repairs. No portable driver, firmware
source, grant or physical device changed in this review.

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

### Original local verification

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

Full prompt rechecked on 2026-12-31 against the integrated tree.
The source reviewer accepted the deadline and rollback repairs at
`b4bd0e9`. The independent implementation reviewer found that impossible
callback and step totals could still pass and framing errors could lose
reply bytes. After `a1fab13` tightened capture and replay and retained
bounded native evidence, that reviewer accepted the runner for 33-37.
No subsequent runner source changed. The new cases include mixed-line steps, simulated polling
gaps and failures after completed steps. Old journals cannot be reused.

### Prior review at b4bd0e9

### Runner confirmation

At `2f5a577` the implementation reviewer confirmed deadline and debit
repairs but found three remaining cases. Both scopes found impossible
step durations and spurious rollback. The implementation scope also
found lost native diagnostics. In `scripts/test_hil.py`,
`test_step_wire_minimum`, `test_native_decode_failure` and
`test_range_refusal_has_no_rollback` exposed 17 failures before repair
and on reversion. Both geometries now accept the timing boundary and
stop one microsecond below it. The requirements reviewer confirmed
`b4bd0e9` with runner and `runner_fuzz`. At that checkpoint EOF,
overlong and extra lines still lost buffered diagnostics. At `a1fab13`
all three retained the available prefix, truncated only at 16 KiB.
All stayed inconclusive with one debit pending and no restore.

### Earlier findings through 2026-12-31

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
Stage 33 is a software producer.

### Independent checkpoint review

On 2026-12-30 reread [the assignment](../prompts/33_bench-runner.md),
its linked assurance and CLI rules and the complete `72704bd..5100174`
change. Local `main` was two commits ahead of the stored upstream ref.
No later edits, untracked work or unrelated changes were present.
Rechecked the pinned peer guards, timeouts, soak and durable checkpoints
read-only, the stage 30 protocol changes through this checkout, both
original [wire sequences](../first-profile-evidence.md#ordinary-edit-at-0027)
and the [runner parity rows](../peer-api.md). All new evidence below
is under ignored `build/r33`. The runner source digest in the tested
journal is `eb1a063d33478760bc03c6ba193bd2928c8ac942ab63c695751e4833443298c0`.

- **Admission.** `probe.py` and `before.log` reproduced two fake copies
  when the restore was called update and its authority was removed.
  `changes` now rejects even a partial return of changed bytes to their
  backup under a different command. It keeps both calculated ranges on
  budget, backup and expectation refusals. A1 had accepted the A2+
  10,000 µs timeout. Checked its 12,500 µs minimum and the other
  exact [hold intervals](../../src/Profile.cpp) at and below the limit.
  A valid but incompatible family, and Arduino with IDF backend 1,
  previously passed dry run. The positive Arduino fixture uses backend 2.
  The mismatched combinations now fail before transport startup.
- **Uncertainty.** A callback could alter the intended payload in place
  and cause one copy before the readback failure. `frozen_call` isolates
  callback inputs and rejects changes. `final.log` shows zero copies.
  `test_partial_mutation_loses_framing` uses an in-memory endpoint.
  A short mutation write preserves the timestamped pending debit and
  backup, then closes without reading a stale prompt or sending anything
  else. Paused jobs share the original timeout through `job step`.
- **Observation.** The original runner accepted a stalled clock, wrong
  discovery identity, inconsistent driver state, missing progress,
  incorrect hold and altered counters that still increased. Rechecked
  those faults in `final.log`. `Runner.diagnostics` compares RX and TX
  deltas to protocol bytes, including LF before Windows translation,
  and checks callback time against command totals. The native fake
  excludes its fixed 1 ms polling increments. A slot without enough
  remaining time refuses further dispatch. The valid reference passed
  before and after the fixes.
- **Trace and replay.** `CampaignFake::startCampaign` observes each
  bus separately. `check_trace` verifies the line mask, staged unit,
  stage and copy addresses and ordered scratchpad and power callbacks
  between preimage and verification reads. `test_wire_and_staged_image`
  changes each independently while keeping the terminal counts. All
  five cases stop with the provisional debit. The summary identifies
  the workload and digest of the private records before finalization.
  Replay recomputes it and rejects a missing or changed summary.
  `test_bounded_journal` adds seed 3318, 32 insertions and 32
  truncations of a complete journal under the fixture's 8 MiB cap.

### Review verification

Used the Windows console interpreter and compiler versions in
[original local verification](#original-local-verification).
Checked the retained CMake flags and Python executable before reusing
the three build directories. Logs in this table are under `build/r33`.

| Scope | Results and reproduction |
| --- | --- |
| Native | Repeated the build, `run_host_tests.py`, compiled replay and ROM example commands above. Release, Debug with GCC analysis and Trap each passed 45/45, replay and example. See `*-build.log` and `*-verified.log`. No suppressions. |
| Focused | The four registered console and runner suites passed in `focus-ctest.log`. Ran `python scripts/test_hil.py build/a33/Release/console_host.exe` and repeated with `--fuzz`. Passed 21 campaign tests and two parser tests in `campaign.log` and `fuzz.log`. |
| Command line | Repeated the [page example](../bench-runner.md#try-a-simulated-soak) with a fresh `page-run`. Simulation and replay agreed on three samples and 3168 bytes, exit 0. Requiring live evidence returned 2. A 2048-byte minimum heap returned 3. Replaying the original `build/a33/page-run` with changed runner sources returned 4. See `cli.log` and `threshold.log`. |
| Packaging | Repeated `scripts/check_package.py build/r33/pack --offline` through the managed 6.1.19 installation and the isolated Release procedure above in `build/r33/client`. Verified both stored archive identities and 72 consumer and eight support members. Client 1/1 passed in `client.log`. No review change is exported. Rechecked the consumer files, Doxyfile and generator inputs for the retained Doxygen result. |
| Repository | `python scripts/test_check_promptset.py` passed 282 cases and registration controls in `prompt-tests.log`. Version metadata, both prompt checks, repository and whitespace checks passed. The two offline handoff commands retain exit 0 and 2 respectively, with hardware unauthorized. See `checks.log`. |
| Runtime limits | Compiled the revised host with the workflow's combined instrumentation flags. The executable probe still lacks MinGW libasan and libubsan. See `sanitized-host.obj` and `link-probe.log`. Linux sanitizer execution remains unverified. |

## Next action

Repeat compiled identity and loss checks through each SDK shell in 36 and 37 before using any campaign evidence.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {
    "28": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f",
    "30": "2c77ef9917e35a75dc36f2195a11adfbd123790b"
  },
  "reopened": null,
  "evidence": [
    {"reference": "2026-12-31 integrated review at 2c77ef9, runner, runner_fuzz and compiled handshake after a1fab13", "result": "PASS"},
    {"reference": "b4bd0e9 verify_console matching replay and rejection of 2f5a577 at the handshake", "result": "PASS"},
    {"reference": "b4bd0e9 host checks, runner, runner_fuzz and native replay, three new capture and replay regressions", "result": "PASS"},
    {"reference": "2026-12-31 open at b4bd0e9. Implementation review confirmation and two fixture builds", "result": "BLOCKED"},
    {"reference": "2026-12-31 reopening under stage 37, repeat the checks in Next action", "result": "NOT RUN"},
    {"reference": "build/r33/before.log, original false passes and changed payload resulting in one simulated copy at 5100174", "result": "FAIL"},
    {"reference": "build/r33/final.log, campaign.log and fuzz.log, corrected controls, 21 campaign and two parser tests", "result": "PASS"},
    {"reference": "build/r33/Release-verified.log, Debug-verified.log and Trap-verified.log, 45/45 each plus replay and example", "result": "PASS"},
    {"reference": "build/r33/cli.log, threshold.log, pack.log, client.log, prompt-tests.log and checks.log on the review diff", "result": "PASS"},
    {"reference": "build/r33/link-probe.log, combined Windows runtime libraries unavailable", "result": "BLOCKED"},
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
