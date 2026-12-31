# Prompt 17 — Read DS2431 controls and evaluate protection

| Field | Value |
| --- | --- |
| Stage | 17 |
| Status | COMPLETE |
| Revision | b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f |
| Outputs | `ds2431-controls` |
| Checks | PASS |

## Evidence

### Reopened and restored on 2026-12-31

The paired-read path feeds control decisions. literal, noPreparation, stale
and unreliable recheck lock and factory settings, disagreement and missing
history without staging or copying.

Previous checkpoint 6e43aa6e519732b8e63dc176dae67b2622f88866 used 16 at
526cc25.

At b4bd0e9 the lead's strict Windows GCC 15.2 Release suite passed 49/49
including `ds2431_controls`. See [shared
verification](prompt_6.md#shared-verification) for Debug and source
equivalence.

### History at 2026-12-26 (6e43aa6)

### Checkpoint review

Reopened 2026-12-26 at 6e43aa6. A default `ControlRead` reported success
without any control acquisition. No completed downstream stage consumes it.
The checkout was clean, one commit ahead of local origin/main. Reviewed
all 23 paths since 11c6191. The initial three review hashes below matched.
No unrelated or untracked changes. Rechecked the stage 16 report, the
526cc25 read implementation, caller and tests, and the stage 14 integrated
recheck. Only ledger and report changes preceded this stage. Recomputed
the 27-page PDF hash below and compared Fig. 5, Figs. 7a–b and the
revision history with stage 3 and both device contracts.

The tested diff over 6e43aa6 changes `ControlRead::status()` in Memory.h
and Memory.cpp and its use by `Driver::readControls`. It keeps the first
read or cleanup error. Success requires the full register range, eight
valid bytes, 16 received bytes and two targeted, corroborated acquisitions.
See `inspectionEvidence` and `refuse` in the suite below, the README
and [test provenance](../../tests/README.md#ds2431-control-row).
SHA-256 prefixes for Memory.cpp, Memory.h and test_ds2431_controls.cpp
are `23177e77`, `3ad54730` and `17802535`.

Repeated the [local commands](#local-checks) under `build/a17-lead`
with the same compiler, CMake, flags and tools. Used Python 3.11.7 for
the host wrapper, 3.12.10 for the packer and repository scripts, and
3.11.5 for the checker regressions and Doxygen. The 3.11.7 installation
lacked `_socket` for the documentation check.

- PASS for the original suites on the checkpoint and the expanded
  suites after repair, 29/29 each in strict Release and Debug (GCC
  `-fanalyzer` in Debug). Both ROM examples, all three ordinary clients
  and the `noPreparation` and `memory_access` D027 cases passed.
- PASS for the fresh offline archive, 29/29 byte matches, isolated
  Release client 1/1 and packed example. Only README.md, Memory.h
  and Memory.cpp changed in the package since 6e43aa6. Compiled and
  linked the README fragment using `g++ -std=c++17`, strict Release
  warnings, packed headers and packed library alone. Ran empty-result
  and unsupported-request checks against that library.
- PASS for Doxygen 1.13.2 in a byte-checked copy, 11 headers, 660
  declarations, both links and nine negative cases.
- PASS for host registration including missing-suite rejection,
  checkout, export and source guards, 269 prompt cases, repository,
  progress, handoff and whitespace checks.
- The workflow sanitizer configuration still cannot link its compiler
  probe on MinGW. The online packer, CI and physical gaps below remain.

### Initial implementation

2026-12-26. Tested the uncommitted stage 17 changes over the clean
main base 11c61918c132f5b5476c9743afb862cbe1e6e25c, matching local
origin/main. AgentCore owns Git writes and synchronization.
No prior stage 17 report or alternative input.
Rechecked the [producer prompt](../prompts/16_ds2431-read.md),
[report](prompt_16.md) and [integrated recheck](prompt_14.md#integrated-recheck).
At 526cc25, Memory.cpp supplied Session::readEvidence, readRange and
Driver::read, exercised by test_ds2431_evidence.cpp. Only ledger and
report changes intervened. Retain the prior read evidence and rerun all
ordinary clients against the shared path.

Rechecked the local [DS2431 data sheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=7)
[source:DS2431], 19-4675 Rev 16, May 2021, 27 pages, SHA-256
`17faab651646bde679172e60068bcfe7b4471cda3bcb4e0f59b1bb5cb2141e98`
against [stage 3](prompt_3.md) and its [traces](../first-profile-evidence.md).
Fig. 5 and pp. 7–8 define the register map and protection, Figs. 7a–b
and pp. 9–12 separate staging, copy and F0 reads. History pp. 26–27
records the FFh prerequisite at Rev 11 and electrical changes at Rev 16.
Compared the [protocol reference](../device-protocol-reference.md) and
[profile contract](../device-profile-contract.md#ds2431-control-inspection).
No online comparison or physical qualification.

### ds2431-controls handoff

- [Driver::readControls](../../include/OneWireEEPROM/Driver.h) returns
  [ControlRead](../../include/OneWireEEPROM/Memory.h). Both public read
  paths use Driver::runRead in [Memory.cpp](../../src/Memory.cpp).
  It checks the exact profile, operation, scope, storage and binding.
  One deadline and lease cover both frames, cleanup and one health update.
  readRange uses the result and eight caller scratch bytes for controls.
  Ordinary reads still stop at 007Fh. No access to 0088h–008Fh.
- Session::readEvidence brackets each F0 80 00 acquisition with fresh
  targeted checks and a new full Match. decodeControls runs once on
  success. The snapshot distinguishes all four page codes, final copy
  lock, factory byte, user or ID bytes, their joint writability and
  identical protected-page refresh. Neither 55h nor AAh at 0084h closes
  an open page. An unknown factory pattern leaves raw diagnostics.
- The optional ControlCheck represents known owner lock history.
  checkOrdinary requires matching source, content, master generation and
  all eight bytes, then checks the absolute ordinary range against every
  touched page. Missing history, a stale input, unknown marking, invalid
  factory byte, protection or emulation denies the edit. The driver
  caches nothing. The owner must report replacements and content changes.
  The result cannot authorize a copy, prove identity or establish D027.
  See [usage](../../README.md#inspecting-ds2431-controls).
- [FakeBus](../../tests/support/FakeBus.cpp) serves literal control bytes
  from [ReadImage](../../tests/support/FakeBus.h). The new
  [ds2431_controls suite](../../tests/test_ds2431_controls.cpp) checks
  28 TX and 16 RX, four searches and two Matches, no scratchpad traffic,
  mixed pages, lock and factory codes, stale history and invalid requests.
  It flips all 64 bits individually in each frame, truncates each at
  0–7 bytes and removes the target before the last search with a live peer.
  noPreparation denies activation history even after an open row and
  eight successful acquisitions of the FFh page's four rows.
  CMake, run_host_tests.py, test_check_promptset.py, check_repository.py
  and check_doxygen.py register the added suite and public declarations.
  Shipped paths and CI jobs are unchanged.

### Local checks

Windows x64, GCC 15.1.0, CMake 4.0.1, Python 3.12.10 and 3.11.5.
Ninja stalled in compiler detection. Used MinGW Makefiles under
`build/p17`. Python 3.12 gave WinError 5 on a temporary JUnit directory.
Ran the host wrapper, documentation and checker regression scripts
unchanged with installed Python 3.11.5.

- PASS in Release and Debug, 29/29 each including ds2431_read,
  ds2431_evidence, read_blocks, memory_access and ds2431_controls.
  `cmake -G "MinGW Makefiles" -S . -B <dir> -DCMAKE_CXX_COMPILER=g++ -DCMAKE_CXX_EXTENSIONS=OFF -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=<config>`
  with [workflow CMAKE_CXX_FLAGS](../../.github/workflows/ci.yml)
  including Debug `-fanalyzer`. Ran `cmake --build <dir> --parallel 3`,
  `python -B scripts/run_host_tests.py <dir> -C <config>` and both ROM examples.
- PASS for `python -B scripts/check_package.py build/p17/package --offline`
  with PlatformIO 6.1.19, all 29 members byte matched. Configured
  package/client alone in strict Release with examples, built and ran
  `ctest --test-dir build/p17/packed -C Release --output-on-failure --no-tests=error`
  (1/1), packed ROM example and `g++ -std=c++17 -fsyntax-only` on
  the new README fragment against packed headers. Online CLI SPDX
  validation NOT RUN under offline scope. Repeat without --offline
  in a fresh directory when online checks are authorized.
- PASS for `python -B scripts/check_doxygen.py` in a fresh copy,
  Doxygen 1.13.2, 11 headers, 660 declarations, both links and nine
  negative fixtures.
- PASS for `python -B scripts/test_check_promptset.py` including missing
  suite rejection, export and source guards and 269 prompt cases.
  `python -B scripts/check_promptset.py` with and without `--next`,
  `python -B scripts/check_repository.py`, `git diff --check` and
  `git diff --cached --check` passed. Checked new files separately.
  Restored the exact objective in HANDOFFS.md after an interim checker
  mismatch and linked the concrete handoff from REUSE.md.
- BLOCKED locally for the workflow sanitizer configuration. MinGW
  cannot link libasan or libubsan. Repeat with the workflow flags on
  Linux with these runtimes. Remote native, native-debug, sanitizer,
  package and doxygen NOT RUN and unverified under D052. Exact merge
  and release checks remain required. No SDK, hardware or independent
  interoperability evidence.

## Review

2026-12-31. Rechecked the full prompt against the revised inputs and the
cases above. The earlier evidence below remains specific to its original
revision.

### History at 2026-12-26 (6e43aa6)

### Independent checkpoint recheck

Two fresh read-only reviewers independently reproduced the empty
inspection at 6e43aa6. The ordinary read result permits zero requested
and zero valid bytes. That success leaked into the fixed-length control
API. Edit admission already defaulted to refusal. A standalone client
and the new regression failed before repair. They now pass, including
rejection of incomplete evidence for refresh and a one-microsecond
budget shortfall before traffic. Both reviewers checked the corrected
diff identified above.

- Source review passed nine focused Release suites and independent
  C++17 checks of 19,642 register, history and range cases, 66 final
  search removals, 32 transient errors masking protection, 66,399
  preflight refusals, 97 invalid evidence and error precedence cases
  and three short deadlines.
- Consumer review passed strict Release 29/29, the example and 1,724
  independent cases covering acquired and borrowed leases, software
  slots, triplets, block splits, stale inputs and faults. All 992
  observable faults refused admission. In 16 cases a silent departure
  after the last low ROM sample left only an expected high complement
  or a write slot. Without owner notification those departures cannot
  be distinguished from continued participation.
- Rebuilt the initial reviewers' four disposable C++ clients against
  the corrected Release libraries with `g++ -std=c++17 -O2` and the
  workflow warnings. Reproduced the four sweep counts below, rejected
  history aliasing and verified all three unlock outcomes. Reread the
  original assignment against the integrated changes.

### Initial review

Reread the [full assignment](../prompts/17_ds2431-controls.md) against
the integrated diff. Two independent read-only reviews covered 11c6191
plus the working changes. Initial SHA-256 prefixes for Memory.cpp,
Memory.h and test_ds2431_controls.cpp were 95b89814, 55ab6597 and
0a586e90 respectively.

- Both reviewers found that supplying the expected row as scratch could
  overwrite stale history. Reproduced before fixing. Reject aliasing
  with the expected row and all three ROM inputs before traffic.
  The aliases regression and independent retests passed.
- The consumer reviewer also found that failed unlock could leave eight
  credited bytes while clearing raw. Reproduced in cleanup. Preserve
  the diagnostic prefix on ordinary cleanup failure. Source loss clears
  credit. Both paths withhold decoding and admission. Retests passed.
- Source reviewer verified the manufacturer PDF and passed five focused
  Release suites, 8,366 decode and range cases and 1,649 fault injections.
  Consumer reviewer passed strict Release 29/29, 336 sizing cases with
  acquired and borrowed leases and 1,904 faults across 272 callbacks.
  The sweeps overlap. Repeated identical data faults and replacements
  invisible to the owner and both probes remain undetectable.

## Next action

Use the refreshed host handoff for stage 18. Hardware qualification remains
open.

### History at 2026-12-26 (6e43aa6)

The ordinary programming integration at 19 must reacquire controls and
call decodeControls and checkOrdinary inside its own session before
staging. At 20 decode fresh observations again for verification. Rerun
ds2431_controls, ordinary read suites and memory_access at integration.
No staging, programming, refresh or irreversible action delivered here.
AgentCore owns the uncommitted diff and synchronization. Earlier outputs
remain under `build/p17`. Automatic approval also rejected cleanup of
the ignored `build/a17-lead`, `build/a17-source` and `build/a17-consumer`
directories with “approval request failed”. All are outside the package.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"16": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"},
  "reopened": null,
  "evidence": [
    {"reference": "b4bd0e9 strict Release host 49/49 including ds2431_controls", "result": "PASS"},
    {"reference": "Default ControlRead at 6e43aa6 reported success with zero acquisitions", "result": "FAIL"},
    {"reference": "Corrected ControlRead status, inspectionEvidence, independent source and consumer rechecks and original sweeps", "result": "PASS"},
    {"reference": "6e43aa6 plus fix, Release and Debug 29/29, offline pack and client, linked API and Doxygen", "result": "PASS"},
    {"reference": "Checkpoint retest of prompt regressions, repository, ledger and whitespace", "result": "PASS"},
    {"reference": "Stage 16 inputs and stage 3 DS2431 Rev 16 hash and figures", "result": "PASS"},
    {"reference": "Initial history alias and cleanup prefix regressions", "result": "FAIL"},
    {"reference": "Corrected aliases and cleanup, independent source and consumer rechecks", "result": "PASS"},
    {"reference": "Release and Debug 29/29, offline archive and client, Doxygen", "result": "PASS"},
    {"reference": "Host registration, 269 prompt cases, repository, ledger and whitespace", "result": "PASS"},
    {"reference": "MinGW missing libasan and libubsan", "result": "BLOCKED"},
    {"reference": "D052 deferred remote jobs and online packer validation", "result": "NOT RUN"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
