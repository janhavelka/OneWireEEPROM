# Arduino on ESP32-S3 and ESP32-S2

Use [PlatformIO Core 6.1.19](https://github.com/platformio/platformio-core/tree/v6.1.19)
and [pioarduino 55.03.311](https://github.com/pioarduino/platform-espressif32/releases/tag/55.03.311)
with Arduino-ESP32 3.3.11 and its bundled IDF 5.5.5. Provision the
pinned tools and board packages before building offline. The two
[environments per shell](../examples/arduino/platformio.ini) select
`esp32-s3-devkitc-1` and `esp32-s2-saola-1`. The shipped images have
no wire pins, board authority or programming sequencer.

## Choose a local source

In a fresh project directory use one of these layouts.

- For the verified archive, extract the reviewed contents of
  `library.tar.gz` into `OneWireEEPROM/`. Keep its packaged source
  revision intact. It contains both the portable core and the optional
  [Arduino library](../backends/esp32/arduino/library.json).
- For a Git reference, materialize the full pinned tree as
  `OneWireEEPROM/`. For example, with a local repository and a verified
  full commit ID, use `git -C REPOSITORY archive --prefix=OneWireEEPROM/ FULL_SHA -o ABSOLUTE_TAR_PATH`
  and extract that tar file here. The resulting build reports
  `unverified`. Retain the SHA independently. Avoid a floating branch.

For either source, the following lines select the core and adapter in
a client with its own `client/main.cpp`. Remove the second dependency
for a portable client. Keep these paths relative to the project root.
The adapter reuses the [master header](../backends/esp32/idf/include/OneWireIdf.h)
and relative common sources. Keep the directory structure intact.
The [shared teardown contract](esp-idf.md#owner-and-console) also
applies to a platform reporting `Platform::cleanupRequired` after
failed setup. Both pinned Arduino boards disable PM, so their GPIO
clock check can fail without acquiring a lock.
The separately checked `arduino.tar.gz` contains those adapter files
and the license at the same relative paths. It requires the matching core.

~~~ini
[platformio]
src_dir = .

[env:client]
platform = https://github.com/pioarduino/platform-espressif32/releases/download/55.03.311/platform-espressif32.zip
board = esp32-s3-devkitc-1
framework = arduino
lib_ldf_mode = off
lib_deps =
    symlink://OneWireEEPROM
    symlink://OneWireEEPROM/backends/esp32/arduino
build_src_filter = +<client/main.cpp>
build_flags = -DARDUINO_LOOP_STACK_SIZE=16384
~~~

Include `<OneWireEEPROM/OneWireEEPROM.h>` for portable calls. For
GPIO include `<OneWireIdf.h>` too. Use one stationary
`onewireeeprom::idf::Master` per line and pass `idf::gpioPlatform()`
to `Master::begin`. Do not also register the native IDF component.

## Compile the shells

Copy `OneWireEEPROM/examples/arduino/platformio.ini` to the project
root beside `OneWireEEPROM/`. In that directory with the provisioned
Core selected and `PLATFORMIO_OFFLINE=1`, run the compile-only targets.

~~~sh
pio run -e s3-basic -e s3-multi
pio run -e s2-basic -e s2-multi
~~~

On Windows use the checkout's `scripts\pio.cmd` with the same arguments
from that directory. The other four environments are client checks
and require a separate client source. Only one sketch main and the
shared console sources enter each example.

## Board ownership

The weak `configureArduino(Setup& first, Setup* second)` in
[ArduinoShell.cpp](../examples/common/esp32/ArduinoShell.cpp) returns
false. This leaves only passive diagnostics. Supply a strong definition
in the same namespace as [ArduinoOwner](../examples/common/esp32/ArduinoOwner.h)
and explicitly include its file in the selected source filter to bind
a reviewed board. Return true only after successful configuration.
A rejected binding stops service. Keep resources and callbacks alive
until all work, recovery and teardown have finished.

- Basic uses one target on port 0 and passes a null second argument.
  Multi requires a second ROM in `first.peer` on port 0 and another
  target on a separate line on port 1. Use distinct data, optional
  detect and sequencer pins. Reserve the complete pad set before
  configuring any output. Exclude console, flash, PSRAM, straps and
  unavailable or input-only pads for outputs.
- Follow the [board guarantees](esp-idf.md#owner-and-console) for
  open drain, startup, exact profiles, observer grants and live owner
  state. The serialized application must establish uniqueness for
  the particular ROM on each request. Use a common monotonic
  microsecond clock, boot and session. Line zero supplies the clock
  and optional session-wide telemetry even after it stops serving ROMs.
  Keep `first.board.context`, its clock and any `first.telemetry`
  resources valid for the entire console lifetime. After shutdown of
  the last line, `pollShell` still calls the clock and `diag` can still
  sample telemetry. These callbacks must work with all wire resources
  released. Stop console service before freeing their context.
  Poll the optional connector input from the owner. Debounce it and
  advance the connection generation on replacement or reconnection.
  A detector fault invalidates the route. A connector level grants
  neither presence nor identity.
- Reserve UART0 at 115200 baud exclusively after boot. Prevent concurrent
  SDK output, drivers, serial events and logging. Leave USB CDC startup
  and debug reports off. Stop using the session on loss or reset.
  UART does not detect host disconnect. The application must retire the
  session and discard partial frames on any separately observed loss.
  For an owner-managed console call `Console::disconnect`, discard all
  old FIFO input and call `Console::reconnect` with a higher session.
  The polling loop consumes at most 64 bytes and drains up to 256 bytes
  subject to FIFO space.
  It yields for one tick outside wire callbacks. Space commands by
  complete terminal replies. No background wire worker runs.
  An overflow, framing or parity indication invalidates the partial
  command and all input already buffered, including queued line endings.
  Stop sending, let the FIFO drain and send a fresh LF to resynchronize.
  Discard the incomplete trace. Check the session before proceeding.
- Start protocol 1 with `1 0 1 version` and LF. Send at most 192 bytes
  before LF, including an optional final CR. Use the returned
  session and increasing sequence numbers. Check `heap` (internal
  8-bit-capable bytes), `console` and `xfer_stats`. Missing metrics
  are unavailable. Discard incomplete traces. The Arduino backend
  number is 2. A read of one byte at offset 17 on an initialized
  DS2431 A2+ uses the command body `read 2 0 2 17 1`. Take the job
  result by sequence before another job. Follow the [retained lease
  procedure](esp-idf.md#owner-and-console) on failure. Shutdown applies
  to the selected line, including all its ROM claims.

Use the [shared diagnostics](../examples/README.md) on either line.
The same [owner rules](esp-idf.md#owner-and-console) apply to addressed
probes and callback budgets. A timeout change rebinds only the selected
line. Job and available adapter statistics span the console session.

## Timing and copy limits

Apply the [standard-speed bounds and sequencer contract](esp-idf.md#admission)
at 240 MHz with a 1 kHz tick and a 16384-byte loop task stack.
The bundled SDK has PM off. Prohibit manual frequency changes, sleep,
flash operations on either CPU, competing users and unbounded interrupts
for the entire lease. Require an internal stack and bounded owner service.
Reject a board if any interval, including deferred interrupt service
after a reset, cannot be guaranteed. The GPIO window uses the hardware
cycle counter and direct registers. No RMT, UART driver, Arduino OneWire
or ISR schedules wire edges.

The shells admit observations only. A dedicated S3 application may
supply `Board::bypass` to the master only with a reviewed autonomous
3.3 V PFET sequencer, circuit evidence and separate authority. Keep
the sequencer, circuit and callback context stationary. The sequencer
must handle the final bit, armed expiry, mandatory hold, independent
cutoff and release confirmation even on host stall. The conditional
copy path is limited to proven original DS2431 A1 and A2+ markings.
Original DS24B33 switched copy lacks a proven zero-offset handoff.
S2 has no bypass path. Loaded timing, electrical qualification,
programming permission and overdrive remain open.
