# Distribution and version verification

`library.json` supplies the full version. Run `python scripts/generate_version.py check`
to check version metadata without changing files. Run `sync` after an
authorized manifest change, `bump patch|minor|major` to increment a core
number while keeping the prerelease, and `set X.Y.Z` to promote explicitly.
The portable API exposes `version()` and `sourceRevision()`. Copies and
Git installs report `unverified`. An archive from a verified commit reports
its full SHA. Build systems use the packaged identity without Git lookup.

## Pack a pinned checkout

Select the exact local checkout before packing. Use console Python with
PlatformIO Core 6.1.19. Record the full lowercase SHA from `git rev-parse HEAD`
in that checkout and read its version from `library.json`. From the tooling
checkout, replace the three placeholders below. Choose a fresh output
directory outside the source checkout.

~~~sh
python scripts/check_package.py /path/to/pack --source /path/to/checkout --candidate FULL_CHECKOUT_SHA
~~~

Append `--offline` to run the pinned archive filters without the CLI's online
SPDX lookup. The script compares every selected input to the local commit
and stages the SHA in `SourceRevision.h` only in the package tree. Omitting
`--candidate` exercises a working copy and emits `unverified`.
`CONSUMER_FILES` and `SUPPORT_FILES` in [check_package.py](../scripts/check_package.py)
are independent inventories. The native support archive contains the reusable
fake, its fixture client, the owner fixture and three owner tests, the MIT license and its own version and source
identity. The packer checks both inventories and bytes before extraction.
It compares extracted bytes against Git and checks the checkout and index
for changes before publishing the identity records.
`archive-identity.json` and `test-support-identity.json` record fingerprints
of sorted JSON member names and file digests. Retain both records for each
candidate. `archive-sha256.json` covers the compressed files for transfer.
Compression and timestamps can change those two transfer checksums on repack.

## Exercise an archive and its relocated install

From a clean directory containing just the resulting `pack/`, use a
single-configuration generator. Keep checkout paths out of compiler and
CMake search variables. Replace `FULL_CHECKOUT_SHA` and `MANIFEST_VERSION`
throughout with the independently selected values. Build the extracted
portable client alone first. The ROM example uses only published bytes.

~~~sh
cmake -S pack/client -B direct -DCMAKE_BUILD_TYPE=Release -DONEWIRE_TEST_EXPECTED_REVISION=FULL_CHECKOUT_SHA -DONEWIRE_TEST_EXPECTED_VERSION=MANIFEST_VERSION -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON
cmake --build direct --parallel 2
ctest --test-dir direct -V --no-tests=error
./direct/OneWireEEPROM/rom_crc_example
cmake --install direct --prefix prefix
cmake -E make_directory installed-client
cmake -E copy pack/client/CMakeLists.txt pack/client/main.cpp pack/client/adapter.cpp installed-client
~~~

The direct build also compiles `owner_example` without any test headers.
For the [owner checks](../examples/README.md#external-owner) configure a
fresh build against the extracted source tree with the matching support
path. Expect five tests including both original profiles. The distribution
fixture repeats these builds and rejects an older same-version pair.

~~~sh
cmake -S pack/client -B owner -DCMAKE_BUILD_TYPE=Release -DONEWIRE_TEST_EXPECTED_REVISION=FULL_CHECKOUT_SHA -DONEWIRE_TEST_MODE=composed -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DONEWIRE_TEST_SUPPORT_PATH=EXTRACTED_TEST_SUPPORT
cmake --build owner --parallel 2
ctest --test-dir owner -V --no-tests=error
~~~

Replace `ORIGINAL_PREFIX`, `RELOCATED_PREFIX` and `EXTRACTED_TEST_SUPPORT`
with absolute paths to `prefix`, `relocated` and `pack/TestSupport`.
Use separate build trees on either side of the move. The last build
adds the adapter and the matching native fake.

~~~sh
cmake -S installed-client -B original -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=ORIGINAL_PREFIX -DONEWIRE_TEST_PROVIDER=installed -DONEWIRE_TEST_EXPECTED_REVISION=FULL_CHECKOUT_SHA -DONEWIRE_TEST_EXPECTED_VERSION=MANIFEST_VERSION
cmake --build original --parallel 2
ctest --test-dir original -V --no-tests=error
cmake -E rename prefix relocated
cmake -S installed-client -B installed -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=RELOCATED_PREFIX -DONEWIRE_TEST_PROVIDER=installed -DONEWIRE_TEST_MODE=composed -DONEWIRE_TEST_EXPECTED_REVISION=FULL_CHECKOUT_SHA -DONEWIRE_TEST_EXPECTED_VERSION=MANIFEST_VERSION -DONEWIRE_TEST_SUPPORT_PATH=EXTRACTED_TEST_SUPPORT
cmake --build installed --parallel 2
ctest --test-dir installed -V --no-tests=error
~~~

The test prints the full version and selected SHA. An application can read
`OneWireEEPROM_VERSION` after `find_package(OneWireEEPROM CONFIG REQUIRED)`
and link `OneWireEEPROM::OneWireEEPROM`. Sibling consumers must select the
same installation. Use a versionless lookup for a prerelease because
CMake package version arguments are numeric. The installed version file
rejects numeric requests even after replacing a stable install. Importing
and building an archive requires CMake and a C++17 compiler.

## Verify fixtures and source selection

Run `python scripts/test_distribution.py /fresh/output` for two disposable
commits built from the current consumer inputs. They differ only in a
non-shipped marker. Use `--fixtures-only` to prepare just `a/`, `b/`
and `repack-b/` for the firmware checks in stages 36 and 37.
Each directory contains both archives and their identity records.
Use GCC and a fresh output outside the checkout for the full suite.

For the stage 34 host audit, run the full suite with
`--candidate-pack /path/to/pack` after packing the current HEAD and
testing the consumer alone. The suite links the archived command processor
and matching fake for each fixture and the candidate. A matching identity
must complete a simulated soak and replay. Changing only the expected
revision must stop the runner at the passive version request. Keep the
generated campaign records outside Git.

To check every packaged standard-speed selection, start with a verified
HEAD pack and run the following command outside the output tree.

~~~sh
python scripts/test_distribution.py /fresh/output --profile-matrix /path/to/pack
~~~

This mode uses GCC, GNU nm and the extracted archives. It needs no
fixture commits. It builds the default, each addition alone, all additions
together and each single omission. The regular `--candidate-pack` suite
includes DS2433, DS24B33A, DS2430A, DS28E07, DS28EC20, DS28EC20A,
GX2431D and GXE00 individually and the combined case. Both modes reject
a missing implementation for each of those eight parts and checkout-only
overdrive configurations.

For each build, compare compiler inputs, linked symbols, registry, both
passive handshakes and the runner's operation masks. Check wrong target
requests with the simulator callback counter. The separate `packed_capture`
client runs the DS2430A read-only cases when selected and refusal cases
otherwise. `packed_family23 --read-only` checks the DS2433 and DS24B33A
selections and runs the producer's paired and raw reads when enabled.
The `packed_ds28e07` and `packed_gx2431` clients exercise read and
control inspection. GX2431 staging stays in the checkout simulator.
The `packed_ds28ec20` client tests raw and CRC reads, including truncated
and damaged responses, for each selected variant. Both use the same
source file. Independent client objects invert one option each for IDs 6,
8, 9, 10, 11, 12 and 24 and require rejection at both binds. Console replay
checks each enabled optional fixture and rejects same-ROM substitutions
within families 14h, 23h, 2Dh and 43h before traffic. The lock query
reports copy protection on IDs 8 and 24, application register status on
ID 10 and separate block and register locks on IDs 11 and 12.
The harness stays outside both archives. These checks cover
selection and simulated reads. They do not qualify a firmware route.

`--pio-cache /local/core` runs the PlatformIO Git-reference client
with cached Native 1.2.1 and SCons 4.40801.0. It uses `git+file` with a
full commit pin. If local Git transport is unavailable, adding
`--pio-worktree` selects that pin in a detached disposable checkout and
uses PlatformIO's `symlink://` dependency. Report which path ran. Both
check the installed HEAD, retained exclusions, compile inputs and client
output with default flags and with `ONEWIRE_EEPROM_OVERDRIVE=0`. On Windows,
`scripts\pio.cmd` selects the first managed PlatformIO installation that
reports 6.1.19. Fixture results are separate from candidate qualification.

The default build exposes the standard-speed original DS2431 and DS24B33
declarations. Consumer builds reject overdrive. Its checkout-only traces
compile separately.
CMake and root ESP-IDF registration use
[OneWireEEPROMSources.cmake](../cmake/OneWireEEPROMSources.cmake).
The default translation units in `src/` are `Bus.cpp`, `Crc.cpp`,
`Driver.cpp`, `Memory.cpp`, `Profile.cpp`, `RomId.cpp`, `Search.cpp`,
`Transport.cpp`, `Types.cpp` and `Version.cpp`.
Set any of these options to `ON` before including the list. Each appends
its ID to `onewireeeprom_selection` in table order. Shared sources compile once.

| Option | Source | ID |
| --- | --- | --- |
| `ONEWIRE_EEPROM_PROFILE_DS24B33A` | `Ds24b33A.cpp` | 6 |
| `ONEWIRE_EEPROM_PROFILE_DS28E07` | `Ds28e07.cpp` | 8 |
| `ONEWIRE_EEPROM_PROFILE_DS2433` | `Ds2433.cpp` | 9 |
| `ONEWIRE_EEPROM_PROFILE_DS2430A` | `Ds2430a.cpp` | 10 |
| `ONEWIRE_EEPROM_PROFILE_DS28EC20` | `Ds28ec20.cpp` | 11 |
| `ONEWIRE_EEPROM_PROFILE_DS28EC20A` | `Ds28ec20.cpp` | 12 |
| `ONEWIRE_EEPROM_PROFILE_DS28E04` | `Ds28e04.cpp` | 13 |
| `ONEWIRE_EEPROM_PROFILE_DS28E05` | [`Ds28e05.cpp`](optional-profiles.md#optional-ds28e05), native checkout tests with `ONEWIRE_EEPROM_OVERDRIVE=ON` only | 14 |
| `ONEWIRE_EEPROM_PROFILE_TMF0008` | `Tmf.cpp`, `Tmf0008.cpp` | 16 |
| `ONEWIRE_EEPROM_PROFILE_TMF0020` | `Tmf.cpp`, `Tmf0020.cpp` | 17 |
| `ONEWIRE_EEPROM_PROFILE_TMF0064` | `Tmf.cpp`, `Tmf0064.cpp` | 18 |
| `ONEWIRE_EEPROM_PROFILE_DS2502` | `Ds2502.cpp` | 19 |
| `ONEWIRE_EEPROM_PROFILE_DS2505` | `Ds2505.cpp` | 20 |
| `ONEWIRE_EEPROM_PROFILE_DS2506` | `Ds2506.cpp` | 21 |
| `ONEWIRE_EEPROM_PROFILE_DS28E54` | `Ds28e54.cpp` | 22 |
| `ONEWIRE_EEPROM_PROFILE_DS2432` | `Ds2432.cpp` | 23 |
| `ONEWIRE_EEPROM_PROFILE_GX2431` | `Gx2431.cpp` | 24 |
| `ONEWIRE_EEPROM_PROFILE_GXE00` | `Gxe00.cpp` | 25 |
| `ONEWIRE_EEPROM_PROFILE_GX2505` | `Gx2505.cpp` | 28 |

An application-owned component must register `${onewireeeprom_sources}`,
expose the public headers and apply `${onewireeeprom_definitions}` **PUBLIC**
to the owning target. See the [component example](esp-idf.md#build-from-the-archive).
PlatformIO always compiles every optional source. Each body stays empty
unless its profile is enabled. Stages 31 and 32 own the SDK links.
