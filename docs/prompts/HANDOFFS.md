# OneWireEEPROM handoffs

Each ID names the producing stage's integrated work, tests and report.
Record the concrete paths, revisions and limitations in that report. A successor
must verify the artifacts it consumes. External prerequisites in the prompt
remain in force even when the dependency rows are complete.

For code handoffs use [REUSE.md](REUSE.md) to locate the owning stage.
In the existing report's **Evidence** section identify the actual file
and symbol, a caller, the test to rerun and any limit on reuse. For
example, [romCrcValid](../../src/RomId.cpp) calls
[crc8](../../src/Crc.cpp). The [crc_and_rom test](../../tests/test_crc_rom.cpp)
shows why successful CRC alone cannot establish presence. Keep one
entry for the shared path. Name a separate implementation only where
the behavior differs.

For a “one of” group, verify the selected producer and record its actual output
and revision in the report. The unconditional Consumes list excludes alternatives.
Reopen affected consumers if their selected evidence changes.

For [58](58_hil-extended.md), verify the integrated rows behind the
stage 54 verdict in addition to the applicable backend review. Require
64 for optional profiles, 65 for overdrive and both for an optional
profile in overdrive. A scheduler suggestion alone grants no access.

For [26](26_audit-core.md), extend [the public client](../../tests/core_client.cpp)
and [selection checks](REUSE.md#memory-and-profiles). Carry `rawFailure`
and `secondAcquisition` into the stage 30 console and stage 35 owner.
Keep the error, prefix, physical counts and source evidence intact.
A raw callback can receive both bytes and still credit zero if the
closing target check fails. Never present an incomplete
capture as a corroborated unit. Stage 27 uses `conditional` for the
expected-neighbor, equal skip and failed second unit cases.

For [27](27_memory-convenience.md), carry the
[helper cases](../../tests/test_cross_profile.cpp) into stage 28's
external client. Reuse `helperReads` at 30 and 35 for conclusive
request-relative mismatch versus conflicting neighbor reads. Repeat
`helperWrites` with a changed expected unit and `longFill` with a skipped
middle unit and lost completion. Keep the per-unit copy charges, verified
prefix, uncertain physical extent and cleanup error through the wrapper.

For [63](63_master-mapping.md), `check_master_mapping` compares the
[seven-master matrix](../master-mapping.md#callback-matrix) and result
inventory with the current headers. The [stage report](../reports/prompt_63.md)
records the pinned source checks and conditional timing results for 26. Keep the
[rerun list](../master-mapping.md#reruns-and-observation-handoff) for
31 and 32, including `observations`, `candidateEdges`, `sdkWaits` and
`bridgeStateLoss`. No backend or physical mode is approved here.

| Stage | Produced IDs | Usable output and boundary |
| --- | --- | --- |
| 1 | `ecosystem-core-audit`, `sibling-parity` | Map all sibling features to the plan and preserve the portable foundation. |
| 2 | `tooling-peer-audit` | Produce a reproducible baseline and a concrete tooling plan before adding features. |
| 3 | `first-profile-evidence` | Resolve the first two parts from manufacturer documents, independently of other planned devices. |
| 4 | `audit-foundations` | Check the initial engineering plan before any public API commitment. |
| 5 | `status-results` | Design the smallest internal vocabulary that explains a failed synchronous call and its effect on memory. Keep the public API provisional under OWE-D014. |
| 6 | `transport-contract` | Build a framework-free, borrowed transport descriptor for one serialized owner. Leave physical pins, scheduling and power hardware with the caller. |
| 7 | `fake-bus` | Give the host suite an independent way to drive the transport and check exact protocol order without hardware. |
| 8 | `session-lifecycle` | Make all devices on one physical line share a single reservation and programming hold while independent lines stay isolated. |
| 9 | `reset-slots` | Provide reusable 1-Wire primitives with explicit line observations, exact transfer lengths and a known speed state. |
| 10 | `rom-search` | Implement read-only Search ROM enumeration with caller-provided capacity, deterministic progress and explicit evidence of incomplete discovery. |
| 11 | `rom-selection` | Select one intended device on a shared wire without trusting a family byte, a cached search or a bus-wide presence pulse. |
| 12 | `programming-power` | Implement the bus-level power primitive with synthetic timing requests before attaching it to chip-specific copy commands. |
| 13 | `audit-bus` | Independently review stages 5–12 using native evidence. Check each physical callback against the guarantees required by both target parts. |
| 14 | `exact-profiles` | Represent both device geometries and capability limits without selecting a destructive operation from a ROM family code. |
| 15 | `driver-lifecycle` | Implement device lifetime against an externally owned Bus. Separate configured identity, observed presence, initialization and transport health. |
| 16 | `ds2431-read` | Deliver the first useful read path and provisional public interface under `include/OneWireEEPROM/`. Keep its layout reviewable against the second profile. |
| 17 | `ds2431-controls` | Expose read-only control information and a conservative policy for admitting ordinary DS2431 writes. Keep irreversible changes in a separate path. |
| 18 | `ds2431-scratchpad` | Prepare an aligned eight-byte row and validate its scratchpad evidence in the active session. Keep Copy Scratchpad unreachable in these staging tests. |
| 19 | `ds2431-program` | Complete ordinary synchronous DS2431 programming, including partial progress reporting and preservation of unaffected bytes. |
| 20 | `ds2431-protection` | Provide explicit, separately authorized DS2431 protection operations in software. Exercise all permanent transitions on simulated devices only. |
| 21 | `audit-ds2431` | Independently verify stages 14–20 against the DS2431 source and the shared ownership contract. Limit execution to native software. |
| 22 | `ds24b33-read` | Implement the original DS24B33 read path and its 512-byte address space using the shared synchronous driver. Keep variant-specific behavior explicit. |
| 23 | `ds24b33-scratchpad` | Construct DS24B33 scratchpad transactions according to the original device rules. Derive the legal copy range separately from DS2431 row behavior. |
| 24 | `ds24b33-program` | Implement original DS24B33 writes with shared status reporting and device-specific power, timing and completion checks. |
| 25 | `cross-profile-faults` | Demonstrate the same result and recovery guarantees with two device profiles on a shared line and independent owners on separate lines. |
| 63 | `master-mapping` | Map every callback, power state and failure to real masters before the portable API is settled. |
| 26 | `audit-core`, `profile-selection` | Use independent native evidence to decide whether both exact profiles satisfy OWE-D014. Review the portable contract without requiring a physical board. |
| 27 | `memory-convenience` | Expose the useful 24Cxx and MB85RC convenience operations through the same verified transfer path. |
| 28 | `native-qualification` | Make host verification reproducible outside the library source tree. |
| 29 | `distribution` | Make a clean consumer able to select the driver with the same version across build systems. |
| 30 | `shared-console` | Share parsing, command policy and output across firmware shells and native tests. |
| 31 | `idf-backend` | Deliver the first target backend outside portable sources, using an application-selected board. |
| 32 | `arduino-backend` | Deliver an independent PlatformIO path with the same public commands and results. |
| 33 | `bench-runner` | Make board evidence reproducible without assuming access to a physical sensor. |
| 34 | `audit-software` | Check the first release candidate independently of board and SDK availability. |
| 35 | `consumer-handoff` | Publish an exact consumer contract usable by the separate TEDS adapter and firmware owners. |
| 36 | `audit-idf` | Establish what the ESP-IDF transport can guarantee before a bench session. |
| 37 | `audit-arduino` | Verify an Arduino consumer can inspect a sensor without implicit writes. |
| 38 | `ci-foundation` | Establish a repeatable exact-commit check for the portable driver and every enabled consumer. |
| 39 | `baseline-review` | Give a scoped verdict on the two original parts while other profiles remain independent. |
| 40 | `ds2430a` | Support the legacy 32-byte device and its distinct eight-byte application register. Keep image interpretation in TEDS. |
| 41 | `family-23-eeprom` | Implement two separate 512-byte EEPROM profiles with independent command and power evidence. |
| 42 | `ds28e07` | Add a distinct eight-byte-row profile for DS28E07 while retaining the original product selection. |
| 43 | `ds28ec20` | Support both revisions with separate operating limits and 2,560 bytes of ordinary memory each. |
| 44 | `audit-conventional` | Independently verify that code sharing has preserved each device’s command semantics and left the first two profiles intact. |
| 45 | `overdrive` | Make high-speed operation an explicit bus-session capability with separate entry rules for dual-speed and overdrive-only devices. |
| 46 | `ds28e05` | Add the 112-byte overdrive-only profile with its dedicated two-byte programming transaction. |
| 47 | `ds28e04-100` | Support the exact external-address ROM rule, memory and optional programmable I/O without changing generic ROM validation. |
| 48 | `tmf-fram` | Implement each FRAM independently with its own status map and protection geometry. |
| 49 | `eprom-read` | Expose read-only access to legacy add-only memories, preserving raw physical addresses and explicit redirection results. |
| 50 | `eprom-program` | Implement a separately selected irreversible programming capability using only a simulated programming transport for this stage. |
| 51 | `authenticated-memory` | Implement each documented subset independently. Keep security features disabled wherever the complete authoritative source or permission is missing. |
| 52 | `gx2431d` | Evaluate GX2431 including GX2431D as a distinct manufacturer profile. Separate documented host behavior from product acceptance. |
| 53 | `gxcas-candidates` | Turn each candidate with adequate documentation into an exact, separately selectable profile. Preserve unresolved entries as acquisition work. |
| 64 | `profile-integration` | Connect each completed optional profile to the static registry, package, examples, console and runner. |
| 65 | `overdrive-integration` | Connect the stage 45 transitions to each supported profile and backend without enabling other combinations. |
| 54 | `audit-extensions` | Review every available extension against the portable core. Reopen this audit when an additional profile or capability becomes eligible. |
| 55 | `bench-protocol` | Make qualification repeatable on a selected board, without selecting GPIOs or a fixture in the core. |
| 66 | `hil-rehearsal` | Deliver one tested campaign command for every selected case, including admission, capture, replay, stop handling and reporting, before connecting a fixture. |
| 56 | `hil-observation` | Measure read access for each available exact part and backend combination for independent review. |
| 57 | `hil-programming` | Exercise maintenance writes on explicitly authorized replaceable hardware in an ordinary scratch region. |
| 58 | `hil-extended` | Measure each optional part or mode for independent review of the exact profile and backend under test. |
| 59 | `audit-hardware` | Review every completed physical campaign among 56, 57 and 58 for this revision and list the campaigns that are absent. |
| 60 | `documentation` | Give a firmware author an accurate first-use path for the verified subset. |
| 61 | `ci-final` | Check the exact combined revision including all currently enabled optional profiles. |
| 62 | `final-independent-audit` | Close the engineering review for the actual subset and state what remains unqualified. |
| 67 | `hil-campaign` | Run the rehearsed campaign once per frozen configuration and report the measurements, exclusions and independent verdicts without developing software on the bench. |

Use the [structured evidence record](../reports/index.md#structured-evidence)
to bind handoffs to exact revisions. Distribution at 29 supplies the
[repack procedure](VERIFICATION.md#candidate-archive-identity) for the
consumer package and separate native test support at 34, 35, 61 and 62.
The bench protocol at 55 supplies the versioned
[capture and replay interface](ASSURANCE.md#capture-and-replay) for 56–59.
The advertised scope from 60 feeds 61 and 62 along with the matching
extension, campaign and backend reviews. Record [per-row inputs and
acceptance](../reports/index.md#conditional-scope) so an audit can finish
while individual claims remain open. Owner retirements at 44 document
excluded scope.

After 39 record the [consumer checklist](../consumer-integration.md#release-candidate-checklist)
with the baseline verdict. Refresh it in 62 against the final source,
archive and evidence. Neither report authorizes publication.
