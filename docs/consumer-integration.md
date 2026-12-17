# Consumer integration

## Status and dependency direction

This document defines the intended integration contract. The initial portable
CRC/ROM utilities do not implement chip transactions or a firmware binding. Every
integration described below remains planned until its code and evidence exist.

OneWireEEPROM is a reusable chip-access library. [TEDS](https://github.com/janhavelka/TEDS) is the separate, independently versioned codec and storage-mapping library. Its raw format foundation exists; full codecs, adapter and consumer integration remain planned. Firmware consumes both and
owns the physical port, scheduling and application policy. Neither library depends
on a complete firmware project.

```mermaid
flowchart TD
    F["Firmware port service"] --> T["TEDS codec and storage mapping"]
    T --> S["Storage contract"]
    S --> A["Optional OneWireEEPROM adapter"]
    S --> I["Offline image adapter"]
    A --> E["OneWireEEPROM chip access"]
    E --> B["Firmware-owned 1-Wire transport"]
```

The TEDS core defines its storage needs without importing OneWireEEPROM headers.
An optional adapter knows both APIs; it is planned as a separate selectable target in TEDS. Offline
decoding requires neither a physical bus nor the memory driver. Versioned TEDS
dialects retain distinct codecs and validation rules.

## Responsibility boundaries

| Component | Responsibility |
| --- | --- |
| OneWireEEPROM | Exact chip profiles, ROM and command handling, chip address spaces, scratchpad checks, protection semantics and verified memory operations. |
| TEDS | Standard field/template interpretation, encoding, validation, logical-to-physical TEDS mapping and preservation of unknown content. |
| Storage adapter | Translate bounded region reads/writes, capabilities and results between the two libraries. |
| Firmware port service | Sensor association, authorization, deadlines, lifecycle, calibration admission, commands/results and published state. |
| Physical bus owner | Exclusive wire access, backend timing, power control, electrical configuration and safe completion of admitted transactions. |

TEDS storage mapping includes format-specific placement and integrity rules.
OneWireEEPROM handles chip addressing and bus integrity. These checks serve
different purposes. A successful memory read does not prove that the contents are
valid TEDS or that their calibration is suitable for the measurement chain.

## Bindings, wrappers and adapters

The terms describe roles, not a requirement for three extra layers.

| Term | Meaning here | Example |
| --- | --- | --- |
| Wrapper | A controlled interface around a library, often hiding its types and limiting the operations exposed to callers. | A firmware memory module exposes read and maintenance commands while keeping its driver instance private. |
| Adapter | Code that translates between interfaces, including statuses, arguments, deadlines or operation semantics. | A storage adapter turns a TEDS region request into checked OneWireEEPROM operations. |
| Binding | The concrete connection of an instance to resources, configuration and callbacks. | A product binds one driver instance to a bus owner, ROM address, selected profile and power capability. |

An adapter can wrap a driver and return a binding. One small object may suffice.
Borrowed callback contexts and buffers must remain valid for the documented
operation lifetime.

## Blank state and bench ownership

Under [OWE-D029 and D030](decisions.md#p1-engineering-decisions) the driver
reports the documented erased value for the exact profile, or unknown,
along with its source and available read evidence. The TEDS adapter owns
repeated-read comparison and the definition of a logically blank image.
Neither a high line nor an all-FF read establishes that state. Only the
product owner can authorize initialization. Keep TEDS ordering, durable
reconciliation and calibration admission outside this driver.

Stages 55–57 measure only the named driver setup. TEDS owns its adapter
campaign with a pinned driver version. SensorCore qualifies its own
electrical arrangement and workload. See the [TEDS decisions](https://github.com/janhavelka/TEDS/blob/2779d8ee62ebaf9fee71341602e74aa1eab4cbd9/docs/decisions.md)
D054, D056 and D058.

## Firmware ownership and behavior

Use one serialized owner per physical 1-Wire bus. Ports may share an executor while
retaining distinct identities and results. Board configuration supplies wiring,
power switching and electrical limits. Product composition selects devices and
maps their channels. The driver supplies no fixed GPIOs, task or global bus.

Discovery is read-only. Distinguish absence, ambiguous profile, transport failure,
corrupt image, unsupported template and usable descriptor. Bind results to the
connection/configuration generation to reject stale calibration after replacement.
Keep ROM, TEDS sensor and application channel identities separate.

Writes are explicit maintenance operations. Validate the encoded image and capacity,
retain a raw backup, and verify by readback. Report partial or uncertain outcomes;
multiple EEPROM writes do not automatically form an atomic update. Protection and
OTP changes are separate operations. Client timeout does not release a bus or
programming-power lease that an active operation still needs.

Keep memory traffic outside critical acquisition and motion paths. Apply sensor
configuration at a controlled boundary. Permissions, calibration suitability,
recovery and lifetime policy remain firmware concerns. Broad library support allows
external profiles while products select original DS2431 and original DS24B33 for
their own transducers.

## Consumer build patterns

### SensorCore

Follow the reviewed-source integration pattern used by
[SensorCore device components](https://github.com/janhavelka/SensorCore-node/tree/main/devices).
Import an exact reviewed library revision with provenance and license notices into
a selected device integration. Compile the shared TEDS sources once. Preserve the
same portable sources for native tests and ESP-IDF composition. Add a dedicated
1-Wire transport contract when a concrete selected binding needs it. Products
without TEDS should omit those dependencies.

### FieldCore

[FieldCore's source build manifest](https://github.com/janhavelka/FieldCore-node/blob/develop/config/build_profiles.json)
owns dependency pins and selected composition. Add an exact reviewed release or
commit there when a product needs this functionality, then regenerate and verify
the PlatformIO configuration. Do not edit the generated configuration directly or
make an unrelated product depend on TEDS. Its resource owner calls the selected
library through a bounded firmware adapter.

### MachineCore

[MachineCore](https://github.com/janhavelka/MachineCore) consumes the same contracts
for mainboard-local transducer ports. A remote sensor module owns its own memory;
MachineCore consumes the module's validated descriptors, results and health. It
does not import the whole sensor firmware or directly operate remote memory as a
local chip.

## Adoption evidence

Adopt a reviewed revision after the applicable chip tests, consumer builds and
physical port checks exist. Record host tests, target builds, electrical checks
and independent TEDS reader round-trips separately. Pin versions in the consumer;
do not download a moving branch during builds. A successful build alone establishes
neither electrical compatibility nor standards conformance.
