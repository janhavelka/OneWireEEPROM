# Prompt 4 — Audit peer alignment and first-profile evidence

| Field | Value |
| --- | --- |
| Stage | 4 |
| Status | COMPLETE |
| Revision | 93f5ec69efdd8e68f61a521148230696f74f2e61 |
| Outputs | `audit-foundations` |
| Checks | PASS |

## Evidence

### 2026-12-25 · Phase d acceptance

The wrapper verified main and origin/main at `93f5ec6`. Its acceptance
receipt for that clean revision passed all eight checks. Since `693a147`
only the phase c report and index changed. The package and Doxygen
inputs are unchanged. This closure updates the report, index and progress.

- CMake 4.0.1 configured Release with GCC 15.1.0, C++17 without
  extensions and the [strict native flags](../../.github/workflows/ci.yml).
  Ninja 1.12.1 found the build up to date. With Python 3.12.10,
  `scripts/run_host_tests.py` executed `crc_and_rom` (1/1 passed).
  The offline `rom_crc_example` reported a valid ROM and family 02.
- `git diff --check HEAD`, `scripts/check_promptset.py --next`,
  `scripts/check_repository.py` and `scripts/test_check_promptset.py`
  passed. The repository check covered 1,667 local link targets and
  three JSON files. Regression checks included the host runner, export,
  production and reference controls and 258 prompt cases.

Remote native, native-debug, sanitizer, package and doxygen jobs
NOT RUN under D052. Acceptance covers the engineering plan and existing
host helpers. Chip I/O, target builds and physical qualification remain
open.

### 2026-12-25 · Phase b planning audit

Resumed the interrupted work from `43d95e18e039d7d8f4071dfe809c5b123d4d2903`
through `85d4968393690144e4e6a0cffb10e3d17ab004e3`. The 21-file change
at `96130a2` had no checkpoint or review credit. The subsequent changelog
merge and runner changes left those files intact. The phase b base was
`812b680e48cb33b2dc1fe5f7e731e714d3615a60`. Its working diff
added this report, index and progress entry and refined the tests in
peer-api.md and prompts 8 and 35. No alternative input.

Checked the producer prompts, reports and Git objects at the three input
revisions below against the checkout and later closing records.

- [1](prompt_1.md) supplies `ecosystem-core-audit` and `sibling-parity`.
  The original 333 decisions remain the comparison baseline. The core
  and tests/test_crc_rom.cpp are unchanged. Stage 2 added the direct
  `crc16` check to tests/package_client/main.cpp.
- [2](prompt_2.md) supplies `tooling-peer-audit`. Checked
  [tooling-plan.md](../tooling-plan.md), CMakeLists.txt, the five jobs
  in .github/workflows/ci.yml, scripts/run_host_tests.py and the isolated
  client path in scripts/check_package.py. Later checker edits cover
  the evidence inventory, CI deferral and single queue selection.
- [3](prompt_3.md) supplies unchanged [first-profile-evidence](../first-profile-evidence.md)
  and [source records](../references/sources.json). Verified both SHA-256
  values before reading the complete cached manufacturer editions with
  PyMuPDF 1.27.2.2. DS2431 19-4675 Rev 16 has 27 pages and DS24B33
  19-5759 Rev 6 has 24. The latter is the registered archive copy.
  No live binary comparison or redistribution permission assumed.

### Peers and compatibility

Used read-only Git objects at the [source key](../peer-api.md#source-key)
pins, including the historical TMP1x2 scaffold. AT21CS11 (A), 24Cxx (E),
MB85RC (M) and TMP1x2 (T) have 97, 186, 62 and 75 files respectively.
Used M at `af1aba7` despite its local HEAD
`cd95ada`. Compared include trees, command and test paths, root files
and 13 + 5 + 5 workflow jobs with the [minimum inventory](../prompts/PARITY.md).
Checked all 341 decision rows for populated fields and producer IDs.
There are 29 adopt, 289 adapt and 23 omit rows. The eight additions cover
callback limits, call budgets, cycle margin, addressing, source filters
and the three refusals below.

- A's `Bus::_claimAddress` and `Driver::bind` motivate transactional claims.
  [D053](../decisions.md#foundation-audit) and [architecture](../architecture.md)
  distinguish a software owner, physical uniqueness and a current grant.
  Unlike A's tracked probe, D028 keeps probes neutral. An inconclusive
  probe suspends owner admission even if health and generations hold.
  One recovery session confirms release, then uses the targeted search
  reset and rechecks identity before READY. No intervening unlock.
- [Conventions](../prompts/CONVENTIONS.md) stand. D032 keeps E/M's
  message-first factory and by-value settings. Stage 5 tests nonzero
  detail-only rejection and the C++17 null-pointer case for literal zero.
  Stage 15 checks the passive getter. No compatibility overloads for A's
  derived message or alternate getter names. Keep the existing umbrella,
  C++17 types and noncopyable live bindings. Stage 26 settles the API.
- E's BlockingMemory and M's synchronous operations map to one range path.
  Explicit offsets replace current pointers and wrap. Neither original
  has an I²C ACK. D008 requires verified effects, and R006 bars polling
  during the hold. Neither original supports the peer sleep and wake
  commands. Keep WP wiring with firmware, lock queries
  read-only and secret dumps unavailable. M's I²C high-speed code has no
  overdrive role. Check modes at 45 and 65.
- E's Eeprom24CxxCli.cpp confirmation strings cannot grant access. M's
  runTransferDemo, runTypedDemo and runXferDemo can continue after errors.
  At 30 and 33 lose the first write reply and prohibit follow-up mutation
  or restore. Reuse E's checkScratchRetainedResult case for a wrong-ID
  take with unchanged output. No fallback scratch range or automatic
  recovery. The [omission rows](../peer-api.md#specific-omissions) retain
  individual refusal tests.
- Retain the [template decisions](../peer-api.md#template-distribution-and-release)
  on local formatting, LF, contribution and security policy, owner assignments,
  private references and exact exports. Stage 29 owns prerelease identity
  and opt-in sources. At 32 and 37 compare effective PlatformIO filters
  with compiler inputs, including a second main and wrong backend.
  Public helpers and developer-only checks keep separate inventories.

### Two client traces

These are planned [reuse paths](../prompts/REUSE.md). The actual portable
code is src/RomId.cpp `romCrcValid` calling src/Crc.cpp `crc8`, plus raw
`crc16`, `RomId` and `familyCode`. The host example and packed client
exercise the umbrella. Registered `crc_and_rom` covers the published ROM,
all-zero CRC, bit flips, split seeds and B001 residue. CRC alone proves
neither presence nor silicon identity.

**Read-only client.** On an initialized binding request two ordinary
bytes at 7 on D (DS2431) or 31 on B (original DS24B33). Family 2D or
23 permits inventory. Require exact provenance, isolation or uniqueness,
read permission, valid claim, route, epoch and generations for memory.
Reject a crossing `readOnce` passively. Range `read` checks bounds and
budget, borrows the owner's lease through `openSession` and uses
`readRange` with one raw `readFrame`. Bracket it with two independent
`checkTarget` searches. Between them use `selectRom`, then F0 07 00
or F0 1F 00. Two one-byte `transferBlock` calls still give one command.
No payload CRC. B reloads scratchpad and changes TA. D retains staging
in silicon. Never use a read to renew copy authority.

Lose the target on closing search despite a peer presence pulse.
Count two transferred, zero valid from this acquisition. Preserve the
first cause and separate cleanup in one `finishSession`. The driver
tracks health once. The owner releases only when safe, discards scratch
on error and keeps the previous image. On success a second complete
capture and final binding checks belong to the image consumer. No
corroborated inner callback or logical blank inference.

**Maintenance owner.** Edit 003F under a single exclusive lease.
Use `checkRange` and `nextUnit` to reserve the entire plan, including
neighbors, storage, wear, deadline and cleanup. Denial on a later unit
prevents all staging. Preserve immutable backup and intent, then persist
each reservation before dispatch. After acknowledgement the owner uses
`verifyOnce` on the expected unit. The parser-free `stepJob` calls
conditional `writeOnce` through `writeRange` and `writeUnit`. Compare
the driver's final `readEvidence` pair against the same expectation
before merge or skip. A newly changed neighbor fails even if the caller
byte now matches. Equal ordinary data costs zero copies.

For a changed unit the driver alone obtains two full preimages and two
verification reads, plus two control reads on D. Each F0 acquisition
has its own two searches and fresh Match. The owner's earlier pair
covers a different instant. Consume the driver's result without another
unit verification. Persist outcome after return, before advancing.
Retain separate whole-image validation and durable closure.

### Independent scratchpad check

Used D pp. 7–12, 19–22 and B pp. 9–13, 20–22. Python integer polynomial
division on low-first bits, zero seed, generators 131h and 18005h,
reversed remainders and complemented low-byte-first CRC-16 gave ROM
checks 57 and 28 for the stage 3 serial. Reproduced its 0027 edit
(49 49, 6E 1E and 9C 6F), D's valid-CRC PF refusal and B's end-at-31
cases (5D 7D and 4C DC). No driver, simulator or lookup table.

For a second case start with bytes 00 through 1F at 0020, change 003F
to 5A and assume corroborated open D controls. Let R be 18 through 1E
then 5A, P be 00 through 1E then 5A. Prefix each command with fresh
standard reset, presence, reset high, 55 and the full corresponding
[ROM](../first-profile-evidence.md#selection-and-search-vectors).

~~~text
D  0F 38 00 R  -> BE A0
   AA          -> 38 00 07 R 67 28
   55 38 00 07 -> hold, safe release, AA
B  0F 20 00 P  -> F2 AE
   AA          -> 20 00 1F P
   55 20 00 1F -> hold, safe release, AA
~~~

Each protected frame gives B001 including its CRC. B has no read
scratchpad CRC. D needs an aligned row. B permits shorter writes but
D026 requires the whole page. Reject D E/S 27 even with matching FE E9,
or B 9F, wrong TA, fixed bits, count or data. Consume returned authorization
once with prescribed reselection only. No F0 or probe before copy.

Under D p. 4 notes 19–21 and B p. 4 notes 18–19, `finishPoweredSlot`
owns bit eight (zero) exactly once. Reserve from its device rising edge
12,505 µs for standard D brand A1, 10,005 for A2 or later, 5,000 for B.
Reject one µs short. Count an unsent trigger as zero and possible dispatch
once via `recordAttempt` even with zero completed bytes. The backend
finishes the hold despite cancellation. Unsafe release blocks the master,
retains the acquirer's lease and forbids slots. Otherwise require AA
(zero first), before reset and paired whole-unit readback. Missing AA
or lost identity leaves the entire unit uncertain. For a second-unit
timeout preserve the first verified slice. Never retry automatically.

### Requirement and evidence routes

Compared [all obligations](../requirements.md) with [producer coverage](../prompts/FULL_COVERAGE.md).
These are acceptance owners and outstanding tests.

| OWE | Producer and discriminating check |
| --- | --- |
| R001, R010 | 5–8 and 26 keep clients portable. 29 and 35 isolate the packed owner from SDKs and TEDS. |
| R002, R009 | 7, 10–11 test collision, disappearance and capacity. 14–15, 18 and 23 refuse ambiguous access, including staging. |
| R003, R004 | 14–24 test region overflow, masked addresses, side effects, row versus page and neighbor preservation. |
| R005, R008 | 16–18 and 22–23 separate reads from staging. Fail authorization with zero copies. Keep D027 preparation and activation separate at 20. |
| R006, R007 | 5, 12, 19, 24–25 test final-bit loss, cancellation, release, partial progress and uncertainty. Only a confirmed D036 mismatch permits a separately authorized second recovery attempt. |
| R011, R013 | 3, 14, 63 and 26 separate exact part and master evidence. 31–32 need target builds. 55–59 require authorized setup-specific timing, load, voltage and current captures. |
| R012 | 6, 8, 14–15 and 27 check deadlines, claim reuse, grant substitution, storage and cleanup. |
| R014 | 1, 2 and 4 map features. 26, 39 and 62 reconcile each implementation, test and outstanding optional row. |

Retain [Q018, Q022 and Q023](../open-questions.md#silicon-questions).
Obtain ADI clarification on short D read CRC placement and B legacy
voltage thresholds. E = 7 can agree at T = 6 without authorizing copy.
Use aligned D rows and full-range B timing. Require a documented handoff
limit under D051 before switched B copies or overdrive D copies on hardware.
No SDK, fixture, bench, interoperability or release claim.

## Review

### Phase b

Two fresh concurrent read-only reviews covered the complete range from
`43d95e1` through `812b680` before the phase b edits.

- Source and requirements review reproduced both ROM and scratchpad
  vectors, timing origins, dispatch and missing-completion outcomes.
  Independent division and the additional 003F edit above agree.
- Implementation and consumer review confirmed raw read counts, conditional
  comparison, retained lease and package boundaries. It identified a
  missing same-owner claim reuse case. Releasing then reclaiming the
  same route and ROM can reproduce the entire owner and epoch tuple.
  [Stage 8](../prompts/8_session-lifecycle.md) now requires an old release
  to be unreachable or ineffective. Walked the unchanged-epoch sequence
  through the matrix and stage 15 rebind tests. A competing claim still
  fails. [Stage 35](../prompts/35_consumer-handoff.md) now distinguishes
  the post-save comparison from redundant verification. Checked changed
  and equal paths against 19, 24 and 27. No disagreement or invalidated
  earlier test result.

Both reviewers then independently rechecked the uncommitted changes
and report evidence. Both confirmed the 003F CRCs, the PF refusal,
same-owner reuse coverage and the three data pairs on success versus
two on an equal skip. No remaining findings in these scopes.

#### Focused checks

Windows, Git 2.52.0.windows.1 and Python 3.12.10. Reread the
[original prompt](../prompts/4_audit-foundations.md) and reviewed the
integrated changes. Doxygen 1.13.2 via `python scripts/check_doxygen.py`
on Python 3.11.5 passed in a fresh byte-checked copy of the 142 base
files. Three headers, five declarations, both links and six negative
cases passed. The working changes touch no Doxygen input.

`python scripts/check_promptset.py` and its `--next` form passed for
65 stages with candidate 4. `python scripts/check_repository.py` passed
with 1,664 local link targets and three JSON files. It checks no local
PDFs. The separate hash check above covers both. `git diff --check`
passed from the stage base and on the working changes. The cached
check was empty. Checked the new report separately for whitespace.
On Python 3.11.5, `python -X utf8 scripts/test_check_promptset.py`
passed the host runner, export, package content, production and reference
controls and 258 prompt metadata, evidence and resume cases.

Remote native, native-debug, sanitizer, package and doxygen jobs
NOT RUN under D052. No native acceptance receipt supplied for this base.

### Phase c independent review

Two fresh read-only reviewers worked concurrently on all 35 files from
`43d95e1` through `693a147`, including `96130a2`, the changelog merge,
runner and regression changes, the functional audit and the phase b
checkpoint. The wrapper confirmed main and origin/main at `693a147`.
The phase c report and index kept stage 4 PARTIAL pending acceptance.

- **Source and requirements.** The reviewer checked both registered
  PDF hashes before reading D Rev 16 and B Rev 6. Independent 003F
  calculations, authorization checks, hold origins and uncertainty on
  lost completion agreed with the traces above.
- **Implementation and consumer.** The reviewer checked the peer
  declarations, package boundary and both proposed clients. Stage 8
  requires a new claim to survive stale release by the same owner.
  Stage 16 gives no credit for a split read if closing search fails. Stage 35
  requires three data pairs on a successful change and two on an equal
  skip, excluding preflight, controls and whole-image validation.

Neither review found a defect or invalidated producer evidence. I reread
the [prompt](../prompts/4_audit-foundations.md) and integrated diff,
rechecked the three producer revisions and walked the claim, recovery,
read and conditional write cases against the cited contracts. The
functional audit at `812b680` covers the helper baseline only.

#### Phase c checks

- On Windows with Python 3.12.10, checked the 341 decisions and all
  13 + 5 + 5 job names against the pinned trees. Compared the 14
  FULL_COVERAGE rows with the requirement labels in sequence order.
  All matched. Rechecked both PDF hashes before inspection with
  PyMuPDF 1.27.2.2. Independent polynomial division reproduced the two
  ROMs, all 17 stage 3 CRC-16 frames and the four 003F frames including
  PF. All 21 complete frames gave B001. The 128 search directions and
  the three standard-speed hold boundaries also matched.
- `python scripts/check_doxygen.py` passed with Python 3.11.5 and
  Doxygen 1.13.2 on a fresh byte-checked copy of 144 tracked files.
  Checked three headers, five declarations, both links and six refusals.
- `python scripts/check_package.py <build>/pack --offline` with PlatformIO
  Core 6.1.19 matched all 13 members and their bytes. Used the
  [isolated client procedure](../prompts/VERIFICATION.md#plan-documentation-and-package-inventory)
  with examples enabled, CMake 4.0.1, Ninja 1.12.1 and GCC 15.1.0.
  Release `packed_client` passed 1/1 and the packed example returned
  valid ROM, family 02. Online CLI manifest validation NOT RUN.
- `python scripts/check_promptset.py --next` passed on the report diff
  with candidate 4. `git diff --check` passed from the stage base and
  from HEAD. The cached diff was empty.
- The supplied documentation receipt at `9311962` passed inventory,
  whitespace, eligibility, repository and prompt regression checks.
  It predates `693a147`. Remote native, native-debug, sanitizer,
  package and doxygen jobs NOT RUN under D052. No hardware access.

### Phase d review

Two fresh concurrent D021 reviewers checked `43d95e1..93f5ec6`.
The source reviewer confirmed both 003F vectors, authorization and
power limits. The consumer reviewer confirmed same-owner reclaim,
single-session recovery, split-read failure and maintenance pair counts.
Neither found a defect. No repair or producer reopening was needed.

I reread the [prompt](../prompts/4_audit-foundations.md), checked the
final diff and receipt logs, reopened all three peer pins and matched
all 14 requirement rows to their producers. After verifying both PDF
hashes separately, I rechecked the cited editions and reproduced both
ROM checks and eight CRC-16 frames for 0027 and 003F, including both
PF refusals. Each frame gave B001.

## Next action

[Stage 5](../prompts/5_status-results.md) takes `audit-foundations`
into the provisional status and result types. Test the D032 factory,
separate primary and cleanup failures, and distinguish verified progress
from possible copies. Preserve `crc_and_rom` and both umbrella clients.
Keep [Q018, Q022 and Q023](../open-questions.md#silicon-questions) open
under the limits above. The wrapper owns the closure commit and push.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {
    "1": "b89d9b8885a65f57c9edd350bd861c6b89c61c7b",
    "2": "20b7aa007ec10fc5be7c24760cb0e155c1508813",
    "3": "3ee065f52ba94a5d284d421245006d27e76441ef"
  },
  "reopened": null,
  "evidence": [
    {"reference": "Pinned peer declarations, 341 matrix rows and producer comparison", "result": "PASS"},
    {"reference": "Both registered PDF hashes and independent 0027 and 003F calculations", "result": "PASS"},
    {"reference": "Concurrent source and consumer reviews through 812b680 plus independent delta rechecks", "result": "PASS"},
    {"reference": "Fresh concurrent D021 reviews of 43d95e1..693a147 and lead verification of 21 CRC-16 frames", "result": "PASS"},
    {"reference": "693a147 Doxygen checks, offline pack, isolated packed_client and packed example", "result": "PASS"},
    {"reference": "Doxygen 1.13.2 public inventory and negative cases", "result": "PASS"},
    {"reference": "Repository, whitespace, prompt checks and 258 regression cases", "result": "PASS"},
    {"reference": "Concurrent D021 source and consumer reviews of 43d95e1..93f5ec6", "result": "PASS"},
    {"reference": "93f5ec6 wrapper acceptance, strict Release, crc_and_rom 1/1, offline example, repository and 258 prompt cases", "result": "PASS"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
