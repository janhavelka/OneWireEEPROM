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
provider strategies exclusive.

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

Keep startup passive. Check protocol 1 version and source identity, then
the approved route and current authority before any observation.
The shell offers read-only commands. It stages bounded output and samples
internal byte-addressable heap statistics. UART0 is polled directly with
a bounded FIFO service quota. The owner must exclude competing console
writers and invalidate partial input on session loss. End the driver and
bus before releasing the master and board resources. Retain the owner on
failed shutdown.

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

A separate ESP32-S3 3.3 V PFET circuit requires a reviewed autonomous
sequencer with timed arm expiry, final low, atomic release and bypass,
mandatory hold, independent cutoff and positive idle evidence. A task
or timer callback controlling a pin alone cannot meet this contract.
Supply a stationary `Bypass` only with these guarantees. Original
DS24B33 switched programming is barred before staging by the missing
handoff limit. The distributed example has no bypass or maintenance
authority. Programming requires separate review and physical qualification.
