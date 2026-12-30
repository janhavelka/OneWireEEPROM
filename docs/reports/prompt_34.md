# Prompt 34 — Review public API consistency and host evidence

| Field | Value |
| --- | --- |
| Stage | 34 |
| Status | PARTIAL |
| Revision | 9692f7bf41b82ef9a22ea03e3feffe1b7977f463 |
| Outputs | `audit-software` |
| Checks | BLOCKED |

## Evidence

On 2026-12-30 the two concurrent reviews and host retests passed on
the repaired diff. **The final archive check needs the AgentCore commit.**
The reviewed checkpoint was clean and one commit ahead of local
`origin/main` at `c2e1aeac70bf9f7bae5e7d569d796c0b195eb6e5`.
The selection repair changes shipped `examples/common/Console.cpp`
and `CHANGELOG.md`. The old archive cannot identify this diff.
The [candidate rule](../prompts/VERIFICATION.md#candidate-archive-identity)
requires a fresh pair. No other local finding remains open.

The earlier local work in `build/a34` included a handshake for
`c2e1aea` and working copies. Repeated the candidate checks at
`9692f7b` in fresh directories. Below, B denotes ignored `build/t34`,
X the separate `sources/t34` test directory, and P = X/pack.
The reviewed ten files changed since the checkpoint have digest
`1f8cd3d6f2ad47b5035c2a129b9c25d5ffbf9ac549dd921a209bba1e5f63f90a`.
The complete 14-file stage diff from `c2e1aea` has digest
`cabc708112e706642d39120b86eda355de556e2027a9c3487c33154d46e219b1`.
Both are SHA-256 over sorted UTF-8 repository paths, each followed
by NUL and the binary file SHA-256. Exclude only this report, its
index and progress. Compare these inputs before reusing either review.

### Inputs and scope

Read the producer prompts, reports and delivered code at the revisions
below. Checked later changes through HEAD, including the scalar refusal
fix in [27](prompt_27.md) at `436b816`, external fault and peer link
repairs in [28](prompt_28.md) at `4235737`, [29](prompt_29.md) packaging
plus the opt-in shells, [30](prompt_30.md) job and drain repairs at
`7f6d12c` and [33](prompt_33.md) admission, replay, clock and callback
checks at `c2e1aea`. No alternative prerequisite applies.

Compared the [peer matrix](../peer-api.md) and [parity rows](../prompts/PARITY.md)
with read-only Git objects for A `7c940041` (BringupCli, CommandContract),
E `104dd7e3` (BlockingMemory, MemoryHelpers, CLI and ConsoleOutput)
and M `af1aba71` (MB85RC, TypedMemory, CliStyle and DiagnosticCore).
Their clean checkouts were at `4f5e20ce`, `c5e3f61` and `d0df5e5`.
Only copied pinned sources entered the coexistence build.

| Scope | Implementation and checked behavior |
| --- | --- |
| Bounds and codecs | The exported [MemoryHelpers.h](../../include/OneWireEEPROM/MemoryHelpers.h) uses `nextUnit` in `checkSingleUnit`. `helperLimits`, `codecs` and `typedEdit` cover region origins, zero length, crossings at 7 and 31, overlap, explicit byte orders, signed and unsigned widths, bool, floating-point bits and unsupported encodings. `crc32Update` and buffer and device `crc32` give CBF43926h for the nine digits across splits. |
| Reads and comparisons | [Driver.h](../../include/OneWireEEPROM/Driver.h) and [Memory.cpp](../../src/Memory.cpp) route `read`, `readOnce`, `readByte`, `readValue`, `verify`, `verifyOnce` and CRC through `runRead`. `observe`, `one` and `helperReads` check callback order, zero copies, valid prefix, failed cleanup, unchanged scalar and checksum outputs, disagreement versus first mismatch and no third read. |
| Ordinary edits | `editWithHelper`, `helperWrites`, `helperMutationFailures` and `longFill` compare `write`, `update`, `writeVerify`, `writeOnce`, `writeByte`, `updateByte`, `writeValue`, `fill` and `fillVerify` through `runWrite`. Check one lease, full exposure, skip, preimage drift, protected neighbors, no replay after loss and separate verification, uncertainty and cleanup. No ordinary entry reaches protection, OTP or interrupted-copy recovery. |
| Command diagnostics | [Protocol.cpp](../../examples/common/Protocol.cpp) supplies `catalogue`, `findCommand` and `emitResult`. Compared all 43 names and 38 aliases in fresh native processes. Checked help, version, status, last, profile, settings, diag, set, color, verbose, discover, select, probe, init, recover, shutdown, read, text, find, strings, verify, crc, selftest, stress, watch, protection, lock, preview, job, xfer_stats, xfer_assert, xfer_reset, console and heap. Checked canonical JSON, sequence, counts and callback effects outside Runner. Preview without a plan and campaign reset refused. Passive commands and rejected maintenance produced no bus calls. |
| Maintenance | Update, fill, scratch, typed_demo, rw_suite, xfer_demo, stress_mix, randbench and restore all require exact route, profile, operation, owner ticket and generations in [Console.cpp](../../examples/common/Console.cpp). [Job.cpp](../../examples/common/Job.cpp) checks planned ordinary units, grant, expected images, deadline and lease. Both polling modes use `stepJob` and conditional `writeOnce`. `Session::readPreimage` compares the entire corroborated unit before skip or stage. One terminal belongs to the job and a separate acknowledgement to the step. `maintenance`, `approvedDemos`, `deniedPlan` and `test_paused_drift_and_restore_drift` check tail authority, repeat images, changed neighbors, no next copy, retained backup and prior debits. |

No new parity omission. Implicit I²C pointers, ACK polling, board WP,
confirmation-only writes, unchecked writes and automatic restore remain
excluded for the reasons in the matrix. The console uses explicit
ordinary plans. The runner exercises a fixed workload, not arbitrary
interactive commands. Multi-step demo plans use the DS2431 fixture.
The one-unit maintenance comparisons cover all three simulated routes.
The full callback matrix covers DS2431 A2+ and original DS24B33.
A1 has separate profile, power and slot tests. Unmarked originals
remain read-only. Overdrive, later profiles and an owner job integrated
with a product or TEDS are outside these results.

### Candidate and distribution

Windows x64, console Python 3.12.10, PlatformIO Core 6.1.19, MinGW GCC
15.1.0, CMake and CTest 4.0.1. Ran `python scripts/check_package.py P
--offline --candidate 9692f7bf41b82ef9a22ea03e3feffe1b7977f463`
before the API builds. Independently checked tar checksums, exact members,
LF bytes, MIT notices, generated revision, extraction and compact JSON hashes
against the commit. The following SHA-256 values apply **only to that commit**.

| Archive | Sorted names | Unpacked contents |
| --- | --- | --- |
| Consumer, 72 | `acdf2f5dc93dc6368ee1ef01d21178141b232856554f538eb25e97c488efd551` | `079618046f7fd247a758df560b338555d94b8ff85f45a38daea73e38f1f57390` |
| Test support, 8 | `a3208eefa4d6a323af0da04239123e4bf7bba12a1215d1cc54de3e855ff4ea7d` | `38c200e8dc5a2fb8c20747e873193663d0ec2cb7639ecee56a568d397ff3bd4e` |

- Built P/client alone first. Repeated [the distribution procedure](../distribution.md)
  with the isolated [package client](../../tests/package_client/CMakeLists.txt).
  Direct plus example, composed, separate fake, installed, relocated
  composed with fake and absent passed 1, 1, 2, 1, 2 and 1 CTests.
  Repeated these modes with the repaired second fixture. Reviewed compile
  databases, dependencies and 39 GNU maps across the runs. Each client
  and packed console map used the ten reviewed core objects from one
  provider. No checkout, SDK, sibling or test support in production.
  The UART owner bounds each service call to 64 input bytes, one poll
  and a drain of at most 256 bytes. The SDK service loop stays outside
  the synchronous driver. No new public API or library dependency.
- Ran `python scripts/test_distribution.py X/d --candidate-pack P
  --pio-cache CACHE --pio-worktree`, repeated as X/f after repair.
  Passed version bump and promotion, stale metadata, filters, dirty inputs,
  identity, registration, wrapper, no-fallback and composition checks.
  Used cached Native 1.2.1 and SCons 4.40801.0 with a disposable pinned
  Git worktree. Copied and Git clients reported `unverified`. Baseline
  and overdrive-disabled PlatformIO builds from P reported the commit.
  `verify_conflicts` rejected a second provider and mixed fake at configure
  time for both P and the fixture, with no driver built. Removing a
  required source or fake, leaking the fake, changing Version.h or
  swapping SourceRevision.h separately failed archive validation.
- [verify_console](../../scripts/test_distribution.py) links the packed
  example, driver and separate matching fake behind `console_host`.
  Only packed mode supplies linked `version()` and `sourceRevision()`.
  The workflow calls this check in `package` and `package-windows`.
  At `0.1.0-dev.1`, the initial A/B fixtures were `b90a936` and
  `4424641`. Repaired A/B were `9df96a8a12edba3580ce61221bde905f364439f0`
  and `2a921ccc19bef9069c98bd0a8309f133d40fbb88`. Only a non-shipped
  marker differed in Git. Name hashes matched, content hashes changed
  and repacking B reproduced both. Each matched handshake completed
  three samples and replay. Changing only the expected revision stopped
  at one passive version request with zero callbacks and zero samples.
  Rechecked the final runner against repaired A/B and P separately.
  X/working also passed the unverified pack, isolated client and example.
  The repaired fixtures and X/working supply no final commit identity.

### Local checks

Used the [stage 33 native commands](prompt_33.md#original-local-verification)
with MinGW Makefiles, strict conversion warnings as errors, exceptions
and RTTI off. For each configuration ran `cmake --build DIR --parallel 2`,
`python scripts/run_host_tests.py DIR -C CONFIG`, `rom_crc_example.exe`,
`python scripts/check_console_replay.py DIR/console_host.exe` and
`DIR/cross_profile.exe --full`. Logs below are under B.

| Check | Result |
| --- | --- |
| Release, Debug `-fanalyzer`, Debug `-fsanitize=undefined -fsanitize-undefined-trap-on-error` | PASS 45/45 each, example, replay and full sweeps, final runs in `host-*.log`. |
| `python scripts/prepare_native_client.py X/peers --peers ..` and the [external procedure](prompt_28.md#reproduce) | PASS 5/5 copied coexistence. Replaced the isolated library with P/client/OneWireEEPROM and the matching fixture files from P/TestSupport. `--suite client` passed 4/4 in each mode including symbol checks, 14 portable headers separately and together and both full sweeps. Repaired B fixture repeated Release 4/4. See `ext-*.log` and `repaired/`. |
| [Fault table](../../tests/support/CrossProfileCases.h) and [caller](../../tests/test_cross_profile.cpp) | PASS 94,591 ordinary and 5,574 diagnostic injections per full run. Changed only DS2431 expected write CRC 49h to 48h in an isolated copy. Exit 1 with 13,297 failures, restored exit 0. For two bytes at 31, lost second completion yielded Timeout detail −7, clean unlock, one verified byte, one confirmed and one possible copy and full uncertainty at 32. Explicit, update, writeVerify, both fills and typed write had identical effects and 1,273 row or 999 page callbacks. See `corrupt.log` and `partial.log` and repeats under `repaired/`. |
| `python scripts/test_hil.py DIR/console_host.exe` and `--fuzz` | PASS 24 campaign and two parser tests. `scripts/hil.py` templates row, page and shared passed dry run, native fake and replay. Replay requiring live evidence rejected with exit 2. Independently setting free_min 901, largest_min 513 or queue_max 1 gave exit 3, zero samples and no programming or recovery on all routes. Heap drop 24 passed at 24 and failed at 23. See `thresholds.log`, `campaign.log` and `fuzz.log`. |
| Negative controls | PASS. Removing write-page or changing update risk in an isolated command table failed `test_maintenance_spellings_and_polling`. Removing the expected image from job storage failed the paused StalePreimage assertions. Positive controls passed. See `aliases.log`, `catalogue.log`, `challenge.log` and `maps-verified.log`. |
| Documentation and registration | PASS `python scripts/check_doxygen.py` in the fresh copied inputs, Doxygen 1.13.2, 15 headers, 835 declarations, links and negative controls. `test_check_idf.py` 9 and `test_check_arduino.py` 10 passed. Workflow YAML and both package invocations parsed locally. `generate_version.py check` passed. `hil.py --plan` returned 0 and `--check-software` correctly returned 2. |

## Review

Reread the complete [assignment](../prompts/34_audit-software.md) against
the integrated diff. Two fresh, independent read-only reviewers ran
concurrently on `c2e1aea..9692f7b`. Both independently rechecked the
ten-file delta, including the final `hil_campaign.py` blob `2c41e87`.
They used direct GCC builds after Ninja compiler detection stalled.

**Source and requirements.** Verified local manufacturer PDFs against
the [register](../references/sources.json) and revision histories.
[DS2431 Rev 16](../first-profile-evidence.md#source-and-applicability)
pp. 3–4, 6–16, 19–22 and original DS24B33 Rev 6 pp. 3–4, 7–17,
20–22 support the [literal trace](../first-profile-evidence.md#ordinary-edit-at-0027).
Recomputed ROM CRCs 57 and 28, write CRCs 49 49 and 9C 6F and DS2431
read scratchpad CRC 6E 1E. DS24B33 has no read scratchpad CRC.
Require fresh Match ROM, address and E/S 07 or 1F, uninterrupted
profile hold, safe release, completion and paired full-unit readback.
The source reviewer independently changed 9C to 9D and got 3,136
failures, then zero restored. All 138 maintenance checks across 23
spellings, both polling modes and three routes passed, as did 21
unresolved lookup probes after repair. No source disagreement.

**Implementation and consumer.** The second reviewer compared 114
alias pairs including callback traces and reproduced two false reports.
I reproduced both and retested the fixes.

- A refused selection on port 1 returned the previously selected port 0
  ROM and profile beside port 1. `Console::dispatch` now starts explicit
  lookups independently and clears partial owner output on failure.
  `diagnostics` checks select and target, zero traffic and the original
  selection on subsequent status. Both reviewers checked continued reads.
- A monotone 1,000-byte queue peak passed three samples despite 1,453-byte
  records. `Runner.exchange` bounds each whole reply with LF normalization.
  `Runner.diagnostics` compares the reported peak with prior records.
  The first change masked a known loss in `test_limits_counters_and_first_failure`.
  Restored loss priority, reran the suites and both reviews. A 1,000-byte
  limit now fails. Underreported telemetry with a sufficient limit is
  inconclusive. Both stop at zero samples. LF and CRLF passed at 1,453
  and failed at 1,452. See `queue-before.log` and `queue-after.log`.
  The reviewer also verified a different synthetic prerelease with the
  revised packed harness. Checkout identities stay synthetic.

Rebuilt the original host sources at `c2e1aea` and reproduced the
checkpoint findings. A second grant changed borrowed images during
pause, a stale ticket survived reconfiguration and another port inherited
the displayed threshold. `CampaignFake::configure` rejects replacement
until collection. `ConsoleFake::authorize` and `maintenanceHook` bind
the original target. Status, settings and diag distinguish active from
staged threshold. See `before-authority.log`, `after-authority.log`,
`test_grant_cannot_replace_borrowed_images` and `reconfiguredPort`.
These additional refusals preserve the producer contracts. Earlier
archive and SDK results remain historical at their recorded revisions.

## Next action

AgentCore owns Git writes. Resume **34** on the committed repairs.
Check the digests above. Run the exact pack command with the new full
HEAD and a fresh P, both isolated clients, variants, conflict and
negative tests, external sweeps and the distribution command in a new
directory. Refresh both sets of fingerprints, the structured archive,
index and progress together. Only then hand off to 35.

MinGW lacks libasan and libubsan. Instrumented objects compiled and
`nm` found runtime references. Linked runtime checks need the Linux
sanitizer job. Online PlatformIO manifest validation and Linux/Windows
archive comparison remain unverified. Under D052 no remote native,
native-debug, sanitizer, runner, package, package-windows, doxygen or
SDK job was dispatched or polled. Retain all merge and release gates.

No SDK results for this revision. Stages 36 and 37 own IDF and Arduino
shell identity and target checks. No ports, bench grants, physical
timing, power qualification, physical assignments, dependent physical
audit or independent interoperability evidence were supplied.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {
    "27": "37214efa31c2b66425ec47ebf21103cc80d7caf2",
    "28": "a7cbc8d6703ca05e86984bc02a5c8b9e3add1cd8",
    "29": "12335b1f7c5add1c364b06b810e20fffc6626962",
    "30": "217a83233e8b99f36f47c6dc468ade7c81d0ea32",
    "33": "5100174a5af054fa447e8fb16d9a91f833258346"
  },
  "reopened": null,
  "evidence": [
    {"reference": "build/t34/pack.log, clients.log, verify.log and distribution.log at 9692f7b", "result": "PASS"},
    {"reference": "build/t34/queue-before.log and mixed port and ROM on 9692f7b", "result": "FAIL"},
    {"reference": "build/t34/host-*.log final runs, ext-*.log, campaign.log, fuzz.log, thresholds.log and queue-after.log", "result": "PASS"},
    {"reference": "build/t34/retest-distribution.log, final-verify.log, challenge.log, aliases.log, maps-verified.log and repaired/ on fixtures", "result": "PASS"},
    {"reference": "Two concurrent scopes and independent retests in Review", "result": "PASS"},
    {"reference": "build/t34/repack-guard.log rejected stale HEAD for changed shipped files. Await AgentCore commit", "result": "BLOCKED"},
    {"reference": "build/t34/instrument.log and repaired/instrument.log, runtime libraries absent", "result": "BLOCKED"},
    {"reference": "Remote jobs deferred under OWE-D052, online CLI, SDK and physical verification", "result": "NOT RUN"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
