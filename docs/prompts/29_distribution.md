# 29 — Verify version and standalone package consumers

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Memory API and distribution**. Type: **software**.
Prerequisites: [26](26_audit-core.md).
Produces: `distribution`.
Consumes: `audit-core`, `profile-selection`.

## Objective and boundaries

Make a clean consumer able to select the driver with the same version across build systems.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R010, OWE-R011, OWE-R013, OWE-R014

## Source audit

Inspect library.json, CMakeLists.txt, the existing CI workflow and sibling Version.h
generation in SOURCE_MAP.md.

## Complete implementation work

- Own CI for packed and independent consumers. Deliver the [reproducible candidate packaging procedure](VERIFICATION.md#candidate-archive-identity) with the exact source inventory and client commands.

- Use [OWE-D025](../decisions.md#p1-engineering-decisions). Inspect the
  actual packed members. Build an isolated client with no checkout on the
  include path. Keep the default SDK-free. Preserve the [local component
  and opt-in target layout](VERIFICATION.md#backend-builds) for 31 and 32.
  Check exclusions and reject leaked developer files or auto-compiled SDK code.
- Apply [static selection](CONVENTIONS.md#static-profile-selection) to
  CMake, root IDF registration and PlatformIO. Compare the baseline and
  disabled-feature inventories. Keep build files usable offline with no
  sibling or registry fetch. Record how to repeat each packed-client
  check on a new revision.
- Use `library.json` as version authority. Supply `scripts/generate_version.py sync` and
  read-only `check`, explicit `set` and `bump` using the 24Cxx command names.
  Share `valid_version` with `scripts/check_repository.py`. Apply the
  [version and package-time source identity rules](CONVENTIONS.md#version-and-source-identity).
  Preserve `0.1.0-dev.1` and the `onewireeeprom` namespace. Test stable,
  prerelease, stale, missing and malformed versions. Commit the generated
  `Version.h`. Check the Doxygen project number, build system metadata,
  release notes and any component manifest against the same full version.
  Test stale metadata independently of a stale header.
- Add a Windows `scripts/pio.cmd` wrapper following the TMP11x wrapper in
  [conventions](CONVENTIONS.md#tooling), with arguments, a missing installation, a wrong
  version and exit codes handled explicitly.
- Move `onewireeeprom_sources` to an includable, packaged
  `cmake/OneWireEEPROMSources.cmake` that the root CMake file uses. A
  consumer can then compile the sources in its own component. Statically check
  native, IDF and PlatformIO source declarations against this inventory.
  Add the public stage 26 calls to [the existing client](../../tests/package_client/CMakeLists.txt).
  Keep its CRC/ROM checks. Exercise direct, installed and relocated
  `find_package` paths using `OneWireEEPROM::OneWireEEPROM`. In a small
  fixture let direct and adapter-like clients share one selected target.
  Check source and link inventories. Reject two providers or conflicting
  revisions and options during composition even if static linking would
  hide duplicates. Also build direct-only and absent configurations.
  Reuse the fixture in IDF builds at 31 and the host example at 35
  without importing TEDS.
- Cover consumers that pin a Git reference or copy the sources. PlatformIO
  ignores `export` for a Git install. Build one PlatformIO client from a
  local Git reference and one CMake client from copied sources. Show that
  neither compiles tests or backends and that both report `unverified`.
  Document the command that packs a pinned commit into an archive with a
  verified identity.
- From a deliberately dirty disposable copy, produce the consumer package
  and a separate native test-support archive containing the reusable fake.
  Extend `prepare_client` in [the packer check](../../scripts/check_package.py).
  Reuse `check_members` and `verify_archive` with independent expected
  lists for the consumer and [test support](REUSE.md#tests-and-tools).
  Derive both archives from one verified candidate. Independently check their
  allowlists, paths, bytes, licenses, versions and source identities.
  Exclude untracked sources, build products and private inputs from both.
  Keep the fake out of PlatformIO and the production install.

## Verification and exit criteria

Test every bump on a prerelease, explicit promotion with `set` and
unchanged files on invalid input. Pack two distinct fixture commits with
identical consumer inputs and the same prerelease. Require
different full source identities and contents fingerprints in extracted
clients, identical member lists and reproducible fingerprints on repack.
Check the compiled identity against the independently selected SHA. Reject a
swapped revision header or modified input. Hand off a repeatable fixture
generator for stages 34, 36 and 37. In a disposable repository derive
two commits from each stage's own consumer inputs and vary only a
non-shipped file. Keep fixture evidence separate from the real candidate.
Stages 30 and 33 can test independently with synthetic identities before
the package is available.

Prove the consumer works alone. Then build a native test client using
the same extracted library and the separate fake. Reject a leaked fake,
a missing fixture and a mixed-revision pair individually. Record the
consumer fingerprints in `archive` and the test-support fingerprints
in the evidence. Leave `archive` null and the stage open until the
actual candidate passes, regardless of the two fixture results.

Build from the extracted archive and moved install prefix with the checkout hidden. A clean
client needs no Python, Git, SDK or sibling repository. Corrupt a version, remove a required
source and add an untracked file in separate cases. Detect drift without changing the source.
Repeat the foundation PlatformIO pack and native client check. Stages
31 and 32 own the actual IDF and Arduino links from their updated packages.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

[Document and review the integrated changes](COMMON.md#deliver-and-review).

## Checkpoint and report

List the delivered `distribution` artifacts in `docs/reports/prompt_29.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
