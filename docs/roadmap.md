# Implementation roadmap

Use the [numbered sequence](prompts/README.md) for execution order and
[progress](prompts/PROGRESS.md) for current status. The milestones below
group related work. See [device coverage](device-support.md) and the
[consumer checkpoints](consumer-integration.md#release-candidate-checklist).

| Milestone | Work | Completion condition |
| --- | --- | --- |
| Foundation | Public structure, decisions, source-backed scope, CRC/ROM helpers, native build and checks. | [Foundation verification](foundation-verification.md) and [plan review](audit-2026-12-16.md) recorded. |
| First transport and discovery | Bounded transport callbacks, fake bus, reset/presence, ROM selection/search, speed and power capability model. | Search/error traces, deadline and ownership tests; exact API review. |
| DS2431 | Read ordinary memory, read controls, scratchpad verification, row-preserving writes/readback, explicit protection interface. | Independent command vectors, every relevant boundary/failure case, then physical fixture. |
| Original DS24B33 | Independent profile, 32-byte scratchpad flow, correct timing/current, page crossings. | Demonstrate shared abstractions fit both first profiles without guessing from family code. |
| Broader conventional EEPROM | DS2430A, DS2433, DS28E07, DS28EC20; separate A/revision profiles where evidence permits. | Per-profile source/trace/build/physical entries, including OTP and power differences. |
| Firmware transport examples | Native ESP-IDF and PlatformIO/Arduino examples with borrowed transports and selected exact dependencies. | Exact pinned SDK/dependency builds and measured bus/strong-pull-up behavior. |
| Additional memory families | DS28E05/E04, authenticated memories, TI FRAM, documented alternative manufacturers and legacy EPROM. | Separate capabilities, source access and explicit test/qualification limits. |
| Consumer adoption | Selected SensorCore, FieldCore and MachineCore products. | Exact library pins, owner/binding integration, replacement/cancellation tests and timing coexistence. |

Under OWE-D018 the independent [TEDS plan](teds-scope.md) owns template
scope, offline codecs and the optional adapter. Offline work and chip access
can proceed independently. Keep optional source selection static and explicit.
