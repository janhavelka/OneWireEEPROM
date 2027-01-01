# Where to extend the implementation

Start at the row for your operation. If you are its first producer,
implement the smallest working path for this stage. When extending it,
open the producer's [report](../reports/index.md), the definition, one
caller and the named test. Search with `git grep -n -w NAME`.
For example, `git grep -n -w romCrcValid -- include src tests examples`
finds the existing declaration, implementation and clients.

The CRC and ROM helpers, build targets and repository tools linked below
exist today. Other paths and function names are **suggested private
implementation locations** for the listed producers. Use the actual name
in the producer's report and current tree. Update this guide if it moves.
Do not add an alias, header, empty module or public API to match the table.
Start with local functions in the owning source file. Move just the common
part to a private header or source when a second caller needs it.

## Portable core

Keep public types under `include/OneWireEEPROM/` and private definitions
in `src/`. Pass the current session by reference down the call chain.
Only the outer operation opens and finishes it. Inner helpers never call
a public operation that would start another session or renew the deadline.

| Start here | Use again for | What stays local |
| --- | --- | --- |
| [Crc.h](../../include/OneWireEEPROM/Crc.h) and [RomId.h](../../include/OneWireEEPROM/RomId.h) | `RomId`, `familyCode` and `romCrcValid` in discovery, targeting and diagnostics. Feed `crc8` and `crc16` the previous raw accumulator across frame fragments. | The exact command selects bytes, seed, inversion and order. The DS28E04-100 exception belongs in [47](47_ds28e04-100.md). |
| [5](5_status-results.md) · `Status.h` and `Types.h` | Preserve one primary status plus separate cleanup. Derive caller progress from unit outcomes. `recordAttempt` updates the same attempt as evidence arrives. Use dispatch evidence to count possible and confirmed copies. | A skipped unit may contribute verified bytes with zero copies. Staging alone costs no copy. |
| [6](6_transport-contract.md) · `Transport.h` | `remaining` checks the same absolute deadline before each callback. Reuse checked arithmetic and phase/count checks on slot, block, bridge and power paths. | Backend clock conversion and hardware completion evidence. |
| [8](8_session-lifecycle.md) · `Bus.cpp` | `openSession` validates a borrowed lease or acquires one. `finishSession` preserves the first error, completes safe cleanup and releases only acquired ownership. | Backend owns master state. On unsafe release the acquirer retains the lease. Recovery reuses it. The Bus never unlocks the caller's lease. |
| [9](9_reset-slots.md) · `Bus.cpp` | `resetLine` invalidates selection on every attempt. `transferBlock` owns slot fallback, wire order and exact counts for ROM and memory traffic. | Timing and power transitions remain explicit. No fallback after possible dispatch. |
| [10](10_rom-search.md) and [11](11_rom-selection.md) · `Search.cpp` | `searchPass` uses one bit-pair decision for enumeration and targeted search. `checkTarget` follows a supplied ROM. `selectRom` resets and sends a fresh full Match ROM. | Enumeration owns the cursor. A targeted mismatch stops. Match alone provides no participation evidence. |
| [11](11_rom-selection.md) · `Session.h` | After `checkTarget` and `selectRom`, pass the current `Selection` to `transferSelected`. End a read acquisition with `confirmTarget`. | `reselectRom` consumes a live selection within one reserved sequence. Never insert a participation probe between staging and Copy. Keep owner assurance through cleanup. |
| [12](12_programming-power.md) · `Bus.cpp` | Give `Session::finishPoweredSlot` the live selection and whole authorization byte once. Budget seven ordinary commands and the copy requirement. Use its effect for `recordAttempt` even on failure. | Each part supplies its timing origin and requirements. Keep completion evidence separate from power release. EPROM pulses stay in separate test support. |
| [15](15_driver-lifecycle.md) · `Driver.cpp` | Use `Driver::isCurrent` for passive source comparison, `checkAccess` for live preflight and `Session::track` once after cleanup. `begin` composes `bind` and `initialize`. | The owner detects reconnects. Passive getters and probes do not update health. For recovery confirm safe release under the session, then let `checkTarget` supply the reset. |

## Memory and profiles

[Stage 14](../reports/prompt_14.md) supplies [profile facts](../../src/Profile.cpp)
and [planMemory](../../src/Memory.cpp). Use that passive calculation,
`checkStorage` and `checkGrant` before traffic. Repeat the grant check
with the actual unit before each trigger. Keep wire commands with the
part. Private execution calls share the same session, exact profile
and caller storage. The numbers identify
where each operation first becomes usable. Keep the range and geometry
calculations pure so an estimate never opens a session.

| Producer | Function and inputs | Reuse boundary |
| --- | --- | --- |
| [14](14_exact-profiles.md) | `checkRange(profile, region, offset, length, physical)` and `nextUnit(profile, region, offset, remainingBytes, boundary, unit)` | Validate relative bounds before adding the origin. Return the physical unit and caller slice separately. Operation-specific preflight adds collateral effects and repeated units for both estimates and execution. Raw reads need not stop at write boundaries. |
| [16](16_ds2431-read.md) · [Memory.cpp](../../src/Memory.cpp) and [22](../reports/prompt_22.md) | `Driver::read` enters `Driver::runRead` once. `readRange` uses `Session::acquireRead` or `Session::readEvidence` with two disjoint buffers. Both reach `Session::readFrame` with the exact profile. Use `readPreimage`, `mergeUnit` and `verifyUnit` for ordinary edits. | Original DS24B33 F0 retires staging evidence. For each extent and purpose [D034](EVIDENCE.md#read-integrity-and-preservation) determines the acquisition count. Bracket each fresh acquisition with `checkTarget`. Compare the required frames without retries or cached raw data. |
| [17](17_ds2431-controls.md) and [18](18_ds2431-scratchpad.md) | For [control inspection](../reports/prompt_17.md) in [Memory.cpp](../../src/Memory.cpp), use `readEvidence` for the whole register row and `decodeControls` once per fresh observation. [Staging](../reports/prompt_18.md) uses `Session::prepareOrdinary` to check protection and retain all intended rows, then `Session::stageOrdinary` and `takeStagedRow` for row-specific authorization. | Reuse the merge in [23](23_ds24b33-scratchpad.md). Keep address, flags, CRC coverage and staging invalidation with the part. No generic copy permission. |
| [23](../reports/prompt_23.md) | `Session::preparePages` shares `readPreimages` and `mergeUnit`. `stagePage` calls the original DS24B33 `stageUnit` overload with the admitted profile. `takeStagedPage` consumes its private authorization. See [scratchpad tests](../../tests/test_ds24b33_scratchpad.cpp). | Use `scratchpadFrame` and require the full 32 bytes with write CRC. Share `writeScratchpad`, `readScratchpadHeader` and `verifyScratchpad` with DS2431. Only DS2431 supplies a Read Scratchpad CRC seed. |
| [19](19_ds2431-program.md) and [24](24_ds24b33-program.md) | Both [Driver::write](../../src/Memory.cpp) overloads use `Driver::runWrite` for admission and one session. `Session::writeRange` uses `readPreimages` before any staging. `writeUnit` merges or skips a unit and uses `stageAndCopy` and `verifyUnit` for changes. See [row](../../tests/test_ds2431_program.cpp) and [page](../../tests/test_ds24b33_program.cpp) tests. | Share traversal, expected-byte check, merge, skip and reporting. Use the exact staging overload, authorization and power limits. Never insert a read between verified staging and Copy. DS2431 and DS28E54 need control history. |
| [24](24_ds24b33-program.md) | `Driver::recoverPage` uses `PageRecovery` across at most two separate calls. See [recovery tests](../../tests/test_ds24b33_recovery.cpp). | Keep D036 admission and persistence separate. Reuse `readPreimage`, `stageAndCopy` and `verifyUnit` with no merge or equal skip. |
| [20](20_ds2431-protection.md) | [Driver::runWrite](../../src/Memory.cpp) shares admission and cleanup. Dedicated calls supply a private `Provision` to `readPreimages` and `writeUnit`, which passes its attempt kind to `stageAndCopy`. See [protection tests](../../tests/test_ds2431_protection.cpp). | Keep `checkTransition`, D027, final lock and the AND rule with the DS2431. Maintain the [guide](../irreversible-operations.md) and refusal tests with every later permanent feature. |
| [25](25_cross-profile-faults.md) and [26](26_audit-core.md) | [Profile.cpp](../../src/Profile.cpp) shares static records between `compiledPart` and `resolveProfile`. Extend the stable IDs and client `ProfileSelection` alongside the registry. Both binds use `ProfileSelection::matches`. Check ordered lists with `matchesSelection`. [Memory.cpp](../../src/Memory.cpp) checks `supportsOperation` in `planMemory` after calculating exposure, even for empty edits. | Extend the same registry for each supported part. Compare the public queries with linked code in the [slot client](../../tests/core_client.cpp) (`registry`, `emptyEdit`) and [packed client](../../tests/package_client/main.cpp). Never dispatch by family alone. |

For optional parts follow DS28E07. Add the exact ID and selection bit
(ID minus 8) in `Profile.h` and append the guarded record to `parts` in
`Profile.cpp`. Register the option, dependencies and numeric selection in
CMake and Kconfig. Gate the source in `OneWireEEPROMSources.cmake` and
guard its body for PlatformIO. Extend `library.json`, the independent package
and compiler inventories, and the enabled and disabled client and host tests.
Pass `clientSelection` to both binds. Check inclusion with `compiledPart`
and `supportsOperation`.

The callers below share the ordinary write logic. Keep the
single-unit limit in the owner path.

| Caller | Route |
| --- | --- |
| Typed write | `writeValue` encodes once → `update` → `write` → `runWrite` → `writeRange` → `writeUnit` per affected unit. Preflight the full range once. |
| Polled maintenance | Owner preflights the job and holds the lease → `stepJob` → conditional `writeOnce` → same write path limited to one unit. Persist outside the synchronous call. |

**Worked example.** For a two-byte ordinary write at physical byte 7,
`nextUnit` yields two DS2431 rows starting at 0 and 8, each with a
one-byte edit. On original DS24B33 it yields one complete page starting
at 0 with a two-byte edit. A DS2431 `writeOnce` rejects the crossing
before traffic. `write` checks both rows before staging either. A denied
second row means zero staging. A failure during the second copy preserves
the first row's verified progress and the second row's possible effect.
At [27](27_memory-convenience.md), repeat with a little-endian 16-bit
write of `0x1234`. The physical bytes at 7 and 8 must be `34 12` on both
parts. Compare each bus trace to that profile's explicit byte-range write.

For conditional writes compare the expected bytes to the driver's final
corroborated unit **before** merge or skip. The owner checks after durable
acknowledgment and the driver checks again inside the call. These cover
different times. Keep both. See [the handoff](../consumer-integration.md#durable-handoff-by-physical-unit).

## Clients and backends

Clients use the public umbrella header. No client includes `src/`.

| Producer | Extend this code | Consumers |
| --- | --- | --- |
| [27](27_memory-convenience.md) | [MemoryHelpers.h](../../include/OneWireEEPROM/MemoryHelpers.h) holds codecs, CRC32 and `checkSingleUnit`. [Driver](../../include/OneWireEEPROM/Driver.h) shares `runRead` for scalar, verify and CRC32 calls and `runWrite` for verified edits and fills. | Reuse [helperReads, typedEdit and longFill](../../tests/test_cross_profile.cpp) for external callers, console commands and owner jobs. |
| [30](30_shared-console.md) | In `examples/common/` keep `stepJob` independent of parsing. Use `findCommand` for names, aliases and risk, and `emitResult` for the machine reply. | The native CLI and both firmware shells share all three. [35](35_consumer-handoff.md) uses the job step without parser or terminal. The [runner](33_bench-runner.md) checks replies independently. |
| [31](31_idf-backend.md) and [32](32_arduino-backend.md) | Implement the same borrowed transport. Move identical private ESP32 code into `backends/esp32/common/` only after testing both paths. | Each target builds alone. Keep SDK locks, GPIO lifetime, clock conversion and timing evidence specific to the selected backend. |
| [64](64_profile-integration.md) and [65](65_overdrive-integration.md) | Extend registry-driven routes and wire the [45 transitions](45_overdrive.md) into selected backends. | Reuse existing operations for each supported mode. Keep mode entry, exit and invalidation on the bus. |

## Tests and tools

- [Stage 13](../master-conformance.md) maps the callbacks to native
  conformance cases. Use `fitsCallback` and `quiescent` from
  [MasterConformance.h](../../tests/support/MasterConformance.h) for
  the stage 63 mapping and stages 31–32 and 36–37 backend checks.
  Supply actual wait bounds, queue counts and buffer activity per build.

- Extend [the registered CMake tests](../../CMakeLists.txt) and preserve
  [the independent vectors](../../tests/test_crc_rom.cpp). [7](7_fake-bus.md)
  supplies one fake transport, clock and fault trace in `tests/support/`.
  [CrossProfileCases.h](../../tests/support/CrossProfileCases.h) supplies
  `cross::Path` and `cross::cases`. For 27 and 28, reuse the event table
  and [the checks in one](../../tests/test_cross_profile.cpp) with each
  shortcut's reachable trace, including disarm after refusal. Derive expected
  frames, counts and effects independently of the routines under test.
- Extend `onewireeeprom_sources` and the existing
  [package client](../../tests/package_client/CMakeLists.txt).
  [29](29_distribution.md) extends `validate_exports`, `verify_archive`
  and `prepare_client` in [check_package.py](../../scripts/check_package.py).
  Keep the independently reviewed file list separate from the manifest.
  Use the isolated package and matching test support in later checks.
- [33](33_bench-runner.md) owns the host parser and replay runner.
  [55](55_bench-protocol.md) extends it with versioned physical captures.
  Use the same reader and checks through 59, with independent expected
  results. Replaying a record must never open hardware.
- Add tests to the [producer's CI job](VERIFICATION.md#ci-ownership).
  Reuse its invocation at review. Check old and new callers after any
  shared edit, including the build with the new option disabled.
