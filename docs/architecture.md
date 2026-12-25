# Architecture and transport design

Status: accepted boundaries; transport and chip I/O interfaces remain proposed.
The portable core implements CRC and ROM-ID helpers and provisional
[synchronous results](../include/OneWireEEPROM/Types.h).

## Responsibilities

~~~mermaid
flowchart TD
  PC["Offline tool"] --> TEDS["TEDS codec and storage mapping"]
  TEDS --> FILE["File or RAM image"]
  FW["Local port owner"] --> TEDS
  TEDS --> STORE["Optional adapter in TEDS"]
  STORE --> MEM["OneWireEEPROM exact chip driver"]
  FW -->|Chip access only| MEM
  MEM --> BUS["Caller-owned 1-Wire transport"]
  REMOTE["Remote client"] --> DATA["Published results from the port owner"]
~~~

Arrows show possible calls. Select one source for a TEDS read. Only the
optional adapter depends on both libraries. A local owner can start with
chip reads alone. Offline tools and remote clients need no driver. See
[consumer integration](consumer-integration.md) for admission and publication.

## Portable core

Use one synchronous call path from a serialized owner. Keep each piece of
mutable state in one place. A captured generation is a check against its
owner's current value.

| Owner | State and lifetime |
| --- | --- |
| Firmware | Physical port, connection and configuration generations, buffers, scheduling, authority and durable records. |
| Backend | Hardware, shared master generation, route, speed and power state across its lines. |
| Bus | Borrowed backend, line binding epoch, bounded driver claims in caller storage and transient wire selection. A session holds or borrows the reservation and carries one absolute deadline. |
| Driver | Borrowed bus, configured ROM and exact profile, health and diagnostics. Several drivers can use one bus in turn. |

Bind without traffic. Under [D053](decisions.md#foundation-audit) use one
Bus per physical route. A claim excludes competing software bindings.
Memory access also needs independent assurance of unique responders or
controlled isolation, an exact profile and current permission.
Before any initialization traffic check admission,
port readiness and lease ownership. For a read on an initialized target,
check the range and budgets, acquire or borrow the lease, select and read,
then finish cleanup and return evidence. Only the acquirer releases a
lease. A firmware owner already executing a request calls directly without
queuing to itself. Optional bridge commands, faster speeds and programming
power add no prerequisites to a standard read that does not use them.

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
| Owner state | One passive, bounded query returns the connection and configuration generations, cancellation and authority. The core may call it at any checkpoint, including during a hold. |
| Shared master and route | Reserve the master across channel selection, configuration, wire traffic, power and cleanup. Bound upstream bus occupancy separately. |
| Select standard/overdrive speed | Advertise supported modes and switch only with the documented bus/device transition. |
| Monotonic time and bounded delay | State units, wrap rules and callback completion semantics; propagate a finite deadline. |
| Write final bits and enable programming power | Allow the backend to perform the time-critical transition atomically with respect to scheduling, then hold required power for the exact profile. |
| Release programming power and recover | Reach a documented safe bus state; distinguish known cleanup from lost power/unknown state. |
| Optional EPROM pulse | Separate voltage-specific arm, trigger, autonomous shutoff, return to read supply and verify delay. Kept in test support from [stage 50](prompts/50_eprom-program.md), outside the ordinary descriptor. |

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
programming-power transition. The firmware owner controls the entire
[Class 1 mode window](consumer-integration.md#reading-a-coherent-image).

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

Use the [same passive calculation](consumer-integration.md#bounded-operations)
for caller estimates and execution. Check the duration of a complete
synchronous call against the owner's blocking limit, each resource against
its own window and the entire job against its deadline. A longer deadline
cannot compensate for an overlong call. Refuse before dispatch if any
required bound is unknown or does not fit.

The [lifecycle contract](prompts/CONVENTIONS.md#ownership-and-hot-plug-behavior)
defines owner-driven detection, passive diagnostics and explicit recovery.
An OFFLINE driver refuses ordinary I/O before touching the wire. Recovery
resets a shared resource, so every selection on that wire becomes invalid.
A recovered connection does not settle a pending write.

The first [programming target](prompts/SILICON.md#programming-master)
requires board support and measured timing. Keep power capability separate
from read capability and from authorization to change data.

## Write contract

1. Preflight the [entire physical exposure](prompts/EVIDENCE.md#mutation-evidence-by-physical-unit)
   before staging. Retain the checked preimages under the lease. Apply the
   [profile policy](device-profile-contract.md#first-two-profiles) to every
   unit, including neighbors and repeated edits.
2. For ordinary writes compare the final corroborated preimage to any
   expected bytes, merge, then skip if equal. For scratchpad parts check
   the complete staged frame before copy. Other protocols own their trigger
   and effect rules.
3. Finish the required powered interval and safe release even on cancellation.
   On cancellation alone finish the current unit's completion check and
   readback within the reserved budget. Start no further unit and report
   cancellation with the actual outcome. Unsafe release, lost identity
   or missing completion stops verification and leaves the unit uncertain.
   Require profile-specific completion and verification. Preserve phase,
   verified progress, uncertain ranges, cause and cleanup. Never replay a
   possible mutation automatically.

The [owner's durable handoff](consumer-integration.md#durable-handoff-by-physical-unit)
surrounds individual calls. No persistence or scheduling hook belongs inside
the command sequence.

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
