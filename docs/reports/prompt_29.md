# Prompt 29 — Verify version and standalone package consumers

| Field | Value |
| --- | --- |
| Stage | 29 |
| Status | COMPLETE |
| Revision | 2c77ef9917e35a75dc36f2195a11adfbd123790b |
| Outputs | `distribution` |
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

Version bump, promotion, drift, inventory, repack, revision swap,
leaked or missing fake and mixed pairs passed their controls. Isolated
direct, composed, installed, moved and copied clients passed provider
and map checks. Native PlatformIO builds from a local Git worktree checked
baseline, disabled and enabled selection and rejected option loss.

The SDK requirements pass resolved two root CMake includes against
the launch directory. Starting inside the library masked the failure
at `f7ce398`, `39944ce` and `b4bd0e9`, including S3. Discard all
pre-fix IDF matrices and CSVs as consumer evidence. At `fde20b8`
the component anchors paths to its list file and the checker starts
outside the library. See [31](prompt_31.md) for the replacement runs.

### Earlier checkpoint at b4bd0e9

### Reopened on 2026-12-31

New consumer and fake bytes and stricter extracted inventory and source
checks invalidate the previous package approval. The candidate check in
scripts/check_package.py now rejects extra extracted files before reuse. The
distribution controls must also reject multiline source overrides and
mismatched pairs.

Previous checkpoint 12335b1f7c5add1c364b06b810e20fffc6626962 used 26 at
612d98c.

On b4bd0e9, `python scripts/check_package.py P --offline --candidate SHA`
with PlatformIO 6.1.19 reproduced the lead's two identities. An initial
run rejected concurrent report edits. A fresh directory passed.
SHA-256 in member and content order follows.

- Consumer (79)
  `dae8968a5811a733c9b7c44b2652ed51d40b4b6dfb9bab6c0fd2a06e5d53902d`
  `4985a0dc57810b82ae22c87d0c636e93926838977855198ee25919dc284a4807`
- Test support (12)
  `34489cb8ff1a9e43a1b4370fbf4fcc84c40c9c2dc9298135abb27f11154b2441`
  `173793f1cf24bbdf71b6561b81a20048b83c9d0fe15549f288b50c9e3fffdba5`

Configured P/client with Ninja Release, GCC 15.2. The default unverified
identity was rejected. With ONEWIRE_TEST_EXPECTED_REVISION set to the
full candidate, ONEWIRE_TEST_EXPECTED_VERSION to 0.1.0-dev.1 and
ONEWIRE_TEST_SUPPORT_PATH to extracted TestSupport, CTest passed
packed_client and packed_fake_client (2/2). These fingerprints predate
the changelog edit. The historical pair below is superseded.

The focused `scripts/test_distribution.py` check_versions run also
passed prerelease bumps, stable promotion, stale header and metadata,
and invalid inputs. See [30](prompt_30.md) for packed identity checks.
The complete fixture run requires disposable Git writes and the lead's
result was unavailable at this checkpoint.

Using the [composed build](prompt_35.md) and a copy of the exact
extracted consumer as the comparison tree, verify_install passed
find_package clients before and after relocation (1/1 each). It checked
installed headers, license and identity, shared provider selection,
conflicting prefixes, prerelease promotion and stale metadata.
These focused results do not cover the two disposable commits.

### History at 2026-12-29 (12335b1)

Independent review covered the diff from `42357375a69a0c54f9afc5efdfedea7db7f7dd1d`
through `dc0ea2d`, `3e4281f` and the committed repairs at `12335b1`.
The candidate was clean before both packs. Only the report, index and
progress changed after verification.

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

### Committed candidate

Ran `python scripts/check_package.py PACK --offline --candidate 12335b1f7c5add1c364b06b810e20fffc6626962`
twice with fresh external directories and PlatformIO Core 6.1.19.
Evidence is in ignored `build/p29-review/12335b1/`. The logs `pack.log`
and `archives.log` cover both packs and an independent comparison of
the tar members, extracted bytes, Git blobs, LF, licensing, version,
generated identities and transfer checksums. Both pairs of unpacked
fingerprints reproduced. The earlier `3e4281f` pack predates the repairs.

| Candidate archive | Members SHA-256 | Contents SHA-256 |
| --- | --- | --- |
| Consumer | `ea8cd31b1f5b600e3554bb17c165f012a4046693226dfdeb4d3f4f8c101b5c3c` | `62215e072e0075d320b9ef4fb50a553db0bc8bf7f229ce3253f8dd1c61b7eb86` |
| Native support | `a3208eefa4d6a323af0da04239123e4bf7bba12a1215d1cc54de3e855ff4ea7d` | `5deedab7f4fa5938df182d9e90ca51776d900452e685591507d07016e9b01ae9` |

- `clients.log` records the [external Release builds](../distribution.md#exercise-an-archive-and-its-relocated-install).
  The compiler and CMake ran without Python, Git, PlatformIO or SDK paths.
  The standalone client passed 1/1 and the ROM example passed before
  adding test support. The original install passed 1/1. Relocated and
  direct compositions each passed 2/2 with the matching fake. All four
  configurations printed `0.1.0-dev.1` and the full candidate SHA.
  Compile records and dependencies excluded the checkout. Each link map
  loaded one core. All 14 installed headers and the license matched the
  archive. Mixed support, a second provider, a numeric stable request
  and a conflicting selection each failed at configure time.
- `pio-archive.log` records PlatformIO Native using the extracted library
  via `lib_deps`. Default and explicit overdrive-off builds compiled only
  the ten portable sources and main, printed the candidate identity and
  rejected `unverified`. In `controls.log`,
  `python scripts/test_distribution.py OUT --fixtures-only --pio-cache CORE --pio-worktree`
  repeated the version and pack controls and built both modes from local
  Git pin `1b1bcc29d102a7150568421a055c58a75d5a0779`. Both Git clients
  printed `0.1.0-dev.1 unverified` with the same source inventory.
- `archives.log` also ties the two retained fixture commits and clients
  below to this candidate. Only the generated identities differ in the
  archives. `host.log` verifies the earlier Doxygen inputs and all 50
  independent client inputs. Rebuilding the strict Release trees and
  rerunning `run_host_tests.py` passed 38/38 host and 4/4 external tests
  including the fault sweep. The offline ROM example passed.
- `repairs-final.log` records the wrapper, sibling providers, stale
  revisions and consumer-only overdrive checks. The retained negative
  fixture intentionally lacked `Version.h`, so the stable control was
  rebuilt from fresh copies. Exact lookup succeeded for `1.0.100` before
  the candidate replaced it and failed afterward. The new client ran.
- `checks.log` and `record.log` cover version metadata, the 67-stage
  plan, 282 promptset regressions, repository and whitespace checks and
  the report comparison against both pairs of saved identities.

### Retained repair verification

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

Full prompt rechecked on 2026-12-31 against the integrated tree.
The discovery defect affected the root registration owned here and
the open 31/36 chain. The external-directory regression and the
replacement links pass. Inherited PlatformIO flags also hid a lost
selection. At `2c77ef9` the native check isolates settings and tests
the expected ID independently. No completed earlier stage claimed
external SDK discovery.

### Prior review at b4bd0e9

2026-12-31. Rechecked the full prompt against the revised inputs and the
cases above. The earlier evidence below remains specific to its original
revision.

### History at 2026-12-29 (12335b1)

I reread [prompt 29](../prompts/29_distribution.md) against the full
diff including the committed repairs, stage 26 evidence, [peer tooling rows](../peer-api.md#template-distribution-and-release)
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
- Windows denied access to the disposable clone directory for `git+file`
  in `finish/git.log`. The escalation request failed. The local Git
  reference check passed through a detached worktree with its HEAD
  checked against the selected commit. The separate clone transport
  remains unverified locally. The Linux `package` job exercises it
  without `--pio-worktree` when CI resumes.

### History at 2026-12-29 (12335b1)

AgentCore owns Git writes. Local main was three commits ahead of its
cached upstream. Reproduce this candidate from its recorded revision.
Repeat the [candidate procedure](../distribution.md) for each new SHA,
including a report-only commit if selected. Stage 30 consumes version
and selection metadata. Stages 31 and 32 own SDK links. Stages 34, 36
and 37 regenerate fixtures with `--fixtures-only`. Stage 35 reuses the
composition fixture. Deferred CI, merge, release and physical evidence
requirements remain open.

## Next action

Repeat both packs and isolated controls for changed inputs. Supply 31 and 32 with the exact candidate.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {
    "26": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"
  },
  "reopened": null,
  "evidence": [
    {"reference": "2026-12-31 integrated review at 2c77ef9, candidate archives and test_distribution with PlatformIO", "result": "PASS"},
    {"reference": "b4bd0e9 verify_install original and relocated 1/1 each plus negative controls", "result": "PASS"},
    {"reference": "check_versions with the working changelog and unchanged version", "result": "PASS"},
    {"reference": "b4bd0e9 offline pack 79/12 and extracted Release clients 2/2", "result": "PASS"},
    {"reference": "Current distribution fixtures and PlatformIO CLI validation unavailable", "result": "NOT RUN"},
    {"reference": "12335b1/pack.log and archives.log, both committed archives and independent repack comparison", "result": "PASS"},
    {"reference": "12335b1/clients.log, direct, installed, relocated and paired clients and four refusal cases", "result": "PASS"},
    {"reference": "12335b1/pio-archive.log and controls.log, extracted candidate and pinned local Git dependency", "result": "PASS"},
    {"reference": "12335b1/host.log, strict Release host and independent suites", "result": "PASS"},
    {"reference": "12335b1/repairs-final.log, checks.log and record.log, regression controls and handoff checks", "result": "PASS"},
    {"reference": "verified.log, walk.log and independent-archives.log for the repaired fixtures", "result": "PASS"},
    {"reference": "host.log, independent.log, api.log and working-final.log", "result": "PASS"},
    {"reference": "clean-client.log and checks.log for standalone builds and repository regressions", "result": "PASS"},
    {"reference": "git.log, direct PlatformIO git+file transport denied in the disposable directory", "result": "BLOCKED"},
    {"reference": "Online CLI SPDX validation and deferred remote jobs including Windows and Linux parity", "result": "NOT RUN"}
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
