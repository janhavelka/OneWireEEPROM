# Examples

[host/rom_crc.cpp](https://github.com/janhavelka/OneWireEEPROM/blob/main/examples/host/rom_crc.cpp)
uses the implemented portable helpers on a
published offline ROM image. Build it using the README's CMake example option.

[common/Job.h](common/Job.h) exposes one bounded step for an owner with
an immutable plan, caller storage, an absolute deadline and a lease.
[common/Console.h](common/Console.h) adds protocol 1 and human help. Build
the checkout with `ONEWIRE_EEPROM_BUILD_TESTS=ON` for `console_host`.
Run `python scripts/check_console_replay.py build/console_host` from the
checkout, adjusting the executable path for the build directory and OS.
The host uses only simulated devices. It starts without maintenance
authority. The [console contract](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/prompts/CLI_CONTRACT.md)
defines the frame, capabilities and owner callbacks.

Append one `--profile` argument per enabled optional ID in registry order.
For example, a build with only DS24B33A and DS2433 added needs
`--profile 6 --profile 9`. DS2430A and GXE00 use IDs 10 and 25.
For DS28E07 and GX2431D together use `--profile 8 --profile 24`. Both
support read-only `protection` and `lock` queries in the simulation.
For DS28EC20 and DS28EC20A together use `--profile 11 --profile 12`.
The corresponding `--campaign ds28ec20` and `--campaign ds28ec20a`
fixtures read ordinary pages with CRC16 and show both locks and all
ten protection modes. Keep each read within 512 bytes. For example,
after selecting and initializing ID 11, `read 11 0 1 2048 512` reads
the last 16 pages. Replay checks each of these fixtures separately on simulated port 1,
including refusal of another part from the same family on the same ROM.
See the [offline runner](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/bench-runner.md)
for the observation plans. None of these optional parts has a firmware route.

On a selected route, `probe 2301020304050628` checks that ROM without
changing selection or health. The observation policy must check
`Route::probeRom` for an explicit address. `page 127` reports the
physical programming unit, position and remaining bytes. While idle,
inspect `timeout` and `stats`. Use `timeout callback_us` to rebind the
line within its backend ceiling, then select and initialize again.
A `configure` hook must compare the captured route with the live one and
return `StaleBinding` before changing anything if the connection was
replaced.
`stats reset` changes the job and adapter display baselines only.
The native `stress_mix` demo includes a separate probe after its first
verified edit. Both firmware owners keep maintenance disabled.

Keep polling and draining under output pressure. A matching cancel,
an active job's transition to manual mode and sequence exhaustion take
effect even with a full queue. Their replies and the job result wait for
space. Other commands, including step, resume and take, can overflow
and consume their sequence without executing. Both UART shells check
deadlines but defer automatic steps while buffered input remains after
the 64-byte quota. Only a complete valid frame can stop a job.

The [ESP-IDF shell](../docs/esp-idf.md) starts without wire pins or grants.
Override the board hook only for a reviewed application configuration.
The [Arduino build guide](../docs/arduino.md) uses the same console
with [basic](01_basic_bringup_cli/main.cpp) and
[multi-device](02_multi_device_cli/main.cpp) entry points.
Both require explicit board configuration for wire operations.

## External owner

Build with `ONEWIRE_EEPROM_BUILD_EXAMPLES=ON` and link the example target
`owner_example` from the source tree. It uses [Job](common/Job.h) and the
public umbrella header. No console, firmware SDK, simulator or TEDS library
is required. The installed core stays independent of the examples.

1. Supply an initialized driver and [Port](owner/Port.h) for each target.
   The owner handles reservations, live identity checks, power and quarantine.
   Use [readChip](owner/Reader.h) for direct access or `capture` for two
   complete raw passes. Keep published images separate from scratch.
2. Use [Owner](owner/Maintenance.h) for bounded single-unit polls. Call
   `start` with a fresh sequence or `automatic`, retain `id()`, then
   `poll` within the declared gap. Inspect `progress`, request `cancel`
   if needed and `take` the terminal result once. Check identity again
   at the cycle boundary. A client timeout cannot free the active slot.
3. Keep maintenance disabled until the owner can verify a complete
   backup, reserve wear, persist each attempt and validate the images.
   On restart use `reconcile` for a read-only comparison. An interrupted
   original DS24B33 copy has a [separate recovery path](owner/Recovery.h).

From a checkout configured with tests enabled, run the simulated cases with
`ctest --test-dir build -C Release -R "^owner_" --output-on-failure --no-tests=error`.
See the [consumer contract](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/consumer-integration.md)
for callback error mapping, budgets and persistence assumptions.
