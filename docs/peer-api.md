# Memory library comparison and handoff

Stage 1 • [OWE-R014](requirements.md) • [D019, D042 and D047](decisions.md) • [minimum inventory](prompts/PARITY.md)

These rows describe acceptance targets. See the [stage reports](reports/index.md)
for current evidence, including [binding, settings and health](reports/prompt_15.md)
and the [portable API review](reports/prompt_26.md#sibling-parity).
A peer's result describes its own protocol. In particular, accepted bytes
alone cannot tell a caller which EEPROM bytes survived a failed copy.

## Source key

Each letter in a row carries this exact tree and path prefix. A shared row
applies separately to each named peer. Paths outside the header directory
are relative to that tree. See the [source map](prompts/SOURCE_MAP.md) for
direct file links. At the 2026-12-21 recheck all four worktrees were clean.
A and E matched their local tracking refs at the pins below. T is the
historical tree named by E in `docs/provenance.md`.

| Key | Repository and inspected commit | Header root and default declaration |
| --- | --- | --- |
| A | [AT21CS11](https://github.com/janhavelka/AT21CS11/tree/7c940041a16d85d68128a1c33f4e931a13fc22d5) `7c940041a16d85d68128a1c33f4e931a13fc22d5` | `include/AT21CS/AT21CS.h` • Driver |
| E | [24Cxx](https://github.com/janhavelka/24Cxx/tree/104dd7e3cd680a298f1118130307446060bab8ff) `104dd7e3cd680a298f1118130307446060bab8ff` | `include/EEPROM24Cxx/EEPROM24Cxx.h` • EEPROM24Cxx. B denotes the BlockingMemory facade in `BlockingMemory.h`, H the helpers in `MemoryHelpers.h` |
| M | [MB85RC](https://github.com/janhavelka/MB85RC/tree/af1aba71d72eb39742d0beac8a0cc5ed73a462d9) `af1aba71d72eb39742d0beac8a0cc5ed73a462d9` | `include/MB85RC/MB85RC.h` • MB85RC. Y denotes M's `examples/common/TypedMemory.h` |
| T | [TMP1x2 scaffold](https://github.com/janhavelka/TMP1x2/tree/a3e567456160079124843aea5ad3ae4738474b6c) `a3e567456160079124843aea5ad3ae4738474b6c` | `include/TMP1x2/` • template comparison only |
| Local | [OneWireEEPROM](https://github.com/janhavelka/OneWireEEPROM/tree/5152e44530f27b4f33881e7add8fb4d3fb021b13) `5152e44530f27b4f33881e7add8fb4d3fb021b13` | [umbrella](../include/OneWireEEPROM/OneWireEEPROM.h) and [architecture](architecture.md) |

The [stage report](reports/prompt_1.md) identifies the reviewed revision.
Its architecture, public headers, implementations, example and native
clients match Local.

M's checkout and local tracking ref advanced to
[`cd95adaf59a9516689ed4b5e51c4497fe605f685`](https://github.com/janhavelka/MB85RC/commit/cd95adaf59a9516689ed4b5e51c4497fe605f685).
Only README.md and CHANGELOG.md changed. They now cover source snapshot
updates and replaying partial-write faults in consumers. The comparison
still uses the pinned tree above.

The later TMP1x2 checkout and tracking ref are
`0d5b1ab0858db48cb7ce5210097498e2b95461ca`. Its root adds CLAUDE.md
and revises build files, manifests and guidance. Its Status.h message-first
Error and TMP1x2.h getSettings forwarding to getSettingsSnapshot are API
comparisons only. E's dated `docs/library-comparison.md` cites earlier A
and M snapshots. Use the actual command tables and collectors below.

## What callers can rely on today

Preserve the C++17 `onewireeeprom` umbrella, signatures and wire order.
The [Crc.h](../include/OneWireEEPROM/Crc.h) functions in
[src/Crc.cpp](../src/Crc.cpp) accept a byte pointer, size and optional
zero-default raw seed of the return width. Both are noexcept, permit null
only for zero length and keep no pointer. Chain raw accumulators. The
command owns coverage, complement and transmitted order.

| Input | Existing caller | Compatibility test and next owner |
| --- | --- | --- |
| crc8 | [romCrcValid](../src/RomId.cpp) compares CRC over seven bytes with the eighth | [crc_and_rom](../tests/test_crc_rom.cpp) checks prefixes, bit flips and 123456789 → A1. Reuse in 10 and 11. |
| crc16 | [native tests](../tests/test_crc_rom.cpp) and, since stage 2, the [packed client](../tests/package_client/main.cpp) | Both check raw BB3D for the digits. Native tests also cover B001 complemented-frame residue, split seeds and corruption. Reuse in 18 and 23 with different coverage. |
| [RomId and familyCode](../include/OneWireEEPROM/RomId.h) | [host example](../examples/host/rom_crc.cpp) and [packed client](../tests/package_client/main.cpp) also call romCrcValid. The client calls crc8 directly. | Preserve array of eight uint8_t, family first, six serial bytes least significant first, CRC last. Native tests cover family 02 and valid all-zero CRC without presence. The [slot client](../tests/core_client.cpp) checks both families in constant expressions. Recompile all clients in 29. |

## Peer call traces

These are source walkthroughs. No sibling was built or exercised on a bus.

**A** • `src/AT21CS.cpp`, `src/Bus.cpp` and `src/TransferValidation.h`.
Bus::bind copies a transport descriptor and Driver::bind claims address
bits without traffic. Keep the backend and user context alive through successful
Bus::end or replacement, the bus through Driver::end and caller buffers through
each call. No callback may retain scratch storage. End drivers before bus
and backend. An optional connector check can stop initialize (also via
begin) or recover before reset. Otherwise both run
_runInitializationSequence with reset/discovery and manufacturer
ID. probe reads and classifies ID and can resynchronize speed. A tracks
probe outcomes via _finishOperation. A successful probe can restore READY.
D028 keeps probes health-neutral and requires explicit recovery from OFFLINE.
Each dispatched reset invalidates earlier speed knowledge by advancing
generation. A successful reset establishes high speed. Standard speed
requires an AT21CS01 with the sole Driver claim. The caller must also
ensure it is physically alone. The address mask cannot prove this.
Bus replacement advances the binding epoch but retains address claims.

- For one byte pass length one to readEeprom or writeEeprom. Within the
  128-byte EEPROM, writeEepromPage rejects an eight-byte page crossing
  before traffic. readEeprom checks bounds and state, synchronizes, then _readRandomRangeRaw
  splits into _readRandomRaw frames of up to eight bytes. Bus::_execute calls transfer with an
  opcode/address, memory pointer and repeated read address. The range scratch
  buffer defers output until the full read succeeds.
- writeEeprom at byte 7 for two bytes splits in _writeRange. Let the first
  _writePageRaw finish its frame and hold. On the second let the data byte
  be accepted and the high hold fail. Bus::_executeWrite retains the hold
  barrier. WriteResult has bytesCommitted 1, lastPageBytesAccepted 1 and
  lastPageEffect MAY_HAVE_COMMITTED. No automatic replay. Even the committed
  prefix here lacks independent readback.

**E** • `src/EEPROM24Cxx.cpp`, `src/BlockingMemory.cpp` and
`docs/integration.md`. bind copies configuration without traffic. Keep callback
contexts to end or successful replacement and the driver and wait context
alive for B. begin and recover call tracked presence, probe calls untracked
presence. Both routes use i2cProbe or a byte-zero read fallback that loses
pointer trust. tick advances time without traffic. After another master's
access the owner must invalidateCurrentAddress. end cancels active work and
drops binding and pointer while retaining the terminal result and write
barrier. In examples/common/Eeprom24CxxCli.cpp, iface_reset refuses a pending
write. After a supported reset attempt, even a failed one, the shell ends
and passively rebinds a previously bound driver and imposes a settling wait.

- B::readByte publishes only after B::read succeeds. B::read → run →
  startRead → runAdmitted → pollTransfer → poll → readTransaction
  → i2cWriteRead with encoded bank and pointer. Copy successful chunks from
  internal RX. B takes the matching terminal result. E::readByte →
  readOnce → readChunk uses readTransaction synchronously. E::read loops
  over chunks. chunkLength caps both directions at bank and adapter
  limits, writes also at the page end. Callback buffers expire on return.
  Job buffers stay valid and source bytes immutable until terminal, including
  cancel or end. finish clears the pointers.
- B::writeByte forwards a one-byte range to write. B::writeVerify →
  startWrite with verification → poll. Use the 256-byte Zetta preset with
  eight-byte pages at offset 7 for two bytes. Complete the first page fragment and settleWrite.
  Fail the second i2cWrite with INDETERMINATE effect. bytesAccepted and
  bytesCompleted are 1, failedChunkOffset and failedChunkLength are 1,
  bytesVerified is 0 because the verification pass follows the writes.
  The terminal failure does not clear _writePending. Taking the result
  cannot shorten the write cycle. For a successful frame, active ACK
  polling requires a positive probe. Without that hook, or after termination,
  tick can release the barrier by time. Only the subsequent verification
  reads can detect a mismatch. A differing byte stops the comparison
  with VERIFY_MISMATCH and the offset, expected and actual bytes.

**M** • `src/MB85RC.cpp` and `examples/common/DiagnosticCore.h`.
bind validates and copies settings silently. begin and recover use tracked
device ID or a byte-zero read for the ID-less MB85RC16V. readDeviceId
uses the special READ_DEVICE_ID transfer and selects or checks the variant.
probe uses raw traffic without installing a new variant or updating health.
tick advances wake state only. setHighSpeedMode changes the
flag selecting later transfers without touching the bus clock.
Keep callback contexts until successful replacement or end. Callback
buffers expire on return. Keep synchronous data through the call and job
buffers valid with immutable input through terminal status, including
any reconciliation pause. end cancels active work, retains the terminal
result without caller buffers and drops ID, pointer, speed and sleep
caches. For iface_reset, IDF's initializeDriverInterface uses resetAndRebind
to end first and require successful reset, wake and recovery delay before
beginDriver. The Arduino shell calls transport::interfaceReset, then
bindDriver (bind followed by readDeviceId) on success or device.end
on failure. A failed reset prevents identification on both platforms.

- readByte and writeByte call _readMemory and _writeMemory for one byte.
  read splits at maxReadDataBytes. _readMemory encodes the address and
  calls _i2cWriteReadTrackedAddr. _i2cWriteReadRaw uses i2cWriteRead or a
  high-speed special transfer. Failed RX may have touched caller storage.
- On MB85RC256V limit TX to four bytes including two pointer bytes.
  writeDetailed of four bytes calls _writeMemory → _i2cWriteTrackedAddr
  twice. Succeed once, then return an indeterminate timeout. bytesAccepted
  is 2, failedChunkOffset 2, failedChunkLength 2, writeCommit INDETERMINATE,
  complete false. No EEPROM wait follows. Even an ACCEPTED final chunk
  can set complete alongside a failed status. writeVerify stops on this
  error. After successful writing it calls verifyDetailed, which can return
  OK with match false. writeVerify converts that mismatch to VERIFY_MISMATCH.

E and M can mark a passive bind READY. Their isOnline getters test binding
or initialization even when health says OFFLINE. E's track and M's
_updateHealth count tracked transfers, so one block can affect the counters
several times. In M, _i2cSpecialTracked can record a successful transfer
and restore READY before recover returns DEVICE_ID_MISMATCH. Here bind
permits no ordinary I/O until initialization. Recovery must validate
the identity and generations before restoring READY.
Count each tracked call once and keep physical attempt counts separate.

## 1-Wire acceptance walkthroughs

Use [session rules](architecture.md), [target checks](prompts/11_rom-selection.md),
[D034](prompts/EVIDENCE.md) and the [exact profiles](device-profile-contract.md).
A's single conductor still uses opcode/address ACKs, repeated starts and
a post-frame high hold. E and M address banks with I²C transactions.
None supplies Dallas reset timing, bit-pair search, LSB-first selection,
scratchpad authority or a final-slot power transition.

1. **Two ROMs on one line.** Bind two drivers silently. Serialize on one
   lease, acquired once or borrowed from the owner. Search both branches
   with bounded caller space. Reject competing software owners for the
   same route and ROM before traffic. That check cannot detect two physical
   responders with identical ROMs. Reject ambiguous silicon for all memory I/O
   even with valid ROM CRC. Require uniqueness assurance or isolation.
   For corroboration, follow the target through all search bits before
   and after each acquisition. Reset and Match the full ROM anew for each
   addressed read. Alternate A, B and A under a borrowed lease without
   reacquiring or releasing it. Check route, epoch and generations throughout. Remove
   target A while B still answers. Presence and successful Match transmission
   cannot rescue A's failed participation. Every reset attempt, including a
   failed one, drops both selections. B must reselect. Its health stays local.
   Retain A's configured ROM, invalidate its connection generation on
   confirmed loss and require explicit recovery before reuse.
2. **Two buses.** Give independent masters separate leases, clocks, cursors,
   generations and storage, even for identical ROMs on separate lines.
   Hold or quarantine one and read the other under
   its own deadline if timing resources permit. With two channels on one
   bridge, serialize the master too. Master reset loses route, speed, assist,
   configuration and dependent cursors and selections across all channels.
   Confirm release and restore verified configuration before reuse.
3. **Timeout after Copy Scratchpad.** For two changed bytes at 7 on
   [DS2431 Rev 16, pp. 9–12, 22](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=9)
   check both 8-byte rows and controls before staging either. Repeat at 31 on
   [original DS24B33 Rev 6, pp. 9–13](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=10)
   with two 32-byte pages under D026 (a full-page project policy).
   Authorize and reserve both complete units, including neighbors, under
   one deadline. Retain paired whole-unit preimages and corroborate any
   required controls twice. Compare expectations before merge
   or skip. Check Write Scratchpad CRC, then Read Scratchpad address,
   fixed bits, clear PF and AA, ending offset (7 or 31 respectively) and
   the complete echo. [DS2431](prompts/18_ds2431-scratchpad.md) also
   returns a read CRC. [DS24B33](prompts/23_ds24b33-scratchpad.md)
   has none and Read Memory destroys staging. A mismatch or intervening
   disturbance discards authority. Consume returned TA1, TA2, E/S once under the
   same lease with prescribed reselection only. Recheck generations,
   authority, time and power before dispatch without intervening traffic.
   For each copy the backend owns the final slot and power transition.
   Measure programming from the last E/S slot's trailing rising edge on
   original DS24B33 (p. 4, note 19). On DS2431 add tREHMAX to that origin
   and require the package marking for the applicable maximum (p. 4,
   notes 20–21). Reject unknown timing before staging. Maintain continuous
   supply through the full [powered interval](prompts/SILICON.md#copy-admission)
   despite expiry or cancellation. Switched assist also requires bounded
   autonomous shutoff and confirmed safe recovery. Issue no slots or reset
   during the hold or with uncertain release. Quarantine on failed release.
   After safe release on unit one check alternating completion before
   reset, then verify by paired full readback. On unit two time out after
   dispatch without completion evidence. Even a later matching read cannot
   establish success. Preserve timeout and cleanup separately. Report two
   attempted units, one verified caller byte, one confirmed first copy and
   a possible second copy covering bytes 8–15 or 32–63. Charge both reservations. Never
   replay. Only the acquirer releases a safe lease. D028 recovery cannot
   settle the effect. D036 permits separately authorized same-image
   DS24B33 recovery only under its [own limits](device-profile-contract.md#interrupted-copy-recovery).

## Reading the matrix

Rows share a feature only where the caller's intent and test agree.
Each row names the disposition, producer stages, owning call or artifact,
reason and outstanding acceptance case. **Adopt** keeps a convention,
**adapt** changes its implementation or safety boundary and **omit** denies
that specific operation. Stages 1 and 4 record refusals. The cited downstream
stages test them. All future cases remain open including optional profiles.

Names below follow [REUSE](prompts/REUSE.md) and describe proposed locations.
Bus means src/Bus.cpp, Search means src/Search.cpp, Driver means src/Driver.cpp.
In src/Memory.cpp, **R** means readRange with the profile's readFrame,
**V** compares readEvidence using that reader, and **W** means one writeRange
preflight then writeUnit per physical unit. W includes corroboration, merge,
equal skip, profile stageUnit, powered completion and V. All share one
session and deadline. Bus openSession validates or acquires the lease,
finishSession preserves cleanup evidence and releases only acquired ownership.
Public wrappers call the corresponding public operation
once. No helper opens an inner session or counts an attempt twice.

## Lifecycle, transport and identity

| Peer declaration | Decision and producer | Owner and reason | Acceptance case |
| --- | --- | --- | --- |
| A Bus.h BusConfig, Bus::bind, isBound, end | adapt 8 | Bus borrows one descriptor and preserves resource lifetime | Refuse teardown with users or pending power |
| A Bus.h BusSnapshot, snapshot, generation | adapt 8–9 | Bus separates binding epoch from reset state | Rebind makes old drivers stale even on the same address |
| A BusSnapshot.claimedAddressMask, src/Bus.cpp _claimAddress, Driver::bind | adapt 8,15,35 | One owner per route and ROM prevents conflicting bindings without a global registry | Duplicate claim or conflicting rebind leaves original usable with zero traffic. Stale teardown cannot free a later claim by the same driver. Same ROM on a separate line succeeds |
| A BusSnapshot.previousTransfer, lastTransfer, lastWriteCycle | adapt 5,8,12 | Session result keeps phase and hold evidence across cleanup | A release fault cannot overwrite the failed frame or double-count an attempt |
| A Transport.h SingleWireTransport, SingleWireTransfer, TransferFn | adapt 6,9 | Transport.h and Session::transferBlock use slots, exact counts and bit order | Compare block and bit paths, no fallback on partial dispatch |
| A ResetDiscoverFn | adapt 9–11 | Session::resetLine and Session::searchPass separate presence from ROM discovery | Fault vs absent vs two conflicting bits, no silent truncation |
| A Transport.h ReadPresenceFn, Bus.h hasPresenceIndicator, readPresenceIndicator | adapt 15,30,31,32 | Owner samples optional connector separately | Disabled, failed and logically absent samples differ from a ROM reply |
| A NowUsFn, WaitUntilUsFn, E/M Config.h NowMsFn, B WaitMsFn | adapt 6,12 | Transport.h remaining budget and backend clock protect the whole interval | Wrap, stall, oversleep and late callback cannot renew time |
| A WriteCycleResult, BusSnapshot.writeHighUntilUs | adapt 12,19,24 | Session::finishPoweredSlot owns atomic handoff, hold and release | Inject lost final bit evidence and failed disarm, bar other traffic |
| A src/Bus.cpp _completeWriteHighHold, E SettingsSnapshot.writeCyclePending and writeReadyAtMs | adapt 8,12,15 | Backend owns power state across the master. Bus blocks reuse and the acquirer keeps its lease independently of driver, job and selection | A failed wait or clock overflow blocks reuse. End, rebind, elapsed host time and taking a result cannot clear an unconfirmed release |
| E/M Config.h i2cTimeoutMs, MIN_I2C_TIMEOUT_MS, DEFAULT_I2C_TIMEOUT_MS, MAX_I2C_TIMEOUT_MS | adapt 6,30 | Both allow 1–1000 ms per callback, default 50. Use bounded backend limits within the remaining deadline | Reject an unbounded setting and a second callback whose worst case no longer fits |
| B DEFAULT_TIMEOUT_MS, E startRead timeoutMs | adapt 6,27,35 | B defaults to 1000 ms per call. E can disable its job timer. Require a finite deadline spanning waits and cleanup | Delay the first poll and split the transfer. Neither grants a new budget |
| E Config.h writeCycleMs, CommandTable.h DEFAULT_WRITE_CYCLE_MS and TIMER_QUANTIZATION_MARGIN_MS | adapt 6,12 | Replace E's tWR override and millisecond margin with the exact profile origin, maximum hold requirement and backend uncertainty | A one-tick shortfall after conversion prevents dispatch. No override can shorten the hold |
| A Config.h addressBits, E/M Config.h i2cAddress | adapt 8,11,15 | Use the physical route and all eight RomId bytes for claims and targeting | Two ROMs with the same family coexist. A different serial cannot satisfy a targeted check |
| E/M Config.h I2cWriteFn, I2cWriteReadFn, E I2cProbeFn | adapt 6,9,11 | Explicit slots, triplets and checkTarget replace byte bus and ACK | Short, excess or inconsistent counts fail even on success code |
| M Config.h I2cSpecialOp, I2cSpecialTransfer, I2cSpecialFn | adapt 6,45,65 | Explicit capability and mode paths prevent generic escape | Missing capability refuses without dispatch |
| A/E/M Config.h Config, A Driver, E EEPROM24Cxx, M MB85RC | adopt 6,8,15 | Noncopyable bindings and borrowed context avoid duplicate ownership | Reject copy and move, keep context valid until last release |
| A/E/M bind, B bind, driver | adapt 15 | Driver::bind validates the bus and exact configuration passively. B borrows and forwards to one driver | Bad replacement preserves original, zero reset |
| A initialize | adapt 15 | Driver::initialize checks epoch and Session::checkTarget | Mismatch leaves ordinary I/O unavailable |
| A/E/M begin, E/B init, B begin | adapt 15 | begin composes bind and initialize | One active check, one health update |
| A/E/M end, E unbind, B end | adapt 8,15 | Reverse teardown drops per-driver trust | Ending A leaves B usable and preserves uncertain records |
| A/E/M probe | adapt 11,15 | Targeted Search check under D028, independent of health | Absence and fault leave counters untouched |
| A/E/M recover | adapt 8,15 | Confirm safe release and use the targeted search reset under one lease | OFFLINE refuses ordinary I/O. A responding peer cannot restore READY. No unlock between reset and target check |
| A/E isBound, A/E/M isInitialized, isOnline | adapt 15 | Separate configured, initialized and reachable states | E/M flags alone cannot authorize an absent target |
| A/E Types.h DriverState, M MB85RC.h DriverState, A/E/M state, E/M driverState | adapt 15 | Driver owns one health transition per tracked call | Threshold crossing, invalid input and recovery follow D028 |
| A/E/M Config.h offlineThreshold, A _finishOperation, E track, M _updateHealth | adapt 15 | Separate the configurable failure threshold from eligibility for I/O. A can enter FAULT on an identity mismatch. E/M OFFLINE alone does not block ordinary access | Exercise zero, just below and at threshold. A successful transport with the wrong identity cannot reopen access |
| A lastStatus, A/E/M lastError | adopt 5,15 | Driver keeps latest outcome and last failure separately | Successful call leaves failure history available |
| A SettingsSnapshot lastOkUs and lastErrorUs, E/M lastOkMs and lastErrorMs, all three consecutiveFailures, totalFailures and totalSuccess | adapt 15 | Timestamp units, availability and streak belong to Driver | Clock absent, counter limit, repeated faults and recovery counted once per tracked operation |
| A snapshot, E settingsSnapshot, getSettingsSnapshot, E/M getConfig, getSettings (both forms) | adapt 15,26 | One passive SettingsSnapshot getSettings() const by value under D032 | Check member type, old snapshot across end, no alias or traffic |
| A/E/M Status.h Err, Status::Ok, Error, ok, is, E/M bool conversion | adapt 5 | Keep code, detail and static msg. Use explicit predicates and E/M Error(Err, const char* message, int32_t detail = 0). A derives text from code | Compile default zero and negative detail, reject A's detail-only call with a nonzero integer |
| A Status.h ProtocolPhase, makeProtocolDetail, protocolDetailPhase, protocolDetailIndex, Transport.h TransferPhase | adapt 5,6 | Preserve phase, index and backend detail independently | Same code at two byte positions, distinct cleanup error |
| A/E toString, E errorName, transportCodeName, driverStateName, writeCommitName, transferKindName, transferStateName, M DiagnosticCore.h errToStr, stateToStr, addressModelToStr, deviceVariantToStr | adapt 5,30 | Stable names at status and console boundaries | Render known and out-of-range values without dynamic strings |
| E/M Status.h BusyDetail, inProgress | adapt 5,35 | Separate owner progress, resource busy and terminal failure | Wrong request ID cannot take a result |
| A Transport.h TransferResult, E Types.h and M Config.h TransportResult, TransportCode | adapt 5,6 | Keep A's phase and possible acceptance, E/M completedTxBytes and completedRxBytes as physical evidence apart from logical completion | Error plus full byte count cannot promote success |
| A Status.h NACK_DEVICE_ADDRESS, NACK_MEMORY_ADDRESS, NACK_DATA, E/M Status.h I2C_NACK, I2C_NACK_ADDR, I2C_NACK_DATA | adapt 5,6,9,11 | Retain actual backend cause and phase. A Dallas slot has no I²C ACK | Distinguish upstream bridge failure, reset absence, line fault and missing targeted responder |
| A detectedPart, manufacturerId, siliconRevision, Types.h PartType, E/M variantName, M deviceId | adapt 14,15 | Passive configured and observed fields with availability | Family 23h gives no exact capacity or vendor |
| A Config.h expectedPart, SerialNumberInfo.productIdOk and crcOk | adapt 10,11,15 | A checks a product byte and serial CRC separately. Keep ROM integrity, observed identity and exact-profile admission separate | Good CRC on an unexpected ROM fails targeting. A correct ROM with uncertain silicon permits inventory only |
| A readManufacturerId, readSerialNumber, SerialNumberInfo, M readDeviceId, readDeviceIdRaw, DeviceIdRaw, DeviceId, decodeDeviceId | adapt 10,11,15 | Search full RomId and decode only evidenced fields | Corrupt CRC, swapped serial and shared family leave memory closed |
| A crc8Maxim | adapt 10 | Reuse crc8 and romCrcValid for valid inputs. A returns zero for a null nonempty span. Local Crc.h forbids it | Check published ROM, empty seed and all-zero negative presence case. Reject missing nonempty input before calling crc8 |
| A/E/M CommandTable.h, E Types.h DeviceVariant, Geometry, geometryFor, M CommandTable.h DeviceVariant, cmd::VariantInfo, KNOWN_VARIANTS, VARIANT_COUNT and MB85RC.h variantInfo | adapt 14,25,26,64 | Immutable registry of compiled exact profiles with stable IDs, regions and commands | Removing an optional profile changes the count without renumbering or exposing its commands |
| E Config.h customGeometry, Types.h CUSTOM and generic presets | adapt 14,26,64 | Require a reviewed profile for a new geometry under D031 | Reject an otherwise valid size and unit layout without exact command evidence |
| M Config.h expectedVariant, CommandTable.h AUTO, findVariantByProductId, src/MB85RC.cpp _selectVariant | adapt 10,14,15,26 | Inventory reports candidates. Check independent exact selection before memory access | Equal family bytes or a disabled profile cannot select a fallback |
| A Types.h SpeedMode, speedMode, isSpeedKnown, M maxNormalBusHz, maxHighSpeedBusHz, supportsHighSpeedMode, highSpeedModeEnabled | adapt 14,45,65 | Expose eligible and active bus mode separately | Lost configuration invalidates speed, read support grants no programming |
| A Config.h startupSpeed, src/Bus.cpp _reserveStandardSpeed | adapt 45,65 | Bus admits mode changes against the entire attached population under one lease | An unclaimed incompatible device or unproven broadcast bars transition even with only one software claim |
| A setSpeedMode, M setHighSpeedMode, enterHighSpeedMode, exitHighSpeedMode | adapt 45,65 | Bus owns explicit overdrive entry and exit. A can send a frame or silently retain a known mode. M selects a callback path | A passive no-op adds no health evidence. Test loss during transition and invalidate selection even on an interrupted exit |

## Memory and helpers

Use [stage 27](prompts/27_memory-convenience.md) MemoryHelpers.h through the
umbrella. Check every I/O wrapper against the explicit operation on both
profiles at 28 and 34, including physical trace, outputs, counts and cleanup.

For permanent changes compare the separate zone and freeze commands in
[Microchip DS20005857I §6](https://onlinedocs.microchip.com/oxy/GUID-A2F9191F-AF17-4DDB-81BD-F8DF95CC2D5A-en-US-3/GUID-A047567A-3B33-40EC-99DD-9062E906B35D.html)
with [DS2431 Rev 16 pp. 7–8](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=7).
Test write protection independently of refresh, emulation and final copy
lock. At [20](prompts/20_ds2431-protection.md) refuse D027 emulation on
an all-FFh page without verified programming history.

| Peer declaration | Decision and producer | Owner and reason | Acceptance case |
| --- | --- | --- | --- |
| A CommandTable.h cmd::EEPROM_SIZE, E/M capacityBytes, maxAddress, M CommandTable.h maxAddressForVariant | adapt 14 | checkRange uses the exact ordinary region | Nonzero origin, last byte and overflow |
| M memorySize, CommandTable.h PRODUCT_ID, MEMORY_SIZE, MAX_MEM_ADDRESS and ADDR_HIGH_MASK | adapt 14,26 | These legacy values describe MB85RC256V. memorySize always returns MEMORY_SIZE. Use identity and bounds from the selected profile | As in M test/test_basic.cpp test_memory_size, change profiles. Byte 128 lies outside DS2431 ordinary memory but inside DS24B33 |
| E/M maxWriteDataBytes, maxReadDataBytes, Config.h maxTxBytes, maxRxBytes, MAX_TRANSPORT_TX_BYTES, MAX_TRANSPORT_RX_BYTES, CommandTable.h MAX_WRITE_DATA_BYTES and MAX_READ_CHUNK, M MAX_WRITE_CHUNK | adapt 6,14,27 | E declares TX/RX limits of 130/128 bytes, M 128/128. Both default to 128/128 and subtract pointer bytes from TX capacity. M's write alias counts up to 126 payload bytes. Count each 1-Wire frame's overhead once, separately from nextUnit and evidence storage | Check exact fit and one byte short for each limit. Insufficient workspace fails before staging |
| E pageSizeBytes, pageRemaining, H pageStart, pageRemaining | adapt 14,27 | nextUnit returns physical unit and caller slice separately | At byte 7 a two-byte request spans two DS2431 rows but one DS24B33 page |
| H bankRemaining, E Types.h Geometry.wordAddressBytes, bankAddressBits and bankAddressShift, M CommandTable.h cmd::AddressModel and addressHighMaskForVariant | adapt 14,27 | Bound remaining region and command extent without I²C bank bits | End at region limit, reject spill into control bytes |
| H fitsRange, Y fitsContiguous, addressDetail, M DiagnosticCore.h rangeFits | adapt 14,27 | checkRange subtracts before adding, detail cannot truncate addresses | Maximal offset and end plus one fail without bus activity |
| E read, readOnce and src/EEPROM24Cxx.cpp admit, A readEeprom, M read, Y fitsContiguous | adapt 14,26,27 | E permits an empty range at capacity and can finish an empty job on admission. E readOnce, A and M reject empty reads | Specify and test each public entry at length zero, at the end and beyond. No traffic or exposure. Empty range CRC32 is zero |
| A readEeprom, E/B/M read, Y readBytes | adapt 16,22 | R returns only documented valid prefix | Fail final frame, withhold unvalidated bytes |
| E/B/M readByte, B/Y readUint8 | adapt 27 | R with length one | Preserve output on release failure |
| E/B/M readOnce | adapt 27 | R constrained by nextUnit, still allows required callbacks | Reject two bytes at row or page end, ordinary read succeeds |
| B/M verify, M VerifyResult, verifyDetailed, VerifyDetailedResult | adapt 16,22,27 | V exposes first mismatch, expected and actual bytes. M verify can return OK with match false | Distinguish consistent mismatch from conflicting reads, no programming |
| B/M verifyOnce | adapt 27 | V with unit limit and the same mismatch semantics as range verify. M verifyOnce returns VERIFY_MISMATCH | Compare both forms on one differing byte. Cross-unit comparison fails passively |
| A writeEeprom, B/M write, M writeDetailed, Y writeBytes | adapt 19,24,27 | W uses retained whole-unit images | Denied second unit prevents first staging, fault after two verified units keeps prefix |
| A writeEepromPage, B/M writeOnce | adapt 27 | W constrained to one unit, conditional input includes neighbors | Crossing or changed expected neighbor prevents trigger even on equality |
| B/M writeByte, B/Y writeUint8 | adapt 27 | W accepts a single byte slice | Check preserved neighbors and exact copy count |
| B/M fill, M fillDetailed, CommandTable.h MAX_FILL_CHUNK | adapt 27 | M caps both synchronous and staged fills at the smaller of 64 bytes and maxWriteDataBytes. W merges the repeated byte by physical unit without a range buffer | Fill 65 bytes starting at byte 1 on each profile. Preserve both ends, skip an unchanged middle unit and report the full uncertain unit on a later fault |
| B update, updateByte | adapt 27 | W compares before every ordinary edit, no optional verify bypass | Equal means zero copies, changed means one per unit |
| B/M writeVerify | adapt 27 | W already verifies | Identical readback trace to write, including mismatch |
| B/M fillVerify | adapt 27 | W with fill input | No extra pass, retain timeout evidence |
| A WriteResult, Types.h WriteEffect, E Types.h and M Config.h WriteCommit, M WriteResult | adapt 5,19,24 | Types.h recordAttempt tracks dispatch, completion, skip and verified progress separately | Reproduce all three failed writes above without equating counts |
| B lastResult, src/BlockingMemory.cpp runAdmitted and crc32 | adapt 5,27,35 | B retains the last consumed transfer, including just the latest read chunk for CRC. Return whole-call evidence and keep owner history by request | Follow success with rejected admission or expiry after the last CRC chunk. Never reuse earlier success or publish a failed checksum |
| E Types.h TransferResult compareStatus, bytesCompared, bytesSkipped, lastChunkCommit, E/M writeStatus and verifyStatus | adapt 5,19,24,27 | W keeps comparison, programming, final verification and cleanup outcomes distinct | Equal unit followed by uncertain copy retains verified skip, failing extent and both causes |
| A readSecurity | adapt 17,40,46,51 | Profile-specific public status or readable user region only | Refuse reserved or secret crossings before command |
| A writeSecurityUserPage, writeSecurityUser | adapt 20,40,51,64 | Dedicated user-region edit. Stage 20 merges permitted bytes into the corroborated DS2431 register row. A copy-and-lock at 40 needs its own authority | Preserve factory and frozen fields. Reject a factory-protected byte, a crossing or any implicit lock |
| A readSecurityLockState | adapt 17,40,46,51 | Fresh documented lock evidence | Contradictory samples yield unknown |
| A readRomZoneState | adapt 17,42,43,46,48,49,52 | Exact control decoder per region | Reject invalid zone, check page, block and partial-block boundaries |
| A permanentlyLockSecurity, MutationResult.alreadyApplied, Types.h MutationEffect | adapt 20,40,51 | Separate authorized permanent operation or explicit refusal | Already set, denied and uncertain postcheck are distinct. ACCEPTED without verified postcheck never suffices |
| A permanentlyEnableRomZone | adapt 20,42,43,46,48,50 | A protects one 32-byte zone. Use the exact page or block and separate write-protection authority | Simulate protection, verify adjacent settings stay unchanged and reject ordinary edits to the protected range |
| A permanentlyFreezeRomZones | adapt 20,42,43,46,50 | A freezes the zone settings. Apply a supported final control lock last, separately from protecting data | At 46 preserve three neighboring nibbles and refuse later protection changes. Reject unsupported freezes and keep add-only pulses simulated |
| H and M DiagnosticCore.h crc32Update | adopt 27 | Pure streaming reflected accumulator separate from wire CRC | Every split of 123456789 agrees |
| H crc32, B crc32 | adapt 27 | Pure buffer checksum and R streaming range, finalize once | CBF43926 for digits, empty zero, unchanged sentinel on fault |
| B/Y readBool, writeBool | adopt 27 | R or W with byte normalization | Read 02 as true, write only 00 or 01 |
| H/Y encodeUint16Le, decodeUint16Le, B/Y readUint16Le, writeUint16Le | adopt 27 | Little-endian codec around R or W | 1234h at 7 gives 34 12 |
| H/Y encodeUint32Le, decodeUint32Le, B/Y readUint32Le, writeUint32Le | adopt 27 | Little-endian codec around R or W | 01020304h starts with 04 |
| H/Y encodeUint64Le, decodeUint64Le, B/Y readUint64Le, writeUint64Le | adopt 27 | Little-endian codec around R or W | Top bit lands in last byte |
| H encodeUint16Be, decodeUint16Be, B readUint16Be, writeUint16Be | adopt 27 | Big-endian codec around R or W | 1234h at 7 gives 12 34 |
| H encodeUint32Be, decodeUint32Be, B readUint32Be, writeUint32Be | adopt 27 | Big-endian codec around R or W | 01020304h starts with 01 |
| H encodeUint64Be, decodeUint64Be, B readUint64Be, writeUint64Be | adopt 27 | Big-endian codec around R or W | Top bit lands in first byte |
| H encodeInt32Le, decodeInt32Le, B/Y readInt32Le, writeInt32Le | adapt 27 | Two's-complement codec around R or W | Minimum ends in 80h |
| H encodeInt64Le, decodeInt64Le, B readInt64Le, writeInt64Le | adapt 27 | Two's-complement codec around R or W | Minus one fills eight FFh bytes |
| H encodeFloatLe, decodeFloatLe, B readFloatLe, writeFloatLe, B/Y readFloat32Le, writeFloat32Le | adapt 27 | Bit-preserving IEEE codec around R or W | Preserve signed zero and NaN bits |
| H encodeDoubleLe, decodeDoubleLe, B readDoubleLe, writeDoubleLe, B/Y readFloat64Le, writeFloat64Le | adapt 27 | Bit-preserving IEEE codec around R or W | Unsupported representation leaves output intact |

## Cooperative owner

The [stage 35 example](prompts/35_consumer-handoff.md) calls the stage 30
parser-free stepJob directly. The owner retains storage, durable backup,
intent, lease and original budget across steps. Recheck after durable
acknowledgement in the owner. Under the borrowed lease, conditional
writeOnce independently compares the driver's final corroborated preimage
before skip or staging (D045). The two checks cover different times.
Use the same read contract for opaque images without a TEDS dependency,
self-queue or second driver.

| Peer declaration | Decision and producer | Owner and reason | Acceptance case |
| --- | --- | --- | --- |
| E Types.h TransferKind, TransferState, TransferResult, AUTOMATIC_REQUEST_ID_FIRST, M corresponding job types | adapt 30,35 | Owner scopes IDs and immutable evidence to session and generation | Duplicate, exhausted and stale IDs never dispatch |
| E/M requestRead, requestWrite, requestFill and requestVerify overloads | adapt 30,35 | Both automatic allocators wrap within the high half of the ID space. Route explicit and generated IDs to the same owner job | Reject zero or a reserved explicit ID. Require a fresh session on exhaustion so old cancellations cannot reach new requests |
| E startRead, E/M requestRead | adapt 35 | stepJob → readOnce | Bound output by completed units, reject replacement |
| E startWrite, E/M requestWrite | adapt 35 | stepJob → conditional writeOnce with expected image | Compare durable intent after restart, stop on drift |
| E/M requestVerifiedWrite | adapt 35 | E verifies after the write pass. M limits this job to one write and read chunk. Use W verification within each admitted unit | A failed first readback prevents the next copy even with budget left |
| E startFill, requestVerifiedFill, E/M requestFill | adapt 35 | Same W job with repeated-byte slice | Preserve adjacent bytes and charge changed units |
| E startVerify, E/M requestVerify | adapt 35 | stepJob → verifyOnce | First mismatch stops without a copy |
| E startUpdate, requestUpdate | adapt 35 | Same W job checks expectation before skip | Drift to intended data still refuses |
| E poll, E/M pollTransfer, M CommandTable.h MAX_TRANSFER_INSTRUCTIONS_PER_POLL and examples/common/DiagnosticCore.h pollStagedTransferToCompletion | adapt 30,35 | E budgets transactions. M clamps a poll to eight instructions. stepJob admits at most one complete physical unit with all required callbacks | Zero budget sends nothing. An oversized budget cannot advance a second unit. Expire a paused job, never pause during a hold |
| E/M tick | adapt 30,35 | Owner clock advances idle scheduling outside the driver | Expire a paused job with no traffic |
| E transferSnapshot, E/M isTransferBusy, getTransferStatus, getTransferProgress | adapt 35 | Passive per-ID progress copy | Snapshot unchanged across wrong-ID polls |
| E cancel, E/M cancelTransfer | adapt 35 | Cancel future units at a safe boundary | During hold finish safe release, retain effects |
| E/M timeoutTransfer, E admit and poll, B validateBlocking and observeClock | adapt 30,35 | E starts its optional transfer timer at first poll. B requires a clock and wait hook. M exposes owner timeout. Use one absolute deadline from admission | Delay the first poll past expiry, stall the clock or time out after dispatch. No late start, revived job or lost effect |
| E takeResult, E/M takeTransferResult, M DiagnosticCore.h takeStagedTerminal | adapt 35 | E offers an ID-checked take. M consumes the pending result without an ID argument. Check identity before the owner's single take | A wrong ID leaves the result available. Reject a second take and overwrite |
| M resumeVerifiedWrite, WAITING_FOR_RECONCILIATION | adapt 35 | After ACCEPTED or INDETERMINATE failure M can promote writeCommit to VERIFIED on a later match while retaining writeStatus. Under D008 use a separate read-only V with fresh authority | Deny wrong ID. Even a match leaves the earlier copy uncertain, with the original error and no replay |

## Specific omissions

| Peer feature | Decision and review | Controlling reason | Refusal case |
| --- | --- | --- | --- |
| E/B/M readCurrentAddress, E startCurrentRead, requestCurrentRead and E/M current, cur | omit 1,27,30 | Implicit pointer bypasses explicit range and ROM selection under R004/R009 | No current read after another client's access |
| E currentAddressKnown, currentAddress, invalidateCurrentAddress, supportsCurrentAddressRead and M SettingsSnapshot pointer | omit 1,15 | Reset and competing selection destroy trust in implicit position under D028 | No pointer restored on reconnect |
| E src/EEPROM24Cxx.cpp Zetta next pointer in poll and observeRead, M src/MB85RC.cpp _wrapAddress | omit 1,14 | Carrying a wrapped page or array position into another call bypasses the explicit span under R004 | End plus one cannot read byte zero |
| M enterSleep, supportsSleepMode, sleepState, SleepState, DiagnosticCore.h sleepStateToStr, sleep, sleep support, sleep enter | omit 1,30 | No baseline sleep transition in the exact profile contract | Unsupported command sends no private opcode |
| M wake, wakeFromSleep, sleepRecoveryUs, sleep wake | omit 1,15,30 | FRAM wake stimulus and delay have no baseline equivalent. D028 recovery is shared | Permit targeted Search ROM resets in probe, never wake or implicitly recover |
| M Config.h highSpeedMasterCode, I2cSpecialTransfer.hsMasterCode | omit 4,45,65 | An I²C high-speed master code has no Dallas slot equivalent. Use the profile's overdrive sequence only | Reject an unsupported speed before traffic. A supported transition sends no I²C preamble |
| E wp input, WriteProtect.h | omit 1,30 | No baseline WP pin readback under the exact profile contract | Unsupported query cannot establish protection |
| E wp setter, Esp32WriteProtect.h | omit 1,30 | D006 reserves GPIO interlocks for firmware | Setter cannot alter pins or permissions |
| M Config.h WriteCommit and docs/DEVICE_REFERENCE.md external WP assumption | omit 1,19,24 | M warns that WP may suppress an acknowledged write. A pin level cannot prove chip protection or stored content under D007/D008 | Reject protected neighbors despite board approval |
| E ACK polling, ackpoll, writeBusyPolls | omit 1,12 | No I²C address ACK, polling slots can violate the mandatory powered interval under R006 | Zero traffic during hold |
| B waitUntilReady | omit 1,19,24 | Elapsed time or presence cannot replace D008 completion and readback | Lost response remains uncertain |
| A BringupCli.h handleReadSecurity byte dump | omit 1,30 | D007 forbids exposing secret regions through diagnostics | No dump on unsupported query |
| A CommandContract.h write-page confirmation alone | omit 1,30 | A checks a literal token. D022 requires independent authority for programming | Matching text without a grant issues zero writes |
| E Eeprom24CxxCli.cpp literal confirm on rw_suite, xfer_demo, stress_mix, randbench, typed_demo and restore | omit 4,30,33 | D022 requires independent authority even with valid syntax and an available backup | Replay each confirmation without a grant. Neither endpoint may dispatch a mutation |
| E/B/M unverified write, fill and E/B optional update verification | omit 1,27,30 | D008 and D034 require completion and readback even if the caller accepts an unverified result | No API flag or CLI alias bypasses W verification |
| E Cli::completeScratch automatic restore after inspection | omit 1,30,33 | D022/D034 require separate restoration authority, durable backup and a fresh expected-state check even after a successful test | Successful inspection alone sends no restore |
| E tools/hil_bench.py Run.finish and restore_commands | omit 1,33,55 | The host can issue uverify to restore a changed window at campaign end. D022 also applies to the host | Finish a successful run with a changed shadow and no restoration grant. Send zero restore commands and retain the backup |
| M Arduino randomBenchAddress, runStress, runStressMix, runReadWriteSuite, stagedDemoAddress and stagedDemoLength, IDF runXferDemo | omit 1,30,33 | Moving scratch work to zero or the array tail, or shortening it to fit, changes the authorized plan under D022/D034 | Use a profile too small for the requested window. Even with a writable fallback range, reject before any wire traffic |
| M Arduino runStress and runStressMix continuing after errors | omit 1,30,33 | D008 bars another iteration after an uncertain write. IDF breaks the loop but still attempts restoration | Lose the first write reply. Keep the primary cause, debit, uncertain extent and backup. No further writes or restore |
| M Arduino runTransferDemo, runTypedDemo and IDF runXferDemo continuing after a failed transfer | omit 4,30,33 | D008 and D034 bar subsequent writes, fills and restoration on unresolved effects | Lose the first write reply. Stop the job, preserve the debit and backup, and send no next command |
| M IDF runSelfTest, runStress, runStressMix, runRwSuite, runRandBench and runTypedDemo, Arduino runRandomBench restoration after a failed write | omit 1,30,33 | D008 and D034 bar further mutation on an unresolved effect | Retain backup on lost reply, no restore dispatch |
| M Arduino runSelfTest and runReadWriteSuite continuing after failed backup | omit 1,30,33 | D034 bars the whole job when any required preimage is missing. A default buffer cannot replace it | Fail the last backup read and verify zero staging across all ranges |
| M Arduino runSelfTest and runStressMix embedded recover | omit 1,30,33 | D028 recovery resets a shared line and requires separate owner action | End a test with failed health without an automatic recovery reset |

## Console and example matrix

Resolve command names against A `examples/common/CommandContract.h`
(COMMAND_CATALOG and dispatch) and BringupCli.h, E
`examples/common/Eeprom24CxxCli.cpp` (canonicalCommand, Cli::printHelp, Cli::processCommand and Cli::advance),
M `tools/_contract_data.py` MANDATORY_COMMANDS and both main.cpp
handlers below. File basenames in this section default to `examples/common/`.
Arduino means `examples/01_basic_bringup_cli/main.cpp`. IDF means
`examples/esp_idf/basic/main/main.cpp` for A/E and
`examples/espidf_basic/main/main.cpp` for M, including in the omissions.
Use [CLI_CONTRACT](prompts/CLI_CONTRACT.md) for all rows. Stage 30 owns
findCommand, stepJob and emitResult shared by the shells. Stage 33 checks
transcripts independently, 34 reviews the packed route. Commands in the
omission table stay refused in every local shell. A's multi-device
registrations cover help, status, presence, probe, serial, read-eeprom,
recover and shutdown. Its other commands are single-device only.
M's handleHighSpeedCommand and handleSleepCommand
report support on both platforms. Arduino refuses transitions, while
IDF dispatches them and follows successful wake with delay, tick and
recover.

| Peer command or file | Decision and producer | Owner and reason | Acceptance case |
| --- | --- | --- | --- |
| A/E/M help, E/M ?, E quickstart, topic and command help | adapt 30 | findCommand shares arity, risk, scope and aliases with help | Reject collisions, wrong form and extra arguments |
| A CommandContract.h CommandSpec, CommandRisk, CommandForm, CommandRegistration and dispatch | adapt 30 | findCommand resolves a single catalogue for allowed routes and permissions | Reject invalid registration, missing wire and a single-device setter in a multi-device command |
| E Eeprom24CxxCli.h Platform, Cli::setup, tick | adapt 30–32 | Shell supplies outputReady and owner clock, holds context through completion | Blocked output cannot pause deadlines or allow reconfiguration with retained backup |
| A BoundedCli.h, E Cli::feed, discardInput, processCommand, M CliShell.h readLine | adapt 30 | Bounded parser drains invalid lines | Oversize, overflow, backspace and reconnect cannot form a write |
| E color, M CliStyle.h printHelpHeader, printHelpSection, printHelpItem, printPrompt | adapt 30 | Human ANSI and plain views share data | Cyan heading, green sections, 32-column names, plain capture free of escapes |
| E/M verbose, A StatusText.h printStatus and printWriteResult | adapt 30 | Bounded human detail outside core | No secret, raw control or framing injection |
| M BuildConfig.h LOG_LEVEL, Log.h LOGE, LOGW, LOGI | adapt 30,32 | Bound Arduino example logging separately from runtime verbosity | Reject an invalid level. Disabling logs must preserve terminal records and leave the core silent |
| E/M version, ver, E Cli::printVersion, M Arduino printVersionInfo and IDF handleCommand, A IDF app_main build banner | adapt 29,30 | emitResult takes the package version from Version.h and identity from SourceRevision.h | Distinguish prerelease, unverified build and different commit |
| A status, E health, drv, state, online, M drv | adapt 30 | Driver health and last error stay passive | E status instead means progress, reject ambiguous alias |
| E Cli::printHealth, M Arduino printDriverHealth and CliStyle.h successRateColor, zeroGoodColor, nonZeroGoodColor | adapt 30 | Display successes over tracked successes plus failures, separate from transfer counts. E shows n/a before the first attempt, M prints zero percent | Report unavailable on zero or saturated totals. One successful call spanning several transfers counts once |
| E/M cfg, settings, E snapshot (M IDF groups with drv via printDrv) | adapt 30 | Separate staged settings from getSettings | Rejected stage leaves active binding intact |
| E diag | adopt 30 | Combine build, bus, console and health passively | No added attempts |
| E bus | adapt 30 | Show owner route and line capability | No reconfiguration or implied authority |
| A presence, E HostPresence.h | adapt 30 | Separate A connector hint and E console connection filter | Host readiness cannot prove target |
| E/M scan, M I2cScanner.h | adapt 30 | Bounded Search inventory replaces address sweep | Exhausted caller storage reports incomplete results |
| E discover, detect | adapt 30 | E narrows the address sweep to the EEPROM range. ROM discovery never assigns a target | Ambiguous family remains inventory only |
| E Cli::printConfiguredBanks, printDetectionSummary | adapt 10,30,33 | Compare configured route and ROM with observed inventory. Bank aliases have no 1-Wire equivalent | Distinguish absent target, unfinished search, unexpected ROM and fault. No binding change |
| E addr | adapt 30 | Stage explicit full ROM and route | Reject selection by scan index |
| E model, E/M variants | adapt 30,64 | Registry-backed profile selection while idle | Disabled profile absent and explicit request fails |
| E bind | adopt 30 | Call passive Driver binding | No traffic until initialization |
| E begin, init with optional address | adapt 30 | E shell calls bind then recover. Resolve explicit ROM and route before Driver::begin | A retained backup bars retargeting. Stale generation refuses before traffic |
| E end, unbind, A shutdown | adapt 30 | Stop safely per route or all | No early teardown during hold |
| A/E/M probe | adapt 30 | Driver::probe only | Other responder cannot mask loss |
| E probe with address, Eeprom24CxxCli.h Platform::probeAddress | adapt 11,30 | Use Bus::checkTarget for an explicit full ROM without changing the configured target | An absent requested ROM leaves the original binding and health intact |
| A/E/M recover | adapt 30 | Require explicit D028 action | No copy or implicit restoration |
| E/M iface_reset, M DiagnosticCore.h resetAndRebind | adapt 30–32 | Owner checks shared resource before reset and verifies configuration and target afterwards | Uncertain power bars reset, failed reset bars reuse |
| E BusRecovery.h recoverOpenDrainBus, Esp32BusRecovery.h recoverEsp32Bus, M I2cTransport.h interfaceReset | adapt 9,15,31,32 | E uses up to nine clocks then START and STOP. M sends nine clocks and STOP. Use bounded line release and the 1-Wire reset sequence under D028 | A stuck line fails distinctly from absence. No I²C recovery clocks on the 1-Wire line |
| A manufacturer, serial, M id, idraw | adapt 30 | Private ROM bytes and decoded CRC evidence | Distinguish observed, configured and unavailable fields |
| E/M size, E geometry, timing | adapt 30 | Show passive region, unit, timing and limits from the same profile | Distinguish staged and active geometry without a read |
| E page | adapt 14,30 | nextUnit supplies physical start, offset and remaining extent instead of bank and pointer encoding | Check last ordinary byte and nonzero origin. Refuse out-of-range input without traffic |
| A status (StatusText.h activeSpeed and speedKnown), M hs, hs support | adapt 30 | Query eligible and active modes | No transition on query |
| M hs enter, hs exit, A speed high or standard (handleSpeed) | adapt 45,65 | Use Bus transition with backend admission | Reject stale line evidence, invalidate selection on failure |
| E timeout, deadline | adapt 30 | Stage bounded callback and whole-job budgets | Refuse disabled deadline or mid-job extension |
| E limits | adapt 30 | Cap sizes at actual backend capacity | Oversize refused before call |
| E offline | adapt 30 | Stage reviewed health threshold | No silent clearing of failures |
| E writecycle | adapt 30 | Display profile timing only under D033 | Refuse override even if requested by operator |
| A read-eeprom, E/M read, dump, hexdump, E readbyte | adapt 30 | R with bounded hex and ASCII output | Partial reply shows valid prefix only |
| E/M text | adapt 30 | Escape nonprinting bytes from R | Embedded terminal escape is harmless |
| E/M strings | adapt 30 | Stream bounded printable runs | Match spans chunk boundary without leaking adjacent region |
| E/M crc | adopt 30 | Stage 27 range CRC32 | Check split reads and expired last chunk |
| E/M verify | adapt 30 | V without writes | First mismatch offset and zero attempts |
| A rom-zone | adapt 17,30 | protection queries safe fields | Unavailable status reported, setter rejected |
| A security-locked, read-security | adapt 30,40,51 | lock status only, with exact authorization | Refuse unsupported query before read |
| E progress, status, job | adapt 30 | Passive owner progress, including the last transfer when idle | Inspect a partial job without advancing or consuming it |
| E result, job result, Cli::printJobResult | adapt 30 | Retain terminal evidence after the owner's single take. Bare result also shows progress in E | Repeated display cannot consume another result. Missing or old session never claims success |
| E job auto, job step | adapt 30,35 | Same stepJob by request ID | One budget advances at most one unit, paused deadline holds |
| E stop, cancel, job cancel, job timeout | adapt 30 | Terminal transition at safe boundary | Stale command cannot revive or undo work |
| E hilmark | adapt 30,33 | emitResult frames boot, session, version and sequence | Echo cannot complete command, lost mutating reply remains unresolved |
| E stats, stats reset | adapt 30 | E resets jobs and available adapter counters. Use idle display baselines for both | Reset preserves health, wear and durable history |
| E xfer_stats, TransportDiagnostics.h | adapt 30–32 | Physical attempts by kind, bytes, errors and time | One logical read may span multiple physical attempts |
| E xfer_assert | adapt 30 | Compare exact passive counters | Reject saturation, missing sample and mixed epochs |
| E xfer_reset, xfer_stats reset | adapt 30 | Idle display baseline only | Refuse during campaign |
| E console, ConsoleOutput.h append and drain, A CliOutput.h, ArduinoCliOutput.h | adapt 30–32 | Bound queues and drain work independently of hold | Report loss, truncation, timeout, high water and unknown RX loss |
| E/M heap | adapt 30–32 | Shell callback for named pool | Free, minimum and largest in bytes, absent marked unavailable |
| E stress | adopt 30 | Rotate paired reads only | Stop on disagreement or finite limit, zero writes |
| E watch | adopt 30 | Sample fixed authorized range | Stop on disconnect or expiry |
| E selftest, selfcheck | adapt 30 | Corroborated full ordinary map and CRC32 | Exclude controls, fail incomplete coverage or cleanup |
| M IDF preview of write, fill, selftest, rw_suite, xfer_demo, stress, stress_mix, randbench, typed_demo | adapt 30,33 | Show a passive plan separately from maintenance. M Arduino can execute these bare forms | Compare both shells, preview never dispatches or authorizes |
| M IDF write!, fill!, selftest!, rw_suite!, xfer_demo!, stress!, stress_mix!, randbench!, typed_demo! | adapt 30,33,34 | Route the functions below only through authorized maintenance. Reject punctuation shortcuts under D022/D034 | Test every spelling without a grant. Neither bare nor confirmed forms may mutate |
| A write-page, E/M write, E writebyte, wverify | adapt 30 | Maintenance W job with explicit slice | Deny before staging if backup or whole-unit grant missing |
| E update, uverify | adapt 30 | Same conditional W job | Unexpected equality after drift refuses |
| E/M fill, E fillverify | adapt 30 | Same job with fill byte | Stop at expired per-unit reservation |
| E scratch | adapt 30 | Show retained backup status safely | Survives disconnect, no raw image |
| E restore, M DiagnosticCore.h restoreVerified | adapt 30,33 | Separately authorized W uses backup as intent and last verified state as expectation | Drift preserves backup and primary failure |
| M stress | adapt 30,33 | Separate maintenance write/read loop | Reject via read-only stress, bound per-byte wear |
| M selftest, both runSelfTest handlers | adapt 30,33 | Separate maintenance job. IDF tests byte zero. Arduino also touches blocks at 10h and 20h and both array ends. Use explicit addresses for boundary checks | Read-only selftest never reaches it. Refuse missing tail authority before touching byte zero. Count repeated edits of the first unit |
| E rw_suite, Cli::scheduleScratch and completeScratch | adapt 30,33 | Plan pattern, read, fill, verify and changed and equal updates through W, R and V | Verify the whole window and zero copies for the equal update. Keep the backup on fault |
| M rw_suite, Arduino runReadWriteSuite and IDF runRwSuite | adapt 30,33 | Arduino covers scratch, fill and tail ranges. IDF backs up one window before write, verify and fill. Preflight the union of complete affected units | Deny just the tail and expect no staging anywhere. Fail the IDF backup and require no writes. Preserve disjoint effects on interruption |
| E xfer_demo, Cli::checkScratchAdmission and checkScratchRetainedResult, M Arduino runTransferDemo and IDF runXferDemo | adapt 30,33 | Exercise staged read, write, verify and fill through stepJob | Check zero and excessive budgets and backpressure. Pending result blocks admission. A wrong-ID take leaves output and result intact without traffic. Take once with the right ID |
| E typed_demo, M Arduino runTypedDemo and IDF runTypedDemo | adapt 30,33 | E checks two layouts. M Arduino uses Y, IDF writes fixed bytes. Exercise stage 27 codecs via W in both shells | Compare with independent bytes, including both byte orders. Refuse an end crossing before traffic |
| E stress_mix, Cli::scheduleScratch | adapt 30,33 | Keep writes, reads, fills, verification, changed and equal updates and a neutral probe. Use explicit positions for pointer cases | Check per-operation totals and timing, including a zero-copy skip |
| M stress_mix, both runStressMix handlers | adapt 30,33 | Arduino mixes byte, block, fill, identity and settings calls. IDF verifies a shadow after each fill or byte edit. Use addressed reads and leave recovery separate | Stop at the first discrepancy, preserve all debits and check unaffected bytes |
| E randbench, M Arduino runRandomBench and IDF runRandBench | adapt 30,33 | Seeded plan with independent shadow. Cover separate write and read passes and immediate readback | Compare operation counts, timings and final window. Detect collateral corruption before authorized restore |

For every maintenance row require both endpoints to check the immutable plan,
generation, deadline, private authority, verified durable backup and per-unit
cycle budget. Persist outside the synchronous call. Never start the next unit
on uncertain effect. Separate primary, cleanup and restoration outcomes.

| Peer example | Decision and producer | Owner and reason | Acceptance case |
| --- | --- | --- | --- |
| A/E/M examples/01_basic_bringup_cli/main.cpp (setup, loop) | adapt 32,37 | Arduino thin shell over common CLI | Link S3 and S2 with one backend and compare transcripts |
| A examples/02_multi_device_cli/main.cpp, WireInstance.h WireArbiter and WorkArbiter | adapt 30,32,35 | One serialized owner schedules commands and bounded background work | Exercise two ROMs and separate lines, no cross-health or starvation |
| A BringupCli.h step, WireInstance.h HotPlugPolicy::nextAction, resetTiming, notePresenceSample | adapt 15,30,35 | Owner debounces hints and schedules probes. A can schedule recovery, D028 requires explicit recovery here | Restart cadence after a long pause. No reset from a connector hint alone |
| A WireInstance.h noteProbe, automaticBlocked, recoveryPending, StatusText.h printInstanceStatus | adapt 15,30,35 | Owner distinguishes pending recovery from current identity and reports why automatic work stopped | Terminal fault blocks background work. Passive display and a positive hint cannot restore trust |
| A WireInstance.h noteRecovery, noteSerial, IdentityObservation | adapt 15,35 | Owner compares fresh ROM and generation after recovery before reuse | Replace during queued work, reject stale results even on same-ROM reconnect |
| A WireInstance.h start, shutdown, completeShutdown | adapt 8,31,32 | Unwind only acquired resources in reverse order, keeping the backend alive until safe | Failed startup releases once. Refuse teardown while a mandatory hold remains |
| A/E/M BoardConfig.h | adopt 31,32 | Example-local pins and serial settings | Change board without changing portable headers |
| A/E BoardConfig.h pin assertions, A src/platform/esp32/Esp32Transport.cpp _pinNumbersInRange | adapt 31,32 | Each backend validates its board pins before configuration | Reject invalid or conflicting data, power and detect pins before I/O, including collisions across lines |
| A platform/esp32/Esp32Transport.h Esp32TransportConfig.presencePin and presenceActiveHigh, _readPresence | adapt 31,32 | Keep optional connector polarity with the board | Exercise both polarities, disabled input and sample failure independently of reset presence |
| A/E examples/esp_idf/basic/main/main.cpp, M examples/espidf_basic/main/main.cpp (app_main) | adapt 31,36 | IDF shell uses same parser and bounded output | Link pinned configurations, compare help and failure replies |
| A IDF configureConsole and readChar, M IDF app_main | adapt 31,36 | A sets up nonblocking input before CLI startup. M blocks on fgets. Keep owner deadlines independent of input | Fail setup before CLI start. Preserve the first byte and resume after an empty read. An idle console cannot stall expiry |
| E both main.cpp initializeConsole, Arduino consoleEvent and loop, IDF checkConsoleInput | adapt 31,32,36,37 | Give each console one owner. E uses S3 USB Serial/JTAG and S2 Arduino CDC with reboot disabled or IDF UART0 | Reject competing SDK defaults. On overflow, framing loss or reconnect discard queued fragments and require a fresh command. Test loss just before end of line |
| E IdfTransportHelpers.h, RtosTimeout.h, M IdfI2cTransport.h | adapt 31 | Borrowed IDF callbacks and checked clock conversion | Tick rounding and late callback cannot overrun borrowed storage |
| E IdfTransportHelpers.h IdfResultMapper::transaction, M IdfI2cTransport.h ResultMapper::mapI2cFailureCommit | adapt 6,31,36 | Provider records SDK cause separately from dispatch and possible effect | Contrast a rejected argument with timeout after submission. Never infer the failing byte from a generic NACK |
| E WireTransportHelpers.h WireTransport::Timeout, M I2cTransport.h ScopedWireTimeout | adapt 6,32,37 | Arduino owns resources and restores temporary timeout settings under the lease | Fail setup and each callback. Verify the original setting, bounded lock time and one cleanup per acquisition |
| E WireTransportHelpers.h discardWireTx and WireTransport::discard | adapt 6,32,37 | E flushes a short staged write, reports NOT_COMMITTED and clears readiness. Distinguish payload from cleanup traffic | Compare missing storage with a discarded prefix. Count zero or one cleanup probe respectively in E. Require evidence of no dispatch before reporting an unsent trigger here |
| M I2cTransport.h wireWrite and closeTransmission | adapt 6,32,37 | Closing can send a buffered prefix. Preserve the primary error, exact known counts and any possible trigger under D008 | A successful close after a short TX can still leave INDETERMINATE. No fallback or replay |
| M I2cTransport.h WireContext.resetSafe and interfaceReset | adapt 8,32,37 | A possibly held legacy mutex bars reset. Quarantine a backend that cannot prove release | Refuse reset and rebind after failed cleanup. Keep the borrowed context alive until safe |
| A platform/esp32/Esp32Transport.h Esp32TransportConfig, begin, descriptor, isInitialized, end and Transport.h BACKEND_NOT_INITIALIZED_DETAIL | adapt 31,32 | Opt-in backends borrow resources and invalidate descriptors on shutdown | Reject repeated begin. As in A test/test_bus.cpp assertStaleResult, a stale descriptor reports a distinct error with zero dispatch |
| A src/platform/esp32/Esp32Transport.cpp _transfer and _releaseTimingLock | adapt 31,32,36,37 | Re-derive cycle guards and PM lock lifetime per provider | Lock failure before slots, balanced release on fault, inspect linked code |

## Tests, collectors and tools

Paths under test/ and tools/ are relative to each pin. For E, a suite
name such as detection denotes `test/test_detection/test_detection.cpp`.
For A, test names denote `test/test_NAME.cpp`. Python tool basenames
below have suffix .py. Require registered executions and independent
expected frames, never a successful collection of zero tests.

| Peer path or symbol | Decision and producer | Owner and reason | Acceptance case |
| --- | --- | --- | --- |
| A test/COVERAGE_MATRIX.md, E docs/audit-2026-09-26.md | adopt 4,26,34 | Link coverage to executable tests and review rows | Challenge a claimed behavior missing a negative case |
| A test/support/ScriptedTransport, ExpectedFrames.h, TestBuilders.h, TestAccess.h, E core, M test/test_basic.cpp fakeWrite, fakeWriteRead, fakeSpecial, fakeNowMs | adapt 7,25 | One tests/support fake and independent trace oracle | Reject wrong order, extra calls, stale clock and short transfers |
| A status_and_contract, bus | adapt 5–9 | Native status, callback and session tests | Reject bad counts and duplicate release |
| A bus test_address_claims_and_transactional_rebind, lifecycle test_address_claims_are_per_bus_and_transactional | adapt 8,15,35 | Exercise competing owners separately from physical uniqueness | A failed move to a claimed target preserves both bindings. Ending one frees only its own claim |
| A lifecycle, health_state, multi_device, E detection | adapt 11,15 | Native replacement and reset tests | Repeat shared and independent walkthroughs |
| M test/test_basic.cpp test_semantic_recover_failure_does_not_create_admission_latch and test_offline_health_is_diagnostic_and_does_not_gate_owner_write | adapt 15,26 | Apply D028 to the same failures in the public client | Force OFFLINE then return a successful transfer with the wrong identity. Neither step permits an ordinary write |
| A src/AT21CS.cpp incrementSaturating, E src/EEPROM24Cxx.cpp increment, M test/test_basic.cpp test_lifetime_counters_wrap_and_consecutive_failures_saturate | adapt 15,30 | A/E saturate totals. M wraps totals but saturates the failure streak. Driver and console must agree on overflow and availability | Cross the counter limit while offline. No accidental recovery or misleading success rate |
| A reads_identity_speed, E core synchronousReadContracts | adapt 16,22,45 | Profile and mode tests | Remove target mid-read and refuse disabled transition |
| A eeprom_writes, E core writeEvidenceAndNoReplay, M test_write_detailed_reports_failed_chunk_and_accepted_prefix in test/test_basic.cpp | adapt 19,24,25 | Native fault matrix tracks physical effects | Inject each callback fault and second-unit timeout |
| A security, rom_and_freeze | adapt 17,20,40,42,43,46,48,50,51 | Dedicated protected path tests | Denial and uncertain postcheck never become successful lock |
| E helpers, core updateSkipsAndVerification, M test/test_basic.cpp | adapt 27,28 | External helper vectors and prefix tests | Recheck unaligned formats, equal skips and mismatch |
| E core requestIdentityAndStaleActions, M test/test_basic.cpp staged transfers | adapt 30,35 | Example job tests | Reject stale cancellation, take once after disconnect |
| M test/test_basic.cpp test_transfer_fill_clamps_high_instruction_budget and test_fill_detailed_reports_failed_chunk_and_accepted_prefix | adapt 27,30,35 | Check synchronous and stepped fills against the same physical unit plan | With a poll budget of 255, check at most one admitted unit. Fail the next copy and compare the verified prefix and uncertain neighbors on both paths |
| M test/test_basic.cpp test_ambiguous_write_waits_zero_io_then_resumes_verify_only_no_replay | adapt 35 | Reconcile only after safe release and new authority | Poll repeatedly without I/O while unresolved. Use V after authorization, never reissue the write or erase its timeout |
| A example_cli, bringup_cli, example_policy, E cli, test/support/CliFixture.h | adopt 30 | Host shell tests | Reject malformed destructive lines and route confusion |
| E console, diagnostics, transport, A esp32_transport, M test/stubs/Arduino.h and Wire.h | adapt 30–32 | Simulated shell and provider tests stay outside core | Backpressure, short I/O, lost host and timer faults |
| E transport main, M test/test_basic.cpp test_example_transport_maps_wire_errors and test_example_transport_short_staging_restores_callback_timeout | adapt 32,37 | Replay the separate short TX paths above against the provider | Inspect payload, cleanup traffic, timeout restoration and uncertain extent independently |
| M test/test_basic.cpp test_example_transport_refuses_reset_with_a_possibly_held_legacy_mutex and test_example_bus_reset_bounds_stuck_lines_and_detaches_wire | adapt 8,32,37 | Test resource release separately from line recovery | Prohibit reset until ownership is safe, then bound a stuck line and keep the original failure |
| E transport main, M test/test_basic.cpp test_idf_transport_maps_error_codes_and_memory_write_commit | adapt 31,36 | Test the IDF error mapping without hardware | Distinguish invalid input, generic rejection and a possibly dispatched copy |
| A esp32_transport test_esp32_public_begin_end_and_presence_paths and test_esp32_timing_profiles_and_pin_ranges_are_exact | adapt 31,32,36,37 | Exercise actual descriptor setup and board validation with simulated inputs | Confirm polarity inversion and pin refusal, then check an ended backend cannot supply a valid sample |
| A test/test_main.cpp, unity_config.h, E test/test_custom_runner.py, M test/test_basic.cpp | adapt 2,28 | Register native suites in CTest and host entry point | Propagate failing case, reject empty discovery |
| A test/consumer/core_only/main.cpp, E test/core_no_arduino/compile_main.cpp, M test/test_public_contracts.cpp | adopt 26,28,29 | Public-only compile and packed client | No SDK, internal include or TEDS, assert ownership traits |
| A test/consumer/phy_smoke/arduino and idf | adapt 31,32 | Separate opt-in clean consumers | Inspect provider linkage and teardown paths |
| E test/cli_host/main.cpp and tools/test_cli_transcript | adopt 30,33 | Run real native parser against independent host checker | Truncated terminal record fails even with prompt |
| A/M tools/check_cli_contract, M tools/_contract_data | adapt 30,34 | Check help, dispatch and risk against contract | Remove alias handler or change permission |
| A tools/check_cli_contract check_native_source_filters and check_platformio | adapt 29,32,37 | Check inherited PlatformIO source filters and actual single and multi-device build inputs | Inject a second main, an IDF example or a backend into a core-only build. Reject each separately |
| A/M tools/check_idf_example_contract, A check_console, check_shell and tools/test_check_idf_example_contract test_nonblocking_console_paths | adapt 31,36 | Check shell, defaults and component dependencies | Reject wrong backend, blocking input or startup before successful console setup |
| A/M tools/check_core_timing_guard, E tools/check_contracts | adapt 2,6,38 | Extend check_portable_includes and timing boundary | Inject SDK include and hidden wait in core |
| A tools/check_core_timing_guard check_transport_guards and check_idf_component | adapt 29,31,32 | Verify provider selection and component registration against the portable source list | Reject a runtime stub, duplicate registration or loss of the public C++17 requirement |
| E tools/check_contracts main | adapt 2,28,31 | Check allocation, logging and framework dependencies at their actual boundaries | Inject heap use or serial output in portable code and an Arduino dependency in the IDF shell |
| A tools/check_no_production_placeholders | adapt 2,38 | Production source guard | Synthetic stub fails, real code passes |
| A tools/check_docs check_links, check_versions and check_doxygen | adapt 2,29,60 | check_repository.py and Doxygen verify links, metadata and public surface | Break example link, change one version or drop member docs |
| A tools/check_docs check_public_symbols and tools/check_core_timing_guard FORBIDDEN_V1_PUBLIC_PATTERNS | adapt 2,26,60 | Compare installed declarations with current guidance and keep retired names in migration notes | Fail a missing public declaration or an obsolete example even when Doxygen succeeds |
| A tools/check_docs check_safety_guidance | adapt 2,20,60 | Check public headers and guides for permanent effects, replay risk and operation without a connector indicator | Remove one warning or make a detect pin mandatory in the guide. Reject each fixture |
| A tools/check_docs check_idf_guide and check_examples | adapt 31,32,38,60 | Compare documented boards, settings, cadence and timing claims to the examples and actual evidence | Fail a changed pin or a physical claim supported only by a link result |
| A tools/check_docs check_artifacts | adapt 2,38 | Check permitted local source digests and obsolete paths offline under D013 | Reject a changed reference or retired artifact. Keep restricted originals outside the checkout |
| A tools/check_esp32_iram_sections | adapt 31,32,36,37 | Inspect objects and linked ELF for required symbols, helpers, callees, literals and PM references | Fail missing symbol or misplaced code and wrong PM dependency |
| E docs/reference/acquire_references, acquire_sources, update_checksums | adapt 2,3 | Maintainer provenance register and authorized private capture only under D013 | No build fetch, separate changed edition and retain notices |
| E tools/check_reference_archive | adapt 2,38 | Offline path and hash guard for permitted inventory | Missing path or changed digest fails |
| E/M tools/hil_runner, test_hil_runner | adapt 33 | Independent framed parser, dry run and replay | Duplicate, partial, reset or out-of-order record fails without hardware |
| E hil_runner Session.write and run_plan, M hil_runner SerialSession.command and main | adapt 33 | A short outbound write can leave a command waiting for a newline. Stop sending on lost framing and preserve the original error and possible effect under D008 | Truncate a mutation with a stale prompt queued. Accept no success and send no further bytes, including newline, marker, retry, cancellation or restore |
| E test_hil_runner test_preflight_failure_never_cancels_foreign_work | adopt 33 | Under D006 the runner may act only on its own session and request | Return another owner's active job at preflight. Reject the plan without sending cancel, reset, restore or any further command |
| E hil_runner main and hil_bench open_serial (--dtr), M hil_runner SerialSession._open_serial | adapt 33,55 | Live runner validates the grant, port and board-specific modem line policy before opening | Simulate control-line setup before open. No implicit reset, discovery or port access during replay |
| M hil_runner --reset, SerialSession.reset and _reopen_until | adapt 33,55 | Separate authorized board reset before a run from iface_reset and wire recovery. Require safe power release and bounded reopen | Refuse during a hold or on missing authority. Require a fresh boot and handshake. A runtime reconnect ends observation |
| E tools/hil_identity, test_hil_identity, M hil_runner detect_profile | adapt 33 | Require exact image, full commit, target, protocol and capability handshake | Prefix, stale boot or wrong profile rejected |
| E tools/hil_guards, test_hil_guards | adopt 33 | Passive refusal plan | Reject success or counter change on invalid range |
| E tools/test_hil_transfer, hil_runner validate_transfer_record | adapt 33 | Check operation and physical-unit evidence independently | Forged verified count or missing uncertain span fails |
| E hil_runner build_plan, run_plan, validate_stage_records | adapt 33,55 | Finite read-only preflight and final whole-image check. Separate any authorized scratch plan and its independent comparison | Missing stage, altered neighbor or mismatch with the durable backup after authorized restoration fails the run |
| E hil_runner durable_write and run_plan, E Cli::abortScratch | adapt 33,35,55 | E's CLI backup lives in RAM. Its host flushes the preimage to disk and checks it before programming. The owner must retain whole units and intent across restart | Remove or alter the saved image before a step. Refuse dispatch and retain the pending operation without implicit restoration |
| M hil_runner make_functional_steps, profile_command and payload_failure_reason | adapt 33,55 | Even without optional stress, M schedules recovery, mode commands and mutating demos. Split by authority and validate each terminal payload | Generate both platform plans with stress off. No implicit mutations or recovery in observation. A missing comparison or restore result fails an authorized run |
| M tools/test_hil_health_snapshot, hil_runner health_failure_reason | adapt 33 | Require complete telemetry for both shells | Missing or duplicated counter invalidates sample |
| E hil_runner qualification_context, M hil_runner strict_failure_reasons and parser_self_test | adapt 33 | Compare framework, capacity, transfer limits, health and heap with the declared run | Reject wrong SDK, changed limits, missing heap sample or reset. A dry run fails a required-live check |
| E tools/hil_artifacts collect_provenance, render_markdown, test_hil_artifacts, M hil_runner write_json, write_markdown | adapt 33,55 | Bind effective options, runner revision and baseline digest to private evidence and redacted reports | Reject stale artifacts. Keep raw target data and private identifiers out of summaries |
| E hil_runner checkpoint_report, RotatingLog, run_soak, M hil_runner SoakSummary | adapt 33,55 | Bound logs and timing aggregates per command. Retain the slowest operation and completion evidence | Interrupt a long run. Preserve an incomplete checkpoint. Storage exhaustion or missing required intervals cannot pass |
| E tools/hil_bench run_bench, test_hil_bench | adapt 33,55 | Benchmark scans, full reads, selftest and stress against the known image on the native fake | Compare timings and byte counts, reject drift and prove zero writes without maintenance |
| E hil_bench bench_programming, guard_programming, write_evidence | adapt 33,55,57,58 | Under separate authority test patterns, crossing writes, updates and scratch suites against a durable whole-unit backup | Expect zero copies on equality, one for one changed unit. Reject a changed neighbor or incomplete evidence, retain the backup |
| E hil_bench run_procedures, proc_stepping, proc_stop | adapt 30,33 | Drive stepJob on the native fake. Count admitted units separately from callbacks | No transfer on zero budget, at most one unit per step and no traffic after terminal stop |
| E hil_bench proc_cancel, proc_deadline, check_retained, restore_retained | adapt 33,35 | Exercise cancellation and expiry between units with durable state | Preserve the prior debit and result. Late steps cannot program. Restoration requires separate authority and an unchanged expected image |
| E hil_bench proc_timed, proc_tight_timeout | adapt 33,55 | Test short callback limits and deadlines on both profiles, including the optional fillverify branch in simulation | Reject timing overrides and budgets shorter than the hold. A smaller transfer limit cannot split a powered interval |
| E hil_bench proc_update | adapt 33 | Compare conditional W with equal and changed input on the fake | Check exact attempts and complete image. Refuse a stale expected unit before a skip |
| E hil_bench proc_coverage | adapt 33 | Compare byte, verify, CRC, page, watch and text replies against independent expected bytes | Fail wrong mismatch offset, incorrect last unit or missing sample. Require separate authority for test data writes |
| E hil_bench proc_recovery, proc_absent | adapt 33,55 | Exercise explicit D028 recovery and absent-target health on the fake | Another responder cannot mask absence. OFFLINE refuses reads. Verify the unchanged array after successful reinitialization |
| E hil_bench proc_alt_model (--alt-model), test_hil_bench test_procedures_with_window_alternative_profile_and_tight_timeout | adapt 33,64 | E rebinds a same-capacity model for selftest and optionally crossing wverify. Use distinct fixtures with independently established profiles under D031 | Reject substitution by capacity alone before memory traffic. A backup or grant cannot follow a new binding |
| E tools/hil_bench run_timeouts without scratch window | adapt 33,55 | Sweep admitted timeouts for selftest and read-only stress, tracking health and physical failures separately | Record each timeout, check the original setting after the sweep and assert zero writes |
| E tools/hil_bench run_timeouts with run.window, test_hil_bench test_timeout_sweep_restores_the_original_timeout | adapt 33,55,57,58 | Each setting also requests fillverify. Exercise conditional W offline at 33 and require separately authorized maintenance for live use | Refuse missing backup, whole-unit permission, wear reserve or hold time. On uncertainty stop without retry or automatic restore |
| E tools/hil_flash, test_hil_flash | adapt 55 | Standalone dry run or separately authorized flash | Reject implicit port, wrong image and absent grant, propagate failure |
| E hil_runner run_soak, M hil_runner make_soak_steps and run_soak | adapt 33,55,56,58 | Bound paced observations and compare original whole array under D022 | Missing sample, drift or loss fails, zero writes and recovery calls |
| E hil_bench run_soak, M make_functional_steps and mutating soak steps | adapt 33,55,57,58,59 | Test admission offline, require separate per-unit wear ledger for private maintenance | Exhaust budget or interrupt before restore, retain unresolved attempt |

A has no tools/hil_runner.py. E's collector checks payload and stage
records beyond its hilmark echo. M's make_soak_steps schedules
recover, rw_suite, xfer_demo and randbench. Its profile_command adds
`!` to those three tests on IDF. See test_hil_runner.py
test_generated_idf_confirmed_plans_require_complete_diagnostics. The
MANDATORY_COMMANDS list alone misses this distinction. Exclude recovery under D028
and all three mutation routes under D022 from observation, even if a
report calls them soak. Keep parser replay, live observation and authorized
programming separate in [assurance evidence](prompts/ASSURANCE.md).
Under [D054](decisions.md#hardware-qualification), carry the runner and
protocol cases from 33 and 55 into the [offline rehearsal](prompts/66_hil-rehearsal.md).
The rows naming 56–59 refer to evidence and review within the
[attended campaign](prompts/67_hil.md).

## Template, distribution and release

T's examples/common/Tmp1x2Cli.cpp uses cyan command text, green
section labels and a 32-character column. E retains this styling and
the common CLI split. See also M CliStyle.h in the console rows.
E splits dependency pins and adds EEPROM operations, guard scripts and a
bench runner. A and M independently illustrate component-oriented builds.
Use [D012, D013 and D025](decisions.md) for the differences below.
A missing template file is recorded here even when its function lives
elsewhere. Keep local project conventions unless a named producer changes them.

| Tree and path | Decision and producer | Owner and reason | Acceptance case |
| --- | --- | --- | --- |
| A .clang-format only | adapt 1,2 | Preserve local four-space C++ layout and portable includes. A uses two spaces and prioritizes SDK headers | Review headers and strict native build without mass reformat |
| A .editorconfig only | adapt 1,2 | Local attributes and checker enforce LF, final newline and whitespace even in Markdown | Trailing whitespace or CRLF consumer input fails |
| M .vscode/extensions.json only | adapt 1,2 | Document reproducible CLI tools independently of personal editors | Build without editor extensions |
| A/M CODEOWNERS only | adapt 1,4 | [AGENTS.md](../AGENTS.md) and D021 assign responsibilities here. Foreign assignments confer no authority | Verify independent reviewers and lead integration |
| A/E/M/T AGENTS.md, A/E/M CLAUDE.md | adopt 1 | Single project instruction source and import, runner owns Git writes | Check import and sibling read-only rule |
| A/M CONTRIBUTING.md, absent E/T | adopt 1,60 | Retain [local contribution policy](../CONTRIBUTING.md) with exact-device evidence | Review new profile guidance and commands |
| A/M SECURITY.md, absent E/T and here at base | adapt 2,60 | Local verified private route and supported scope required | Confirm route, redact reproducer, ship current policy |
| A/E/M/T .gitattributes | adapt 1,29 | A pins selected generated files, M defaults LF, E/T exempt reference trees and use CRLF cmd. Pin all shipped text LF here | Compare clean archive bytes across Windows and Linux |
| A/E/M/T .gitignore | adapt 1,29,55 | Group builds, SDK state and caches locally. A also hides secrets and editors, E/T hil_logs, M tarballs and selected editor files. Keep private captures external | Dirty checkout must not leak sentinels, ignored files grant no privacy |
| A docs/AT21CS01-AT21CS11-1-Kbit-Serial-EEPROM-Data-Sheet-DS20005857.pdf, M docs/reference-pdfs/, E/T docs/reference/, E docs/archive/tmp1x2-reference/ | adapt 2,3 | [Source register](references/README.md) records editions and access. No redistribution of restricted material or historical sensor archive | Review URLs, rights and digests, reject archive leakage |
| A/E/M/T LICENSE | adopt 1,29 | MIT for original work only | Check manifest, attribution and packed LICENSE bytes |
| A/E/M/T library.json | adapt 29 | Keep include/src and local umbrella. Use an exact export in place of A/M source globs and E/T broad example trees | decode_json rejects duplicate keys. validate_exports rejects extras and hidden dependencies |
| A/E/M/T idf_component.yml | adapt 29,31 | A/M target S2 and S3 from IDF 6.0.1, E/T require at least 5.3.0. Local registration via root CMakeLists.txt needs no registry manifest | Build offline with explicit component paths and D024 pins. Link the opt-in adapter separately |
| E/T CMakeLists.txt dual mode, A/M component roots | adapt 29 | [onewireeeprom_sources](../CMakeLists.txt) feeds native and IDF. Keep A's ESP32 source outside auto-built core | Compare source and link maps for one portable core |
| A/E/M/T platformio.ini, E platformio-pins.ini | adapt 29,32 | Add only tested example environments when ready, pin platforms under D024 | Check exact S3/S2 tools and no unreviewed download |
| A/E/T examples/esp_idf/basic CMake and sdkconfig.defaults, E nested platformio.ini, M examples/espidf_basic CMake | adapt 31 | Local example plus explicit backend, no inherited board defaults | Check target config and linked image independent of Arduino |
| T tools/check_idf_sdk_compile | adapt 31,36 | Native IDF jobs must also link beyond header compilation | Missing component fails link |
| A/E/M/T scripts/pio.cmd | adapt 29,32 | All four use the user profile. Follow [TMP11x scripts/pio.cmd at 922cc94d9bb517f137aa8f408d4b7b57686f5c08](https://github.com/janhavelka/TMP11x/blob/922cc94d9bb517f137aa8f408d4b7b57686f5c08/scripts/pio.cmd) to honor PLATFORMIO_CORE_DIR first | Test missing installation, space in path and child exit code |
| A/E/M/T scripts/generate_version.py and Version.h | adapt 29 | library.json sole authority, deterministic Version.h. A uses --check. Extend E/M/T sync, check, set and bump grammar for prereleases | Preserve 0.1.0-dev.1 on sync and check, reject stale bytes. A local patch bump gives 0.1.1-dev.1. Only explicit set drops the suffix |
| A/E/M/T Version.h VERSION, VERSION_MAJOR, VERSION_MINOR, VERSION_PATCH, VERSION_CODE and E/M/T VERSION_INT | adapt 29 | Preserve numeric components for comparisons. Use the full version string for identity since packed numbers can collide and lose the prerelease | Distinguish 1.0.100 from 1.1.0 and 0.1.0-dev.1 from 0.1.0. Never silently narrow a component |
| A examples/esp_idf/basic/main/GenerateBuildIdentity.cmake, E examples/esp_idf/basic/version_metadata.py, E/M/T Version.h BUILD_DATE, BUILD_TIME, BUILD_TIMESTAMP, GIT_COMMIT, GIT_STATUS, VERSION_FULL | adapt 29,34 | Separate packaged SourceRevision.h replaces build timestamps and consumer Git lookup | Packed client and CLI agree on full commit, reject dirty claim |
| M tools/check_metadata_consistency.py, E tools/check_contracts.py | adapt 2,29,60 | Check version and policy across manifests, docs and generated headers | One stale version fails without mutating checkout |
| A tools/check_package.py validate_archive and safe_extract, E/M tools/check_package_contents.py | adapt 29,61 | [verify_archive and prepare_client](../scripts/check_package.py) compare bytes and reject filesystem links. Isolate consumer and test support | Missing, additional, linked or altered member fails, clean packed client runs |
| A tools/check_package.py validate_package_links, E/M tools/check_package_contents.py main | adapt 29,60 | Check Markdown targets against extracted files. Use repository URLs for developer documents | A relative link to a checkout-only report fails even when that report exists locally |
| A tools/check_package.py reject_checkout_text, validate_framework_text | adapt 29,60,61 | Check distributed text for private paths and claims beyond the tested frameworks | Inject a checkout path and an unsupported SDK claim separately. Reject both |
| A tools/check_package.py repository_snapshot, describe_repository_change, main | adapt 29,61 | Verify status, index and tracked and untracked input bytes before and after the pack, including failures | In a disposable checkout change an already dirty file without changing its status. Detect drift and withhold the archive |
| A tools/check_package.py build_platform_neutral and clean_compiler_environment | adapt 29,61 | Isolate the client from checkout include paths and inspect its compiler dependencies | Seed a checkout include path and remove one packed header. The build cannot borrow the missing file |
| A tools/check_package.py export_archive and archive_checksum | adapt 29,61 | Check archive bytes across job transfers separately from reproducible member and content fingerprints | Reject a modified payload before extraction. Refuse to replace an unrelated file at the destination |
| E/T examples/README.md and docs/README.md, A/E/M/T README.md | adapt 2,35,60 | Public start guide separates offline host, board and owner instructions | Compile shipped commands with only stated inputs |
| A/E/M/T Doxyfile | adapt 2,38 | Strict Doxygen 1.13.2 following E CI | Fail missing enum, parameter or member docs and check example page |
| A docs/ESP_IDF.md and example README, M docs/IDF_PORT.md, E/T docs/integration.md | adapt 31,32,35,60 | Document lease, bindings and per-backend integration | Compile both shells, test shutdown on failure |
| E docs/field-helpers.md | adapt 27,35 | Document codecs, synchronous lifetime and skipped units | Compare examples with helper vectors |
| A docs/MIGRATION.md | adopt 26,60 | Document compatibility and unsafe substitutions | Rebuild original CRC/ROM callers |
| M README.md Manual and the [later guidance](#source-key) | adapt 29,60 | Keep public headers, sources and license at one recorded revision. Product recovery remains with the caller | Replay a partial-write regression against the refreshed client and check the uncertain extent |
| A docs/AT21CS01_AT21CS11_complete_driver_report.md, M docs/DEVICE_REFERENCE.md, E docs/provenance.md | adapt 3,60 | Per-profile primary sources and implementation limits | Check revision, command and power evidence independently |
| A docs/IRREVERSIBLE_OPERATIONS.md | adapt 20,40,50,51,60 | Document each permanent change and denied path | Trace uncertain lock and unsupported simulation to tests |
| A docs/HARDWARE_VALIDATION.md, E/T docs/hardware-validation.md and validation.md | adapt 55–60 | Record exact fixtures and untested configurations separately | Reconcile measurements with approved captures |
| E/T docs/library-comparison.md | adopt 1,4 | This checkout-only comparison supersedes dated peer assumptions for local planning | Recheck both directions against pins |
| A/E/M/T CHANGELOG.md | adopt 60,61 | Match release history to implemented scope | Reconcile version, breaking changes and unsupported claims |
| M docs/RELEASE_CHECKLIST.md | adapt 60–62 | Candidate ledger covers metadata, CI, package, security and qualification | Withhold readiness for missing jobs or unsupported claims. Publication requires owner permission |

## Workflow jobs and reconciliation

All triggers and jobs below resolve to `.github/workflows/ci.yml` at the named
pin. Follow [CI ownership](prompts/VERIFICATION.md#ci-ownership) and
the [local workflow](../.github/workflows/ci.yml). Stages 38 and 61
reconcile terminal results on the exact candidate. Pins supply precedents
only, including M's legacy compatibility build.

| Peer trigger or job | Decision and producer | Local owner and reason | Acceptance case |
| --- | --- | --- | --- |
| A/E/T push and pull_request, E/T workflow_dispatch, M main pushes and pull requests, `v*` tags and workflow_dispatch | adapt 2,60,61 | Local CI runs on main pushes, pull requests and manual dispatch. The push filter leaves tag pushes uncovered. Track the tag check in the release procedure under [AGENTS.md](../AGENTS.md#ci-and-local-verification) | For an owner-authorized release, verify the candidate first. Require a separate successful run on the pushed tag at that SHA before publication. A branch run alone cannot close this gate |
| A/E/T native, M native-tests | adapt 2,28 | native and native-debug enforce strict conversions, GCC analysis and registered tests | Fail zero tests, missing host suite or warning |
| A native-sanitize and scripts/configure_native_sanitizers.py, E native sanitizer flags | adapt 25,28 | sanitizer uses nonrecovering ASan and UBSan | Replay both profiles and external clients |
| A static, M native-tests, E native guards | adapt 2,31,32 | Native boundaries plus backend section checks | SDK leak or missing timing symbol fails |
| A docs-contract, E/M docs | adapt 2,30,31 | doxygen and shell contracts | Verify negative documentation and CLI fixtures |
| A version, M native-tests metadata | adapt 29 | package checks deterministic generation | Two identical generations, reject stale header |
| A package-inspect, E package, M validate-library | adapt 29 | package inspects exact dirty export | Reject matrix, report or tool leakage |
| A package-core, E package consumer | adopt 29 | Build isolated packed_client | No source fallback |
| A package-arduino, phy-smoke | adapt 32 | Explicit adapter plus minimal client | Link both boards, provider absent from default |
| A package-payload | adapt 29 | Verify member and content fingerprints before handoff | Corrupt byte invalidates identity |
| A package-idf | adapt 31 | Consume same validated payload | Wrong archive or duplicate core fails |
| E/T arduino, M build | adapt 32 | Pinned Arduino job per board, compatibility claims require separate pins | Check bundled SDK separately, M legacy_54 is no local qualification |
| A esp-idf-example, E/T esp-idf, M esp-idf-build | adapt 31 | Link each supported target and SDK under D024 | Compare actual target and effective configuration |
| A esp-idf-smoke | adapt 31,36 | sdkconfig.defaults and sdkconfig.pm builds with object and final ELF inspection | Check lock references, wrapper placement and PM-off independence |
| E native hil_runner and cli_transcript, M native-tests parser checks | adapt 33,55 | runner uses synthetic replay with no hardware | Refuse malformed terminal record and ungranted live access |

**Forward check.** Compare recursive tree names at each pin (A 97, E 186,
M 62 files), then public declarations, aliases, handlers, suites, collectors
and job IDs against the rows. Count reference payloads by inventory only.
A supplies the separate multi-device shell, hold and permanent-state cases.
E supplies the blocking facade, update, manual stepping, console counters,
guards and flash tooling. M supplies special modes, reconciliation and
mutating diagnostics. Do not infer a feature from another peer's name.

**Reverse check.** Resolve every peer cell through the source key, including
B, H and Y, to its declaration or file and each owner through the
[sequence](prompts/README.md) and [reuse guide](prompts/REUSE.md).
For the original profiles, [stage 26](reports/prompt_26.md#sibling-parity)
maps the portable rows to host tests. Later producers retain the acceptance
cases in each row. No peer supplies Dallas copy authority,
owner persistence or TEDS decoding. Those requirements come from the local
contracts. Keep SDK links, bench measurements and independent interoperability
open separately.

**Handoff.** [2](prompts/2_tooling-peer-audit.md) consumes both the traces
and this inventory. Each producer records its rows, actual symbol or artifact,
revision, case, result and remaining limits in its report. Update this matrix
when a disposition changes. Repeat both directions independently at
[26](prompts/26_audit-core.md) for portable API settlement,
[39](prompts/39_baseline-review.md) for baseline delivery and
[62](prompts/62_final-independent-audit.md) for every row. Diff additions,
removals and changes, challenge each omission and withhold affected parity
on missing, stale or optional evidence.
