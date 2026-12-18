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

Under [OWE-D029](decisions.md#p1-engineering-decisions), report a sourced
erased byte per exact profile and region, or unknown. DS2431 factory data
is undefined ([Rev 16 p. 7](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=7)).
Do not infer an erased value from a sample or a family code. Report the
address, actual transfer count, valid prefix, participation, integrity
coverage, binding generations, primary error and cleanup for each read.
Keep the driver's [corroboration checks](prompts/EVIDENCE.md#read-integrity-and-preservation)
for preservation, skips and verification.

The optional [TEDS adapter](https://github.com/janhavelka/TEDS/blob/b4ef8dcf364088f1d353530f66a6d3352cd159ad/docs/prompts/39_storage-contract.md)
translates errors and compares repeated complete ordinary-memory captures
byte for byte under one stable binding. It alone determines logical blank
state. Unknown erased value, idle-high data without a verified target,
partial or conflicting captures, replacement or failed cleanup preclude
positive evidence. Even confirmed blank media require separate product
authorization and enrollment before initialization.

Under OWE-D030 stages 55–59 cover the driver fixture only. Keep the driver,
TEDS and each firmware consumer in separate records with their own owner,
revision, setup, grant, workload, captures and verdict. TEDS owns its
adapter firmware, reader comparisons and campaigns 62–66. SensorCore
owns its board, acquisition coexistence and provisioning tests. Each
additional product qualifies its own installation. Evidence or authority
for one setup cannot qualify or authorize another.

## Durable handoff by physical unit

The [stage 35 example](prompts/35_consumer-handoff.md) will model an
external owner. The [TEDS plan](https://github.com/janhavelka/TEDS/blob/b4ef8dcf364088f1d353530f66a6d3352cd159ad/docs/consumer-integration.md#identity-and-write-safety)
supplies ordered page images. The driver reports checked physical addresses,
region bounds, page size, alignment, programming granularity, complete
footprints including neighbors, OTP and protection or lock status (including
unknown), time and power costs before issue. The driver alone splits,
merges and programs units. Exclude controls and OTP from ordinary requests.

For an aligned 32-byte TEDS page at physical byte B, use the driver's
[unit queries and single-unit calls](prompts/27_memory-convenience.md).

| Exact profile | Full footprint for the supplied page |
| --- | --- |
| [DS2431 Rev 16 pp. 7–12](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=7) | Four 8-byte rows starting at B, B+8, B+16 and B+24 |
| [Original DS24B33 Rev 6 pp. 8–10](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=8) | One full 32-byte page at B under OWE-D026, even for a one-byte edit |

1. Hold one exclusive lease. Revalidate the entire original image and
   [preflight every step](prompts/EVIDENCE.md#mutation-evidence-by-physical-unit)
   before mutation. Include temporary and repeated units, wear reserves,
   persistence latency, power, cleanup and one absolute deadline. Require
   durable owner acknowledgement of the pending operation ID, port, ROM,
   binding epoch, both generations, exact chip and storage profiles,
   edition, physical ranges, immutable original and approved bytes and
   ordered plan. Block normal admission while pending.
2. Before **each** potential copy recheck target, protection, authority
   and remaining budgets. Persist the operation, phase, attempt number,
   whole unit range and possible wear debit. Wait for durable acknowledgement
   before calling `writeOnce`. Recheck binding and limits after the wait.
   No logging callback, yield or extra probe inside staging, authorization,
   powered hold or cleanup. Keep the lease through verification.
3. Before advancing, persist the actual outcome, verified progress,
   primary error and cleanup. Separate corroborated equal skips and proven
   unsent triggers (zero copies) from confirmed or possible copies. Charge
   every possible copy without a durable contrary result. Stop on failure,
   cancellation, stale binding or missing acknowledgement. Finish any
   mandatory hold and safe release. Never replay automatically.
4. Require the complete physical readback in one stable generation against
   the immutable approved bytes, external integrity and format validation,
   resolved chip effects and durable owner closure before retiring the backup.
   After restart, a missing outcome stays possible. Unreadable records block
   all potentially affected ports. Reconcile only under fresh authority on
   the revalidated target against exact original or approved bytes. Matching
   bytes cannot supply lost completion evidence. Any [chip recovery](device-profile-contract.md#interrupted-copy-recovery)
   or restoration needs a separately authorized plan and new attempt records
   under the pending operation, preserving prior uncertainty.

In the [stage 35 fault cases](prompts/35_consumer-handoff.md#verification-and-exit-criteria)
fail saves before issue and after dispatch, exhaust a unit budget and
replace a target during persistence. Assert zero further dispatches.
Restart after uncertain dispatch or failed closure and verify the pending
record, wear charge and refusal to replay on both geometries.

TEDS-D038 as refined by D058 owns the order. Skip unchanged images. For
one changed page verify just that page before final image verification.
For multiple changed pages TEDS supplies temporary page 0 with original
payload and invalid checksum, then the other changed pages, then approved
page 0. Verify each complete page before advancing, including the temporary
bytes and checksum failure in TEDS. Decide whether to copy final page 0
from the temporary state even when the original matched the approved
page. Interruption can leave
a checksum-valid image. No atomicity guarantee follows.

Under [TEDS-D037 and D054–D058](https://github.com/janhavelka/TEDS/blob/b4ef8dcf364088f1d353530f66a6d3352cd159ad/docs/decisions.md),
offline editing and validation stay in TEDS. For the separate
[DS2430A application register](prompts/40_ds2430a.md) the adapter only
reads data and lock state. Only the owner may invoke a supported explicit
irreversible driver operation under separate authority after verifying the
image. No adapter or handoff test locks a part.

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

Import a reviewed release tag resolved to an exact revision with provenance and license notices into
a selected device integration. Compile the shared TEDS sources once. Preserve the
same portable sources for native tests and ESP-IDF composition. Add a dedicated
1-Wire transport contract when a concrete selected binding needs it. Products
without TEDS should omit those dependencies.

Before provisioning, the SensorCore and TEDS owners must reconcile the
proposed first-party extension commit state with the
[TEDS extension plan](https://github.com/janhavelka/TEDS/blob/b4ef8dcf364088f1d353530f66a6d3352cd159ad/docs/prompts/69_extension-recovery.md).
The off-device pending record is compatible. The proposed first and last
block transitions affect the same intended image if provisioned through
that adapter. The layout is not frozen, and TEDS reserves no on-media
marker. Do not assume the field fits or can follow the page order.
The driver neither reserves bytes nor interprets commit state.

### FieldCore

FieldCore's source build manifest (`config/build_profiles.json`) owns
dependency pins and selected composition. Add an exact reviewed release or
commit there when a product needs this functionality, then regenerate and verify
the PlatformIO configuration. Do not edit the generated configuration directly or
make an unrelated product depend on TEDS. Its resource owner calls the selected
library through a bounded firmware adapter.

### MachineCore

MachineCore consumes the same contracts for mainboard-local transducer ports.
A remote sensor module owns its own memory.
MachineCore consumes the module's validated descriptors, results and health. It
does not import the whole sensor firmware or directly operate remote memory as a
local chip.

## Release candidate checklist

Fill this in after [39](prompts/39_baseline-review.md) in the baseline
report. Refresh each row in [62](prompts/62_final-independent-audit.md) against the
final candidate. For every operation record required and delivered scope,
evidence links, gaps, responsible owner and next check. All rows are
planned. An external adoption gap limits the corresponding claim only.

| Consumer | Required driver capability and adoption evidence |
| --- | --- |
| TEDS host | Reviewed commit, fake transport and bounded reads for both originals with ROM selection, exact counts, replacement and cancellation. Separately test powered writes and durable attempts, multidrop per-ROM reads and optional DS2430A status, register and memory reads. Use one provider for the binding and adapter. |
| TEDS bench | Actual driver tag resolved to the host-tested commit. TEDS tests read-only bridge and switched-mode setups, safe release, node loss and replacement per topology. Scratch maintenance needs separate programming evidence and permission. TEDS owns independent readers and campaign review. |
| SensorCore | Reviewed tag with both original profiles, discovery, ROM CRC, bounded scheduling, read-only binding and fake tests. Verify selected and omitted native and ESP-IDF products. Join a tagged TEDS adapter on the same driver revision. Separately gate provisioning on verified scratchpad writes, protection, power, interruption tests and layout agreement. Qualify the actual port and workload. |
| FieldCore | Exact release or commit in the source manifest. Verify generated PlatformIO builds with and without the selected binding, bounded reads and any separately enabled writes on the product setup. |
| MachineCore | Pin the reviewed local profile and backend. Verify reads, generation checks and any authorized maintenance outside control deadlines on that setup. Remote-only clients consume fresh owner results without a local driver. |

- Record repository, full commit, version, license, selected sources,
  configuration, pinned tools and [package identity](prompts/VERIFICATION.md#candidate-archive-identity)
  including both SHA-256 fingerprints and isolated client results.
- Require terminal success for the [applicable CI jobs](prompts/VERIFICATION.md#ci-ownership)
  on the exact candidate. Check 38 and final 61, including native, analysis,
  sanitizers, docs, package, runner and selected target jobs. Match backend
  reviews 36/37 and extension review 54 where applicable. Missing checks
  allow a local verdict only.
- Record [hardware scope](prompts/ASSURANCE.md#capability-ledger) per
  chip, operation, speed, backend, firmware and electrical setup. Require
  56 for baseline reads, 57 for programming or 58 for extensions and 59
  review for physical claims. Keep unmeasured rows open. A software tag
  cannot substitute for consumer qualification.
- Only the owner can authorize tagging or publication. Carry evidence to a
  tag only if its resolved commit, archive identities and tested configuration
  match. Recheck all release commits and tag CI under [AGENTS.md](../AGENTS.md#ci-and-local-verification).
  On drift reopen affected reviews, rebuild, retest and requalify changed
  setups before claiming coverage. Record the actual tag and resolved SHA
  downstream. Never fetch a moving dependency during a build.
