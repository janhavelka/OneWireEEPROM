# Distribution and version verification

`library.json` supplies the full version. Run `python scripts/generate_version.py check`
to check version metadata without changing files. Run `sync` after an
authorized manifest change, `bump patch|minor|major` to increment a core
number while keeping the prerelease, and `set X.Y.Z` to promote explicitly.
The portable API exposes `version()` and `sourceRevision()`. Copies and
Git installs report `unverified`. An archive from a verified commit reports
its full SHA. Build systems use the packaged identity without Git lookup.

## Pack a pinned checkout

Select the exact local checkout before packing. From the tooling checkout,
use console Python with PlatformIO Core 6.1.19 and choose a fresh output
directory outside the source checkout. Replace the three placeholders below.

~~~sh
python scripts/check_package.py /path/to/pack --source /path/to/checkout --candidate FULL_CHECKOUT_SHA
~~~

Use `--offline` to run the pinned archive filters without the CLI's online
SPDX lookup. The script compares every selected input to the local commit
and stages the SHA in `SourceRevision.h` only in the package tree. Omitting
`--candidate` exercises a working copy and emits `unverified`.
`CONSUMER_FILES` and `SUPPORT_FILES` in [check_package.py](../scripts/check_package.py)
are independent inventories. The native support archive contains the reusable
fake, its fixture client, the same MIT license, and its own version and source
identity. The packer checks both inventories and bytes before extraction.
`archive-identity.json` and `test-support-identity.json` record fingerprints
of sorted JSON member names and file digests.

## Exercise an archive and its relocated install

Supply the independently selected SHA to CMake. Build the extracted
portable client alone first.

~~~sh
cmake -S pack/client -B direct -DCMAKE_BUILD_TYPE=Release -DONEWIRE_TEST_EXPECTED_REVISION=FULL_CHECKOUT_SHA
cmake --build direct --parallel 2
ctest --test-dir direct -V --no-tests=error
cmake --install direct --prefix prefix
cmake -E rename prefix relocated
~~~

Copy only `CMakeLists.txt`, `main.cpp`, and `adapter.cpp` from `pack/client`
into `installed-client`. Replace `RELOCATED_PREFIX` and `EXTRACTED_TEST_SUPPORT`
with absolute paths to the moved prefix and `pack/TestSupport`.

~~~sh
cmake -S installed-client -B installed -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=RELOCATED_PREFIX -DONEWIRE_TEST_PROVIDER=installed -DONEWIRE_TEST_MODE=composed -DONEWIRE_TEST_EXPECTED_REVISION=FULL_CHECKOUT_SHA -DONEWIRE_TEST_SUPPORT_PATH=EXTRACTED_TEST_SUPPORT
cmake --build installed --parallel 2
ctest --test-dir installed -V --no-tests=error
~~~

The test prints the full version and selected SHA. An application can read
`OneWireEEPROM_VERSION` after `find_package(OneWireEEPROM CONFIG REQUIRED)`
and link `OneWireEEPROM::OneWireEEPROM`. Use a versionless lookup for a
prerelease because CMake package version arguments are numeric. Importing
and building an archive requires CMake and a C++17 compiler.

## Verify fixtures and source selection

Run `python scripts/test_distribution.py /fresh/output` for two disposable
commits built from the current consumer inputs. They differ only in a
non-shipped marker. `--fixtures-only` prepares archives for a downstream
review. `--pio-cache /local/core` runs the PlatformIO Git-reference client
with cached Native 1.2.1 and SCons 4.40801.0. On Windows,
`scripts\pio.cmd` selects the first managed PlatformIO installation that
reports 6.1.19. Fixture results are separate from candidate qualification.

Stage 29 exposes the standard-speed original DS2431 and DS24B33 declarations.
Explicitly disabling overdrive retains the baseline inventory. An enabled
overdrive request is rejected until its producer supplies an implementation.
CMake and root ESP-IDF registration use
[OneWireEEPROMSources.cmake](../cmake/OneWireEEPROMSources.cmake).
A local component can include that list and register it with the public
headers. PlatformIO source filters use the same inventory when Git
installation ignores the export filter. Stages 31 and 32 own the SDK links.
