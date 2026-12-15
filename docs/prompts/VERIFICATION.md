# Verification and evidence levels

Run from the repository root. Start with the focused tests for the active stage.
Use clean build directories for changed toolchains, flags or package modes.

~~~sh
python3 scripts/check_promptset.py --next
python3 scripts/test_check_promptset.py
python3 scripts/check_repository.py
cmake -S . -B build -DONEWIRE_EEPROM_BUILD_TESTS=ON -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
./build/rom_crc_example
git diff --check
git diff --cached --check
~~~

Use the current workflow at `.github/workflows/ci.yml` for exact compiler,
sanitizer, SDK and package commands. Use a separate debug build for native fault injection.
Use the managed PlatformIO installation. On Windows prefer `scripts/pio.cmd`
when present. Record a missing environment explicitly. Never weaken a failed
check or hide required coverage behind a success exit.

| Evidence | What it establishes |
| --- | --- |
| Source review | Exact edition, scope, permitted use, identified ambiguities |
| Host tests | Specific vectors, boundaries, faults and portable consumer behavior |
| Target link | Toolchain, selected features and linked example at an exact revision |
| Bench | Observations on identified hardware, power, firmware and fixture |
| Interoperability | Captures exchanged with a named independent implementation |
| Consumer adoption | Actual product revision, reviewed dependency pin and product tests |

Use PASS, FAIL, NOT RUN or BLOCKED for each check with actual commands and versions.
Preserve automatic CI triggers. Batch deliberate remote checks at CI checkpoints,
after material build or integration changes and on a final revised candidate.
Verify terminal job results at the relevant SHA. Reopen stale results after changes.
Use the [project verification record](../verification.md) for additional evidence.
