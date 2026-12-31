# Verification and evidence levels

Start with the active prompt's acceptance checks. Run the relevant sections
below from the repository root. Record exact commands, versions, test counts,
revision, output artifacts and PASS, FAIL, NOT RUN or BLOCKED per check.
A missing SDK or CI service leaves the affected evidence open. It does not
prevent unrelated local work or an independent review of available evidence.

## Plan, documentation and package inventory

~~~sh
python3 scripts/check_promptset.py --next
python3 scripts/test_check_promptset.py
python3 scripts/check_repository.py
git diff --check
git diff --cached --check
~~~

On Windows, where `python3` may be only a Store alias, run the same scripts with
`python` and record its version. Check working changes
and any staged changes. Check developer inventory separately from the
[consumer export list](COMMON.md#checkpoint-and-resume-rules). For
package or consumer changes use Python with PlatformIO Core 6.1.19
and a fresh output directory. The [package checker](../../scripts/check_package.py)
rejects extra root files that PlatformIO would add automatically, then
prepares a dirty disposable copy with sentinels. Check every member
and byte before building the independent client from the archive alone.

Keep a passing control for each checker regression. Change one invariant
per negative fixture and assert its stable diagnostic ID and relevant
path or row. Preserve coverage for missing checkout files, duplicate
manifest keys, altered filters, automatic PlatformIO additions, missing
or leaked members, changed bytes and line endings. Cover portable
`.c` and `.hpp` inputs, computed and SDK includes, reviewed exceptions,
empty source registers and unknown citations.

~~~sh
python3 scripts/check_package.py build-package
cmake -S build-package/client -B build-client -DCMAKE_BUILD_TYPE=Release
cmake --build build-client --config Release --parallel 2
ctest --test-dir build-client -C Release --output-on-failure --no-tests=error
~~~

If SPDX lookup is unavailable, `--offline` exercises the pinned archive
filters and client preparation only. Report CLI validation separately.
CI requires the full CLI check. Keep SDK builds separate.
Verify version and license consistency, portable headers, public documentation
and example commands. Run the documented API documentation checks once available.

### Candidate archive identity

Stage 29 delivers the [packaging and isolated-client procedure](../distribution.md).
The one-argument pack check above is an unverified working-copy control.
For candidate evidence, pass `--candidate` with the full selected HEAD.
Run the procedure at
29, 34, 35, 61 and 62 from the exact candidate checkout with a fresh output
directory, using the commands above. From 29 verify the [source revision
member](CONVENTIONS.md#version-and-source-identity) against the candidate
before hashing the staged contents. Confirm all selected inputs match
the tested commit. A local diff or synthetic revision can exercise the
procedure. Keep those results in prose, leave `archive` null and keep
the stage open until the real candidate passes. Apply the same rule to
source identity for linked SDK images.
Record the candidate SHA, packer version and archive and client check
results. The packer writes `archive-identity.json` with SHA-256 fingerprints
of the sorted member names and the sorted mapping of names to hashes of
unpacked bytes. Both use compact JSON with ASCII escaping. Archive order,
timestamps and compression metadata do not affect those fingerprints.
Pin LF in [.gitattributes](../../.gitattributes) for every shipped text
file. Reject CRLF inputs before packing and compare the extracted bytes
unchanged. Check that clean Windows and Linux checkouts agree.
Record both consumer fingerprints in the [report's archive field](../reports/index.md#structured-evidence).
From 29 also package the reusable fake separately as native test support
at the same revision. Verify its own exact inventory and both fingerprints
in the evidence section. Test the consumer alone first, then combine the
extracted artifacts for host tests with the checkout hidden. Exclude test
support from PlatformIO and the production install. Repeat both packs and
the isolated builds after candidate inputs change.

## Native code and consumers

Use clean build directories for changed toolchains, flags or package modes.

~~~sh
cmake -S . -B build -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure --no-tests=error
./build/rom_crc_example
~~~

For multi-configuration generators use the matching Release executable path.
Check the registered tests and actual assertion behavior in Release builds.
Register new native, CLI, replay and negative tests in the relevant host suite
and CI as they land. Run the updated suite after additions. A zero-test build
cannot establish coverage.

## Public API documentation

Stage 2 pins [Doxygen 1.13.2](https://github.com/doxygen/doxygen/releases/tag/Release_1_13_2)
as in [24Cxx CI](SOURCE_MAP.md#tooling-and-project-files). Record and
verify artifact provenance, checksum and license when provisioning.
Create `build/doxygen` in a clean build tree. Require `doxygen --version`
to report 1.13.2, then run `doxygen Doxyfile`
from the root locally and in CI. Use this minimum configuration.

```ini
INPUT                  = include README.md CHANGELOG.md SECURITY.md examples/README.md
USE_MDFILE_AS_MAINPAGE = README.md
IMPLICIT_DIR_DOCS      = NO
FILE_PATTERNS          = *.h *.hpp *.md
RECURSIVE              = YES
OUTPUT_DIRECTORY       = build/doxygen
GENERATE_HTML          = YES
GENERATE_LATEX         = NO
EXTRACT_ALL            = NO
EXTRACT_PRIVATE        = NO
EXTRACT_STATIC         = YES
WARNINGS               = YES
WARN_IF_UNDOCUMENTED   = YES
WARN_IF_UNDOC_ENUM_VAL = YES
WARN_IF_DOC_ERROR      = YES
WARN_IF_INCOMPLETE_DOC = YES
WARN_NO_PARAMDOC       = YES
WARN_AS_ERROR          = FAIL_ON_WARNINGS
```

Document files and namespaces. Compare input and generated declarations
with all installed public headers. Keep the examples README as a linked
page and test the link from the main page. Extend patterns and paths for
each new suffix, opt-in public tree and user guide as delivered. Check
contributor and planning links separately with the repository checker.
Each stage that adds, renames or removes a public symbol updates the
expected declarations and compound kinds in
[check_doxygen.py](../../scripts/check_doxygen.py) in the same change.
Keep rejecting every unlisted one. Exclude private evidence. In disposable
copies individually remove documentation from a public member, an enum value and a parameter.
Require the matching warning and nonzero exit each time. Verify clean
generation again in 38 and 61. Keep generated output out of source packages.

## Development with CI deferred

When [SEQUENCE.json](SEQUENCE.json) marks both 38 and 61 with
`"archived": true`, [OWE-D052](../decisions.md#dispatch-and-evidence-rules)
overrides the remote waits below and in individual development prompts.
The checker and both runners skip those two prompts. Leave their progress
and evidence untouched. On 2026-12-31 the owner also disabled the
`Foundation checks` workflow in GitHub, so pushes start no checks. Leave
it disabled until [67](67_hil.md).

- Keep registering tests and jobs. Run applicable local checks and record
  any remote-only coverage as `NOT RUN` with the job name and reason.
  Do not dispatch, poll or wait for remote CI during development, including
  audits and stages 25, 28 and 30. Fix known failures.
- Complete a stage once its local checks, reviews and other prerequisites
  pass. Deferred CI alone does not require `RESULT: CI_PENDING`. Keep
  archive identity, SDK evidence, hardware authorization and all other
  gates in force. Without exact CI evidence, reviews 39 and 62 can issue
  only a partial product verdict.
- To restore normal CI at 67, run `gh workflow enable ci.yml`,
  remove the `archived` fields on 38 and 61, rerun
  `python scripts/check_promptset.py --next` and refresh the active runner's
  selection. Reconcile deferred jobs at 38 and 61 before claiming release
  readiness. Required merge and release checks always apply.

## CI ownership

The stage that adds a check owns its CI registration and first exact-SHA
result. Earlier producers register new tests in the existing native suite
as they land. Optional producers extend the jobs for their enabled scope.

Under [OWE-D049](../decisions.md#dispatch-and-evidence-rules) a stage that
adds or changes a CI job waits for it on the pushed SHA. So do 25, 28 and
30, since their sanitizer cases need the Linux runner where the local
compiler has none. A stage that only adds cases to an existing job can
finish on passing local checks. Record its CI result as `NOT RUN` in the
evidence. The next audit that covers the stage verifies those jobs on the
pushed SHA before it completes. Reviews 39 and 62 can instead list the
open jobs under a `partial` verdict, and 38 or 61 closes them. A failed
job reopens its producer and every dependent stage.

| Producer | Owned coverage |
| --- | --- |
| 2 | Register the host entry point and the pinned public API check in `doxygen` |
| 5–24, 27 and 63 | Native Release tests for portable APIs, evidence, replayable faults and compile checks |
| 25 | Cross-profile faults under ASan and UBSan in `sanitizer` |
| 26 | Native two-profile consumer, registry and selection checks |
| 28 | Strict Release external consumer and `native-debug` tests, GCC analysis and sanitizer client coverage |
| 29 | Consumer and native test-support archives, version and standalone clients in `package`. Compare both identities in `package-windows` and exercise the Windows wrapper. |
| 30 | CLI and its deterministic parser regressions in native and sanitizer jobs |
| 31 | ESP-IDF jobs with structural checks and per-target sizes |
| 32 | PlatformIO/Arduino jobs with structural checks and per-target sizes |
| 33 | Host `runner` job for framing, soak limits and replay, with bounded parser regressions under sanitizers |
| 34 | Test the packed version and revision through the integrated console and runner in host CI |
| 35 | Packaged owner example through the isolated client |
| 40–43, 45–53, 64–65 | Selected and disabled configurations, including redirection fuzzing in 49 and applicable target variants |
| 55 | Capture schema, correlation, soak dry run and synthetic replay in host CI |
| 60 | Documentation, version and compile-tested examples |
| 38 and 61 | Reconcile all applicable producers, exact revisions, jobs, test counts, artifacts and gaps |

Audit owners rerun the producer's relevant jobs and challenge their evidence.
At 38 record every completed backend row and its revision. At 61 repeat the
foundation jobs and include all applicable extensions and every delivered
backend row.
Map the actual jobs to the [CI record](../reports/index.md#structured-evidence).
Record the image digest produced by each SDK job separately from the
image reviewed in 36 or 37. The embedded source revision changes the
image on every commit. Under [OWE-D050](../decisions.md#dispatch-and-evidence-rules)
a backend review or measurement carries to a later candidate only if a
clean rebuild of that candidate with the reviewed `SourceRevision.h`
reproduces the reviewed image digest under the same SDK and configuration.
Use that build for comparison only. Record both revisions and digests.
An Arduino image may differ only in the build metadata fields accepted
in 37. Any other difference needs a new review and new measurements. Finish
changes to shipped code before a campaign starts.
Physical stages record bench results separately. An advertised SDK build
needs both the applicable job and the matching independent review. Pending,
canceled, failed, skipped or unavailable jobs leave the applicable CI gate open.

Stage 29 checks the host archive, version and source inventory with a clean
client. Use stages 31 and 32 for ESP-IDF and Arduino/PlatformIO builds.
Keep an actual framework package test distinct from the host archive test.
Use a separate debug build for native fault injection. Keep physical timing
and power measurements in the applicable hardware campaign.

Follow `.github/workflows/ci.yml` for current compiler flags, toolchain pins
and job commands. Use the managed PlatformIO installation. On Windows prefer
`scripts/pio.cmd` when available. Record missing tools and exact commands for
reproduction. Do not silently drop a required test or lower an acceptance bar.

## Backend builds

Use [OWE-D023–D025](../decisions.md#p1-engineering-decisions) for stages
29, 31–32, 36–38, 64–65 and 61. Record SDK commit, board, compiler, configuration and
dependency revisions per job. Build the default core without any SDK.
Compile ESP32-S3 first, then S2 and P4 where supported on ESP-IDF v6.0.1
([8c19b15](https://github.com/espressif/esp-idf/tree/8c19b156084a0753687347cca1f5355782893533), compatibility)
and v6.1.1 ([051e4c4](https://github.com/espressif/esp-idf/tree/051e4c4eb20346e043cdd47bc388fde75ff8af63), consumer).
ESP32-S31 is a supported target in v6.1.1 and absent from v6.0.1. Report
it and unavailable combinations separately.
Use PlatformIO Core 6.1.19 and [pioarduino 55.03.311](https://github.com/pioarduino/platform-espressif32/releases/tag/55.03.311)
for `esp32-s3-devkitc-1` and `esp32-s2-saola-1`. This Arduino platform
uses ESP-IDF 5.5.5. Count neither Arduino build as a native IDF 6.x build.
A linked backend proves no physical timing or programming capability.

Stage 29 preserves the portable root `idf_component_register` and
`library.json` source selection. Use local components with explicit
paths and dependencies. No registry resolution or automatic download.
For stage 31 place the unpacked core under `OneWireEEPROM` and add it to
`EXTRA_COMPONENT_DIRS`. Add `backends/esp32/idf` only for opt-in clients.
Register that component with `REQUIRES OneWireEEPROM` and name the SDK
components used only by the implementation in `PRIV_REQUIRES`. Check
registration against the [v6.0.1](https://docs.espressif.com/projects/esp-idf/en/v6.0.1/esp32s3/api-guides/build-system.html)
and [v6.1.1](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32s3/api-guides/build-system.html)
build guides. Stage 32 adds an opt-in
`backends/esp32/arduino` library with its own source list. Keep any shared
implementation under `backends/esp32` and select exactly one provider.
Ship supported targets and their build files explicitly. Require no
`idf_component.yml` for local registration. Any future managed dependency,
including `espressif/onewire_bus`, requires review of exact source revision,
provenance, license, transitive pins and timing, a matching manifest and
offline provisioning before use. No implicit dependency on Arduino OneWire.

### Structural CI

Stages 31 and 32 add their jobs with the backends. Stages 36 and 37
independently repeat and challenge them. Stage 38 reconciles the results.
Use the [AT21CS11 comparison](SOURCE_MAP.md#esp32-comparison).

1. Link the unpacked core alone and each explicit adapter separately.
   Check compile inputs and link map for exactly one core, the intended
   backend and no fallback to the checkout. Run the default IDF build
   and cover both PM disabled and `CONFIG_PM_ENABLE=y` with distinct
   configurations. Verify generated configuration,
   effective CPU clock, tick rate and optimization against the job.
   Check the actual bundled Arduino SDK separately. A fixed SDK build
   cannot stand in for the missing PM variant. Set
   `CONFIG_APP_REPRODUCIBLE_BUILD=y` for IDF and `PROJECT_VER` from the
   library version, so no Git description enters the image. Show that two
   clean builds give one digest. Build Arduino twice from one path. If the
   images differ, list the offset, field and cause of each difference.
   Review 37 can accept only build metadata such as a timestamp or a
   checksum over it, never code, constants or configuration.
2. Use target `objdump` on objects and linked ELF with a reviewed list
   of required symbols and sections. Fail on missing objects, helpers,
   callees, literals or data in inaccessible flash on cache-off paths.
   Include callbacks and inlined code via disassembly and map evidence.
   Check lock acquisition/release references and their failure paths
   where relied on, and absence of unintended PM dependencies when off.
3. Check the pinned version's generated interrupt configuration and
   actual allocation flags, priority, masking and cache-safe ISR paths.
   For RMT compare TX and RX separately, including refill and encoder
   placement. For example [IDF v6.0.1 S3, Cache Safe](https://docs.espressif.com/projects/esp-idf/en/v6.0.1/esp32s3/api-reference/peripherals/rmt.html#cache-safe)
   uses `CONFIG_RMT_TX_ISR_CACHE_SAFE` and `CONFIG_RMT_RX_ISR_CACHE_SAFE`.
   Re-derive names from each pin. Fail on ignored options. Test negative
   fixtures for misplaced code or data, missing PM behavior and wrong
   interrupt configuration. Retain configuration, symbols, maps and logs.
4. For other implementations require equivalent, checked worst-case bounds
   through cache stalls, flash activity on another core, interrupt load,
   clock changes and peripheral starvation. Require neither IRAM nor a
   particular lock where independent evidence proves the bound.
   Reapply [master conformance](ENGINEERING.md#master-conformance).
   Record read and programming verdicts separately from measurements.

## Remote CI and release readiness

Preserve automatic triggers, required checks and hooks. Batch deliberate remote
runs at CI checkpoints, material integration changes and revised candidates.
Reuse an applicable run for the same SHA. Keep hardware access, private fixtures
and restricted material out of public runners.

Stages 38 and 61 require an already pushed candidate with verified
results. Stages 29, 34, 35, 61 and 62 require a committed candidate
for archive evidence. The same applies to firmware identity. When a
needed commit or push would only occur after runner completion, record
`PARTIAL` or `BLOCKED` with that gate open. Outside the runner session
the lead can synchronize the candidate, verify its exact jobs and resume
the checkpoint. Never mark an incomplete review passed to trigger a push.
In AgentCore end a review that only waits for CI with `RESULT: CI_PENDING`.
Recording the pass there makes no commit. Once the jobs pass, the lead
closes the report, index and progress row together in one commit.

1. **Verify the candidate.** Run affected local checks. In a manual
   session commit and push the candidate under the AGENTS.md Git workflow.
   In either runner, record the base, diff and local evidence, leaving remote
   checks pending. The runner owns commits and pushes. After the push the
   lead verifies the exact SHA outside the worker. In either case identify
   the matching workflow. Inspect each required job to a terminal result. Record the SHA,
   job links, versions, test counts and failures. Fix confirmed defects and
   repeat for the corrected SHA. A pending, canceled, skipped or unavailable
   job cannot count as a pass. If access is missing, keep the remote checkpoint
   blocked and continue independent local review.
2. **Verify the delivered revision.** Record the candidate evidence in the
   report and update the index, progress and repository inventory. If this creates
   another commit, the report still describes the tested candidate. Recheck
   the delivered SHA separately. Keep reports out of consumer inputs.
   From 29 a repack of a report-only commit changes the generated source
   revision and contents fingerprint. Reproduce the original candidate
   from its recorded SHA for reviews. A new candidate requires fresh
   archive and CI evidence even when only the revision member differs.
   Give its hash and exact run results in the final handoff. No additional
   commit is needed just to record that commit's own hash.

For a release verdict, check the exact proposed revision, all required jobs,
distribution contents and the evidence for every advertised feature. Reopen
affected checks when inputs change. Explicitly identify outstanding gates.
The promptset ends with a review. Tagging and publication require separate
owner instructions.

## Evidence scope

| Evidence | What it establishes |
| --- | --- |
| Source review | Exact edition, scope, permitted use and identified ambiguities |
| Host tests | Specific vectors, boundaries, faults and portable consumer behavior |
| Target link | Toolchain, selected features and linked example at an exact revision |
| Bench | Observations on identified hardware, power, firmware and fixture |
| Interoperability | Captures exchanged with a named independent implementation |
| Consumer adoption | Actual product revision, reviewed dependency pin and product tests |

Keep identifying or restricted data outside public reports. Retain permitted
references to original measurements, capture conditions and reproducible test
inputs. See the [project verification record](../verification.md) for additional
evidence and the [report format](../reports/index.md) for checkpoints.
