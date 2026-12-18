# Architecture and transport design

Status: accepted boundaries; transport and chip I/O interfaces remain proposed.
The implemented kernel consists of CRC and ROM-ID helpers only.

## Responsibilities

~~~mermaid
flowchart TD
  FW["Firmware port service"] --> TEDS["TEDS formats and storage mapping"]
  TEDS --> STORE["Optional storage adapter"]
  STORE --> MEM["OneWireEEPROM exact chip driver"]
  MEM --> BUS["Caller-owned 1-Wire transport"]
  FILE["PC file or RAM image"] --> TEDS
  FW --> BUS
~~~

Arrows show use at runtime. The optional storage adapter depends on both public
contracts; the TEDS core has no mandatory OneWireEEPROM dependency. Calibration
admission, maintenance permissions and channel assignment remain firmware policy.

## Portable core

Use a small managed synchronous driver called from one serialized owner context.
Each operation is bounded. A firmware that needs asynchronous behavior submits work
to its own owner and publishes copied results; the driver does not create that
owner, queue or task. Independent buses can have independent instances.

Planned public types include explicit statuses, byte views, ROM IDs, exact profile
IDs, region capabilities and operation results. Keep buffers caller-owned. Avoid
framework objects, dynamic registries, unbounded allocations and implicit retries.
Add the concrete API only with the first useful read/write implementation.

The [exact-profile contract](device-profile-contract.md) defines device semantics.
Do not force devices with different command state machines into a single table of
capacity constants. Share proven protocol operations and keep variant behavior
explicit. Alternative silicon may share a family code without sharing write rules.

## Proposed transport boundary

| Operation/capability | Required meaning |
| --- | --- |
| Acquire/release a bus session | Serialize the entire reset, ROM selection, memory command and programming interval; the existing owner may already hold the lease. |
| Reset and presence observation | Return observed presence separately from transfer/line faults; never infer a chip type. |
| Read/write bit slots and byte blocks | Preserve least-significant-bit order and exact speed/timing requirements; support ROM search without guessing byte-only behavior. |
| Optional search triplet | Take a preferred direction. Return both sampled bits and the direction actually sent, with completion evidence. |
| Shared master and route | Reserve the master across channel selection, configuration, wire traffic, power and cleanup. Bound upstream bus occupancy separately. |
| Select standard/overdrive speed | Advertise supported modes and switch only with the documented bus/device transition. |
| Monotonic time and bounded delay | State units, wrap rules and callback completion semantics; propagate a finite deadline. |
| Write final bits and enable programming power | Allow the backend to perform the time-critical transition atomically with respect to scheduling, then hold required power for the exact profile. |
| Release programming power and recover | Reach a documented safe bus state; distinguish known cleanup from lost power/unknown state. |
| Optional EPROM pulse | Separate voltage-specific arm, trigger, autonomous shutoff, return to read supply and verify delay. Disabled on ordinary masters. |

Transport callbacks are borrowed. Their context must outlive the driver and every
in-flight operation. Byte buffers remain valid through each synchronous call.
Instances and transports are not internally thread-safe or ISR-safe; the caller
serializes access. No transport may silently make an unbounded retry.
Even on timeout, hardware must have stopped using caller storage before
return. Apply the [master checks](prompts/ENGINEERING.md#master-conformance)
to discovery and reads as well as writes.

The physical backend owns GPIO, hardware bridge, level shifting, pull-up switching
and electrical mode changes. It must state whether it can deliver the required
voltage/current and preserve timing on the selected cable and load. A simple
write-byte callback followed by a delayed GPIO change may not satisfy the chip's
programming-power transition. Class 1 TEDS analog/digital switching is an additional
port capability, not a different CRC algorithm.

## Shared masters and power states

Identify the upstream bus, master and physical line separately. With a
shared master, serialize channel changes and all clients on one master
lease. A wire reset invalidates that wire's selection. A bridge reset or
lost configuration invalidates the master generation, channel, speed,
active pull-up (APU), assist state and dependent cursors and selections
on **all** its lines. Reconfirm safe release, then restore and verify
configuration before any new transaction. Preserve possible effects.

For switched copy power, distinguish off, armed, active and uncertain.
Arming reserves one backend-controlled final slot for that operation.
Abort before dispatch requires confirmed disarm. Permit no other slots,
route changes or resets while armed. Active or uncertain power excludes
all slots and resets, including recovery resets. Use the backend's own
clock for a bounded hold and autonomous shutoff even if the owner stalls.
Confirm release and recovery before unlocking. A failed cleanup quarantines
the shared resource. Wire traffic cannot serve as a release mechanism.
See the [master sources](prompts/ENGINEERING.md#master-conformance) and
[separate EPROM rules](prompts/SILICON.md#add-only-programming).

## Admission and recovery

The [lifecycle contract](prompts/CONVENTIONS.md#ownership-and-hot-plug-behavior)
defines owner-driven detection, passive diagnostics and explicit recovery.
An OFFLINE driver refuses ordinary I/O before touching the wire. Recovery
resets a shared resource, so every selection on that wire becomes invalid.
A recovered connection does not settle a pending write.

The first [programming target](prompts/SILICON.md#programming-master)
requires board support and measured timing. Keep power capability separate
from read capability and from authorization to change data.

## Write contract

1. Validate profile, region, bounds, protection, bus/power capability and available
   deadline before changing anything. Use subtraction-based bounds checks to avoid
   overflowing address plus length.
2. Determine the physical extent from both silicon rules and the
   [chosen profile policy](device-profile-contract.md#first-two-profiles).
   Authorize and preserve every affected neighbor. Original DS24B33 edits
   deliberately use a whole page even when a shorter transfer is legal.
3. Write and read the scratchpad, checking the exact returned data, address, flags
   and CRC coverage before issuing the authorized copy command.
4. Hold bus ownership and programming power through the chip's non-interruptible
   copy interval. Cancellation stops new work; it does not truncate that interval.
5. Require profile-specific completion evidence and readback where available.
   Original DS24B33 needs alternating completion and a full page comparison.
   Report verified progress
   and any region whose outcome remains uncertain. Do not automatically replay an
   uncertain mutation.

For scratchpad/copy protocols, failure before the copy command means that unit was
not programmed. Other programming mechanisms need their own phase model. After a copy
command, lost communication or power may leave its outcome unknown. A result should
identify completed verified units, the failing/uncertain range, operation phase
and underlying error. A caller timeout is not proof of rollback. Future TEDS
writers must preserve a raw backup and validate encoded size before the first copy.

Protection and OTP programming use explicit separate operations. Authentication,
secret provisioning and add-only EPROM programming require further reviewed APIs.
They cannot be reached by crossing the end of ordinary user memory.

## Dependency and integration rules

The core has no adopted third-party runtime dependency. Backend libraries, if
selected, need exact versions, license review and capability evidence. Do not make
an Arduino OneWire library or one ESP32 SDK mandatory for every consumer.

Keep library instance, physical port, memory ROM and logical measurement channel
as separate concepts. Firmware binds them and invalidates outstanding results on
replacement/configuration generation changes. See [consumer integration](consumer-integration.md).
