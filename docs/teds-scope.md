# TEDS scope and library boundary

Status: shared architecture and roadmap. The independent [TEDS foundation](https://github.com/janhavelka/TEDS/tree/91757c72292a19f108c0f9104b54a87430b32120) implements raw packed-bit, Basic TEDS, checksum, page-image and capacity primitives. Complete template codecs, normative conformance, the optional adapter and physical interoperability remain planned. OneWireEEPROM does not implement TEDS encoding.

## Separate reusable libraries

The separate public [**TEDS**](https://github.com/janhavelka/TEDS) repository now exists with a portable core.
OneWireEEPROM provides chip access; TEDS interprets the data.
This separation permits independent releases and use outside transducer firmware.

| Layer | Responsibility |
| --- | --- |
| Consumer firmware | Port ownership, scheduling, device-to-channel association, permissions, calibration admission and application behavior |
| TEDS core | Explicit standard/edition selection, decoding, encoding, template interpretation and semantic validation |
| TEDS storage mapping | Conversion between a logical TEDS image and the physical placement/checksums required by a supported storage arrangement |
| Optional storage adapter | Connect the TEDS storage contract to OneWireEEPROM operations and geometry |
| OneWireEEPROM | ROM identity, exact chip profiles, commands, memory regions, scratchpads, programming and verification |
| Hardware binding | Bus timing, reset/presence, electrical mode switching, serialization and programming power |

The optional adapter may depend on both libraries. Neither portable core should
require the other. A caller-owned buffer or file adapter must be sufficient for
offline TEDS work. SensorCore, FieldCore and MachineCore consume these contracts
without introducing a dependency on another complete firmware application.

The repository/package is `TEDS`, C++ namespace `teds`, public
entry header `TEDS/TEDS.h` and native CMake target `TEDS::teds`. The optional adapter remains planned. Keep the optional OneWireEEPROM
adapter in an independently selectable target within TEDS. A third repository is
not needed merely to connect the two libraries.

The TEDS layer must not treat a 32-byte memory page as a universal write unit.
Physical geometry and transfer rules come from the selected chip profile. The
driver must not interpret calibration coefficients or decide whether they are
safe to apply to a measurement channel.

## A versioned standards catalogue

TEDS is a family of descriptions, not one universal EEPROM structure. IEEE's
[registration FAQ](https://standards.ieee.org/faqs/regauth/) explains that the
family members define their own storage formats. Use an explicit dialect and
edition in APIs, fixtures and support reports. Avoid format detection based only
on EEPROM size or ROM family code.

The initial complete-format target is IEEE 1451.4-2004 and the corresponding
ISO/IEC/IEEE 21451-4:2010 scope, subject to normative review. Common-function
formats such as IEEE 1451.0-2007 and IEEE 1451.0-2024 require separate versioned
modules. Their fields and validity rules must not be inferred from the compact
1451.4 format. See [standards and conformance](standards-and-conformance.md).

## Complete mixed-mode TEDS target

The intended scope extends beyond load cells. The
[IEEE TEDS tutorial](https://standards.ieee.org/wp-content/uploads/import/documents/tutorials/teds.pdf)
describes Basic TEDS, sensor templates, calibration templates and user data.
Implementation should cover the published template collection and all its
defined alternatives, rather than only common defaults.

| Area | Planned coverage |
| --- | --- |
| Identity and representation | Basic TEDS, packed data primitives, selectors, range checks and version-specific encoding |
| Sensor templates | Published templates 25–39 and 43, including acoustic, acceleration/force, voltage, current, resistance, bridge, displacement, strain and temperature applications |
| Calibration | Templates 40–42: tables, polynomial curves and frequency response |
| Extensibility | User data, manufacturer templates, template identity/versioning and controlled TDL support |
| Compatibility | Explicitly selected legacy draft formats with independent evidence |
| Image handling | Decode, validate, encode, capacity planning, raw backup and preservation of unknown content |

Template Description Language (TDL) support should have a bounded embedded
representation. A host-side parser/compiler may prepare reviewed descriptors for
firmware. A full embedded text interpreter is not required merely to support
compiled standard templates. The design must document which TDL constructs and
versions it implements and reject unsupported ones explicitly.

[NI's template overview](https://www.ni.com/en/support/documentation/supplemental/06/ieee-1451-4-sensor-templates-overview.html)
notes that legacy draft Basic TEDS differs from the published format and that
EEPROM representations include checksums absent from the illustrated virtual
representation. File containers and physical memory images therefore need
separate, documented import/export handling.

Unknown templates must remain recoverable as original data. Their lengths must
not be guessed to find a later record. Encoding or editing a partially understood
image must require enough information to preserve every affected field.

## Supported setups as separate qualification targets

- **Class 2:** separate digital memory connection; first physical target.
- **Class 1:** shared analog/digital connection, through a qualified electrical
  frontend and firmware-controlled mode switching.
- **Multiple devices:** independent ports, multidrop discovery and standard-defined
  multi-node storage arrangements, with explicit device/channel association.
- **Offline and virtual TEDS:** raw images, documented file formats and caller-owned
  buffers, usable without a GPIO driver or physical EEPROM.

ADI's [mixed-mode interface description](https://www.analog.com/en/resources/technical-articles/ieee-14514-class-1-mmi-smart-transducer-digital-driver-circuit.html)
distinguishes ordinary positive-voltage Class 2 access from the more complex
Class 1 interface. Class 1 support requires hardware qualification; it is not a
parser option. The memory family code also does not by itself establish TEDS
compatibility.

## Expansion beyond 1451.4

Plan separate codecs for the reviewed editions of IEEE 1451.0 and legacy or
interface-specific TEDS requirements from other IEEE 1451 members. Maintain an
inventory of published formats and applicable extensions. Add entries only with
an identified source, format/version rules and independent fixtures.

A common application view may expose identity, units, range and calibration.
Keep the original dialect and source image alongside it. Cross-format conversion
must report unsupported or lossy fields. Full NCAP/TIM services, MQTT, RFID and
wireless communication stacks belong to separately scoped integrations.

## Implementation sequence

Capacity planning is a required codec operation, independent of writing. Report
logical bits, rounded logical bytes, mapped storage bytes/pages and remaining
capacity before a caller commits an update. Use overflow-checked arithmetic and
caller-supplied limits; a valid template can be larger than either 128 or 512 bytes.
See the [worked memory budgets](teds-memory-budget.md). A small-memory product
profile limits what it stores without limiting the portable library's file and
buffer support.

The [standards catalogue](teds-standards-catalog.md) separates published editions,
legacy formats, interface extensions and unfinished projects. Codec completeness
must be claimed per edition and feature; the repository name does not assert
support for every standard.

1. Establish exact chip access for DS2431 and original DS24B33, including verified
   writes and failure handling.
2. Obtain normative sources and create the edition/requirement/test inventory.
3. Implement independent 1451.4 image handling and all published template families.
4. Add physical storage mappings, offline tooling and the optional driver adapter.
5. Qualify Class 2, additional memory arrangements and then Class 1 hardware.
6. Extend the standards catalogue with separate common-function and other codecs.

Library support and hardware selection remain separate. Supporting a shorter-life
memory for interoperability does not select it for a consumer product. Initial
product qualification prioritizes original DS2431 and original DS24B33.
