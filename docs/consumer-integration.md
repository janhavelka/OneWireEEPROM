# Consumer integration

## Status and dependency direction

The portable C++17 driver and [native client](../tests/core_client.cpp)
support adapter simulation for original DS2431 and DS24B33. Use the
[reviewed source and test inputs](reports/prompt_26.md) together.
The [source package example](../examples/README.md#external-owner) adds
a simulated owner under [stage 35](reports/prompt_35.md). A product binding needs
its own adoption review, backend and qualification evidence.

The [architecture](architecture.md#responsibilities) supports direct chip
access and an optional adapter built in [TEDS](https://github.com/janhavelka/TEDS).
TEDS has a raw format foundation and its own read interface. Full codecs,
adapter and product bindings remain planned. Keep each dialect's validation
in TEDS. Use the [comparison revisions](prompts/SOURCE_MAP.md#consumer-comparison)
when checking the contracts.

## Responsibility boundaries

| Component | Responsibility |
| --- | --- |
| OneWireEEPROM | Exact chip profiles, ROM and command handling, chip address spaces, scratchpad checks, protection semantics and verified memory operations. |
| TEDS | Standard field/template interpretation, encoding, validation, logical-to-physical TEDS mapping and preservation of unknown content. |
| Storage adapter | Translate bounded region reads/writes, capabilities and results between the two libraries. |
| Firmware port service | Sensor association, authorization, deadlines, lifecycle, calibration admission, commands/results and published state. |
| Physical bus owner | Exclusive wire access, target uniqueness or isolation, backend timing, power control, electrical configuration and safe completion of admitted transactions. |

Leave `OwnerState::exclusiveRom` empty unless the owner can assure a
unique or isolated physical device for that exact ROM on the live route.
Keep this assertion current through cleanup. Withdraw it on uncertainty
and advance the connection generation on replacement or absence.
[Inventory and probes](architecture.md#target-participation-and-selection)
remain available without it. A missed transient disconnect can escape
even a fresh search on both sides of a transfer.

TEDS storage mapping includes format-specific placement and integrity rules.
OneWireEEPROM handles chip addressing and bus integrity. These checks serve
different purposes. A successful memory read does not prove that the contents are
valid TEDS or that their calibration is suitable for the measurement chain.

## Bounded operations

Check [the compiled selection](../README.md#planning-memory-access)
before binding a port. Use the records from `compiledPart` for the
capability list and `resolveProfile` for an owner declaration and ROM.
Both refer to the same static profile data. Pass the client expectation
by value in both `BusConfig::selection` and `Config::selection`. Default
construction selects all four standard declarations. A library mismatch
fails before a claim, owner query or I/O. Keep the operation grant and
electrical review separate from this check.

The adapter binds a single region to a port, ROM, exact profile, binding
epoch and connection and configuration generations. A logical offset is
relative to that region. Validate its physical origin and capacity against
the chip first. Check offset and remaining length before adding the origin.
Keep format pages, callback lengths and silicon boundaries independent.

Use [planMemory](device-profile-contract.md#passive-planning) for both
planning and execution. This is the single bounds query for the stage 16
client and stages 26, 27 and 30. A successful estimate alone gives
no device capability or permission.
Return the next physical unit and covered bytes, region kind, page size,
unit size, alignment, complete risk extent, maximum attempts, power and
time bounds. Include
caller workspace bytes, alignment and evidence slots for the full request.
Count retained preimages once when immutable caller storage suffices.
Report a current, source-bound control observation, unknown, or that the
exact profile has no protection controls. Read controls explicitly when
required. Refuse an edit if even one affected neighbor is outside the
authorized region. Never clip a physical footprint.

The owner checks three limits before admitting work.

1. The entire synchronous call including checks, hold and cleanup must fit
   the execution context. When running TEDS `readSnapshot` directly, budget
   its whole loop and callbacks. Smaller chunks provide no scheduling point.
   Choose a legal shorter operation or a separately budgeted window before
   starting. Never divide a mandatory interval. Expect long calls. At the
   65 µs minimum standard slot one targeted search takes about 14 ms. By
   slot count a bracketed read takes tens of milliseconds and a verified
   DS2431 row write about a quarter of a second. These are estimates. Use
   a dedicated worker or a declared maintenance window and take exact
   bounds from the passive query.
2. Check wire occupancy, CPU exclusion, power and each upstream transfer
   against resource windows. A reserved line and master can release the
   upstream bus between transfers. Reject circular waits, including storage
   that needs an already reserved resource.
3. Fit all calls, scheduling gaps, owner checks, persistence and safe exit
   in one absolute deadline. Recheck remaining time before dispatch.

[The mixed-port test owner](../tests/test_cross_profile.cpp) uses
`Reservation::admits` to fit a whole edit before the next acquisition.
After a configuration change, retire the old binding, revalidate the
envelope and calculate new limits. A retained reservation on one master
can coexist with work on another only if their shared resources are free.

### Standard-speed call bounds

These worst cases are for the [slot client](../tests/core_client.cpp)
with a 1 µs tick, 1,200 µs per callback and 4 µs upstream per callback.
It acquires a shared master, selects the route and unlocks once. No
triplet, block transfers, connector detector or switched assist are needed.
The times include cleanup. They are conservative simulator budgets.
Recompute with `estimateCheck` and `planMemory` for the actual descriptor.

| One successful call or its failure path | DS2431 A2+ (8-byte unit) | Original DS24B33 (32-byte unit) |
| --- | ---: | ---: |
| Target check | 244,800 µs | 244,800 µs |
| Raw unit | 679,200 µs | 909,600 µs |
| Corroborated unit | 1,354,800 µs | 1,815,600 µs |
| Conditional unit edit including one possible copy | 4,882,021 µs | 4,894,021 µs |
| Raw full ordinary image (128 or 512 bytes) | 1,831,200 µs | 5,517,600 µs |
| Corroborated full ordinary image | 21,622,800 µs | 28,995,600 µs |

Count 201 commands per targeted search and `499 + 8n` for one bracketed
n-byte read. Add three setup and exit callbacks once. A corroborated
image takes two frames per unit. A conditional edit uses six frames
including controls on DS2431, four on DS24B33, then accounts for staging,
inspection, authorization and completion. The totals are 4,053 and 4,063
ordinary commands respectively. Add 14,821 µs per possible trigger for
four callbacks, a 10 µs arm and a 10,011 µs autonomous release bound on
the synthetic continuous supply. Reserve 37 or 101 scratch bytes and one
aligned `UnitResult` in addition to the payload and full expected unit.
For a DS2431 marked A1, the 12,500 µs hold requires a longer supply
window. The client's 12,511 µs release bound gives **4,884,521 µs** for
the conditional edit. The read and target bounds stay the same for all
three DS2431 declarations. Unmarked originals remain read-only.
Whole-job limits include any additional owner calls,
persistence, gaps and final checks.

## Reading a coherent image

For the [TEDS source callback](prompts/SOURCE_MAP.md#consumer-comparison)
choose a maximum transfer that fits the worst permitted start offset.
Use bounded raw `read` with target evidence under the owner's lease. The
adapter's two complete captures supply the second acquisition. A
corroborated callback would double every transfer. A two-byte callback can
span two physical units even with a small maximum. Use `Driver::read`
for such callbacks. `Driver::readOnce` refuses a crossing before traffic.
Keep the actual count, valid prefix, primary cause and cleanup distinct.
Any error wins over an exact count. Stop on short, excess or invalid
results. Keep scratch storage disjoint from the previously published image.

Check the source before reading and after each successful callback,
including the last. Exclude content changes or check an owner revision
throughout. For multiple ROMs retain per-source evidence and recheck all
bindings after the final read. On a Class 1 port the owner switches modes,
waits for settling, reads, quiesces the bus, restores measurement and waits
for settling within the same budget. Quarantine an unsafe release.
Only publish after cleanup, final owner checks and applicable validation.
On failure preserve the old bytes and mark stale results unusable.

For a raw adapter callback, pass the exact subrange to `Driver::read`
with `MemoryOp::Read`. This single stream receives only the requested
payload. Report `result.transfer.rxBytes` in the
[TEDS callback result](https://github.com/janhavelka/TEDS/blob/b4ef8dcf364088f1d353530f66a6d3352cd159ad/include/TEDS/ReadSource.h)
even on failure. Preserve the error, cleanup and `validPrefix` separately.
In [rawFailure](../tests/core_client.cpp) a two-byte request receives
one byte before a slot fault or both bytes before the closing target
check fails. Neither result credits any bytes. Require successful status,
an exact count, a full valid prefix, one acquisition, `ReadOrigin::Targeted`
and `driver.isCurrent` plus live owner checks before using the data.

On `Corroborate`, physical RX includes neighbors and repeated units.
Only `validPrefix` describes how many requested bytes passed the checks.
A failed second acquisition never credits its unit. Integrity describes only an
already credited prefix, even when a later unit or cleanup fails.
For example, losing the fourth frame of a two-unit read leaves only the
first slice corroborated if the source stays current. Participation on
the failed frame is unknown. A lost source withdraws all credit. Keep
the previous published image untouched on every failure. An empty driver
range at capacity succeeds without observations. The TEDS snapshot loop
requires nonempty input.

### Callback mapping

[Reader.h](../examples/owner/Reader.h) mirrors the pinned synchronous
callbacks with local types. Borrow the destination only for the call.
`readSnapshot` checks the range first, then the owner before and after
each chunk. `capture` retains both full passes in separate scratch, checks
all sources again after release and restoration and publishes only on
success. Use the observation hook for each `MemoryRead`, including a
failed frame. `CaptureReport` holds the last observation per source,
physical byte totals, release and restoration separately.

`Port::reserve` returns the primary admission status and an optional
`rollback`. The acquire hook must return the held key even on selection
failure and leave rollback to the port. If selection fails, the lease
mismatches or the source changes after acquisition, the port attempts
release once. A failed rollback quarantines the port.
Capture and reconciliation expose that attempt in `release`, even on
success. Recovery reports the attempt in its optional
`cleanup` and keeps the key available on failure. An absent result means
the port attempted no release. Keep the primary cause even if release
fails. The simulated unlock also checks the live source. Check actual
ownership before recovery because that check can fail after unlocking.

After maintenance allocates a journal, every failed start records its
cause in `record().failure` and any rollback in `record().release`.
There is no new job to take. Invalid or exhausted sequence numbers, a
busy slot or port, missing session or poll and service bounds, and a
failed initial port check return before allocation. In those cases
`record()` still belongs to the previous request or is empty. Use the
returned status for the refusal.

In the shared console, `Job::start` returns `JobAdmission` with the
primary status, optional release status and whether this reservation
is held or disputed. The admission hook returns any acquired key even
on error. Only the job calls the release hook on rollback, exactly once.
The failed admission reply and passive `last` retain the first error.
`release` reports the hook result including final source checks.
`cleanup` reports `Ok` for confirmed unlock or `Uncertain` for retained
or disputed ownership. Both are null when no rollback was attempted.
Keep a disputed reservation quarantined for explicit recovery. Never
repeat unlock based on a failed source check. In other replies a null
`release` means no job-owner release was attempted. Direct driver calls
report their own cleanup in `cleanup`. Passive queries do no bus work.

| Local result | Proposed TEDS ReadStatus |
| --- | --- |
| Ok, InvalidArgument, OutOfRange, BufferTooSmall, NoDevice, UnsupportedProfile, Timeout, Cancelled | Same name |
| StaleBinding, content revision or configuration change | SourceChanged |
| ConflictingReads or CRC failure | IntegrityError |
| Successful callback with fewer bytes than requested | ShortRead |
| Excess count, transport, protocol, cleanup or other failure | TransportError |

Preserve the first failure even with an exact or misleading count.
Keep the original error detail and cleanup in owner diagnostics.
Neither `readChip` nor the callback supplies an edit grant.

## Blank state and bench ownership

Under [OWE-D029](decisions.md#p1-engineering-decisions), report a sourced
erased byte per exact profile and region, or unknown. The DS2431 leaves
factory data undefined ([Rev 16 p. 7](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=7)).
The original DS24B33 memory map and read protocol
([Rev 6 pp. 8, 12–13](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=8))
supply no erased-byte guarantee. Keep both unknown without further evidence.
Do not infer an erased value from a sample or a family code. Report the
address, actual transfer count, valid prefix, participation, integrity
coverage, binding generations, primary error and cleanup for each read.
Keep the driver's [corroboration checks](prompts/EVIDENCE.md#read-integrity-and-preservation)
for preservation, skips and verification.

The optional [TEDS adapter](https://github.com/janhavelka/TEDS/blob/b4ef8dcf364088f1d353530f66a6d3352cd159ad/docs/prompts/39_storage-contract.md)
translates errors and compares repeated captures of the entire ordinary
memory byte for byte under one stable binding. It alone determines logical
blank state, requiring verified presence and the documented erased value
at every byte. Unknown erased value, idle-high data without a verified target,
partial or conflicting captures, replacement or failed cleanup preclude
positive evidence. Even confirmed blank media require separate product
authorization and enrollment before initialization. Unknown erased data
blocks blank claims, including restoration to blank. Existing validated
images remain eligible for separately authorized edits.

Under OWE-D030 and [D054](decisions.md#hardware-qualification), the
driver fixture has its own offline rehearsal at 66 and attended campaign
at 67 with evidence records 56–59. Keep the driver,
TEDS and each firmware consumer in separate records with their own owner,
revision, setup, grant, workload, captures and verdict. TEDS owns its
adapter firmware, reader comparisons and campaigns 62–66. SensorCore
owns its board, acquisition coexistence and provisioning tests. Each
additional product qualifies its own installation. Evidence or authority
for one setup cannot qualify or authorize another.

## Durable handoff by physical unit

The [stage 35 example](../examples/owner/Maintenance.h) models an
external owner. The [TEDS plan](https://github.com/janhavelka/TEDS/blob/b4ef8dcf364088f1d353530f66a6d3352cd159ad/docs/consumer-integration.md#identity-and-write-safety)
supplies ordered page images. Use [bounded operations](#bounded-operations)
for each step. Only the driver splits, merges and programs physical units.
Keep controls and OTP outside ordinary requests. Reference the immutable
original, approved and temporary bytes from the plan without copying
whole images into each step.

For simulation, use `nextUnit` and submit exactly one unit's slice to
[`Driver::writeOnce`](../README.md#ordinary-memory-helpers). Set
`MemoryStorage::expected` and `expectedBytes` to the immutable full
preimage and its length. Pass a pointer to the DS2431 `ControlCheck`
after storage, or omit it on original DS24B33. A crossing is refused
before traffic. A stale neighbor or an unexpected match to the intended
image fails before staging or reporting an equal skip. An aligned
32-byte TEDS page at chip byte B has the following footprint.

| Exact profile | Full footprint for the supplied page |
| --- | --- |
| [DS2431 Rev 16 pp. 7–12](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=7) | Four 8-byte rows starting at B, B+8, B+16 and B+24 |
| [Original DS24B33 Rev 6 pp. 8–10](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=8) | One full 32-byte page at B under OWE-D026, even for a one-byte edit |

1. Refuse new work if an operation is pending or an expected owner
   record is missing or unreadable. Hold one exclusive lease. Compare a
   fresh complete preimage with the immutable original and
   [preflight every step](prompts/EVIDENCE.md#mutation-evidence-by-physical-unit)
   before mutation. Include temporary and repeated units, wear reserves,
   persistence latency, power, cleanup and one absolute deadline. Require
   durable owner acknowledgement of the pending operation ID, port, ROM,
   binding epoch, both generations, exact chip and storage profiles,
   edition, physical ranges, immutable original and approved bytes and
   ordered plan. Block normal admission and new transactions while pending.
2. Before **each** potential copy recheck target, protection, authority
   and remaining budgets. Persist the operation, phase, attempt number,
   whole unit range and possible wear debit. Wait for durable acknowledgement
   before calling `writeOnce` for exactly that unit. After the wait and
   before dispatch recheck the complete binding, generations, authority,
   cancellation, protection, power, time and reserved budget. Confirm
   the full unit still matches the preimage expected at this step.
   Pass those expected bytes to conditional `writeOnce`. It must compare
   its final [D034 evidence](prompts/EVIDENCE.md#read-integrity-and-preservation)
   before skipping or staging, even if the ROM and generations still match.
   For a repeated unit use its last verified image.
   No logging callback, yield or extra probe inside staging, authorization,
   powered hold or cleanup. Keep the lease through verification.
3. Before advancing, persist the actual outcome, verified progress,
   primary error and cleanup. Separate corroborated equal skips and proven
   unsent triggers (zero copies) from confirmed or possible copies. Charge
   every possible copy without a durable contrary result. Stop on failure,
   cancellation, stale binding or missing acknowledgement. Finish any
   mandatory hold and safe release. Never replay automatically.
4. Read the entire physical image in the same stable generation. Compare
   every byte with the immutable approved copy. Require external integrity
   and format validation, resolved chip effects and durable owner closure
   before retiring the backup. A failed close leaves the operation pending.

On restart treat an attempt without a durable outcome as possibly issued.
Missing expected or unreadable records block all potentially affected ports.
Check unresolved records across the owner's ports. Moving a device cannot
clear its pending state or transfer a reservation to its replacement.
Preserve the historical binding. Reconciliation requires fresh authority
for the proven original target under a freshly checked binding, a complete
readback in one stable generation and applicable integrity and format checks.
Ambiguity keeps the affected scope blocked. Never reuse an expired token.
Only the driver can resolve chip-specific uncertainty.
Close only after resolving chip effects and recording an
exact original or approved outcome. Matching bytes cannot supply lost
completion evidence. TEDS owns any restored-blank classification.

Any [chip recovery](device-profile-contract.md#interrupted-copy-recovery)
or restoration needs separate authority. Before mutation durably append
the fresh preimage, approved recovery bytes and ordered plan to the pending
record. Give each new driver request its own ID linked to that operation.
Preserve both original images and all previous attempts. Repeat
preflight and per-attempt recording, even for identical data. Ordinary
`writeOnce` cannot perform D036 recovery or reset its attempt limit.
Each D036 call covers one attempt. Persist every outcome. Only the
documented first mismatch permits a separate second reservation under
the same lease and deadline. Loss of either acknowledgement stops the
sequence. A restart cannot resume it.

TEDS-D038 as refined by D058 owns the order. Skip unchanged images. For
one changed page write and verify just that page before final image verification.
For multiple changed pages TEDS supplies temporary page 0 with original
payload and invalid checksum, distinct from both original and approved
pages. Reject an unavailable physical page 0 or unsupported order before
mutation. Before saving pending work, pass the immutable candidate and
original page 0 to the external validator. Require the original payload
and a failing checksum. Repeat that validation on the full verified
readback before advancing. Write and verify each other changed page,
then approved page 0. Compare each final page 0 unit against its temporary state, even
when the original matched the approved page. Interruption can leave a
checksum-valid image. No atomicity guarantee follows.

Under [TEDS-D037 and D054–D058](https://github.com/janhavelka/TEDS/blob/b4ef8dcf364088f1d353530f66a6d3352cd159ad/docs/decisions.md),
offline editing and validation stay in TEDS. For the separate
[DS2430A application register](prompts/40_ds2430a.md) the adapter only
reads data and lock state. Only the owner may invoke a supported explicit
irreversible driver operation under separate authority after verifying the
image. No adapter or handoff test locks a part.

### Running the simulated owner

The [maintenance tests](../tests/owner_maintenance.cpp) supply opaque
images, synthetic parity and an in-memory store. Include `Maintenance.h`
and use `onewireeeprom::example::maintenance::Owner` and its sibling
`Request` alongside the separate console and ESP32 types. Share one
serialized bus owner across both clients. The maintenance owner copies the
request into a stationary slot. The job references those bytes through
cleanup. The polled example accepts a whole ordinary region with an
explicit subrange, and caps the sum of step lengths at 512 bytes, including
repeats. For multiple changed pages, count 32 bytes each for temporary
and final page 0, even when page 0 ends unchanged. Up to 14 other
changed pages fit in ascending order. This covers every DS2431 page
combination. On original DS24B33, changing all 15 nonzero pages takes
17 steps (544 bytes) with or without a page 0 change. Before per-step
approval or bus reservation, `start` returns `Err::InvalidArgument` with
the 512-byte limit in `msg` and required bytes in `detail`.

The last argument to `Services::validate` supplies the corresponding
original bytes. Budget `Schedule::ownerUs` for each approval and
validation. Admission checks every step and validates both images.
Each edit poll checks authority four times before dispatch and once
after saving the outcome. The final poll also checks authority before
and after comparing and validating the full image. Charge temporary
page validation once at admission and once on readback. The last
pre-write check reserves time through outcome, applicable page checks,
final checks, release and durable closure. Reconciliation budgets load,
authorization and validation separately. DS2431 checks
the supplied control history and requires all pages in its scope open.
Poll gaps, each save including its acknowledgment, and all other owner
work per dispatch need independent upper bounds. The lease spans the
gaps. A zero instruction budget never starts a unit.

The firmware owner must implement all hooks, serialize calls, never
recycle a session identifier and retain the evidence after a timeout.
Once a pending save is attempted, use a fresh sequence even if `start`
returns an error. The store may have committed the previous ID. Recheck
pending maintenance before each read poll and before delivering its result.
Treat `Services::allow` as a live check of the exact request, power,
durable backup and per-address reserves, including both page 0 steps.
Advance the owner revision on outside changes and invalidate old results
when closing a mutation. Keep the reservation key available for explicit
safe release if unlock fails. Keep the port quarantined meanwhile.

Use an atomic, versioned store with independent integrity and rollback
checks. Encode values, including status codes and details. Never persist
object representations or pointers. The store owns the pending index
across ports and verifies the preceding record on every append. An
unacknowledged close must remain blocked until the store proves closure.
On restart load the full record, account for `Journal::debit()` and any
separate [recovery attempts](../examples/owner/Recovery.h), and require
new proof that the original physical device is still on the same port.
A ROM match alone is insufficient. `reconcile` never calls the writer.
It leaves unknown effects pending even when bytes match. No persistence
implementation, format adapter or automatic restoration ships in the core.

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

Keep the request ID and a small copied result in the owner. Reference
larger evidence in owner storage with a checked generation. A client
timeout can expire delivery. Keep buffers until the operation finishes,
preserve physical effects through reconciliation and reject late results
for a reused slot. Recheck generations when consuming a result.

Keep memory traffic outside critical acquisition and motion paths. Apply sensor
configuration at a controlled boundary. Permissions, calibration suitability,
recovery and lifetime policy remain firmware concerns. Broad library support allows
external profiles while products select original DS2431 and original DS24B33 for
their own transducers.

## Consumer build patterns

The planned backends cover ESP32 GPIO and timer paths. No bridge backend is
delivered, so a board with an external 1-Wire master stays unsupported until
one exists. A Git reference or copied sources report an `unverified`
identity. Use the packed archive of the pinned commit where a
[verified identity](prompts/CONVENTIONS.md#version-and-source-identity) is required.

### SensorCore

Start with a read-only port owner using the reviewed driver tag resolved
to an exact revision, with provenance and license notices. Two ports may
share one executor. Add the independently tagged TEDS adapter for discovery
using that same driver provider and configuration. Compile each selected
library once with the same portable sources on host and ESP-IDF. Omit
unused dependencies. Keep acquisition windows and calibration admission
under firmware control.

Before provisioning, the SensorCore and TEDS owners must reconcile the
proposed first-party extension commit state with the
[TEDS extension plan](https://github.com/janhavelka/TEDS/blob/b4ef8dcf364088f1d353530f66a6d3352cd159ad/docs/prompts/69_extension-recovery.md).
The off-device record needs the per-unit evidence above. The proposed
first and last block transitions affect the same intended image if
provisioned through that adapter. TEDS expects a committed extension on
update but reserves no on-media marker. The owners must show how the
field fits the selected format and write order and test interruption at
each step before enabling this path. One changed DS24B33 page allows
only one ordinary copy under D026. Temporary page 0 retains its original
payload. Neither sequence guarantees two commit-field transitions.
The driver reserves no bytes and leaves commit state to the owners.

Keep blank-part initialization disabled while the [erased value is
unknown](#blank-state-and-bench-ownership). A valid ROM CRC cannot
verify ordinary Read Memory data. Neither [DS2431 Rev 16 p. 21](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=21)
nor [original DS24B33 Rev 6 pp. 12–13, 22](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=22)
returns a payload CRC for that command.

### FieldCore

FieldCore's source build manifest (`config/build_profiles.json`) owns
dependency pins and selected composition. Add an exact reviewed release or
commit there when a product needs this functionality, then regenerate and verify
the PlatformIO configuration. Do not edit the generated configuration directly or
make an unrelated product depend on TEDS. Its resource owner calls the selected
library through a bounded firmware adapter.

### MachineCore

For local ports admit the same calls outside acquisition and control
deadlines. A remote-only build needs neither library. Consume copied,
validated descriptors, measurements, calibration generations and health
from the remote owner. Reject stale generations and apply changes at a
controlled cycle boundary. Never fall back to a local bus read.

## Release candidate checklist

Fill this in after [39](prompts/39_baseline-review.md) in the baseline
report. Refresh each row in [62](prompts/62_final-independent-audit.md) against the
final candidate. For every operation record required and delivered scope,
evidence links, gaps, responsible owner and next check. All rows are
planned. An external adoption gap limits the corresponding claim only.

| Consumer | Required driver capability and adoption evidence |
| --- | --- |
| TEDS host | Test the real driver on its fake transport at one reviewed commit. Require bounded reads on both originals with ROM selection, exact counts, repeated captures, replacement, cancellation and safe release (TEDS 40). Check each enabled path at that commit, including powered writes on both profiles (42), per-ROM region reads (68) and separate DS2430A status, application register and memory reads (72). Verify one provider per integrated build (56). |
| TEDS bench | Resolve the actual driver tag to the host-tested commit. Use stage 40 tests for Class 2 bridge reads (62) and Class 1 owner-controlled mode changes (64), and stage 68 tests for node loss and replacement (65). Scratch maintenance (63) needs separate permission and stage 42 tests for per-unit attempts, power hold, readback, uncertainty and recovery. TEDS owns independent reader tests and campaign review (66). |
| SensorCore port | Reviewed driver tag with both original profiles, discovery, ROM CRC and bounded reads. Test the read-only owner without TEDS, including fake transport contention, power lifetime and cancellation (143). Record the selected board and backend. |
| SensorCore discovery | Join the tagged TEDS read adapter to the same driver revision (144). Reject stale generations on replacement. Verify selected and omitted native and ESP-IDF products. Qualify the actual port and acquisition workload separately. |
| SensorCore provisioning | Separately require verified scratchpad programming and fake write tests for both profiles, applicable protection, board power evidence, interruption tests and layout agreement (145). The tagged TEDS adapter must support verified maintenance. SensorCore owns enrollment, maintenance authorization and independent editor round trips. |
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
- Only the owner can authorize tagging or publication. Carry CI and archive
  evidence to a tag only if its resolved commit, archive identities and tested
  configuration match. Carry backend reviews and measurements only through the
  [image comparison](prompts/VERIFICATION.md#ci-ownership). Recheck all release commits and tag CI under [AGENTS.md](../AGENTS.md#ci-and-local-verification).
  On drift reopen affected reviews, rebuild, retest and requalify changed
  setups before claiming coverage. Record the actual tag and resolved SHA
  downstream. Never fetch a moving dependency during a build.
