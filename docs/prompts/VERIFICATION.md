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
and any staged changes. Check `library.json` against the actual files and
the [active export policy](COMMON.md#checkpoint-and-resume-rules). Test packaging
from an isolated checkout with an untracked sentinel. Compare the expected
members and contents, then build a separate client using only the distribution.
Verify version and license consistency, portable headers, public documentation
and example commands. Run the documented API documentation checks once available.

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
29, 31 and 32. Record SDK commit, board, compiler, configuration and
dependency revisions per job. Build the default core without any SDK.
Compile ESP32-S3 first, then S2 and P4 where supported on ESP-IDF v6.0.1
and v6.1.1. Report S31 preview and unavailable combinations separately.
Use PlatformIO Core 6.1.19 and [pioarduino 55.03.311](https://github.com/pioarduino/platform-espressif32/releases/tag/55.03.311)
for the S3 DevKitC-1 and S2 Saola-1 environments. This Arduino platform
uses ESP-IDF 5.5.5. Count neither Arduino build as a native IDF 6.x build.
A linked backend proves no physical timing or programming capability.

## Remote CI and release readiness

Preserve automatic triggers, required checks and hooks. Batch deliberate remote
runs at CI checkpoints, material integration changes and revised candidates.
Reuse an applicable run for the same SHA. Keep hardware access, private fixtures
and restricted material out of public runners.

1. **Verify the candidate.** Run affected local checks. In a manual
   session commit and push the candidate under the AGENTS.md Git workflow.
   In AgentCore, record the base, diff and local evidence, leaving remote
   checks pending. The runner owns commits and pushes. After the push the
   lead verifies the exact SHA outside the worker. In either case identify
   the matching workflow. Inspect each required job to a terminal result. Record the SHA,
   job links, versions, test counts and failures. Fix confirmed defects and
   repeat for the corrected SHA. A pending, canceled, skipped or unavailable
   job cannot count as a pass. If access is missing, keep the remote checkpoint
   blocked and continue independent local review.
2. **Verify the delivered revision.** Record the candidate evidence in the
   report and update the index, progress and package inventory. If this creates
   another commit, the report still describes the tested candidate. Recheck
   the delivered SHA separately, including package changes caused by reports.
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
