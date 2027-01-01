# OneWireEEPROM

Portable C++17 access to Dallas/Maxim-compatible 1-Wire nonvolatile memories.
EEPROM is the primary target; explicit FRAM, authenticated-memory and legacy
EPROM profiles are part of the extension plan.

**Status: host-tested portable API.** Implemented code currently provides CRC-8,
CRC-16 and ROM-ID helpers, synchronous results, checked callbacks,
Bus sessions, standard reset, ordered byte transfers, bounded ROM inventory
and targeted ROM checks for a caller-owned master. Exact DS2431 and original
DS24B33 records describe command evidence and physical units. A synchronous
`Driver` claims one ROM and tracks targeted checks. Host tests exercise
ordinary and control-row DS2431 reads, verified writes and separate
protection operations on simulated original DS2431 A1 and A2+ parts.
The same driver reads and writes all 512 ordinary bytes of a simulated
original DS24B33 and supports a separate, bounded interrupted-page
recovery operation. The opt-in [ESP-IDF GPIO master](docs/esp-idf.md)
includes a passive console and requires a board contract for wire access.
The [Arduino guide](docs/arduino.md) covers the separate PlatformIO
adapter and single-line and multi-device examples for S3 and S2.
TEDS codecs belong to the separate
[TEDS](https://github.com/janhavelka/TEDS) library. No chip driver or physical board is qualified yet.

## Implementation plan

[Start or resume](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/prompts/START_HERE.md) · [Ordered prompts](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/prompts/README.md) · [Progress](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/prompts/PROGRESS.md) · [Requirement coverage](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/prompts/FULL_COVERAGE.md)

From a full checkout, run `python3 scripts/check_promptset.py --next`
(`python` on Windows) to find the next eligible stage. Compare it with the
AgentCore queue or the standalone Codex handoff. The plan begins with the
[sibling API review](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/prompts/1_ecosystem-core-audit.md).

## Direction

- Start with **DS2431 and original DS24B33**, then add the broader
  [device catalogue](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/device-support.md) through exact, independently tested profiles.
- Keep command framing, memory geometry, scratchpad verification and protection
  behavior inside the library. Keep hardware, scheduling and policy with the caller.
- Use borrowed buffers and bounded operations, without a hidden task, global bus,
  heap requirement or mandatory SDK dependency.
- Keep TEDS formats in the independently versioned [TEDS library](https://github.com/janhavelka/TEDS). An optional storage
  adapter connects it to OneWireEEPROM; offline TEDS processing needs no physical bus.
- Select long-retention parts in product profiles. Broad driver support does not
  make every supported chip suitable for every product.

The initial hardware qualification target is original DS2431/original DS24B33 at
3.3 V and industrial temperature. Their datasheets specify minimum 200,000 writes
at +25°C, 50,000 at +85°C and 40-year retention at +85°C. These are separate
temperature-qualified specifications, not a promise of 200,000 writes throughout
the range. See the [selection and sources](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/device-support.md).

## Start here

Report suspected vulnerabilities through the [security policy](SECURITY.md).

1. [Decisions](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/decisions.md) and [requirements](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/requirements.md)
2. [Architecture and transport design](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/architecture.md)
3. [Device coverage](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/device-support.md), [chip documents and protocols](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/device-protocol-reference.md), and [exact profile contract](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/device-profile-contract.md)
4. [GX2431D compatibility](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/gx2431-compatibility.md)
5. [TEDS memory budgets](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/teds-memory-budget.md), [library scope](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/teds-scope.md), and [standards catalogue](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/teds-standards-catalog.md)
6. [Standards and conformance](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/standards-and-conformance.md)
7. [Firmware integration](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/consumer-integration.md)
8. [Implementation roadmap](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/roadmap.md), [open questions](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/open-questions.md) and [verification](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/verification.md)
9. [Sources and distribution policy](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/references/README.md)

## Build the implemented foundation

From the repository or the unpacked source package, build the library and
[offline example](examples/README.md) with a C++17 compiler and CMake.

~~~sh
cmake -S . -B build -DONEWIRE_EEPROM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
~~~

To use the unpacked library from another CMake project, place it in a
`OneWireEEPROM` subdirectory, include `<OneWireEEPROM/OneWireEEPROM.h>`
in your source and link the existing application target.

~~~cmake
add_subdirectory(OneWireEEPROM)
target_link_libraries(my_app PRIVATE OneWireEEPROM::OneWireEEPROM)
~~~

An installed package supports `find_package(OneWireEEPROM CONFIG REQUIRED)`
with the same target. `onewireeeprom::version()` returns the full manifest
version. `onewireeeprom::sourceRevision()` returns the commit recorded in a
verified archive, or `unverified` for copied sources and Git installs.

The package excludes tests, tooling and planning documents. The links
above point to the development repository. For verification from a full
checkout, run the following additional commands.

~~~sh
cmake -S . -B build -DONEWIRE_EEPROM_BUILD_TESTS=ON
cmake --build build --config Release
python3 scripts/run_host_tests.py build
python3 scripts/check_repository.py
git diff --check
~~~

The checkout test command requires Python 3.10+ and CTest 3.21+.
The [bench runner](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/bench-runner.md)
can exercise the compiled console on simulated lines and replay a private
transcript without a board. Run `python3 scripts/hil.py --plan` for the offline handoff.
See the [tooling plan](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/tooling-plan.md)
for strict builds and API checks. Use `python` on Windows.
The host example validates a published ROM image. It does not access hardware.
For simulated firmware integration, see the [external owner](examples/README.md#external-owner).
It uses the public driver with a bounded reader, polled maintenance and
an independent record of pending writes. The tests supply all simulated I/O.
Tests cover published CRC-8 values, CRC-16 vectors, incremental calculation and
single-bit corruption. See [test provenance](https://github.com/janhavelka/OneWireEEPROM/blob/main/tests/README.md).

CMake also provides core-only ESP-IDF component registration. PlatformIO metadata
selects the same portable source. Select the GPIO adapter explicitly
in each SDK. See the verification record for build and qualification limits.

## Interpreting results

These types describe observations supplied by a caller. They perform no
bus I/O. Use `status()` on the complete result. A timeout can accompany
full physical counts, and failed cleanup can prevent success after all
requested bytes were verified. Inspect `transfer.primary` and
`transfer.cleanup` separately. Use only static strings with `Status::Error`.
If a physical counter overflows, its value saturates and `txOverflow`
or `rxOverflow` marks the exact total unavailable. The other counter
continues to accumulate.

- For reads, call `ReadResult::recordChunk` once per checked slice with
  the combined physical counts from all its acquisitions. Only destination
  bytes before `validPrefix` are valid. Discard a failed snapshot.
- For a write in one region, supply the caller range, the planned exposure
  and a fresh `UnitResult` for each whole unit. Run `checkUnits` before
  traffic. An absent risk range means unknown exposure. A zero-length
  range means known empty. Exact profile geometry and permission checks
  remain the producer's responsibility.
- After successful comparison and staging, reserve an unsent attempt with
  `recordAttempt`. Update that same slot as dispatch and completion become
  known, before recording a terminal write failure. Give each separately
  authorized repeat its own record. Pass disjoint intended and corroborated
  images to `recordReadback`. It omits byte
  details unless disclosure of ordinary data is expressly enabled.
- Supply whole-call physical totals to `summarizeWrite`. They must cover
  at least one full image per successful comparison and conclusive readback
  plus the bytes staged. The profile checks exact frame sizes and required
  repeats. Progress counts only the caller's portion of each unit. A verified
  equal skip counts as completed and verified with zero wear. A staged
  byte can be accepted with no copy. A one-byte change in a 32-byte page
  can expose all 32 bytes. Each possible or confirmed copy costs one
  wear charge even when verification fails.

## Planning memory access

Include `<OneWireEEPROM/OneWireEEPROM.h>`. The standard-speed native
contract covers original DS2431 and DS24B33. Rebuild the library and
clients together. CRC and ROM calls are unchanged. The appended
`BusConfig::selection` and `Config::selection` fields default to the four
declarations below. Both binds compare this client value with the linked
registry before any callbacks. A mismatch returns `Err::UnsupportedProfile`
and preserves an existing binding. Keep discovery separate from exact
part selection and use dedicated calls for control access.

Before binding a bus, check the selection in the linked library. For
example, a client requiring the complete standard-speed default can use
this passive check.

~~~cpp
using namespace onewireeeprom;
constexpr auto expected = clientSelection;
const bool compatible = expected.matches();
~~~

Stop on a mismatch. Use the same value in both configuration structures.
To enumerate parts, call `compiledPart(i)` from zero
until it returns null. Each entry supplies its mode and `count` static
`variants`. Use `supportsOperation` on those records to list compiled
operations. The three DS2431 declarations distinguish package markings.
The fourth declaration identifies original DS24B33. A match still requires
owner provenance, line admission and operation authority.

1. Supply an `Identity` with an exact `ProfileId` and a nonzero owner
   record for the original part and package marking. Keep the static
   pointer returned by `resolveProfile`. Missing or ambiguous provenance
   permits only ROM inventory. A proven original DS2431 of unknown
   marking permits reads only. Even a zero-length edit returns
   `Err::UnsupportedProfile` during planning and execution.
2. Use `checkRange` and `nextUnit` offline. Offsets are relative to the
   supplied region. Results use chip coordinates. For a live Bus token,
   call `planMemory(request, plan)` with the reviewed population entry,
   channel, generations and operation. It makes no callbacks.
   `plan.regionKind` identifies the requested address space for the
   primary ranges. On failure discard the estimates. An absent risk
   means unknown exposure.
3. For an edit, reserve the entire `plan.extent` even for one changed
   byte. Check the additional control or page extent separately. Supply
   `plan.workspaceBytes` of byte scratch and `plan.records` constructed
   `UnitResult` slots. Keep payload, expected image, scratch and records
   disjoint through cleanup. `checkStorage` validates those capacities.
4. Only the owner issues a grant. `checkGrant` checks its scope and
   live owner state before traffic and again for each proposed trigger.
   It cannot prove target participation, remaining time or protection
   state. Keep the owner record current through any reserved interval.

For example, this offline calculation reports the first affected row
for a two-byte edit. The ROM and owner reference are synthetic.

~~~cpp
using namespace onewireeeprom;
const RomId rom{0x2d, 1, 2, 3, 4, 5, 6, 0x57};
const auto* part = resolveProfile({ProfileId::Ds2431A2Plus, 1}, rom);
const Region data{RegionKind::Ordinary, {0, 128}};
Unit unit{};
if (part && nextUnit(*part, data, 7, 2, Boundary::Programming, unit).ok()) {
    // Row [0,8), slice [7,8). Continue at 8 with one byte left.
}
~~~

See the [planning rules and acquisition counts](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/device-profile-contract.md#passive-planning)
for the difference between raw and corroborated reads.

### Optional DS28E07

Enable ID 8 with CMake `-DONEWIRE_EEPROM_PROFILE_DS28E07=ON`, the ESP-IDF
OneWireEEPROM menu or PlatformIO `build_flags = -DONEWIRE_EEPROM_PROFILE_DS28E07=1`.
Rebuild all clients together. Set both `BusConfig::selection` and
`Config::selection` to `clientSelection` before binding. An omitted selection
always expects the four original IDs, even with the option enabled.
Keep the default off for the original two parts. Declare `ProfileId::Ds28e07`
from owner records and use a reviewed 3.0 to 5.25 V standard-speed window.
Use the same ordinary read and control inspection calls as for DS2431.
The four 32-byte pages end at 007Fh. Corroboration reads each complete
eight-byte row twice. Inspect 0080h through 0087h separately.

[ADI Rev 7](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E07.pdf)
pp. 8 and 13 conflict with Fig. 7b. A reserved read at 00FFh returns
`UnsupportedProfile` with zero valid bytes. Discard any supplied value.
The standard-speed maximum hold-off required by note 20 is missing.
No copies, protection changes or overdrive traffic are enabled.

### Optional 512-byte EEPROMs

Choose an exact part from owner records. Set either or both CMake options
to `ON`, select the corresponding ESP-IDF menu entries or define the same
names as `1` in PlatformIO build flags. Both default off. Rebuild all
clients and pass `clientSelection` to both binds. Changing the part for
a bound ROM requires fresh provenance.

| Option | Profile | Standard-speed operations |
| --- | --- | --- |
| `ONEWIRE_EEPROM_PROFILE_DS2433` | `ProfileId::Ds2433` (9) | Raw and corroborated reads |
| `ONEWIRE_EEPROM_PROFILE_DS24B33A` | `ProfileId::Ds24b33A` (6) | Raw and corroborated reads, verified ordinary edits with continuous power |

Use `Driver::read` on ordinary bytes 0-511. Allow 64 workspace bytes
for paired reads and grant every touched 32-byte page. A read changes
the target address and can also replace scratchpad contents on DS24B33A.
Discard prior staging. DS2433 has no guaranteed maximum programming
current in the [October 2010 table](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2433.pdf#page=20).
The driver refuses every DS2433 edit.

For [DS24B33A Rev 6](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=4)
wait at least 2 ms after the new part reaches 2.8 V. Review charging
separately. Prevent insertion during programming or demonstrate isolation.
On disturbance advance the line configuration, withdraw existing approval
and restart `poweredUs` for the whole bus. Finish any active hold and safe
release. Keep the exposed page uncertain.

Use the four-argument `Driver::write` for DS24B33A. Grant whole pages and
budget a 6 ms interval at up to 2 mA per changed page. Switched assist
is unavailable. Neither optional part supports `recoverPage`. Preserve
any uncertain result and never replay a copy automatically.

### Optional DS2430A

Enable ID 10 with CMake `-DONEWIRE_EEPROM_PROFILE_DS2430A=ON`, the ESP-IDF
menu or PlatformIO `build_flags = -DONEWIRE_EEPROM_PROFILE_DS2430A=1`.
Pass `clientSelection` to both binds and declare `ProfileId::Ds2430a` from
owner records. This standard-speed profile has host simulation coverage only.

Use ordinary `Driver::read` with `{RegionKind::Ordinary, {0, 32}}`.
Even a short F0 read replaces the entire EEPROM scratchpad. Corroboration
requires 64 scratch bytes. Use the four-argument `Driver::write` for an
`Edit`. A one-byte change needs a grant for all 32 bytes and one copy,
96 scratch bytes and one unit record. Supply all 32 expected bytes if
the edit depends on an earlier observation. Size calls with `planMemory`.

For a read-only capture, plan `MemoryOp::Capture` on
`{RegionKind::Otp, {0, 8}}` with span `{0, 8}`. Grant that operation over
the register with `additional` set to `{RegionKind::Lock, {0, 1}}`.
Give `driver.captureDs2430a(job, request, grant, eeprom)` a separate
`Corroborate` grant for the entire EEPROM at the same source. Check
`status()` before using `bytes`, `memory` or `origin`. An unlocked
register returns **volatile scratchpad bytes**. See the
[application register guide](docs/irreversible-operations.md#ds2430a-application-register)
for separate reads and permanent provisioning.

### Optional TI SDQ FRAM

Choose each part independently. For example, use
`-DONEWIRE_EEPROM_PROFILE_TMF0020=ON` in CMake, the corresponding ESP-IDF
menu item or `-DONEWIRE_EEPROM_PROFILE_TMF0020=1` in PlatformIO. Substitute
TMF0008 or TMF0064 as needed. All default off. Rebuild the library and all
clients for the appended line, plan and grant fields. Pass `clientSelection`
to both binds and declare the exact part from owner records.

| TI part and ProfileId | ID | Ordinary bytes | Block controls | Block lock |
| --- | --- | --- | --- | --- |
| [TMF0008](https://www.ti.com/lit/ds/symlink/tmf0008.pdf) `Tmf0008` | 16 | 960 | 03C0h through 03C7h | 03CEh |
| [TMF0020](https://www.ti.com/lit/ds/symlink/tmf0020.pdf) `Tmf0020` | 17 | 2560 | 1FA0h through 1FA9h | 1FC0h |
| [TMF0064](https://www.ti.com/lit/ds/symlink/tmf0064.pdf) `Tmf0064` | 18 | 8096 | 1FA0h through 1FBFh | 1FC0h |

Set `LineEnvelope::tmf` for the whole route before inventory. Require a
500 ohm resistor with at most 1% tolerance, at most 1700 pF of cable,
no added SDQ capacitors, passive pull-up and independently verified
startup without a hard reset. Allow at least 10 ms as policy. TI gives
only a nominal startup time. Use 480 to 550 us resets, -10 to 85 C and
one standard-speed band, 3130 to 3460 or 4750 to 5250 mV. The bundled
ESP32 GPIO board contract cannot declare an SDQ population. Use a
transport that supplies this evidence. Builds without any TI option
reject declared TI routes before inventory.

Use `Driver::read` with `Read` or `Corroborate`. Grant the full touched
32-byte pages and provide 32 workspace bytes. Each fresh A5 frame checks
the command, address and page CRC before returning the requested slice.
For defined status bytes use the same call with `ReadControls`, a
`Control` region, a separate grant and one workspace byte per requested
byte. For example, use region `{RegionKind::Control, {0x1fa9, 1}}`
and span `{0, 1}` for TMF0020 block 9. Two F0 reads must agree.
Use `Boundary::Protection` on ordinary data for block extent.
55h marks write protection and AAh marks EPROM mode. Discard failed reads.
TI gives no maximum programming current. Writes, protection changes,
overdrive and hard reset are unavailable.

## Using the transport

Supply a `Transport` for one configured line. Keep the descriptor,
contexts and reservation key alive through safe release, including any
recovery. If a getter returns a value, name it first with
`const auto transport = master.transport();` and pass `transport` to
`TransportCall::open`. The call borrows the descriptor through `finish`.
The serialized owner controls scheduling, authorization,
hardware and power. Each callback must terminate independently within
its bound, quiesce hardware access to buffers and return exactly once.
Never re-enter, retain arguments, retry or implicitly recover. Always
discard a failed receive buffer.

1. Call `estimate` with the maximum work for the remaining job. Give
   `TransportCall::open` the same plan, the owner's independent limits,
   original `Deadline`, connection generation and a unique lease key.
   The initial speed is standard. A borrowed call requires the exact
   reservation and verified route already in place.
2. Count one command per ordinary callback. Reserve three for a search
   triplet without hardware acceleration. A reset reports clean absence
   through its output. Check status before using any sample. Use the
   dedicated wait and copy fields for those operations.
3. Call `finish` on every exit. Check the returned `Transfer::status`,
   its primary and cleanup outcomes and `effect()`. Only an acquirer
   unlocks. A failed power release retains ownership for explicit
   recovery. A possible copy remains chargeable even on failure.

Every copy plan, including a raw callback test, needs an immutable
`CopyCircuit` matching the reviewed line and a `CopySupply` with
independent timing and release guarantees. Set `settleUs` for any
additional circuit requirement on idle time after cutoff. Its default
of zero leaves line recovery in force. Budget all eight authorization
slots, the unused arm lifetime, hold, recovery and release.
Cancellation stops further work after mandatory cleanup. The backend
must finish a possible trigger and shut off autonomously even if the
caller stops. Inspect both dispatch and release evidence. No physical
programming path is qualified. Switched power with a zero start offset
remains limited to synthetic tests.

An owner borrowing out a reservation across calls must validate each
direct acquire, select and unlock with `checkControlReply`. This public
entry point reuses the driver's callback evidence rules because examples
cannot include its private session code. Recheck `checkOwner` with the
live snapshot, envelope, connection and ROM before selection. Inspect the
master independently. Charge the checks before and after a callback to
its `callbackUs` bound. Roll back an acquired key once when safe. After
any snapshot with a different master, key or reserved line or with
unexplained power, keep the reservation for explicit recovery even if a
later one looks normal. A failed release quarantines the master. Keep
release errors separate from completed work. See
[the job owner](examples/common/Job.cpp).

These are low-level callbacks. No profile, line qualification, selection
or write authorization is inferred. See the
[backend obligations](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/architecture.md#checked-callbacks)
and the [synthetic client](https://github.com/janhavelka/OneWireEEPROM/blob/main/tests/test_transport.cpp).

## Searching a line

Use a bound, qualified Bus and start with `SearchCursor cursor{};`.
Pass an array of `RomObservation` and its capacity. Each entry allows
one pass. Call `bus.estimateSearch(capacity, borrowed, bounds)` to
size the page before checking it against the owner's budget. Then call
`bus.search(request, cursor, observations, capacity)` with the admitted
limits and deadline. Keep the cursor and output disjoint.

Inspect `stored`, `valid` and each observation's `status`. Raw ROMs
remain useful for diagnostics even when their CRC fails. Only
`canResume` permits another page. Supply fresh space, the unchanged
cursor and the original job deadline. A backend failure can also
report `Err::BufferTooSmall`. When `canResume` is false, stop
and check `transfer.status()` and `complete`. Clean absence completes
an empty scan. A bad CRC keeps the whole scan incomplete.

Search observes ROMs over time. Identical responders look like one.
No result proves physical uniqueness, identifies an exact memory part,
or authorizes memory access or initialization.

For one known ROM, size a single pass with
`bus.estimateSearch(1, borrowed, bounds)`. Supply those bounds and
the owner's deadline in the request. Call `bus.checkTarget(request, rom)`
and inspect the returned transfer's `status()`, including cleanup.
The probe follows the requested bits without touching an inventory
cursor. `Err::NoDevice` indicates no presence or a missing branch.
On absence or replacement the owner advances the connection generation.
Treat other failures as inconclusive. Even success only establishes
participation during this pass. It leaves no reusable selection.

## Binding a line

Start the backend first. Dedicate one stationary `Bus` and an array of
`ClaimSlot` to each physical route. Call `bind` with the transport, array,
capacity and expected active pull-up setting. Zero slots allow bus-only
work. Binding checks the descriptor, the owner's configuration generation
and passive master state without wire traffic. A rejected replacement
preserves the current claims. Save `binding()` with the owner's connection
generation. Even replacement on the same line invalidates old tokens and claims.

For standalone recovery pass a `BusRequest` with that binding, connection,
original deadline and limits. Estimate one command with recovery enabled.
If the owner holds the master, include its `BorrowedLease` and estimate
with borrowing enabled too. Supply the same key, binding, generations
and deadline throughout. Only the acquirer unlocks. A failed power release
keeps the master reserved. Once safe to try, explicitly call `recover`
with the same ownership and an admitted budget. It confirms safe release,
restores the route and resets once. It cannot resolve an uncertain write.
This reset requires caller-verified electrical and timing
conditions. Supply the immutable `Transport::envelope` through safe
shutdown. A Bus without an envelope can hold software claims only.

Before any reset, review the entire permitted route and population,
including silent peers and startup load. Intersect the participants'
timing rows with the actual voltage range and guaranteed preceding
recovery. Include clock resolution and worst-case errors. Keep the
worksheet with the owner and bind the resulting `LineEnvelope` to the
master, channel and configuration. See the
[route admission tests](https://github.com/janhavelka/OneWireEEPROM/blob/main/tests/README.md#route-admission).
Publish its nonzero ID in `OwnerState::envelopeId` and the guaranteed
time since minimum supply in `poweredUs`. Advance the configuration
on any relevant change, withdraw approval and recompute before reuse.

Reset callbacks must wait through the whole reset-high interval, even
after detecting presence. Confirm release and sufficient idle above
threshold after interrupted slots too. Missing evidence retains the
reservation for explicit recovery. Only standard timing is admitted.
The [wire contract](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/architecture.md#qualified-wire-operations)
describes the callback evidence and short-read rules.

End all drivers before `Bus::end`. Keep the Bus, storage, backend and
callback contexts alive until shutdown succeeds. Resolve a failed shutdown
explicitly. Never use destruction, rebind or elapsed time to clear a hold.
See [session ownership](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/architecture.md#session-ownership).

## Checking one device

1. Start the backend and bind a Bus with a reviewed envelope and a
   free claim slot. Keep both objects stationary. Set `Config::rom`, the
   owner's exact `identity` (including DS2431 marking), operating `window`,
   physical uniqueness or isolation assurance and a nonzero failure threshold.
   Call `driver.bind(bus, config)`. This copies the declaration and claims
   the target without callbacks. A failed bind preserves the previous claim.
2. Size a check with `driver.estimateCheck(false, borrowed, bounds)`.
   Supply a nonzero connection generation and check the owner's blocking
   and resource limits. Call
   `driver.initialize(request)` and inspect the returned transfer's
   `status()`. For `driver.begin(bus, config, request)` size the request
   beforehand with `bus.estimateSearch(1, borrowed, bounds)`.
3. Schedule `driver.probe(request)` explicitly. A successful targeted
   search never proves uniqueness. On absence or replacement, advance
   the connection generation and retire old permissions. On any doubt,
   withhold ordinary I/O through the owner callback, even if all counters
   and generations are unchanged. Probes leave cached health untouched.
4. For recovery use `estimateCheck(true, borrowed, bounds)`, authorize
   the check and call `driver.recover(request)` directly. It confirms safe
   release and checks the target under one reservation. Keep earlier write
   results. Recovery cannot resolve or replay a possible copy.
5. Inspect `driver.getSettings()` for an independent cached value.
   Call `driver.end()` before ending the Bus. Serialize all access,
   including diagnostics and teardown. No callback may re-enter.

Only a successful check through cleanup establishes Ready. Offline blocks
ordinary access until explicit recovery. `checkAccess` checks proposed
scope and live authority without sending commands. See [driver health](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/architecture.md#driver-health).

## Reading DS2431 ordinary bytes

Use an initialized driver for a known original part. The caller supplies
the source, operation-specific grant, and a `BusRequest` with a deadline
and resource limits in microseconds that cover `planMemory`. Keep the Bus,
owner declarations, grant and writable disjoint buffers alive through
return. The call is synchronous. It uses one reservation or borrows the
owner's lease and leaves that lease held.

~~~cpp
using namespace onewireeeprom;
// Read chip bytes 7 and 8. The caller already supplied driver, job,
// source and a grant covering those bytes for MemoryOp::Read.
MemoryRequest request{source, MemoryOp::Read, {RegionKind::Ordinary, {0, 128}}, {7, 2}};
std::uint8_t data[2]{};
const auto read = driver.read(job, request, grant, {data, sizeof data});
if (read.status().ok()) {
    // Both bytes passed the target checks. Raw reads have no data CRC.
}
~~~

`MemoryOp::Read` is the default. For `MemoryOp::Corroborate`, plan again,
obtain a grant for the entire `plan.extent` and supply 16 scratch bytes
as the last two fields of `ReadBuffer` (pointer and capacity). This
example crosses a row boundary, so corroboration reads bytes 0–15 twice
and returns two bytes. A zero-length range at 128 needs no buffer or
wire traffic. A nonempty read may end there but cannot include byte 128.

`result.transfer.rxBytes` counts physical bytes, including incomplete
frames. `result.validPrefix` counts checked destination bytes. The rest
may have changed and is invalid. On failure inspect the first error,
failed range and cleanup separately. Never publish a failed snapshot.
`origin` describes target participation and `integrity` describes the
prefix. Even matching FF data leaves `erasedByte` unknown and grants no
initialization or programming rights. Raw data cannot justify skipping
a write or preserving neighbors.

## Reading original DS24B33 bytes

Use `Driver::read` as shown above with a proven
`ProfileId::Ds24b33`, an ordinary region of `{0, 512}` and the matching
grant. Family 23h alone cannot distinguish the original from DS24B33A
or DS2433. Use separate declarations for the optional parts. Allow at least 2 ms after
power-up and any longer startup required by the approved line envelope.

A raw read of `{255, 2}` crosses into the upper half in one frame.
Corroboration needs 64 scratch bytes and authority over bytes 224–287.
It reads each 32-byte page twice, receives 128 bytes and returns two.
The last ordinary byte is 511. A read can replace the chip's target
address and scratchpad even when the call fails. Discard prior staging.
There is no payload CRC, erased-value guarantee or DS2431 control region.

## Ordinary memory helpers

The umbrella header includes `MemoryHelpers.h`. Use `readByte`,
`readValue<ByteOrder::Little>` or `readValue<ByteOrder::Big>` with
an ordinary `Read` or `Corroborate` request sized to the encoded value.
`writeByte`, `updateByte` and `writeValue` use `Edit`. Use fixed-width
integer types, `bool`, `float` for binary32 or `double` for binary64.
Boolean writes store 0 or 1. Reads also accept other nonzero bytes as true.
Byte, scalar and checksum outputs change only after successful cleanup.
An unsupported scalar representation returns `Err::UnsupportedProfile`
before traffic. A width error returns `Err::InvalidArgument`. Both leave
the planned physical risk in the write result when it can be calculated.

For the original DS24B33 crossing above, use a `Corroborate` request for
`{255, 2}`, a grant covering `{224, 64}` and a job sized for that plan.
Pass the workspace as the fifth argument. The bytes `34 12` give `0x1234`.
A raw `Read` can omit the workspace. Corroboration on DS2431 needs
16 scratch bytes instead.

~~~cpp
std::uint8_t scratch[64]{};
std::uint16_t value{};
const auto result = driver.readValue<ByteOrder::Little>(
    job, request, grant, value, ReadWorkspace{scratch, sizeof scratch});
if (result.status().ok()) {
    // The complete value is available here.
}
~~~

Plan `Corroborate` and grant access to the full touched units for
`verify` and device `crc32`. Pass the planned scratch as `ReadWorkspace`.
`verify` reports the first conclusive difference as an offset from the
start of the request. Conflicting acquisitions give `Err::ConflictingReads`.
Device CRC32 covers the requested bytes in ascending order. The pure buffer
`crc32Update` takes the raw accumulator initialized to `0xffffffff`.
Apply the final XOR with `0xffffffff` once after all chunks.
An empty range at the end of a partition is valid for block operations,
including the single-unit forms, and sends nothing. Its CRC32 is zero.
Byte and scalar calls always require their exact width.

`readOnce`, `verifyOnce` and `writeOnce` allow one programming unit.
The boundary uses the physical address, including the partition origin.
For conditional `writeOnce`, supply its complete immutable preimage in
`MemoryStorage::expected` and set `expectedBytes` to the unit size.
The driver compares all bytes before an equal skip or staging.
Pass DS2431 control history as the last argument to the
write helpers. Original DS24B33 uses the default null history.

`update` and `writeVerify` return the existing verified `WriteResult`
and leave per-unit evidence in caller storage. `fill` and `fillVerify`
use the same preflight and record sizes. Leave their payload fields empty.
Use `planMemory` for sizing. Public `checkStorage` checks explicit range
buffers and expects a payload for a nonempty ordinary edit. Fill supplies
the value during merge. Keep inputs immutable and scratch and records
exclusive and disjoint through synchronous return.
All edits reserve for every exposed unit, including an eventual equal skip.

### Conditional edit on a simulated original DS24B33

The host test supplies an initialized `test::OwnerFake& fake` from
`tests/support/OwnerFake.h` and a `CHECK` that stops on failure.
Its serialized owner approves one copy on chip bytes 32–63. The port's
`check()` checks the Bus epoch, route configuration, attachment
(`source.connection`), master generation (`p.generation`) and live
content revision (`source.content`). Check again before delivery.

~~~cpp
using namespace onewireeeprom;
auto& p = fake.ports[1];
CHECK(!p.busy() && p.check().ok());
auto& driver = *p.driver;
const Deadline deadline{p.now(), 500000000};
const example::Windows limits{500000000, 500000000, 500000000, 4, 500000000};
const auto job = [&] (const MemoryRequest& q) {
    MemoryPlan plan{};
    CHECK(planMemory(q, plan).ok() && limits.fits(plan.bounds, deadline, p.now()));
    return BusRequest{q.source.binding, q.source.connection, deadline, plan.bounds};
};
const Region page{RegionKind::Ordinary, {32, 32}};
const MemoryRequest read{p.source, MemoryOp::Corroborate, p.region, page.physical};
const MemoryGrant inspect{p.source, read.operation, page};
std::uint8_t original[32]{}, scratch[101]{};
const auto before = driver.readOnce(job(read), read, inspect, {original, 32, scratch, 101});
CHECK(before.status().ok() && before.result.validPrefix == 32 && p.check().ok());

const MemoryRequest edit{p.source, MemoryOp::Edit, p.region, {34, 1}};
const MemoryGrant change{p.source, edit.operation, page, {}, 1};
const std::uint8_t value = 42;
UnitResult unit{};
MemoryStorage storage{&value, 1, scratch, 101, &unit, 1, original, 32};
const auto written = driver.writeOnce(job(edit), edit, change, storage);
CHECK(written.status().ok() && written.verified == 1 && p.check().ok());
if (written.wear()) p.source.content = ++fake.revisions[1];
CHECK(!p.busy() && p.check().ok());
~~~

The simulated partition starts at zero. Its request offsets equal chip
addresses. The driver compares all 32 original bytes before skipping or
staging. In firmware, follow the [durable handoff](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/consumer-integration.md#durable-handoff-by-physical-unit).
Reserve wear before dispatch and retain the result and unit record even
on failure. Keep uncertain changes pending and never retry automatically.

## Writing original DS24B33 pages

Use the four-argument `driver.write(job, request, grant, storage)` with
`MemoryOp::Edit` at standard speed. Plan the full request first. A change
at offset 31 spanning two bytes needs permission for bytes 0–63, two
potential copies, two records and 133 scratch bytes. Pass the two input
bytes as payload. If the edit depends on an earlier observation, supply
all 64 original bytes in `storage.expected`. Keep both buffers immutable.
An expected neighbor that changed stops the entire request before staging.

The driver reads each affected page twice before the first edit. It skips
equal pages. Each changed page needs verified full-page staging, uninterrupted
power, AAh before reset and two fresh matching full-page reads. The power
path must maintain the programming voltage continuously. Switched assist
is unavailable for this profile. See the
[power limits](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/prompts/SILICON.md#copy-admission).
Inspect `status()`, `verified`, `skipped`, `wear()`, `uncertain` and the
unit records. A second-page failure can leave one caller byte verified
and all of bytes 32–63 uncertain. Never automatically repeat the edit.

### Interrupted programming

Keep the original outcome and debit. Missing completion alone cannot
establish interruption during programming. For a documented interruption,
the owner must preserve a durable `InterruptedPage` with the original
ordinary unit record, verified backup, edit range, exact intended page,
identity and uninterrupted history. Re-establish safe release and
exclusive ownership first. Bus recovery never repeats the edit.

1. Keep one stationary `InterruptedPage` per interruption. Construct
   `PageRecovery` from it before the first reservation. A call consumes
   the first reservation on that object even if acknowledgement is lost.
   Plan `MemoryOp::Recover` on that entire page with a borrowed lease,
   an owner gap bound and budget for two additional copies. Retain the
   same lease, deadline, continuity counter and two record slots. Supply
   a separate immutable intended payload and expected current page.
2. Durably reserve the attempt, advance `reserved` and supply a fresh
   `RecoveryPermit` with the interruption ID, request ID and matching
   reservation acknowledgement. Call
   `driver.recoverPage(job, request, permit, sequence, storage)` once.
   It stages even equal data. Persist the separate result after return.
3. Stop unless `sequence.mismatch()` returns a page. Only the first
   confirmed, corroborated mismatch can qualify. Preserve all 32 returned
   bytes in a separate immutable expected buffer for the next call.
   Require fresh authority, acknowledgement of the first request in
   `resultAck`, and a second durable reservation with a new request ID.
   Stop after that call. Missing evidence, changed ownership, restart
   or uncertainty ends the sequence. Keep every debit until durable
   evidence rules out dispatch.

Persist the owner fields, including the reservation count. Reconstruct
the status values with static message text. Bus bindings, pointers and
the live sequence are process-local. A restart with any reservation
already recorded cannot resume recovery. The owner must prevent duplicate
or rolled-back records and signal any loss of continuity. See the
[recovery contract](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/device-profile-contract.md#interrupted-copy-recovery).

## Inspecting DS2431 controls

Use a separate read grant for the entire register row. Size the job
with `planMemory` for this request. Supply a disjoint eight-byte array
for the second acquisition. Both acquisitions use one reservation and
deadline. The driver stores no control cache.

~~~cpp
using namespace onewireeeprom;
MemoryRequest request{source, MemoryOp::ReadControls, {RegionKind::Control, {128, 8}}, {0, 8}};
std::array<std::uint8_t, 8> work{};
const auto row = driver.readControls(job, request, grant, work);
if (row.status().ok()) {
    // raw[5] is the factory byte. field describes raw[6] and raw[7].
    // pages[0] through pages[3] report the four data permissions.
}
~~~

Check `row.status()` before using any decoded field. An empty result
or incomplete pair cannot establish the lock state. An invalid factory
byte leaves `field` unknown and prevents admission. A failed read's
valid raw prefix is diagnostic only. Never infer identity, permission
or programming history from the bytes.

For a proposed ordinary edit, supply a final `const ControlCheck*` only
when the owner knows the lock history. Include its exact source, nonzero
content revision, master generation, expected eight bytes and absolute
data range. Inspect `editStatus` separately. It defaults to refusal.
Success covers only protection for that range at inspection time.
Discard on replacement or change. A write needs its own grant and
fresh evidence under its lease.

## Writing ordinary DS2431 data

`Driver::write` supports an initialized original DS2431 with a known
A1 or A2+ marking at standard speed. The caller supplies the qualified
line, programming supply and current owner permission. This entry refuses
control, protected and emulated bytes. Protected refresh is unavailable.
Read the [irreversible operations guide](docs/irreversible-operations.md)
before considering separate provisioning. Never replay an uncertain change.

For a two-byte edit at byte 7, plan an `Edit` and admit the complete
`plan.bounds` under one deadline. The grant must cover both rows
(bytes 0–15), two possible copies and a read of the control row
(bytes 128–135). Supply a `ControlCheck` with the known lock history
and absolute edit range. Here `changes` contains the two input bytes
and `expected` holds the owner's 16 original bytes in address order.

~~~cpp
using namespace onewireeeprom;
MemoryRequest request{source, MemoryOp::Edit, {RegionKind::Ordinary, {0, 128}}, {7, 2}};
std::array<std::uint8_t, 45> scratch{};  // plan.workspaceBytes for this edit
std::array<UnitResult, 2> rows{};         // plan.records
MemoryStorage storage{changes.data(), changes.size(), scratch.data(), scratch.size(),
                      rows.data(), rows.size(), expected.data(), expected.size()};
const auto result = driver.write(job, request, grant, history, storage);
~~~

Keep all inputs immutable and storage disjoint until return. Omit the
last two storage fields only for an edit without a data precondition.
The driver checks controls and reads every affected row twice before
staging anything. A changed neighbor can fail the expected image check
even when the requested bytes already match.

Check `result.status()` and retain the result and row records. For this
edit, if row 0 is equal and row 8 loses completion, `verified` and
`skipped` are both one, `wear()` is one and `uncertain` covers bytes 8–15.
For a partition starting at byte 16, the same relative edit starts at
chip byte 23. The result uses chip addresses whenever `risk` is present.
If the driver cannot determine the exposure, `risk` is absent and
`result.request` retains the original relative span.

A completed copy with conflicting reads is also uncertain. Two matching
reads of the wrong row contents give `Err::VerifyMismatch`, including
when only a preserved neighbor differs. A failed cleanup can prevent
success after verification. Cancellation alone after dispatch allows the
current row to finish. No subsequent row starts. Never automatically
replay an uncertain write or revise its outcome after a later read.

## Full repository layout

| Path | Role |
| --- | --- |
| `include/OneWireEEPROM/` | Portable public headers including Bus, Driver and exact profiles |
| `src/` | Portable implementation |
| `tests/` | Native executable tests and test-source notes |
| `examples/host/` | Executable offline example |
| `examples/owner/` | Optional external C++17 reader and maintenance owner |
| `docs/` | Requirements, decisions, contracts, coverage and roadmap |
| `scripts/` | Repository checks |
| `.github/workflows/` | Native build, tests and documentation checks |

Future platform examples and device implementations are added when there is real
code to build. Proposed interfaces in documentation are not a stable API.

## License

[MIT](https://github.com/janhavelka/OneWireEEPROM/blob/main/LICENSE), matching the existing THYMOS portable chip-library convention.
Referenced standards, datasheets, trademarks and third-party material retain their
owners' rights. This repository contains original code and design notes, not copies
of licensed normative standards. 1-Wire is an Analog Devices/Maxim trademark.
