# Prompt 34 — Review public API consistency and host evidence

| Field | Value |
| --- | --- |
| Stage | 34 |
| Status | COMPLETE |
| Revision | 2c77ef9917e35a75dc36f2195a11adfbd123790b |
| Outputs | `audit-software` |
| Checks | PASS |

## Evidence

### Integrated checks on 2026-12-31

PlatformIO 6.1.19, `python scripts/check_package.py P --offline --candidate SHA`
at the report revision, 82 consumer files (identity below) and 12 native
support files. Support SHA-256 in member and content order follows.

- `34489cb8ff1a9e43a1b4370fbf4fcc84c40c9c2dc9298135abb27f11154b2441`
- `061f08d3cf5159a801cb0a722985c456f00e63d21d41aaa9b1866d229f677638`

The lead ran `scripts/test_distribution.py OUT --candidate-pack P --pio-cache CORE --pio-worktree`.
The candidate and same-version fixtures passed. Online CLI manifest
validation and hosted jobs remain outside this offline result (D052).

`verify_console` matched both 0.1.0-dev.1 fixtures (`7591517` and
`b0a73d4`) and HEAD, then rejected crossed revisions before traffic.
The [host runs](prompt_30.md) repeat helper parity, alias and job paths,
soak refusals, corrupted traces, partial writes and pause/restore faults.
The isolated client and fake, composition, relocation, one-provider
maps and conflict controls passed. SDK and physical gates are separate.

### Earlier retest at b4bd0e9 on 2026-12-31

The repaired console and runner replace the earlier integrated verdict.
The lead verified native replay, both fuzzers and the maintenance
suites. At `2f5a577` `cross_profile --full` had 94,591 ordinary and 5,574
diagnostic cases with zero failures. The independent native client
passed 4/4 under each sanitizer. See [35](prompt_35.md) for the focused
extracted client builds. Full fixture checks remain open.

### Candidate archives

The lead ran `python scripts/check_package.py P --offline --candidate SHA`
with PlatformIO 6.1.19 on clean Windows `b4bd0e9`. SHA-256 identities
from the two generated records follow.

| Archive | Sorted members | Unpacked contents |
| --- | --- | --- |
| Consumer (79) | `dae8968a5811a733c9b7c44b2652ed51d40b4b6dfb9bab6c0fd2a06e5d53902d` | `4985a0dc57810b82ae22c87d0c636e93926838977855198ee25919dc284a4807` |
| Native support (12) | `34489cb8ff1a9e43a1b4370fbf4fcc84c40c9c2dc9298135abb27f11154b2441` | `173793f1cf24bbdf71b6561b81a20048b83c9d0fe15549f288b50c9e3fffdba5` |

CLI manifest validation was NOT RUN. The distribution result is
pending, so the structured archive stays open.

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

Previous report revision `c9c24b4861249d452a976ad922e1c0d1f83110e1`. Earlier results
apply only to their recorded revisions.

**Reopened 2026-12-31.** The stage 30 and 33 changes invalidate the integrated console, final
accounting and package verdict. The fingerprints at `c9c24b4` below
remain historical. The current archive and verdict are open.
The prior results below describe the earlier revision. See the
[stage 37 dispositions](prompt_37.md#dispositions).

### Final host candidate

On 2026-12-31 the `audit-software` review retested the shared console,
runner and external consumers at `c9c24b4`. The [final review](#final-independent-review)
resolves the open review of the manual-step accounting at `a302880`
and the additional findings below. The software audit is complete.
The product verdict remains partial. Hardware and the downstream
handoff reviews remain open.

Before repeating the API tests, ran
`python scripts/check_package.py build/z34/pack --offline --candidate
c9c24b4861249d452a976ad922e1c0d1f83110e1` using PlatformIO Core 6.1.19.
Verified the inventories and extracted bytes against Git. Compared
with the preceding `68a4f6d` pair. Only the generated revision header
and separate support identity file changed.

| Archive at `c9c24b4` | Sorted names SHA-256 | Unpacked contents SHA-256 |
| --- | --- | --- |
| Consumer, 72 | `acdf2f5dc93dc6368ee1ef01d21178141b232856554f538eb25e97c488efd551` | `c1ededa70afd266f70e63a32b4d380f95b4b5bd928bdf6633bf101ca48916729` |
| Test support, 8 | `a3208eefa4d6a323af0da04239123e4bf7bba12a1215d1cc54de3e855ff4ea7d` | `9a364d3680fe9881bd68fa9b3fbd63e9352be1ee3c28b23fbe4b88445c5c9c18` |

The following checkpoints retain the earlier evidence and failed
controls. An old test using `82c52cf` after HEAD advanced to `ad53756`
stopped at the revision guard. Rebuilt and verified matching packages
for the subsequent candidates. No credit is taken from the stale run.

### Checkpoint archives

Ran `python scripts/check_package.py X/pack --offline --candidate
485a5b801894e18797cf018492708763dfeeaace` with PlatformIO 6.1.19
before the new API checks. Here X is the separate `sources/r34`
directory and logs are under ignored `build/r34`. Compared both
archives, extracted files and compact JSON fingerprints with Git
and rechecked the prior pair in `sources/v34`. Only the generated
revision fields changed. Both packages exclude the runner, its guide
and its tests.

| Archive at `485a5b8` | Sorted names SHA-256 | Unpacked contents SHA-256 |
| --- | --- | --- |
| Consumer, 72 | `acdf2f5dc93dc6368ee1ef01d21178141b232856554f538eb25e97c488efd551` | `f2e48d0fa508ac4aed7b073a261125a92287a3caac07d0a96f8b290c964a2e72` |
| Test support, 8 | `a3208eefa4d6a323af0da04239123e4bf7bba12a1215d1cc54de3e855ff4ea7d` | `9d8b447e520d17c35c6618beae231168f1332bc31234873c2ac45ef75b5ff21e` |

Tested the isolated consumer first, then the separate fake, installed
and relocated clients, selection variants, PlatformIO native builds
and negative controls below. Verified every generator input, marker-only
delta, repack and isolated client against the retained stage 29
fixtures `aa64af3` and `b74ab91` before rebuilding from those artifacts.
The prior generator run remains applicable. Checked 27 link maps,
including the six from the final packed handshake rerun, against the
ten core sources. All used one provider. Mixed support and second
providers failed before building. See `verify-old.log`, `verify.log`,
`clients.log`, `variants.log`, `distribution.log` and `maps.log`.

### Previous candidate

On 2026-12-31 the `audit-software` review verified the committed repairs
at `0dead0e` with freshly packed consumer and test-support archives.
The portable API, shared console and offline runner passed the host
checks below. The product verdict remains partial. The tests cover
standard-speed DS2431 and original DS24B33 fakes. Target and bench
qualification remain open.

On 2026-12-30 the two concurrent reviews and retests covered the diff
on top of `9692f7bf41b82ef9a22ea03e3feffe1b7977f463`. The repair changed
shipped `examples/common/Console.cpp` and `CHANGELOG.md`. The packer
correctly refused to label those bytes with the old SHA.
On resume, checked the full stage diff from local `origin/main`
(`c2e1aeac70bf9f7bae5e7d569d796c0b195eb6e5`) and the clean checkout.
Both recorded review digests matched. The ten files changed since
`9692f7b` have digest
`1f8cd3d6f2ad47b5035c2a129b9c25d5ffbf9ac549dd921a209bba1e5f63f90a`.
The complete 14-file stage diff from `c2e1aea` has digest
`cabc708112e706642d39120b86eda355de556e2027a9c3487c33154d46e219b1`.
Both are SHA-256 over sorted UTF-8 repository paths, each followed
by NUL and the binary file SHA-256. Exclude only this report, its
index and progress. The two independent reviews cover that committed diff.
Compared both extracted trees with the repaired fixture `2a921cc`.
Only `SourceRevision.h` and `TestSupportIdentity.cmake` differed.
See `build/v34/inputs.log`. Earlier logs remain in `build/t34` and
`build/a34`. Below, B denotes ignored `build/v34`, X the separate
`sources/v34` test directory, and P = X/pack.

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
--offline --candidate 0dead0e4d67fcd4d4a565aad93001e34c46cd158`
before the API builds. Independently checked tar checksums, exact members,
LF bytes, MIT notices, generated revision, extraction and compact JSON hashes
against the commit. The following SHA-256 values apply **only to that commit**.

| Archive | Sorted names | Unpacked contents |
| --- | --- | --- |
| Consumer, 72 | `acdf2f5dc93dc6368ee1ef01d21178141b232856554f538eb25e97c488efd551` | `f4a1ee8206c6defbacd0d31714155de151f0316a12794dfe3fb3cb5a902fec66` |
| Test support, 8 | `a3208eefa4d6a323af0da04239123e4bf7bba12a1215d1cc54de3e855ff4ea7d` | `15eaefae1feb9c5a5aa1382bc302f67a79dd5e152435391c91a425cf6b5dd3e0` |

The [candidate procedure](../prompts/VERIFICATION.md#candidate-archive-identity)
gave the same member lists as on 2026-12-30 at `9692f7b`. That earlier
commit's content hashes were `079618046f7fd247a758df560b338555d94b8ff85f45a38daea73e38f1f57390`
and `38c200e8dc5a2fb8c20747e873193663d0ec2cb7639ecee56a568d397ff3bd4e`.

- Built P/client alone first. Repeated [the distribution procedure](../distribution.md)
  with the isolated [package client](../../tests/package_client/CMakeLists.txt).
  Direct plus example, composed, separate fake, installed, relocated
  composed with fake and absent passed 1, 1, 2, 1, 2 and 1 CTests.
  Explicitly disabled overdrive passed 1/1. Enabling it failed at both
  configuration and compilation. Reviewed compile databases, dependencies
  and 21 GNU maps across the candidate, control and fixture runs. Each client
  and packed console map used the ten reviewed core objects from one
  provider. No checkout, SDK, sibling or test support in production.
  The UART owner bounds each service call to 64 input bytes, one poll
  and a drain of at most 256 bytes. The SDK service loop stays outside
  the synchronous driver. No new public API or library dependency.
- Ran `python scripts/test_distribution.py X/f --candidate-pack P
  --pio-cache CACHE --pio-worktree`.
  Passed version bump and promotion, stale metadata, filters, dirty inputs,
  identity, registration, wrapper, no-fallback and composition checks.
  Used cached Native 1.2.1 and SCons 4.40801.0 with a disposable pinned
  Git worktree. Copied and Git clients reported `unverified`. Baseline
  and overdrive-disabled PlatformIO builds from P reported the commit.
  `verify_conflicts` rejected a second provider and mixed fake at configure
  time for both P and the fixture, with no driver built. Repeated both
  rejections with the relocated install and composed client. Removing a
  required source or fake, leaking the fake, changing Version.h or
  swapping SourceRevision.h separately failed archive validation.
- [verify_console](../../scripts/test_distribution.py) links the packed
  example, driver and separate matching fake behind `console_host`.
  Only packed mode supplies linked `version()` and `sourceRevision()`.
  The workflow calls this check in `package` and `package-windows`.
  At `0.1.0-dev.1`, the new A/B fixtures were
  `aa64af3f00f57a469340c24ac37574457c8f142d` and
  `b74ab910e05e12c09d1139128f7a86623907fca9`. Only a non-shipped
  marker differed in Git. Name hashes matched, content hashes changed
  and repacking the second fixture reproduced both identities. Each
  matched handshake (both fixtures and the candidate) completed three
  samples and replay.
  Changing only the expected revision stopped each at one passive
  version request with zero callbacks and zero samples.
  X/working also passed the unverified pack, isolated client and example.
  The earlier `9df96a8` and `2a921cc` handshakes remain fixture evidence.

### Local checks

At `0dead0e` used the [stage 33 native commands](prompt_33.md#original-local-verification)
with MinGW Makefiles, strict conversion warnings as errors, exceptions
and RTTI off. For each configuration ran `cmake --build DIR --parallel 2`,
`python scripts/run_host_tests.py DIR -C CONFIG`, `rom_crc_example.exe`,
`python scripts/check_console_replay.py DIR/console_host.exe` and
`DIR/cross_profile.exe --full`. Logs below are under B.

| Check | Result |
| --- | --- |
| Release, Debug `-fanalyzer`, Debug `-fsanitize=undefined -fsanitize-undefined-trap-on-error` | PASS 45/45 each, example, replay and full sweeps, final runs in `host-*.log`. |
| `python scripts/prepare_native_client.py X/peers --peers ..` and the [external procedure](prompt_28.md#reproduce) | PASS 5/5 copied coexistence. In X/native used P/client/OneWireEEPROM and the matching fixture files from P/TestSupport. `--suite client` passed 4/4 in each mode including symbol checks, 14 portable headers separately and together and both full sweeps. See `ext-*.log`. |
| [Fault table](../../tests/support/CrossProfileCases.h) and [caller](../../tests/test_cross_profile.cpp) | PASS 94,591 ordinary and 5,574 diagnostic injections per full run. Changed only DS2431 expected write CRC 49h to 48h in an isolated copy. Exit 1 with 13,297 failures, restored exit 0. For two bytes at 31, lost second completion yielded Timeout detail −7, clean unlock, one verified byte, one confirmed and one possible copy and full uncertainty at 32. Explicit, update, writeVerify, both fills and typed write had identical effects and 1,273 row or 999 page callbacks. See `corrupt.log` and `partial.log`. |
| `python scripts/test_hil.py DIR/console_host.exe` and `--fuzz` | PASS 24 campaign and two parser tests. `scripts/hil.py` templates row, page and shared passed dry run, native fake and replay. Replay requiring live evidence rejected with exit 2. Independently setting free_min 901, largest_min 513 or queue_max 1 gave exit 3, zero samples and no programming or recovery on all routes. Heap drop 24 passed at 24 and failed at 23. See `thresholds.log`, `campaign.log` and `fuzz.log`. |
| Packed console with `--campaign` outside Runner | PASS. Sent each of 23 maintenance spellings for byte 39 in manual and automatic mode on row, page and shared routes. All 138 matched canonical results, full staged images, read offsets and callback traces, with one terminal per accepted sequence. Each of 69 wrong-profile controls returned `UnsupportedProfile` with zero calls. See `packed-routes.log`. |
| Negative controls | PASS. Removing write-page or changing update risk in an isolated command table failed `test_maintenance_spellings_and_polling`. Removing the expected image from job storage failed the paused StalePreimage assertions. Positive controls passed. See `aliases.log`, `catalogue.log`, `challenge.log` and `maps-final.log`. |
| Documentation and registration | PASS `python scripts/check_doxygen.py` in the fresh copied inputs, Doxygen 1.13.2, 15 headers, 835 declarations, links and negative controls. `test_check_idf.py` 9 and `test_check_arduino.py` 10 passed. Workflow YAML and both package invocations parsed locally. `generate_version.py check` passed. `hil.py --plan` returned 0 and `--check-software` correctly returned 2. |
| Repository | PASS `python scripts/test_check_promptset.py` (282 cases and registration, inventory and reference controls), `python scripts/check_promptset.py` with and without `--next`, `python scripts/check_repository.py`, `git diff --check` and `git diff --cached --check`. |

## Review

Full prompt rechecked on 2026-12-31 against the integrated tree.
The source review at `b4bd0e9` and the implementation review through
`a1fab13` closed the timing, rollback and lost diagnostic findings.
See [33](prompt_33.md) for the runner retests.

The original API, preimage and refusal checks still apply to unchanged
helper and console logic. The integrated suites and candidate controls
above retest shared binding changes and resolve the remaining host gaps.

### Prior review at b4bd0e9

The requirements reviewer accepted `b4bd0e9` after the timing and
refusal retests. At `2f5a577` the implementation reviewer confirmed
rollback, timing and debit repairs, rejection of an injected Version.h,
indirect source overrides and a missing `owner_headers.cpp`. Native
decode failures still lost bytes. See the [three runner fixes](prompt_33.md#runner-confirmation)
and the remaining pipe diagnostic limit. The second verdict followed at `a1fab13`.

### Earlier findings through 2026-12-31

Reread the complete [assignment](../prompts/34_audit-software.md) against
the integrated diff. Two fresh, independent read-only reviewers ran
concurrently on `c2e1aea..9692f7b`. Both independently rechecked the
ten-file delta, including the final `hil_campaign.py` blob `2c41e87`.
They used direct GCC builds after Ninja compiler detection stalled.
On 2026-12-31, checked both scopes against the digests above and
replayed 12 final synthetic transcripts from `build/a34-src2` and
`build/a34-cli2` with the committed runner. All reproduced the original
outcome, reason and sample count (`build/v34/reviews.log`). This
preserves the independent reviews of the repairs. The new archive
checks cover the identities generated from the committed candidate.
The original finding and retest logs below are in `build/t34`.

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

### Independent checkpoint review

On 2026-12-31 checked the stage diff against `c2e1aea` and the
records-only checkpoint `485a5b8`. The original two scope digests
matched and all 12 synthetic replays reproduced their outcomes, sample
counts and reasons before the new repair. See `build/r34/inputs.log`
and `reviews.log`. Rebuilt the original host and reproduced the mixed
selection, grant replacement, stale ticket, port threshold and queue
errors. The checkpoint passed the same probes in `reproduce.log`.

The DS2431 manual scratch step queued an 841-byte acknowledgement
and a 911-byte job result before any drain. With both limit and
reported peak set to 1,500 bytes the runner accepted the run, including
restore. The console actually needed 1,752 bytes. The working change to
[Runner.exchange](../../scripts/hil_campaign.py) counts all records in
one dispatch, normalizing each line ending to LF. `Runner.diagnostics`
uses the peak from prior dispatches. The [runner guide](../bench-runner.md)
and `test_manual_step_queue_includes_both_records` in
[test_hil.py](../../scripts/test_hil.py) cover this case.

The three changed files above have digest
`3481b242251a207748ea7cd5929164621ecc9e48b26f43b41509b2d214317744`
using the path and content procedure above. The other changes are the
report, index and progress. The two previous reviews cover the original
repairs. At this checkpoint the campaign verdict still required independent
review. The following self-checks preceded the final independent passes.

- **Protocol and source.** Traced `jobControl` through `advance` and
  `stepJob`. In [Console.cpp](../../examples/common/Console.cpp)
  `dispatch` publishes the step acknowledgement then calls `terminal`
  before [console_host](../../tests/console_host.cpp) can drain.
  Direct packed checks matched each sequence and callback effect.
  With single-digit sequences the two records occupied 840 + 910 bytes.
  Automatic polling emitted just the 910-byte job result. The full
  runner scenario uses two-digit sequences. Both results agree with
  the observed counter deltas and peaks.
- **Runner and consumer.** The new test failed on the checkpoint runner
  with a false completion and passed after repair. With LF and CRLF,
  the exact peak passed. One byte below it stopped at the step with
  the backup and first debit retained. With a higher limit and a false
  diagnostic peak, the run stopped at the diagnostic before restore.
  Replayed complete and limited runs on row, page and shared routes.
  Page and shared peaked at 2,238 bytes during a full read.
  The earlier runner's journal was refused unchanged. See
  `final/red.log`, `final/green.log`, `pair-after.log` and `final/direct.log`.

The changed runner digest invalidates old transcripts for current replay.
The 12 original review replays remain historical. Repeated the packed
checks with the working runner. Each of the two fixtures and checkpoint
completed three samples and replayed all 31 exchanges. Swapping the
expected revision stopped after one passive request with zero callbacks.
All six traces matched their pre-repair controls. See `final-packs.log`.

Repeated the external tests in Release, analyzer and trap modes (4/4
each), copied peer coexistence (5/5), full host Release sweep and
the damaged and restored CRC run. The same 13,297 failures returned
to zero. All 12 two-byte partial-write comparisons matched. Removing
the full-unit expectation failed the paused preimage test. Verified
43 commands and 38 aliases, 138 accepted maintenance cases and 69
wrong-profile refusals outside Runner. See `ext-*.log`, `host-release.log`,
`corrupt.log`, `partial.log`, `challenge.log`, `catalogue.log` and
`packed-routes.log`.

With the working change, `python scripts/test_hil.py DIR/console_host.exe`
and `--fuzz` passed 25 campaign and two parser tests. Repeated the
three native templates, dry runs, replay, rejection of live claims and
nine threshold failures with zero samples. See `final/campaign.log`,
`final/fuzz.log` and `final/thresholds.log`. Repeated
`python scripts/run_host_tests.py DIR -C CONFIG` and
`python scripts/check_console_replay.py DIR/console_host.exe` on
the fresh Release build and the two unchanged Debug builds in
`build/v34`. All three passed 45/45 and replay. Retained the Debug
full sweeps after checking their inputs. See `final-*.log` and
`final/inputs.log`.

Repeated the repository checks above, including the 282 prompt tests,
version metadata and both offline handoff commands. The software
handoff remains pending and hardware unauthorized. Doxygen checked
15 headers and 835 declarations. The IDF and Arduino checker suites
passed 9 and 10 tests respectively. These are host checks.

### Final independent review

Two concurrent reviews derived console occupancy from the formatter,
queue and native drain, and separately checked the consumer's verdict,
replay and restoration against the `485a5b8..a302880` change. The
interrupted `665eb92` tree was identical to `a302880`. Both confirmed
the manual reply pair and reproduced an acceptance error for nonzero
queued bytes on the next serialized diagnostic. The caller review
also exposed impossible initial transfer counts and a peak formed by
adding two separate exchanges.

- [Console.cpp](../../examples/common/Console.cpp) enqueues the
  acknowledgement and completed job together before drain. The
  841-byte sequence 17 acknowledgement plus 911-byte sequence 16
  terminal needs 1752 queue bytes. LF and translated CRLF give the
  same charge. At the exact limit the run completes. At 1751 the row
  stops with one pending debit and its backup, before any restore.
  The page and shared cases pass at 2238 and stop at 2237.
- `82c52cf` checks the drained state and exact byte deltas against
  full dispatches. A fresh native run starts at transfer epoch 1
  with all eight counts zero. A persistent endpoint can have prior
  traffic. Its initial peak is bounded by the larger of the prior
  feasible queue and observed version reply, within 12288 bytes.
  Later peaks track the maximum. Replayed constant RX and TX
  offsets, peak drift and fabricated initial copies and failures.
  The runner stopped before the first sample or further mutation.
- Concurrent follow-up reviews checked the changed accounting and
  the IDF caller. A well-formed padded terminal could exceed the
  actual formatter capacity. `68a4f6d` enforces 6142 JSON bytes
  plus LF with space for the trailing NUL. Each terminal is checked
  separately. Both newline encodings pass at the limit and fail one
  byte over. Two maximum records consume 12286 queue bytes.
- The [IDF review](prompt_36.md) found a stale connector hint after
  failed teardown. The fix at `68a4f6d` withholds the hint when
  revalidation fails. Fresh independent source and caller checks
  of `ad53756..68a4f6d` agreed on both fixes. Both also identified
  the startup gap. Inserting a width-preserving 0 or 1 for the
  first null hint used to complete three samples. `c9c24b4`
  requires null at startup. Both values now stop after `version`
  and `diag`, and both still pass on the selected route. This
  diagnostic never establishes ROM identity.

### Final local checks

Local outputs for these checks are under ignored `build/z34` for
packages and isolated clients and `build/z36` for native suites.
Used Python 3.12.10, MinGW GCC 15.1.0, CMake and CTest 4.0.1.

- Passed `scripts/test_distribution.py --candidate-pack` with the
  two independent marker revisions `f9ec3ab` and `3389085` and
  `0.1.0-dev.1` throughout. Each of the three matching packed
  handshakes completed. Each same-version swap stopped at `version`
  with zero dispatches. Direct 1/1, composed with the matching fake
  2/2 and installed after relocation 2/2 passed. The three client
  and 14 fixture maps selected ten core objects from one provider
  each. Rejected mixed support and second providers before build.
  Repeated disabled selection, unavailable overdrive, prerelease
  mismatch, omitted sources, leaked support and changed identity.
- Used `verify_git_consumer` in a disposable local fixture with
  cached Native 1.2.1 and SCons 4.40801.0. The Git baseline and
  disabled clients reported `unverified`. Both packed clients
  reported the candidate. Each compile database contained the ten
  intended sources and one external main.
- `scripts/run_host_tests.py` passed 45/45 in Release, Debug with
  `-fanalyzer` and Debug with undefined-behavior traps. Replayed
  the console and ROM example in each. The full cross-profile
  runs each passed 94,591 ordinary and 5,574 diagnostic cases.
  The isolated archive client passed 4/4 in each configuration.
  The separate three-library fixture passed 5/5. Damaging the
  expected trace produced 13,297 failures and restoring it gave
  zero. In 12 partial-write comparisons the failed second completion
  retained one verified byte, one confirmed and one possible copy.
  Each helper matched the explicit 1273 row or 999 page calls.
- All 43 commands and 81 spellings matched the native catalogue.
  Checked 46 accepted and 23 wrong-profile maintenance cases per
  route in the packed engine. Repeated the omitted preimage, changed
  risk and missing alias controls. The 28 campaign and two framing
  tests passed. Each of three soak fixtures passed its control and
  stopped before sampling on the three heap or queue violations.
  Offline replay cannot substitute for a live run.
- Version metadata, the IDF and Arduino checker suites, prompt and
  repository checks passed, including 282 prompt and resume cases.
  `hil.py --plan` succeeded and
  `hil.py --check-software` returned the expected pending result
  (2). The downstream campaign remains unavailable.

## Next action

Use the tested pair for 35. Keep both SDK reviews and physical qualification separate.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {
    "27": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f",
    "28": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f",
    "29": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "30": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "33": "2c77ef9917e35a75dc36f2195a11adfbd123790b"
  },
  "reopened": null,
  "evidence": [
    {"reference": "2026-12-31 integrated review at 2c77ef9, candidate verify_console, provider controls and integrated host suites", "result": "PASS"},
    {"reference": "b4bd0e9 verify_console matching replay and rejection of 2f5a577 at the handshake", "result": "PASS"},
    {"reference": "b4bd0e9 host checks, console, runner, both fuzzers, replay and offline archive identities", "result": "PASS"},
    {"reference": "2026-12-31 open at b4bd0e9. Final implementation review and isolated distribution checks", "result": "BLOCKED"},
    {"reference": "2026-12-31 reopening under stage 37, repeat the checks in Next action", "result": "NOT RUN"},
    {"reference": "build/t34/pack.log, clients.log, verify.log and distribution.log at 9692f7b", "result": "PASS"},
    {"reference": "build/t34/queue-before.log and mixed port and ROM on 9692f7b", "result": "FAIL"},
    {"reference": "build/t34/host-*.log final runs, ext-*.log, campaign.log, fuzz.log, thresholds.log and queue-after.log", "result": "PASS"},
    {"reference": "build/t34/retest-distribution.log, final-verify.log, challenge.log, aliases.log, maps-verified.log and repaired/ on fixtures", "result": "PASS"},
    {"reference": "Two concurrent scopes and independent retests in Review, 12 final replays in build/v34/reviews.log", "result": "PASS"},
    {"reference": "build/t34/repack-guard.log rejected stale HEAD. Both review digests match 0dead0e in build/v34/inputs.log", "result": "PASS"},
    {"reference": "build/v34/pack.log, verify.log, clients.log, variants.log, distribution.log and maps-final.log on 0dead0e", "result": "PASS"},
    {"reference": "build/v34/host-*.log, ext-*.log, corrupt.log, partial.log and challenge.log", "result": "PASS"},
    {"reference": "build/v34/packed-routes.log, aliases.log, catalogue.log, thresholds.log, campaign.log and fuzz.log", "result": "PASS"},
    {"reference": "build/v34/api.log, prompt-tests.log, repository.log and offline handoff checks in Local checks", "result": "PASS"},
    {"reference": "build/v34/instrument.log, MinGW libasan and libubsan absent", "result": "BLOCKED"},
    {"reference": "build/r34/inputs.log, reviews.log and reproduce.log before the additional repair", "result": "PASS"},
    {"reference": "build/r34/pack.log, verify-old.log, verify.log, clients.log, variants.log, distribution.log and maps.log on 485a5b8", "result": "PASS"},
    {"reference": "build/r34/ext-*.log, corrupt.log, partial.log, challenge.log, catalogue.log and packed-routes.log", "result": "PASS"},
    {"reference": "build/r34/final/red.log at 485a5b8, synthetic manual step with an understated queue peak", "result": "FAIL"},
    {"reference": "build/r34/final/green.log, direct.log, thresholds.log, campaign.log and fuzz.log plus build/r34/final-packs.log on the repair", "result": "PASS"},
    {"reference": "build/r34/final-release.log, final-analysis.log and final-trap.log with the working runner", "result": "PASS"},
    {"reference": "build/r34/api.log, idf.log, arduino.log and build/r34/final/prompt-tests.log, repository.log, plan.log and handoff.log", "result": "PASS"},
    {"reference": "At a302880, independent review of the manual-step repair was unavailable. Resolved in Final independent review", "result": "BLOCKED"},
    {"reference": "Remote jobs deferred under OWE-D052, online CLI, SDK and physical verification", "result": "NOT RUN"},
    {"reference": "Manual step, accounting, record capacity and connector reviews in Final independent review", "result": "PASS"},
    {"reference": "build/z34/pack.log, distribution.log, packed34.log, pio.log, challenge.log and variants.log at c9c24b4", "result": "PASS"},
    {"reference": "build/z34/ext-*.log, corrupt.log, partial.log, direct2.log, aliases.log and packed-routes.log", "result": "PASS"},
    {"reference": "build/z36/host-final-release.log, host-analysis.log, host-trap.log, sweep-*.log, catalogue.log and final campaign, fuzz and threshold logs", "result": "PASS"},
    {"reference": "Hosted jobs deferred under OWE-D052. Online packaging, Linux sanitizer runtimes and hardware", "result": "NOT RUN"}
  ],
  "scope": {},
  "archive": {
    "members_sha256": "5a1fd8ba647c56466a3409692f3a767396f9b0db98d025af051422a9a119a1c1",
    "contents_sha256": "809ae975a5433d9e6f5ce581303e5579a188ad59f28260d12688953b5a16f5e5",
    "candidate": "2c77ef9917e35a75dc36f2195a11adfbd123790b"
  },
  "ci": {},
  "verdict": null
}
~~~
