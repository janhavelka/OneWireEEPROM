# Prompt 29 — Verify version and standalone package consumers

| Field | Value |
| --- | --- |
| Stage | 29 |
| Status | PARTIAL |
| Revision | 3e4281f9be8721b7c715ac8513fe0de23f362900 |
| Outputs | `distribution` |
| Checks | BLOCKED |

## Evidence

Independent review covered `42357375a69a0c54f9afc5efdfedea7db7f7dd1d`
through `dc0ea2d` and `3e4281f`, then the repair diff on that checkpoint.
The initial worktree was clean. The shipped inputs have since changed.
The candidate check remains open until AgentCore commits those repairs.

[Stage 26](prompt_26.md) supplied the settled API and selection at
`612d98c48da7320d881361e37b03f6e1886b83c3`. I checked `compiledPart`
and `matchesSelection` in [Profile.cpp](../../src/Profile.cpp), the
[registry tests](../../tests/core_client.cpp) and the existing
[packed caller](../../tests/package_client/main.cpp). The stage 27 helpers
and expanded stage 28 external suite retain the four standard-speed
declarations. The packed client also checks CRC/ROM, bounds, refusals,
the exact uncertain extent after a partial write and the compiled identity.

The [reproduction procedure](../distribution.md) lists the ten portable
sources and commands. The distribution handoff includes these paths.

- [generate_version.py](../../scripts/generate_version.py) implements
  `sync`, read-only `check`, `set` and `bump`. The repository checker
  imports `valid_version`. Manifest `0.1.0-dev.1`, generated `Version.h`,
  CMake, Doxygen and changelog agree. Component metadata is checked when
  present. [Version.cpp](../../src/Version.cpp) returns the linked
  version and `SourceRevision.h` identity without Git lookup.
- [OneWireEEPROMSources.cmake](../../cmake/OneWireEEPROMSources.cmake)
  feeds native and root IDF registration. PlatformIO filters the same
  inputs. The [composition fixture](../../tests/package_client/CMakeLists.txt)
  links the direct client and `memory_adapter` to
  `OneWireEEPROM::OneWireEEPROM` and can add a separate `packed_fake`.
- [prepare_client](../../scripts/check_package.py) verifies the selected
  commit and packs dirty disposable copies. `check_members` and
  `verify_archive` enforce separate inventories of 37 consumer and eight
  support files. The support package includes the MIT notice,
  `TestSupportIdentity.cmake`, `FakeBus`, supporting headers and fake client.
  Neither the production install nor the consumer archive contains the fake.

### Committed checkpoint before repairs

`python scripts/check_package.py PACK --offline --candidate 3e4281f9be8721b7c715ac8513fe0de23f362900`
passed. The external direct client and ROM example ran first. Original
and moved prefix clients passed. Direct and relocated compositions each
passed both client tests with that SHA. Installed headers matched the
archive bytes. See `pack.log`, `candidate.log` and `pack-*-identity.json`
under ignored `build/p29-review/finish/`.

| Checkpoint archive | Members SHA-256 | Contents SHA-256 |
| --- | --- | --- |
| Consumer | `ea8cd31b1f5b600e3554bb17c165f012a4046693226dfdeb4d3f4f8c101b5c3c` | `85744218a32e27db397744ad582c6a36b04afa4c6a96ab34aa39294291aeb389` |
| Native support | `a3208eefa4d6a323af0da04239123e4bf7bba12a1215d1cc54de3e855ff4ea7d` | `9073d0c08465c9e18e1df0859a1e38859b91cbe867fbadeb289d4e1ee4a895aa` |

### Repair verification

Windows console CPython 3.12.10, Git 2.52.0.windows.1, MinGW GCC 15.1.0,
CMake 4.0.1 and PlatformIO Core 6.1.19 were used. The managed interpreter
was `%USERPROFILE%\.platformio\penv\Scripts\python.exe`.
[pio.cmd](../../scripts/pio.cmd) rejected Core 6.2.0 and selected the
adjacent `pio.exe` at 6.1.19. External builds used MinGW Makefiles.
Logs below are under `build/p29-review/finish/`. Earlier stage work
remains in `build/stage29/` and `build/p29-review/`.

| Check | Local evidence |
| --- | --- |
| Version and packaging | PASS in `verified.log` from `python scripts/test_distribution.py OUT --pio-cache CORE --pio-worktree`. All prerelease bumps, promotion, deterministic sync, stale metadata independently of the header, malformed and missing inputs, wrapper probes, spaces, fallback and exit codes. Modified, missing, untracked, swapped, leaked, mixed and transient inputs were rejected. |
| Independent consumers | PASS in `verified.log`. Direct, composed, absent, copied, stable exact, original and relocated lookups and separate fake. Checked compile inputs and link maps, no checkout header fallback, duplicate providers, version and selection conflicts. The IDF host registration stub built baseline and disabled inventories. `walk.log` repeats the documented commands on repaired fixture B including the moved install with both tests. |
| Caller-owned component | PASS in `clean-client.log`. With Python, Git and PlatformIO absent from PATH, a standalone CMake project compiled the packaged source list into its own target. That client and a separate relocated client reported the expected fixture B SHA. |
| PlatformIO Native | PASS with Native 1.2.1 and SCons 4.40801.0 cached locally. `lib_deps` used a detached Git checkout at `40ee4c770ac0f25a425a17fa23c51889233e6cb2` via `symlink://`. Both default and explicitly disabled builds retained four tracked exclusion probes, compiled only ten sources plus main and printed `0.1.0-dev.1 unverified`. The copied CMake client printed the same. |
| Working-copy pack | PASS in `working-final.log`. `check_package.py OUT --offline`, extracted client 1/1 and ROM example. The old SHA failed with `SOURCE_INPUT` on CMakeLists.txt before output creation in `stale-checkpoint.log`. |
| Native and API | PASS in `host.log`, `independent.log` and `api.log`. The [workflow](../../.github/workflows/ci.yml) strict Release flags, `run_host_tests.py` and external `--suite client` passed 38/38 and 4/4 including the fault sweep. ROM example passed. `check_doxygen.py` on clean copied inputs with 1.13.2 passed 14 headers, 786 declarations, links and warning controls. |
| Registration | The workflow registers both packages, the explicit Git transport and Windows checkout parity. Local YAML and job structure checks passed. Remote `package`, `package-windows`, `native`, `native-debug`, `sanitizer` and `doxygen` remain unverified under D052. Online SPDX validation and actual Linux comparison were not run offline. |
| Repository | PASS in `checks.log`. `generate_version.py check`, `check_promptset.py` with and without `--next`, `test_check_promptset.py` (282 cases), `check_repository.py` and working, cached and base-to-diff whitespace checks. |

Repaired fixture commits `3966bb05dc7b70acb41b47cb4ed19946ad119199`
and `776fdb1c37a4cd2703877dd3eb1fb04614acc32a` differed only in
`fixture-marker.txt`. A separate tar and Git comparison checked all
eight archives including the checkpoint and repack, original blobs,
license, LF, transfer hashes and compact JSON fingerprints. Only the two
identity members varied between fixtures. Both B fingerprints reproduced
for each archive. See `independent-archives.log` and
`{a,b,repack-b}-*-identity.json`. Fixture B contents hashes were
`8fb379a7fad5d1484dfe424413c0b06f674164be4f148766c9ffea67ab13f976`
and `d51f249d020858b525ebd5263dc596f3c46b31a73feb962970d7d9f3adf2e078`
for consumer and support respectively. These are fixture results only.

## Review

I reread [prompt 29](../prompts/29_distribution.md) against the full
diff, stage 26 evidence, [peer tooling rows](../peer-api.md#template-distribution-and-release)
and [source map](../prompts/SOURCE_MAP.md). The pinned 24Cxx generator
at `104dd7e3` and TMP11x wrapper at `922cc94` match their respective
local HEAD files at `d298f17` and `892a93e`. This was an independent
software review. No hardware, SDK or TEDS qualification is claimed.

- Two sibling directories could each import a different provider and
  link both archives. A Ninja compiler probe stalled. MinGW Makefiles
  reproduced the duplicate link in `duplicate.log`. The config now promotes the
  imported target to global visibility. The same prefix works across
  siblings and a different one fails at configure time.
- Installing a prerelease over a stable prefix let a lookup for
  `1.0.100 EXACT` succeed against `0.1.0-dev.1` in `overwrite.log`.
  The prerelease now replaces the old version file and rejects numeric
  requests. The installed client also checks the config's full version.
- The previous preprocessor guard treated `ON` as zero and could miss
  consumer-only definitions. The public profile header rejects enabled
  values. A transient edit could also reach both staging trees while
  leaving the repository snapshot unchanged. `check_extracted_candidate`
  now checks both payloads against the original Git bytes. Individual
  source and fake mutation cases failed as expected.
- Direct `git+file` installation failed at the disposable clone directory
  with Windows access denied in `git.log`. The escalation request failed.
  The pinned worktree route above verifies a local Git dependency.
  The Git transport itself remains unverified. Repeat without
  `--pio-worktree` on a host permitting the temporary Git clone.

## Next action

AgentCore owns Git writes. Local main started two commits ahead of its
cached upstream. After it records the repairs, use the [candidate procedure](../distribution.md)
from that new SHA in a fresh external directory. Check both packs, the
standalone client, installed and moved clients, and matching support.
Record the new consumer identity in `archive` and both support hashes here
before closing the report, index and progress. Stages 31 and 32 own SDK
links. Stages 34, 36 and 37 regenerate fixtures with `--fixtures-only`.
Stage 35 reuses the composition fixture. Merge, release and physical
requirements remain open.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {
    "26": "612d98c48da7320d881361e37b03f6e1886b83c3"
  },
  "reopened": null,
  "evidence": [
    {"reference": "pack.log and candidate.log at 3e4281f before shipped repairs", "result": "PASS"},
    {"reference": "verified.log, walk.log and independent-archives.log for the repaired fixtures", "result": "PASS"},
    {"reference": "host.log, independent.log, api.log and working-final.log", "result": "PASS"},
    {"reference": "clean-client.log and checks.log for standalone builds and repository regressions", "result": "PASS"},
    {"reference": "git.log, direct PlatformIO git+file transport denied in the disposable directory", "result": "BLOCKED"},
    {"reference": "stale-checkpoint.log, repaired package requires a new AgentCore candidate commit", "result": "BLOCKED"},
    {"reference": "Online CLI SPDX validation and deferred remote jobs including Windows and Linux parity", "result": "NOT RUN"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
