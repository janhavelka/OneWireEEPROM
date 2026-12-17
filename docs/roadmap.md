# Implementation roadmap

Each milestone produces usable code and evidence. The list expresses order, not a
claim of completion or a delivery date. The device and standard matrices remain the
authority for coverage.

| Milestone | Work | Completion condition |
| --- | --- | --- |
| Foundation | Public structure, decisions, source-backed scope, CRC/ROM helpers, native build and checks. | Current work; record actual local/CI evidence separately. |
| First transport and discovery | Bounded transport callbacks, fake bus, reset/presence, ROM selection/search, speed and power capability model. | Search/error traces, deadline and ownership tests; exact API review. |
| DS2431 | Read ordinary memory, read controls, scratchpad verification, row-preserving writes/readback, explicit protection interface. | Independent command vectors, every relevant boundary/failure case, then physical fixture. |
| Original DS24B33 | Independent profile, 32-byte scratchpad flow, correct timing/current, page crossings. | Demonstrate shared abstractions fit both first profiles without guessing from family code. |
| Broader conventional EEPROM | DS2430A, DS2433, DS28E07, DS28EC20; separate A/revision profiles where evidence permits. | Per-profile source/trace/build/physical entries, including OTP and power differences. |
| Firmware transport examples | Native ESP-IDF and PlatformIO/Arduino examples with borrowed transports and selected exact dependencies. | Exact pinned SDK/dependency builds and measured bus/strong-pull-up behavior. |
| First complete TEDS path (TEDS repository) | Independent TEDS core plus optional storage adapter, full standard record validation, bridge example and offline tools. | Normative-source access; independent encoded images; round trip with named external reader. |
| Full mixed-mode TEDS coverage (TEDS repository) | All published templates, calibration supplements, manufacturer extensions, Class 1 and Class 2 arrangements and virtual/file formats. | Per-template/setup conformance matrix, electrical and independent-reader evidence. |
| Additional memory families | DS28E05/E04, authenticated memories, TI FRAM, documented alternative manufacturers and legacy EPROM. | Separate capabilities, source access and explicit test/qualification limits. |
| Additional TEDS dialects (TEDS repository) | IEEE 1451.0 editions and separately reviewed interface-specific TEDS modules. | Independent parsers, source-image preservation and explicit conversion limits. |
| Consumer adoption | Selected SensorCore, FieldCore and MachineCore products. | Exact library pins, owner/binding integration, replacement/cancellation tests and timing coexistence. |

Rows marked TEDS repository are delivered there under OWE-D018. This repository
supplies the chip contract they consume. These streams can progress independently
after their contracts are concrete. Full
TEDS work must not wait for every memory chip; extra chip drivers must not require
every TEDS dialect. A host TEDS tool can use files before any hardware backend exists.

The detailed [TEDS scope](teds-scope.md) is deliberately broader than load-cell
records. The library scope does not require every product to compile every profile
or template. Keep optional source selection static and explicit.
