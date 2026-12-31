# ESP-IDF component and GPIO example

The portable component and opt-in GPIO master are separate. The build
matrix uses [v6.0.1](https://github.com/espressif/esp-idf/tree/8c19b156084a0753687347cca1f5355782893533)
and [v6.1.1](https://github.com/espressif/esp-idf/tree/051e4c4eb20346e043cdd47bc388fde75ff8af63)
for S3, S2 and P4. S31 exists only in the second pin. Use the complete
local SDK including its pinned submodules and matching toolchain. Leave
the component manager disabled. The builds exercise linkage only.

## Build from the archive

Extract to a directory named `OneWireEEPROM`. With the pinned SDK
environment active, run these compile-only commands in its parent.

~~~sh
export IDF_COMPONENT_MANAGER=0 IDF_SKIP_CHECK_SUBMODULES=1
cmake -G Ninja -S OneWireEEPROM/examples/esp_idf -B out -DIDF_TARGET=esp32s3 -DSDKCONFIG="$PWD/out/sdkconfig"
cmake --build out --target app
~~~

For another project, add the absolute path to `OneWireEEPROM` to
`EXTRA_COMPONENT_DIRS` before including the SDK project file. Require
`OneWireEEPROM` in the consuming component. For the opt-in route add
`OneWireEEPROM/backends/esp32/idf` too and require `idf`. Alternatively,
include [the core list](../cmake/OneWireEEPROMSources.cmake) and
[the adapter list](../backends/esp32/idf/Sources.cmake) in one application
component. Register both lists once, expose their respective include
directories and use the adapter's private SDK dependencies. Keep the two
provider strategies exclusive. Set any profile options before including
the lists. After registering `${onewireeeprom_sources}` and
`${onewire_idf_sources}`, apply the matching definitions **PUBLIC** to
the owning component so every client uses the same registry.

~~~cmake
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
target_compile_definitions(${COMPONENT_LIB} PUBLIC ${onewireeeprom_definitions})
~~~

`onewireeeprom_selection` gives the ordered selection text. With
`ONEWIRE_EEPROM_PROFILE_DS28E07=ON`, expect `standard:1,2,3,4,8`.

Use the shipped defaults including the P4 and S31 suffixes. On these
two targets require `CONFIG_HAL_GPIO_USE_ROM_IMPL=n` for direct register
access. Reject a build with external calls in the cycle window.
On Windows the same commands can use `-G "MinGW Makefiles"` instead
of Ninja. For a PM build append a second defaults file containing
`CONFIG_PM_ENABLE=y` via `SDKCONFIG_DEFAULTS` in a fresh build tree.

## Owner and console

[Board.h](../examples/esp_idf/main/Board.h) declares the application
hook. The supplied weak hook leaves all wire pins unassigned and offers
passive diagnostics only. A board must reserve an exclusive UART0,
select a unique boot and session, configure its own pins, declare
the ROM, exact profile, electrical window and grants, and supply live
owner and monotonic clock callbacks. Keep the owner, context and PM
handle stationary until successful teardown. Select a dedicated data pad
with input enabled, open-drain latch released, an external reviewed
pull-up and interrupts disabled. Disable internal pulls. Exclude board
straps, flash, PSRAM, console and other reserved pins. A separate input
may supply either polarity of connector hint. A hint never selects a ROM.
Use explicit probe for presence. Schedule debounce outside the master.

If the CPU clock check fails after lock acquisition, `Master::begin`
returns `Err::Transport` for the clock failure. A detail of
`Platform::cleanupRequired` means the rollback also failed. Keep the
master, board context and lock alive. Call `Master::end` under the same
exclusive ownership and retry failed releases explicitly. Each call
attempts one release. Until success, another begin returns `Busy` and
no transport or connector is available. Successful cleanup retires
the lock once. Ordinary setup refusals retain no new resources.

The supplied shell cannot perform that retry. When startup fails its
`app_main` returns without service, and its owner stays private with any
retained lock until restart. An application that must recover without a
restart provides its own `app_main`, keeps the example `Owner` and calls
`Owner::master.end` after a failed `Owner::start`.

Provide a strong `onewireeeprom::example::configureBoard(Setup&)`
in the application. Only return true after setup succeeds. The hooks
run in the main task. `Board::clock` counts wrapping microseconds.
`Board::owner` must report current authorization, configuration,
connection, worksheet, powered interval and a unique or isolated ROM.
`Setup::allow` checks each requested observation and supplies the exact
memory grant. The example uses port 0 and backend 1. Its operation
mask allows raw, corroborated and control reads within the selected
profile. Keep maintenance disabled. For diagnostics with no board,
send `1 0 1 version` followed by LF. Use the returned session in
subsequent requests. Confirm the heap pool and loss counters before
relying on a trace. Discard a session with gaps or truncation.

Keep startup passive. Check protocol 1 version and source identity, then
the approved route and current authority before any observation.
The shell offers read-only commands. It stages bounded output and samples
internal byte-addressable heap statistics. UART0 is polled directly with
a bounded FIFO service quota. The owner must exclude competing console
writers and invalidate partial input on session loss. End the driver and
bus before releasing the master and board resources. When the bus unbinds,
the UART switches to the system timer and stops sampling board telemetry.
Retain the owner on failed shutdown. If platform cleanup fails after the
bus has unbound, the route stays closed. Do not retry through the console
or reuse the pins. The board owner must supervise a safe teardown before
releasing the context or restarting the application.

On UART overflow, framing or parity loss the parser rejects the current
command and all queued fragments. Stop sending, allow the FIFO to drain
and send a fresh LF before resuming. Discard the incomplete trace.

If a read loses idle evidence, keep the same owner and binding. Take
the terminal job result with `job take <sequence>`. After confirming
that recovery is safe, authorize `recover` on the selected route. The
owner lends its retained key for the idle check, reset and targeted
search. A failed idle check retains the lease and prevents shutdown.
Inspect both cleanup and release, and select the target again after
recovery. Never retry a memory operation as part of recovery.

The shared [console](../examples/README.md) exposes the passive unit
query and idle job statistics. Review `Route::probeRom` in the board's
observation callback before admitting an addressed probe. `timeout`
accepts only callback budgets that fit the line timing and the original
1500 microsecond ceiling. Allow at least 1100 microseconds for reset
plus the owner and interlock overhead. A successful change retires both claims on
that line. Select and initialize again. The firmware owner keeps
maintenance and the host's three-operand `set` disabled.

## Admission

Standard speed only. The cycle window targets 520 µs reset low, 70 µs
presence sampling after release, 7 µs read and write-one low, 65 µs
write-zero low, read sample at 12 µs, and an 85 µs slot. The owner must
establish at most 1 µs combined error for each complete interval,
including oscillator, instruction, GPIO, propagation, sample and load
effects. Require at most 1 µs rise, 5–8 µs required recovery, at least
2 ms startup and the full population's reviewed worksheet. The 12 µs
pre-reset guard and 500 µs high interval reserve 10 and 480 µs
respectively. These are admission requirements. Loaded measurements and
board qualification are open.

The master reads the pad 3 µs before each scheduled release, including
read and write slots. A failed pull-down can mimic an empty reset or a
one bit, or leave a write unsent. If the pad reads high, the master
still releases the latch and finishes the window. It reports `LineFault`
and retains the lease for recovery. This check is local. An open cable
beyond a working pad can still look like an empty bus.

The cycle counter brackets the presence and data samples. The read
must finish within 1 µs of the scheduled sample, including register
latency. A late sample causes `LineFault` and yields no bit. Keep the
complete error budget above even when these checks pass.

Use a pinned task and internal stack. Exclude flash/cache operations on
all cores, migration, sleep, competing owners and unbounded high-priority
interrupts. PM-enabled builds borrow a CPU maximum-frequency lock for
the complete binding. Supply the configured fixed frequency. The
synchronous callbacks use a 1 µs clock and a 1500 µs ceiling including
owner checks and return. The slot engine has zero queued operations,
DMA, scheduler waits and upstream locks. No peripheral retains a payload.
A failed idle check quarantines the lease. Explicit recovery checks
idle before the driver's reset. Preserve the lease while recovery is
unconfirmed.

The CPU cycle counter must run continuously. IRQ masking covers only
the synchronous window, up to 1032 µs plus execution error for reset.
No GPIO, timer or RMT ISR is installed. Budget the delayed tick and
other pending interrupts before the next dispatch. Inside the window,
bound each interval at the receiver, including time between counter
reads and register access. Cycle checks detect overruns but cannot
establish that board guarantee. Outside it require uncontended owner
callbacks, PM setup and teardown under exclusive control, at least
one clock increment per 1024 polls and at most 10 µs for a lease
update or delay exit. Reserve 1100 µs for reset, 150 µs for a slot
or idle check and the balance of 1500 µs for checks, preemption and
return. Add explicit delay and autonomous hold separately. Do not bind
if any bound is unknown. Refuse an unreviewed bus population even
when the selected ROM alone fits.

A separate ESP32-S3 3.3 V PFET circuit requires a reviewed autonomous
sequencer with timed arm expiry, final low, atomic release and bypass,
mandatory hold, independent cutoff and positive idle evidence. A task
or timer callback controlling a pin alone cannot meet this contract.
Supply a stationary `Bypass` only with these guarantees. Original
DS24B33 switched programming is barred before staging by the missing
handoff limit. The distributed example has no bypass or maintenance
authority. Programming requires separate review and physical qualification.
The sequencer must reject expired tickets itself. Its reserve callback
takes the requested bit and timer interval in microseconds. The trigger
returns at final release. Drain must retain the full hold even on a lost
reply and return a cleanup reply with the same ticket, latest floor
attainment, guaranteed hold and latest safe idle. The portable check
includes the 5 µs DS2431 offset, latest rise, timer error, recovery and
10 ms (A2+) or 12.5 ms (A1) programming. Missing marking, supply,
cutoff or trustworthy completion keeps programming unavailable.
