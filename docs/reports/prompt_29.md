# Prompt 29 — Verify version and standalone package consumers

| Field | Value |
| --- | --- |
| Stage | 29 |
| Status | PARTIAL |
| Revision | 42357375a69a0c54f9afc5efdfedea7db7f7dd1d |
| Outputs | `distribution` |
| Checks | BLOCKED |

## Evidence

Started from the clean stage 28 review at `4235737`, which retains the
separate fixture link, exact external test registration and strengthened
fault assertions. The tested stage 29 changes are the working diff on top
of that revision. See the [procedure](../distribution.md) for the exact
candidate pack, standalone, install and fixture commands. Local logs and
copied fingerprints are under ignored `build/stage29/`.

- [generate_version.py](../../scripts/generate_version.py) implements the
  reviewed 24Cxx command names with the repository's full prerelease grammar.
  `valid_version` is shared with the repository checker. `library.json`
  remains `0.1.0-dev.1`. The generated `Version.h`, CMake metadata,
  Doxygen number and release notes agree. Optional component manifests
  are checked when present. `version()` and `sourceRevision()` return
  the metadata compiled into the portable library.
- [OneWireEEPROMSources.cmake](../../cmake/OneWireEEPROMSources.cmake) is
  reused by native and root ESP-IDF registration. PlatformIO filters the
  same ten sources, including when a Git install retains developer trees.
  Direct and installed consumers link `OneWireEEPROM::OneWireEEPROM`.
  The composition fixture checks the revision and static selection at
  configure time and checks the linked archive count.
- [check_package.py](../../scripts/check_package.py) extends
  `prepare_client`, `check_members` and `verify_archive`. It validates
  selected Git blobs, stages the revision in the disposable consumer
  package and checks both archives against independent inventories and
  bytes. The consumer contains 37 members and test support contains eight,
  including its own license and identity. The separate fake is absent
  from the production package and install. The [package workflow](../../.github/workflows/ci.yml)
  registers the real candidate, relocated install and fixture checks.

| Check | Local result |
| --- | --- |
| Version and Windows wrapper | PASS. Prerelease bumps, explicit stable promotion, missing and malformed inputs, independent stale header and metadata, and unchanged files after invalid input. The [wrapper](../../scripts/pio.cmd) test checks a missing executable, wrong version, failed version probe, fallback, quoted argument forwarding and exit codes. |
| Fixture packaging and controls | PASS. Two fixture commits share consumer inputs and prerelease. Member fingerprints agree, content fingerprints differ, and the repack of the second commit agrees for both archives. Modified and missing sources, untracked production input, swapped revisions, leaked fake, missing fixture and private support inputs failed their individual controls. |
| Isolated CMake consumers | PASS. Direct, composed, absent, original install, relocated install, copied and separate-fake configurations ran. The adapter and direct user shared one linked archive. Duplicate providers, conflicting options and revisions, and mixed support pairs were rejected. |
| Static selection and registration | PASS. The stage 26 client checked CRC/ROM and passive profile, geometry and refusal queries. Baseline and explicit-disabled source inventories matched in the portable and compile-only IDF registration fixtures. Overdrive enabled was rejected. |
| Native and API verification | PASS. Checkout Release ran 38 tests plus the offline example. The stage 28 strict external suite ran four tests, including its full fault sweep. Doxygen 1.13.2 verified 14 headers, 786 declarations and the independent warning controls. |
| Foundation pack | PASS for the offline PlatformIO 6.1.19 filters, exact working-copy contents, isolated client and ROM example. CLI SPDX validation remains unverified offline. |
| PlatformIO Native source inventory | PASS from an extracted local Git tree. All ten portable sources compiled, the three tracked exclusion sentinels stayed out of the compile database, and the executable reported `0.1.0-dev.1 unverified`. See `pio-vendor-archive.log`. |
| PlatformIO local Git-reference install | BLOCKED. The pinned native platform reached the local Git URI. Windows denied access to the PlatformIO clone directory and Git for Windows could not create the shell mapping for its local transport. The escalation request could not be approved. See `fixtures2.log` and `pio-vendor-local.log`. |
| Repository verification | PASS. Version, promptset, repository inventory and whitespace checks were run with console CPython 3.12.10 and Git. |

Fixture revisions `5f1aa33b4ad04e646774e61be13ee0253f67ad9c` and
`daab31a9813937f49f1a77b767f04e1f8fb50bab` were compiled from separate
archives outside the checkout. See `fixtures-final.log`. The files
`{a,b,repack-b}-archive-identity.json` and
`{a,b,repack-b}-test-support-identity.json` record their full fingerprints.
The second fixture's consumer contents fingerprint is
`ac4e0580808dc441873df141e3495948137326cc22ffa837897d45e0b737f442`.
Its test-support contents fingerprint is
`09ece3045c93e06c4618be7376c9578085135daa3c5da691ed1913f6ec9bcf4f`.
Those archives are fixture evidence only.

## Review

Reviewed the [stage 26 contracts](prompt_26.md), package workflow, local
copies of the pinned 24Cxx version and TMP11x wrapper precedents, package
file inventories and failure controls against the stage prompt. The
composition link map initially showed the same archive twice. Linking
the adapter before the shared portable dependency gives one archive
load. The independent AgentCore review follows this handoff.

## Next action

Pack the real candidate from its committed checkout and rerun the extracted
and relocated client checks. The local packer correctly rejects `4235737`
as the identity for these modified inputs. Keep `archive` null until the
candidate passes. Repeat the local Git-reference client on a host where
PlatformIO and Git can use a disposable clone directory. Stages 31 and 32
own SDK links, and stages 34, 36 and 37 can generate identity fixtures with
`test_distribution.py --fixtures-only`. Remote checks are unverified under
D052. Merge, release and physical evidence gates remain in force.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {
    "26": "612d98c48da7320d881361e37b03f6e1886b83c3"
  },
  "reopened": null,
  "evidence": [
    {"reference": "fixtures-final.log and paired fixture fingerprints, with standalone and relocated consumers", "result": "PASS"},
    {"reference": "root.log, native-final.log, docs-final.log and pack-final.log", "result": "PASS"},
    {"reference": "pio-vendor-archive.log, PlatformIO native compilation from an extracted local Git tree", "result": "PASS"},
    {"reference": "Local PlatformIO Git install could not use the disposable clone directory", "result": "BLOCKED"},
    {"reference": "Actual candidate archive requires a commit with the stage 29 inputs", "result": "BLOCKED"},
    {"reference": "Online PlatformIO CLI validation and remote CI under D052", "result": "NOT RUN"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
