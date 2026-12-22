# Prompt 1 — Compare memory APIs and single-wire ownership

| Field | Value |
| --- | --- |
| Stage | 1 |
| Status | COMPLETE |
| Revision | b89d9b8885a65f57c9edd350bd861c6b89c61c7b |
| Outputs | `ecosystem-core-audit`, `sibling-parity` |
| Checks | PASS |

## Evidence

### Accepted handoff on 2026-12-21

The tested revision above includes both outputs. The closing change
updates only this report, the [index](index.md) and [progress](../prompts/PROGRESS.md).
Stage 1 has no prerequisites. No downstream stage had started.

- `ecosystem-core-audit` covers the [read and failed write traces](../peer-api.md#peer-call-traces)
  and [shared line, independent masters and copy timeout cases](../peer-api.md#1-wire-acceptance-walkthroughs).
  Repeated both CRC and ROM searches below. The architecture, library,
  clients and package inputs match the initial base.
- `sibling-parity` covers [333 decisions](../peer-api.md#reading-the-matrix)
  with 29 adopt, 284 adapt and 20 omit rows. Checked the producer IDs
  against SEQUENCE.json and traced the cases back to the [source key](../peer-api.md#source-key).
  The three memory trees contain 97, 186 and 62 files respectively and
  23 CI jobs in total. Checked the 75-file historical TMP1x2 scaffold
  separately. Read-only `git ls-remote` checks of main matched the local
  tracking refs. TMP11x scripts/pio.cmd also matched its pin at local
  checkout `c851728ac3f26f7609d29108fa6e4d3e40173e68`.

Repeated the [checkout checks](#initial-audit) and [Release checks](#local-verification)
with the same Windows tool versions. Used `build-p1-close/native` for the
native build and these commands for the full package test.

~~~powershell
& "$HOME/.platformio/penv/Scripts/python.exe" scripts/check_package.py build-p1-close/candidate
cmake -S build-p1-close/candidate/client -B build-p1-close/client -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build-p1-close/client --config Release --parallel 2
ctest --test-dir build-p1-close/client -C Release --output-on-failure --no-tests=error
~~~

PASS for crc_and_rom (1/1), the example (valid ROM, family 0x02),
PlatformIO Core 6.1.19 CLI validation, all 12 members and their bytes,
and packed_client (1/1). Both fingerprints matched the original offline
pack. This resolves the earlier SPDX and temporary directory blocker.
The inventory and leakage controls, 242 prompt checks and whitespace
checks passed. The closing records move the next suggestion from 1 to 2.

[Foundation checks](https://github.com/janhavelka/OneWireEEPROM/actions/runs/50741169141)
passed at the tested revision on Ubuntu 24.04 with GCC 13.3.0, CMake
3.31.6 and Python 3.12.3. Verified the checkout SHA in each job log.
[Release](https://github.com/janhavelka/OneWireEEPROM/actions/runs/50741169141/job/156576472809),
[Debug with GCC analysis](https://github.com/janhavelka/OneWireEEPROM/actions/runs/50741169141/job/156576472562)
and [ASan/UBSan](https://github.com/janhavelka/OneWireEEPROM/actions/runs/50741169141/job/156576472888)
each passed crc_and_rom (1/1). The [package job](https://github.com/janhavelka/OneWireEEPROM/actions/runs/50741169141/job/156576472904)
passed the pinned CLI check (12/12) and packed_client (1/1).

### Delivery check on 2026-12-22

The [closing commit](https://github.com/janhavelka/OneWireEEPROM/commit/fd123ec7dc4f1985d85fe81ac0a34765048ef3c3)
changed only the three checkpoint files. All four [Foundation jobs](https://github.com/janhavelka/OneWireEEPROM/actions/runs/50741578035)
passed there. The stage 2 candidate at `20b7aa0` still has the same
333-row matrix and SHA-256 as the final stage 1 review.

### Reopening history

2026-12-20 • Reopened stage 1 at
`ad0f56247e3ba811e9e84e3da793c1a1676b154b` to correct the MB85RC
version source and incomplete bench procedure mappings. The next two
revisions expanded the matrix from 265 to 294 and then 325 rows.

### First recheck

2026-12-20 • Reopened and rechecked the initial audit at
`12882c4461873352d4d26cf352300e9c2d8987c9`,
one commit ahead of local origin/main. The reviewed working diff updates
[peer-api.md](../peer-api.md), this report and the [index](index.md).
The [progress row](../prompts/PROGRESS.md) returned to COMPLETE after
review. No downstream stage had started. The architecture, portable sources,
headers, examples, tests and consumer inputs match the initial base.

- `ecosystem-core-audit` now traces the byte entry points, reset paths,
  competing bindings and verification outcomes alongside the original
  read and failed-write cases.
- `sibling-parity` now has 265 rows (29 adopt, 222 adapt, 14 omit).
  Rechecked the [source key](../peer-api.md#source-key) and all three
  inventories against pinned Git objects. The later MB85RC README and
  changelog are a separate documentation delta. Checked the TMP11x
  wrapper at `922cc94d9bb517f137aa8f408d4b7b57686f5c08` only. Its bytes
  were unchanged at local origin/main `ec59ccc35d2863eff03224c533dc17bbb15ba37f`
  and checkout `4e1a4874af87e2b1c306e19a5bec010eb85a2b8c`.

### Initial audit

2026-12-20 • Inspected main at `5152e44530f27b4f33881e7add8fb4d3fb021b13`,
matching local origin/main.
No predecessors or alternatives. AgentCore owns synchronization and Git
writes. The tested working diff adds [peer-api.md](../peer-api.md), this
report, [index](index.md) and [progress](../prompts/PROGRESS.md) entries
and changes three checkout scripts. No consumer inputs changed.

- `ecosystem-core-audit` covers the [public foundation](../peer-api.md#what-callers-can-rely-on-today),
  [calls and failure traces](../peer-api.md#peer-call-traces) and
  [1-Wire walkthroughs](../peer-api.md#1-wire-acceptance-walkthroughs).
- `sibling-parity` is the [matrix](../peer-api.md#reading-the-matrix),
  with 250 disposition rows, including 13 specific omissions. Its
  [source key](../peer-api.md#source-key) fixes all full revisions.
  Compared clean AT21CS11, 24Cxx and MB85RC objects and historical TMP1x2
  using Git status, rev-parse, ls-tree -r and show. Used the original
  [DS2431 Rev 16](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=9)
  and [DS24B33 Rev 6](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=10)
  command descriptions for the comparison. Stage 3 owns full protocol evidence.
- [check_repository.py](../../scripts/check_repository.py) check_inventory
  requires the matrix via REQUIRED. [test_check_promptset.py](../../scripts/test_check_promptset.py)
  check_exports exercises deletion (CHECKOUT_FILE) and both manifest
  and tar injection (PACKAGE_MEMBERS) with the offending path and clean
  controls. [check_package.py](../../scripts/check_package.py) prepare_client
  includes the path as a dirty-tree sentinel. validate_exports and
  verify_archive retain independent expectations.

PASS for the checkout checks below. The first suggestion was stage 1.
The integrated checkpoint selects stage 2. The regression suite passed
before and after the inventory change, including the checkout and packed
membership controls plus 242 metadata, evidence and resume cases.
Cleanup approval failed for the ignored build-audit1 directory.

~~~powershell
python scripts/check_promptset.py --next
python scripts/check_promptset.py
python scripts/test_check_promptset.py
python scripts/check_repository.py
git diff --check
git diff --cached --check
~~~

### Local verification

Windows • Python 3.12.10, CMake/CTest 4.0.1, MinGW GCC 15.1.0.
The following commands ran separately from the repository root.

~~~powershell
git grep -n -E 'RomId|crc(8|16)|Crc(8|16)' -- include src tests examples scripts
git grep -n -w -e romCrcValid -e familyCode -- include src tests examples
cmake -S . -B build-audit1/native -G "MinGW Makefiles" -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS="-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -fno-exceptions -fno-rtti"
cmake --build build-audit1/native --config Release --parallel 2
ctest --test-dir build-audit1/native -C Release --output-on-failure --no-tests=error
./build-audit1/native/rom_crc_example.exe
& "$HOME/.platformio/penv/Scripts/python.exe" scripts/check_package.py build-audit1/offline --offline
cmake -S build-audit1/offline/client -B build-audit1/packed -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build-audit1/packed --config Release --parallel 2
ctest --test-dir build-audit1/packed -C Release --output-on-failure --no-tests=error
~~~

PASS for both searches, native build, crc_and_rom (1/1) and example (valid
ROM, family 0x02). PASS for PlatformIO Core 6.1.19 offline filters,
12 matching members and bytes, isolated Release build and packed_client
(1/1). Used the managed user-profile installation because the configured
core directory contained 6.2.0. An initial Ninja 1.12.1 configure stalled
during compiler detection and was stopped. The fresh Makefiles build above
used the same compiler.

BLOCKED for additional online CLI validation. The same pinned interpreter
with `scripts/check_package.py build-audit1/package` could not load SPDX
3.27.0 and temporary cleanup was denied. Escalation failed and a fresh
workspace-temp retry did not resolve access. Repeat without --offline in
a fresh output directory with SPDX and temp access. The [verification
procedure](../prompts/VERIFICATION.md) allows offline filter and client
evidence here. Full CLI validation remains required in CI.

### Resumed verification on 2026-12-20

Repeated both searches and the Release commands above with
`build-review1` replacing `build-audit1`, using the same tool versions.
PASS for the native test (1/1), example (valid, 0x02), pinned offline
pack (12/12 files), and isolated packed client (1/1). Both archive
fingerprints matched the initial offline run. The scripts and all
consumer inputs were unchanged throughout the recheck.

The additional online command
`& "$HOME/.platformio/penv/Scripts/python.exe" scripts/check_package.py build-review1/package`
remained BLOCKED on SPDX lookup and temporary directory access.
The outside-sandbox retry with `build-review1/cli` could not start
because the approval request failed. Use the full CLI check in CI.

PASS for the checkout commands above, including the manifest and archive
leakage tests, 242 prompt cases and the stage 2 resume suggestion.
Also checked the full working change with
`git diff --check 5152e44530f27b4f33881e7add8fb4d3fb021b13`.

## Review

### Final review on 2026-12-21

Two independent read-only reviews ran concurrently against the initial
base through `ec8b7f933620e8cd1a2a95a84deb7de72e147514`. Rechecked
the interim edits at `1906ae31209ceda3bb298cde029f628066e10309`
against MB85RC Version.h, Arduino printVersionInfo, IDF handleCommand
and all eleven procedures in 24Cxx tools/hil_bench.py run_procedures.
Verified the optional model and write-enabled timeout branches separately.

- **Sources and requirements.** Confirmed the fixed MB85RC256V aliases
  in CommandTable.h and memorySize against test_memory_size. Separated
  the payload, fill and poll limits using fillDetailed, pollTransfer and
  test_transfer_fill_clamps_high_instruction_budget. Traced the 24Cxx host
  Run.finish → restore_commands path separately from CLI restoration.
  Added refusal cases for unauthorized restoration and unresolved effects.
- **Implementation and consumers.** Traced short serial writes in both
  tools/hil_runner.py implementations and the foreign-job refusal in
  24Cxx test_hil_runner.py. Added cases for zero follow-up bytes,
  MB85RC scratch relocation, truncated ranges and both stress failure paths.
  Compared all workflow triggers. The local main push filter leaves tag
  pushes uncovered. Stages 2, 60 and 61 own the [release check](../peer-api.md#workflow-jobs-and-reconciliation).

Reread the [full prompt](../prompts/1_ecosystem-core-audit.md) and integrated
diff. Both reviewers independently cleared the corrected matrix (SHA-256
`b279283eb95f2fc3efd5e72ce09bc4f3817728a4755b7b80be1535f124f72fd3`).
No unresolved disagreement. The diagnostic cases are acceptance criteria
for their producers. No sibling code or hardware was run.

### Initial review on 2026-12-20

Reread the [full prompt](../prompts/1_ecosystem-core-audit.md) and
reviewed the integrated diff. Compared the three pinned recursive lists,
public declarations, command tables, handlers and workflow jobs with the
matrix. Checked the reverse mapping to source files, producer stages,
shared operations and acceptance cases. No prior stage evidence to reopen.

Two concurrent independent read-only reviews covered the initial base
plus the matrix and three script changes. Both identified the same two
command discrepancies. Reproduced each in the original handlers.

- Source and requirements review checked the scaffold, lifetimes, failed
  write counts and manufacturer copy sequences. Corrected A's speed setter
  versus passive status, distinguished M's Arduino mode refusals from IDF
  dispatch and clarified the two CRC and programming timing rules.
- Implementation and consumer review checked ownership, helpers, CLI,
  error paths and archive isolation. Added all nine M IDF preview and
  confirmed forms found outside MANDATORY_COMMANDS, including the runner
  rewrite for soak tests. Expanded helper, shell and codec mappings and
  separated the owner's post-save check from the driver's final comparison.

Both reviewers independently rechecked the corrected matrix (SHA-256
`767e4702c677eee15457215fa0e8e3921a683787381e17a16e4088562f708c4e`)
and cleared the findings. No unresolved disagreement. Local tests above
cover the foundation and checkout tools only.

### Resumed review on 2026-12-20

Two fresh independent reviewers concurrently checked the initial base
through `12882c4461873352d4d26cf352300e9c2d8987c9`. Both flagged the newer
MB85RC documentation and the write-enabled 24Cxx timeout sweep. Reproduced
the latter from `tools/hil_bench.py` run_timeouts and
`tools/test_hil_bench.py` test_timeout_sweep_restores_the_original_timeout.
Separated read-only sweeps from gated fillverify and assigned offline tests
to 33. A timeout cannot authorize replay or automatic restoration.

- Source and requirements review identified AT21CS address claims and
  speed reservations, different MB85RC reset sequences, probe reset wording
  and wrapper provenance. Checked _claimAddress and _reserveStandardSpeed
  against test_bus.cpp and test_lifecycle.cpp. Added competing-owner
  refusals separately from physical ROM uniqueness and traced both shells.
- Implementation and consumer review identified the success-rate display
  and prerelease bump expectation. Checked printHealth and printDriverHealth
  and applied the [version rules](../prompts/CONVENTIONS.md#version-and-source-identity).
  Further checks of the handlers separated explicit-address probes,
  progress and retained results, and range versus single-unit mismatches.

Reread the complete prompt and integrated changes. Both reviewers checked
the revised matrix independently (SHA-256
`3b63fa18d302c94c3796da6f98c01c8536046de4e414a3c5e53b8f10c6263643`)
and cleared their findings. No unresolved disagreement.

## Next action

[Stage 2](../prompts/2_tooling-peer-audit.md) consumes both outputs.
Repeat the portable, baseline and complete parity checks at 26, 39 and 62.
SDK builds, physical tests and independent interoperability remain open.
No chip I/O, hardware qualification or release claim follows.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {},
  "reopened": null,
  "evidence": [
    {"reference": "docs/peer-api.md pinned peer walks and 333 OWE-R014 rows", "result": "PASS"},
    {"reference": "Release crc_and_rom and isolated packed_client, each 1/1", "result": "PASS"},
    {"reference": "check_exports and 242 prompt checks with the registered matrix", "result": "PASS"},
    {"reference": "Independent source and consumer rechecks of the revised matrix", "result": "PASS"},
    {"reference": "PlatformIO Core 6.1.19 CLI pack and 12 matching members", "result": "PASS"},
    {"reference": "Foundation checks run 50741169141 at the report revision, 4/4 jobs", "result": "PASS"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
