# Memory library comparison and handoff

Stage 1 • [OWE-R014](requirements.md) • [D019, D042 and D047](decisions.md) • [minimum inventory](prompts/PARITY.md)

The portable foundation implements CRC and ROM helpers. Everything below
about future driver calls, tools and qualification is an acceptance target.
A peer's result describes its own protocol. In particular, accepted bytes
alone cannot tell a caller which EEPROM bytes survived a failed copy.

## Source key

Each letter in a row carries this exact tree and path prefix. A shared row
applies separately to each named peer. Paths outside the header directory
are relative to that tree. See the [source map](prompts/SOURCE_MAP.md) for
direct file links. All four local worktrees were clean. A, E and M matched
their local upstream refs. T is the historical tree named by E in
`docs/provenance.md`.

| Key | Repository and inspected commit | Header root and default declaration |
| --- | --- | --- |
| A | [AT21CS11](https://github.com/janhavelka/AT21CS11/tree/7c940041a16d85d68128a1c33f4e931a13fc22d5) `7c940041a16d85d68128a1c33f4e931a13fc22d5` | `include/AT21CS/AT21CS.h` • Driver |
| E | [24Cxx](https://github.com/janhavelka/24Cxx/tree/104dd7e3cd680a298f1118130307446060bab8ff) `104dd7e3cd680a298f1118130307446060bab8ff` | `include/EEPROM24Cxx/EEPROM24Cxx.h` • EEPROM24Cxx. B denotes E's `BlockingMemory.h` facade, H its `MemoryHelpers.h` |
| M | [MB85RC](https://github.com/janhavelka/MB85RC/tree/af1aba71d72eb39742d0beac8a0cc5ed73a462d9) `af1aba71d72eb39742d0beac8a0cc5ed73a462d9` | `include/MB85RC/MB85RC.h` • MB85RC. Y denotes M's `examples/common/TypedMemory.h` |
| T | [TMP1x2 scaffold](https://github.com/janhavelka/TMP1x2/tree/a3e567456160079124843aea5ad3ae4738474b6c) `a3e567456160079124843aea5ad3ae4738474b6c` | `include/TMP1x2/` • template comparison only |
| Local | [OneWireEEPROM](https://github.com/janhavelka/OneWireEEPROM/tree/5152e44530f27b4f33881e7add8fb4d3fb021b13) `5152e44530f27b4f33881e7add8fb4d3fb021b13` | [umbrella](../include/OneWireEEPROM/OneWireEEPROM.h) and [architecture](architecture.md) |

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
| crc16 | [native tests](../tests/test_crc_rom.cpp) only | Raw BB3D for the digits, B001 complemented-frame residue, split seeds and corruption. Reuse in 18 and 23 with different coverage. |
| [RomId and familyCode](../include/OneWireEEPROM/RomId.h) | [host example](../examples/host/rom_crc.cpp) and [packed client](../tests/package_client/main.cpp) also call romCrcValid. The client calls crc8 directly. | Preserve array of eight uint8_t, family first, six serial bytes least significant first, CRC last. Check constexpr family 02 and valid all-zero CRC without presence. Recompile both clients in 26 and 29. |

## Peer call traces

These are source walkthroughs. No sibling was built or exercised on a bus.

**A** • `src/AT21CS.cpp`, `src/Bus.cpp` and `src/TransferValidation.h`.
Bus::bind copies a transport descriptor and Driver::bind claims address
bits without traffic. Keep the backend and user context alive through Bus::end,
the bus through Driver::end and caller buffers through each call. No callback
may retain scratch storage. End drivers before bus and backend.
initialize (also via begin)
and recover run _runInitializationSequence with reset/discovery and manufacturer
ID. probe reads and classifies ID and can resynchronize speed. A tracks
probe outcomes via _finishOperation. D028 keeps probes health-neutral.
Each dispatched reset invalidates earlier speed knowledge by advancing
generation. Only a
successful reset establishes high speed. Binding epoch changes invalidate
old bindings independently.

- readEeprom checks bounds and state, synchronizes, then _readRandomRangeRaw
  splits into _readRandomRaw frames. Bus::_execute calls transfer with an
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
pointer trust. tick advances time without traffic. Interface reset or another
master invalidates pointer assumptions. end cancels active work and drops
binding and pointer while retaining the terminal result and write barrier.

- B::read → startRead → runAdmitted → pollTransfer → poll → readTransaction
  → i2cWriteRead with encoded bank and pointer. Copy successful chunks from
  internal RX. B takes the matching terminal result. Direct E::read can
  instead call readChunk synchronously. Callback buffers expire on return.
  Job buffers stay valid and source bytes immutable until terminal, including
  cancel or end. finish clears the pointers.
- B::writeVerify → startWrite with verification → poll. Use the Zetta preset
  at 7 for two bytes. Complete the first page fragment and settleWrite.
  Fail the second i2cWrite with INDETERMINATE effect. bytesAccepted and
  bytesCompleted are 1, failedChunkOffset and failedChunkLength are 1,
  bytesVerified is 0 because the verification pass follows the writes.
  The terminal failure does not clear _writePending. Taking the result
  cannot shorten the write cycle.

**M** • `src/MB85RC.cpp` and `examples/common/DiagnosticCore.h`.
bind validates and copies settings silently. begin and recover use tracked
device ID or a byte-zero read for the ID-less variant. probe uses raw
traffic. tick advances wake state only. Keep callback contexts until
replacement or end, synchronous data through return and job storage through
terminal, including any reconciliation pause. end cancels active work,
retains a pending pointer-free result and drops ID, pointer, speed and sleep
caches. resetAndRebind ends before interface reset and requires wake before
rebinding. A reset failure prevents identification.

- read splits at maxReadDataBytes. _readMemory encodes the address and
  calls _i2cWriteReadTrackedAddr. The raw path uses i2cWriteRead or a
  high-speed special transfer. Failed RX may have touched caller storage.
- On MB85RC256V limit TX to four bytes including two pointer bytes.
  writeDetailed of four bytes calls _writeMemory → _i2cWriteTrackedAddr
  twice. Succeed once, then return an indeterminate timeout. bytesAccepted
  is 2, failedChunkOffset 2, failedChunkLength 2, writeCommit INDETERMINATE,
  complete false. No EEPROM wait follows. Even an ACCEPTED final chunk
  can set complete alongside a failed status. Verification is separate.

## 1-Wire acceptance walkthroughs

Use [session rules](architecture.md), [target checks](prompts/11_rom-selection.md),
[D034](prompts/EVIDENCE.md) and the [exact profiles](device-profile-contract.md).
A's single conductor still uses opcode/address ACKs, repeated starts and
a post-frame high hold. E and M address banks with I²C transactions.
None supplies Dallas reset timing, bit-pair search, LSB-first selection,
scratchpad authority or a final-slot power transition.

1. **Two ROMs on one line.** Bind two drivers silently. Serialize on one
   lease, acquired once or borrowed from the owner. Search both branches
   with bounded caller space. Reject ambiguous silicon for all memory I/O
   even with valid ROM CRC. Require uniqueness assurance or isolation.
   For corroboration, follow the target through all search bits before
   and after each acquisition. Reset and Match the full ROM anew for the
   addressed read. Check route, epoch and generations throughout. Remove
   target A while B still answers. Presence and successful Match transmission
   cannot rescue A's failed participation. Every reset attempt, including a
   failed one, drops both selections. B must reselect. Its health stays local.
2. **Two buses.** Give independent masters separate leases, clocks, cursors,
   generations and storage. Hold or quarantine one and read the other under
   its own deadline if timing resources permit. With two channels on one
   bridge, serialize the master too. Master reset loses route, speed, assist,
   configuration and dependent cursors and selections across all channels.
   Confirm release and restore verified configuration before reuse.
3. **Timeout after Copy Scratchpad.** For two changed bytes at 7 on
   [DS2431 Rev 16, pp. 9–12, 22](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=9)
   check both 8-byte rows and controls before staging either. Repeat at 31 on
   [original DS24B33 Rev 6, pp. 9–13](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=10)
   with two 32-byte pages under D026 (a full-page project policy).
   Retain paired whole-unit preimages. Compare expectations before merge
   or skip. Check Write Scratchpad CRC, then Read Scratchpad address,
   fixed bits, clear PF and AA, ending offset (7 or 31 respectively) and
   the complete echo. [DS2431](prompts/18_ds2431-scratchpad.md) also
   returns a read CRC. [DS24B33](prompts/23_ds24b33-scratchpad.md)
   has none and Read Memory destroys staging. A mismatch or intervening
   disturbance discards authority. Consume returned TA1, TA2, E/S once under the
   same lease with prescribed reselection only. No intervening probe.
   Verify the first unit by alternating completion then paired full readback.
   Lose the response after dispatch on unit two. Finish the mandatory
   powered interval despite expiry or cancellation. Measure programming
   from the last E/S slot's trailing rising edge on original DS24B33.
   On DS2431 add tREHMAX to that origin (p. 4, notes 19 and 20 in the
   DS24B33 and DS2431 sheets respectively). Require proven continuous
   supply or autonomous shutoff and safe recovery for switched assist
   under [profile timing](prompts/SILICON.md#copy-admission).
   Issue no slots or reset during the hold or with uncertain release. Quarantine
   on failed release. Preserve timeout and cleanup separately. Report one
   verified caller byte, one confirmed first copy and a possible second
   copy covering bytes 8–15 or 32–63. Charge both reservations. Never
   replay. Only the acquirer releases a safe lease. D028 recovery cannot
   settle the effect. D036 permits separately authorized same-image
   DS24B33 recovery only under its [own limits](device-profile-contract.md#interrupted-copy-recovery).

## Reading the matrix

Rows share a feature only where the caller's intent and test agree.
Each row names the disposition, producer stages, owning call or artifact,
reason and outstanding acceptance case. **Adopt** keeps a convention,
**adapt** changes its implementation or safety boundary and **omit** denies
that specific operation. Stage 1 records refusals. The cited downstream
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
| A BusSnapshot, snapshot, generation | adapt 8–9 | Bus separates binding epoch from reset state | Rebind makes old drivers stale even on the same address |
| A Transport.h SingleWireTransport, SingleWireTransfer, TransferFn | adapt 6,9 | Transport.h and Bus::transferBlock use slots, exact counts and bit order | Compare block and bit paths, no fallback on partial dispatch |
| A ResetDiscoverFn | adapt 9–11 | Bus::resetLine, Search::searchPass separate presence from ROM discovery | Fault vs absent vs two conflicting bits, no silent truncation |
| A ReadPresenceFn, Bus::hasPresenceIndicator, readPresenceIndicator | adapt 15,30 | Owner samples optional connector separately | Missing, failed and low samples differ from a ROM reply |
| A NowUsFn, WaitUntilUsFn, E/M Config.h NowMsFn, B WaitMsFn | adapt 6,12 | Transport.h remaining budget and backend clock protect the whole interval | Wrap, stall, oversleep and late callback cannot renew time |
| A WriteCycleResult, BusSnapshot.writeHighUntilUs | adapt 12,19,24 | Bus::finishPoweredSlot owns atomic handoff, hold and release | Inject lost final bit evidence and failed disarm, bar other traffic |
| E/M Config.h I2cWriteFn, I2cWriteReadFn, E I2cProbeFn | adapt 6,9,11 | Explicit slots, triplets and checkTarget replace byte bus and ACK | Short, excess or inconsistent counts fail even on success code |
| M Config.h I2cSpecialOp, I2cSpecialTransfer, I2cSpecialFn | adapt 6,45,65 | Explicit capability and mode paths prevent generic escape | Missing capability refuses without dispatch |
| A/E/M Config.h Config, A Driver, E EEPROM24Cxx, M MB85RC | adopt 6,8,15 | Noncopyable bindings and borrowed context avoid duplicate ownership | Reject copy and move, keep context valid until last release |
| A/E/M bind, B bind, driver | adapt 15 | Driver::bind validates the bus and exact configuration passively | Bad replacement preserves original, zero reset |
| A initialize | adapt 15 | Driver::initialize checks epoch and Search::checkTarget | Mismatch leaves ordinary I/O unavailable |
| A/E/M begin, E/B init, B begin | adapt 15 | begin composes bind and initialize | One active check, one health update |
| A/E/M end, E unbind, B end | adapt 8,15 | Reverse teardown drops per-driver trust | Ending A leaves B usable and preserves uncertain records |
| A/E/M probe | adapt 11,15 | Targeted Search check under D028, independent of health | Absence and fault leave counters untouched |
| A/E/M recover | adapt 8,15 | Explicit safe reset, selection loss and identity recheck | OFFLINE refuses ordinary I/O, replacement cannot restore READY |
| A/E isBound, A/E/M isInitialized, isOnline | adapt 15 | Separate configured, initialized and reachable states | E/M flags alone cannot authorize an absent target |
| A/E/M state, DriverState, E/M driverState | adapt 15 | Driver owns one health transition per tracked call | Threshold crossing, invalid input and recovery follow D028 |
| A lastStatus, A/E/M lastError | adopt 5,15 | Driver keeps latest outcome and last failure separately | Successful call leaves failure history available |
| A SettingsSnapshot counters, E/M lastOkMs, lastErrorMs, consecutiveFailures, totalFailures, totalSuccess | adapt 15 | Timestamp availability and streak belong to Driver | Clock absent, repeated faults and recovery counted once |
| A snapshot, E settingsSnapshot, getSettingsSnapshot, E/M getConfig, getSettings (both forms) | adapt 15,26 | One passive SettingsSnapshot getSettings() const by value under D032 | Check member type, old snapshot across end, no alias or traffic |
| A/E/M Status.h Err, Status::Ok, Error, ok, is, E/M bool conversion | adapt 5 | Keep explicit predicates and E/M Error(Err, const char* message, int32_t detail = 0) with static text. A derives text from code | Compile default zero and negative detail, reject A's detail-only call |
| A ProtocolPhase, makeProtocolDetail, protocolDetailPhase, protocolDetailIndex, Transport.h TransferPhase | adapt 5,6 | Preserve phase, index and backend detail independently | Same code at two byte positions, distinct cleanup error |
| A/E toString, E errorName, transportCodeName, driverStateName, writeCommitName, transferKindName, transferStateName, M DiagnosticCore.h errToStr, stateToStr, addressModelToStr, deviceVariantToStr | adapt 5,30 | Stable names at status and console boundaries | Render known and out-of-range values without dynamic strings |
| E/M Status.h BusyDetail, inProgress | adapt 5,35 | Separate owner progress, resource busy and terminal failure | Wrong request ID cannot take a result |
| A Transport.h TransferResult, E Types.h and M Config.h TransportResult, TransportCode | adapt 5,6 | Preserve physical evidence apart from logical completion | Error plus full byte count cannot promote success |
| A detectedPart, manufacturerId, siliconRevision, Types.h PartType, E/M variantName, M deviceId | adapt 14,15 | Passive configured and observed fields with availability | Family 23h gives no exact capacity or vendor |
| A readManufacturerId, readSerialNumber, SerialNumberInfo, M readDeviceId, readDeviceIdRaw, DeviceIdRaw, DeviceId, decodeDeviceId | adapt 10,11,15 | Search full RomId and decode only evidenced fields | Corrupt CRC, swapped serial and shared family leave memory closed |
| A crc8Maxim | adopt 10 | Reuse existing crc8 and romCrcValid | Published ROM and all-zero negative presence case |
| A/E/M CommandTable.h, E Types.h DeviceVariant, Geometry, geometryFor, M CommandTable.h DeviceVariant, cmd::VariantInfo, KNOWN_VARIANTS, variantInfo, findVariantByProductId | adapt 14,25,26,64 | Immutable exact profile registry replaces AUTO, custom geometry and opcode inference | Ambiguous, disabled and mismatched compiled selections send no memory command |
| A SpeedMode, speedMode, isSpeedKnown, M maxNormalBusHz, maxHighSpeedBusHz, supportsHighSpeedMode, highSpeedModeEnabled | adapt 14,45,65 | Expose eligible and active bus mode separately | Lost configuration invalidates speed, read support grants no programming |
| A setSpeedMode, M setHighSpeedMode, enterHighSpeedMode, exitHighSpeedMode | adapt 45,65 | Bus owns overdrive entry and exit, independent of I²C clock or A reservation | Refuse unsupported line and test loss during transition |

## Memory and helpers

Use [stage 27](prompts/27_memory-convenience.md) MemoryHelpers.h through the
umbrella. Check every I/O wrapper against the explicit operation on both
profiles at 28 and 34, including physical trace, outputs, counts and cleanup.

| Peer declaration | Decision and producer | Owner and reason | Acceptance case |
| --- | --- | --- | --- |
| A cmd::EEPROM_SIZE, E/M capacityBytes, maxAddress, M memorySize, maxAddressForVariant | adapt 14 | Exact ordinary region bounds replace default capacity | Nonzero origin, last byte and overflow |
| E/M maxWriteDataBytes, maxReadDataBytes, Config TX/RX limits | adapt 6,14,27 | Combine backend limits with nextUnit and evidence space | One-short workspace fails before staging |
| E pageSizeBytes, pageRemaining, H pageStart, pageRemaining | adapt 14,27 | nextUnit returns physical unit and caller slice separately | At byte 7 a two-byte request spans two DS2431 rows but one DS24B33 page |
| H bankRemaining, M cmd::AddressModel, addressHighMaskForVariant | adapt 14,27 | Bound remaining region and command extent without SLA bank bits | End at region limit, reject spill into control bytes |
| H fitsRange, Y fitsContiguous, addressDetail, M DiagnosticCore.h rangeFits | adapt 14,27 | checkRange subtracts before adding, detail cannot truncate addresses | Zero length and maximal offset, no bus activity |
| A readEeprom, E/B/M read, Y readBytes | adapt 16,22 | R returns only documented valid prefix | Fail final frame, withhold unvalidated bytes |
| E/B/M readByte, B/Y readUint8 | adapt 27 | R with length one | Preserve output on release failure |
| E/B/M readOnce | adapt 27 | R constrained by nextUnit, still allows required callbacks | Reject two bytes at row or page end, ordinary read succeeds |
| B/M verify, M VerifyResult, verifyDetailed, VerifyDetailedResult | adapt 16,22,27 | V exposes first mismatch, expected and actual bytes | Distinguish consistent mismatch from conflicting reads, no programming |
| B/M verifyOnce | adapt 27 | V with unit limit | Cross-unit comparison fails passively |
| A writeEeprom, B/M write, M writeDetailed, Y writeBytes | adapt 19,24,27 | W uses retained whole-unit images | Denied second unit prevents first staging, fault after two verified units keeps prefix |
| A writeEepromPage, B/M writeOnce | adapt 27 | W constrained to one unit, conditional input includes neighbors | Crossing or changed expected neighbor prevents trigger even on equality |
| B/M writeByte, B/Y writeUint8 | adapt 27 | W accepts a single byte slice | Check preserved neighbors and exact copy count |
| B/M fill, M fillDetailed | adapt 27 | W merges a repeated byte without a range buffer | Unaligned ends and unchanged middle unit |
| B update, updateByte | adapt 27 | W compares before every ordinary edit, no optional verify bypass | Equal means zero copies, changed means one per unit |
| B/M writeVerify | adapt 27 | W already verifies | Identical readback trace to write, including mismatch |
| B/M fillVerify | adapt 27 | W with fill input | No extra pass, retain timeout evidence |
| A WriteResult, WriteEffect, E Types.h and M Config.h WriteCommit, M WriteResult, B lastResult | adapt 5,19,24 | Types.h recordAttempt tracks dispatch, completion, skip and verified progress separately | Reproduce all three failed writes above without equating counts |
| A readSecurity | adapt 17,40,51 | Profile-specific public status or readable user region only | Refuse reserved or secret crossings before command |
| A writeSecurityUserPage, writeSecurityUser | adapt 40,51,64 | Dedicated authorized user or application region only where specified | Unsupported or locked window refuses, no generic secret writer |
| A readSecurityLockState | adapt 17,40,51 | Fresh documented lock evidence | Contradictory samples yield unknown |
| A readRomZoneState | adapt 17,42,43 | Exact control decoder per region | Reject invalid zone, check physical granularity |
| A permanentlyLockSecurity, MutationResult, MutationEffect | adapt 20,40,51 | Separate authorized permanent operation or explicit refusal | Already set, denied and uncertain postcheck are distinct |
| A permanentlyEnableRomZone | adapt 20,42,43 | Profile-specific irreversible protection | Refuse D027 without programming history even on FFh |
| A permanentlyFreezeRomZones | adapt 20,43,50 | Final copy lock or control freeze only if documented. Isolate add-only simulation | Reject nonexistent freeze and ordinary lock shortcuts, no physical pulse |
| H and M DiagnosticCore.h crc32Update | adopt 27 | Pure streaming reflected accumulator separate from wire CRC | Every split of 123456789 agrees |
| H crc32, B crc32 | adapt 27 | Pure finalizer and R streaming range, finalize once | CBF43926 for digits, empty zero, unchanged sentinel on fault |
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
| E startRead, E/M requestRead | adapt 35 | stepJob → readOnce | Bound output by completed units, reject replacement |
| E startWrite, E/M requestWrite, requestVerifiedWrite | adapt 35 | stepJob → conditional writeOnce with expected image | Compare durable intent after restart, stop on drift |
| E startFill, requestVerifiedFill, E/M requestFill | adapt 35 | Same W job with repeated-byte slice | Preserve adjacent bytes and charge changed units |
| E startVerify, E/M requestVerify | adapt 35 | stepJob → verifyOnce | First mismatch stops without a copy |
| E startUpdate, requestUpdate | adapt 35 | Same W job checks expectation before skip | Drift to intended data still refuses |
| E poll, E/M pollTransfer, M DiagnosticCore.h pollStagedTransferToCompletion | adapt 35 | One whole admitted unit per step, callback count can vary | Zero budget does nothing, no pause during hold |
| E/M tick | adapt 30,35 | Owner clock advances idle scheduling outside the driver | Expire a paused job with no traffic |
| E transferSnapshot, E/M isTransferBusy, getTransferStatus, getTransferProgress | adapt 35 | Passive per-ID progress copy | Snapshot unchanged across wrong-ID polls |
| E cancel, E/M cancelTransfer | adapt 35 | Cancel future units at a safe boundary | During hold finish safe release, retain effects |
| E/M timeoutTransfer | adapt 35 | Absolute owner deadline | Late step cannot extend or revive work |
| E takeResult, E/M takeTransferResult, M DiagnosticCore.h takeStagedTerminal | adapt 35 | Single terminal take with backpressure | Reject stale take, second take and overwrite |
| M resumeVerifiedWrite | adapt 35 | Fresh authority for read-only V after uncertainty, preserve prior outcome | Wrong ID denied and matching data cannot retroactively prove copy |

## Specific omissions

| Peer feature | Decision and review | Controlling reason | Refusal case |
| --- | --- | --- | --- |
| E/B/M readCurrentAddress, E startCurrentRead, requestCurrentRead and E/M current, cur | omit 1,27,30 | Implicit pointer bypasses explicit range and ROM selection under R004/R009 | No current read after another client's access |
| E currentAddressKnown, currentAddress, invalidateCurrentAddress, supportsCurrentAddressRead and M SettingsSnapshot pointer | omit 1,15 | Reset and competing selection destroy trust in implicit position under D028 | No pointer restored on reconnect |
| E preset page/array wrap and M current pointer rollover | omit 1,14 | Wrap crosses the approved span under R004 | End plus one cannot read byte zero |
| M enterSleep, supportsSleepMode, sleepState, SleepState, sleepStateToStr, sleep support/enter | omit 1,30 | No baseline sleep transition in the exact profile contract | Unsupported command sends no private opcode |
| M wake, wakeFromSleep, sleepRecoveryUs, sleep wake | omit 1,15 | FRAM wake stimulus and delay have no baseline equivalent. D028 recovery is shared | No wake or implicit reset from probe |
| E wp input, WriteProtect.h | omit 1,30 | No baseline WP pin readback under the exact profile contract | Unsupported query cannot establish protection |
| E wp setter, Esp32WriteProtect.h | omit 1,30 | D006 reserves GPIO interlocks for firmware | Setter cannot alter pins or permissions |
| M external WP assumption | omit 1,19,24 | A pin level cannot prove chip protection or stored content under D007/D008 | Reject protected neighbors despite board approval |
| E ACK polling, ackpoll, writeBusyPolls | omit 1,12 | No I²C address ACK, polling slots can violate the mandatory powered interval under R006 | Zero traffic during hold |
| B waitUntilReady | omit 1,19,24 | Elapsed time or presence cannot replace D008 completion and readback | Lost response remains uncertain |
| A unrestricted read-security output | omit 1,30 | D007 forbids exposing secret regions through diagnostics | No dump on unsupported query |
| A confirmation-only write-page, E/M unverified write options | omit 1,30 | D022 and D034 require independent authority and verification | Confirmation alone issues zero writes |
| E/M automatic scratch restoration | omit 1,30,33 | D008 forbids replay on an unresolved effect | Retain backup on lost reply, no restore dispatch |

## Console and example matrix

Resolve command names against A `examples/common/CommandContract.h`
(COMMAND_CATALOG and dispatch) and BringupCli.h, E
`examples/common/Eeprom24CxxCli.cpp` (canonicalCommand, Cli::printHelp, Cli::processCommand and Cli::advance),
M `tools/_contract_data.py` MANDATORY_COMMANDS and both main.cpp
handlers below. File basenames in this section default to `examples/common/`.
Use [CLI_CONTRACT](prompts/CLI_CONTRACT.md) for all rows. Stage 30 owns
findCommand, stepJob and emitResult shared by the shells. Stage 33 checks
transcripts independently, 34 reviews the packed route. Commands in the
omission table stay refused in every local shell. A's speed setter is
single-device only. M's handleHighSpeedCommand and handleSleepCommand
report support on both platforms. Arduino refuses transitions, while
IDF dispatches them and follows successful wake with delay, tick and
recover.

| Peer command or file | Decision and producer | Owner and reason | Acceptance case |
| --- | --- | --- | --- |
| A/E/M help, E/M ?, E quickstart, topic and command help | adapt 30 | findCommand shares arity, risk, scope and aliases with help | Reject collisions, wrong form and extra arguments |
| E Eeprom24CxxCli.h Platform, Cli::setup, tick | adapt 30–32 | Shell supplies outputReady and owner clock, holds context through completion | Blocked output cannot pause deadlines or allow reconfiguration with retained backup |
| A BoundedCli.h, E Cli::feed, discardInput, processCommand, M CliShell.h readLine | adapt 30 | Bounded parser drains invalid lines | Oversize, overflow, backspace and reconnect cannot form a write |
| E color, M CliStyle.h printHelpHeader, printHelpSection, printHelpItem, printPrompt | adapt 30 | Human ANSI and plain views share data | Cyan heading, green sections, 32-column names, plain capture free of escapes |
| E/M verbose, M Log.h, A StatusText.h | adapt 30 | Bounded human detail outside core | No secret, raw control or framing injection |
| E/M version, ver, A IDF app_main build banner, M BuildConfig.h | adapt 29,30 | emitResult uses package version and source identity | Distinguish prerelease, unverified build and different commit |
| A status, E health, drv, state, online, M drv | adapt 30 | Driver health and last error stay passive | E status instead means progress, reject ambiguous alias |
| E/M cfg, settings, E snapshot (M IDF groups with drv via printDrv) | adapt 30 | Separate staged settings from getSettings | Rejected stage leaves active binding intact |
| E diag | adopt 30 | Combine build, bus, console and health passively | No added attempts |
| E bus | adapt 30 | Show owner route and line capability | No reconfiguration or implied authority |
| A presence, E HostPresence.h | adapt 30 | Separate A connector hint and E console connection filter | Host readiness cannot prove target |
| E/M scan, M I2cScanner.h | adapt 30 | Bounded Search inventory replaces address sweep | Exhausted caller storage reports incomplete results |
| E discover, detect | adapt 30 | ROM discovery never assigns target | Ambiguous family remains inventory only |
| E addr | adapt 30 | Stage explicit full ROM and route | Reject selection by scan index |
| E model, E/M variants | adapt 30,64 | Registry-backed profile selection while idle | Disabled profile absent and explicit request fails |
| E bind | adopt 30 | Call passive Driver binding | No traffic until initialization |
| E begin, init | adapt 30 | Explicit Driver initialization | Stale generation refuses before traffic |
| E end, unbind, A shutdown | adapt 30 | Stop safely per route or all | No early teardown during hold |
| A/E/M probe | adapt 30 | Driver::probe only | Other responder cannot mask loss |
| A/E/M recover | adapt 30 | Require explicit D028 action | No copy or implicit restoration |
| E/M iface_reset, E BusRecovery.h, Esp32BusRecovery.h, M resetAndRebind | adapt 30–32 | Owner checks shared resource before reset | Uncertain power bars reset, failed reset bars reuse |
| A manufacturer, serial, M id, idraw | adapt 30 | Private ROM bytes and decoded CRC evidence | Distinguish observed, configured and unavailable fields |
| E/M size, E geometry, timing, page | adapt 30 | Show passive region, unit, remaining extent and limits | Same boundary as nextUnit, no guessed bank |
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
| E progress, status, job, result, job result | adapt 30 | Passive retained owner result | Missing or old session never claims success |
| E job auto, job step | adapt 30,35 | Same stepJob by request ID | One budget advances at most one unit, paused deadline holds |
| E stop, cancel, job cancel, job timeout | adapt 30 | Terminal transition at safe boundary | Stale command cannot revive or undo work |
| E hilmark | adapt 30,33 | emitResult frames boot, session, version and sequence | Echo cannot complete command, lost mutating reply remains unresolved |
| E stats, stats reset | adapt 30 | Logical counters and local baseline | Reset preserves health, wear and durable history |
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
| M selftest | adapt 30,33 | Separate destructive scratch test | Read-only selftest never reaches it |
| E/M rw_suite | adapt 30,33 | Predeclare pattern, fill and update sequence | Check whole window and retained backup on fault |
| E/M xfer_demo | adapt 30,33 | Exercise staged transfer ownership | Zero budget, wrong ID, backpressure and one terminal result |
| E/M typed_demo | adapt 30,33 | Run stage 27 encoded vectors via W | Independent layout bytes, refused crossing |
| E/M stress_mix | adapt 30,33 | Finite list of distinct operations | Check exact per-operation totals and timing |
| E/M randbench | adapt 30,33 | Seeded plan with independent shadow | Detect collateral corruption before authorized restore |

For every maintenance row require both endpoints to check the immutable plan,
generation, deadline, private authority, verified durable backup and per-unit
cycle budget. Persist outside the synchronous call. Never start the next unit
on uncertain effect. Separate primary, cleanup and restoration outcomes.

| Peer example | Decision and producer | Owner and reason | Acceptance case |
| --- | --- | --- | --- |
| A/E/M examples/01_basic_bringup_cli/main.cpp (setup, loop) | adapt 32,37 | Arduino thin shell over common CLI | Link S3 and S2 with one backend and compare transcripts |
| A examples/02_multi_device_cli/main.cpp, WireInstance.h WireArbiter and WorkArbiter | adapt 30,32,35 | One serialized owner schedules commands and bounded background work | Exercise two ROMs and separate lines, no cross-health or starvation |
| A BringupCli.h step, WireInstance.h HotPlugPolicy | adapt 15,30,35 | Owner debounces hints and schedules probes, recovery explicit | Replace during queued operation, invalidate old results |
| A/E/M BoardConfig.h | adopt 31,32 | Example-local pins and serial settings | Change board without changing portable headers |
| A/E examples/esp_idf/basic/main/main.cpp, M examples/espidf_basic/main/main.cpp (app_main) | adapt 31,36 | IDF shell uses same parser and bounded output | Link pinned configurations, compare help and failure replies |
| E IdfTransportHelpers.h, RtosTimeout.h, M IdfI2cTransport.h | adapt 31 | Borrowed IDF callbacks and checked clock conversion | Tick rounding and late callback cannot overrun borrowed storage |
| E WireTransportHelpers.h, M I2cTransport.h | adapt 32 | Arduino owns resources, no implicit Wire dependency | Failed setup and partial transfer unwind once |
| A platform/esp32/Esp32Transport.h Esp32TransportConfig, begin, descriptor, isInitialized, end | adapt 31,32 | Opt-in backends borrow resources and invalidate descriptors on shutdown | Uninitialized, repeated begin and stale descriptor fail safely |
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
| A lifecycle, health_state, multi_device, E detection | adapt 11,15 | Native replacement and reset tests | Repeat shared and independent walkthroughs |
| A reads_identity_speed, E core synchronousReadContracts | adapt 16,22,45 | Profile and mode tests | Remove target mid-read and refuse disabled transition |
| A eeprom_writes, E core writeEvidenceAndNoReplay, M test_write_detailed_reports_failed_chunk_and_accepted_prefix in test/test_basic.cpp | adapt 19,24,25 | Native fault matrix tracks physical effects | Inject each callback fault and second-unit timeout |
| A security, rom_and_freeze | adapt 17,20,40,50,51 | Dedicated protected path tests | Denial and uncertain postcheck never become successful lock |
| E helpers, core updateSkipsAndVerification, M test/test_basic.cpp | adapt 27,28 | External helper vectors and prefix tests | Recheck unaligned formats, equal skips and mismatch |
| E core requestIdentityAndStaleActions, M test/test_basic.cpp staged transfers | adapt 30,35 | Example job tests | Reject stale cancellation, take once after disconnect |
| A example_cli, bringup_cli, example_policy, E cli, test/support/CliFixture.h | adopt 30 | Host shell tests | Reject malformed destructive lines and route confusion |
| E console, diagnostics, transport, A esp32_transport, M test/stubs/Arduino.h and Wire.h | adapt 30–32 | Simulated shell and provider tests stay outside core | Backpressure, short I/O, lost host and timer faults |
| A test/test_main.cpp, unity_config.h, E test/test_custom_runner.py, M test/test_basic.cpp | adapt 2,28 | Register native suites in CTest and host entry point | Propagate failing case, reject empty discovery |
| A test/consumer/core_only/main.cpp, E test/core_no_arduino/compile_main.cpp, M test/test_public_contracts.cpp | adopt 26,28,29 | Public-only compile and packed client | No SDK, internal include or TEDS, assert ownership traits |
| A test/consumer/phy_smoke/arduino and idf | adapt 31,32 | Separate opt-in clean consumers | Inspect provider linkage and teardown paths |
| E test/cli_host/main.cpp and tools/test_cli_transcript | adopt 30,33 | Run real native parser against independent host checker | Truncated terminal record fails even with prompt |
| A/M tools/check_cli_contract, M tools/_contract_data | adapt 30,34 | Check help, dispatch and risk against contract | Remove alias handler or change permission |
| A/M tools/check_idf_example_contract, A test_check_idf_example_contract | adapt 31,36 | Check shell, defaults and component dependencies | Reject wrong backend and missing console contract |
| A/M tools/check_core_timing_guard, E tools/check_contracts | adapt 2,6,38 | Extend check_portable_includes and timing boundary | Inject SDK include and hidden wait in core |
| A tools/check_no_production_placeholders | adapt 2,38 | Production source guard | Synthetic stub fails, real code passes |
| A tools/check_docs | adapt 2,60 | check_repository.py and Doxygen verify links and public surface | Break example link or drop member docs |
| A tools/check_esp32_iram_sections | adapt 31,32,36,37 | Inspect objects and linked ELF for required symbols, helpers, callees, literals and PM references | Fail missing symbol or misplaced code and wrong PM dependency |
| E docs/reference/acquire_references, acquire_sources, update_checksums | adapt 2,3 | Maintainer provenance register and authorized private capture only under D013 | No build fetch, separate changed edition and retain notices |
| E tools/check_reference_archive | adapt 2,38 | Offline path and hash guard for permitted inventory | Missing path or changed digest fails |
| E/M tools/hil_runner, test_hil_runner | adapt 33 | Independent framed parser, dry run and replay | Duplicate, partial, reset or out-of-order record fails without hardware |
| E tools/hil_identity, test_hil_identity, M hil_runner detect_profile | adapt 33 | Require exact image, full commit, target, protocol and capability handshake | Prefix, stale boot or wrong profile rejected |
| E tools/hil_guards, test_hil_guards | adopt 33 | Passive refusal plan | Reject success or counter change on invalid range |
| E tools/test_hil_transfer, hil_runner validate_transfer_record | adapt 33 | Check operation and physical-unit evidence independently | Forged verified count or missing uncertain span fails |
| M tools/test_hil_health_snapshot, hil_runner health_failure_reason | adapt 33 | Require complete telemetry for both shells | Missing or duplicated counter invalidates sample |
| E hil_runner qualification_context, M strict_failure_reasons, parser_self_test | adapt 33 | Strict identity, heap, failure and actual-run gates | Dry run fails required-live mode, unknown heap cannot pass threshold |
| E tools/hil_artifacts, test_hil_artifacts, M hil_runner write_json, write_markdown | adapt 33,55 | Preserve provenance, private transcript and redacted reports | Interrupt run, retain incomplete checkpoint and unknown metadata |
| E tools/hil_bench run_bench, run_procedures, test_hil_bench | adapt 33,55 | Benchmark and explicit manual fault procedures | Absent target, wrong configuration and cancellation stop safely |
| E hil_bench run_timeouts | adapt 55 | Observation-only deadline series | Record individual timeout without allowing replay |
| E tools/hil_flash, test_hil_flash | adapt 55 | Standalone dry run or separately authorized flash | Reject implicit port, wrong image and absent grant, propagate failure |
| E hil_runner run_soak, M hil_runner make_soak_steps and run_soak | adapt 33,55,56,58 | Bound paced observations and compare original whole array under D022 | Missing sample, drift or loss fails, zero writes and recovery calls |
| E hil_bench run_soak, M make_functional_steps and mutating soak steps | adapt 55,57,58,59 | Private maintenance campaign with separate per-unit wear ledger | Exhaust budget or interrupt before restore, retain unresolved attempt |

A has no tools/hil_runner.py. E's collector checks payload and stage
records beyond its hilmark echo. M's make_soak_steps schedules
recover, rw_suite, xfer_demo and randbench. Its profile_command adds
`!` to those three tests on IDF. See test_hil_runner.py
test_generated_idf_confirmed_plans_require_complete_diagnostics. The
MANDATORY_COMMANDS list alone misses this distinction. Exclude recovery under D028
and all three mutation routes under D022 from observation, even if a
report calls them soak. Keep parser replay, live observation and authorized
programming separate in [assurance evidence](prompts/ASSURANCE.md).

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
| A/E/M/T library.json | adapt 29 | Keep include/src and local umbrella. Exact export replaces peer glob filters and broad example trees | validate_exports rejects extras, duplicate keys and hidden dependencies |
| A/E/M/T idf_component.yml | adapt 29,31 | Local registration via root CMakeLists.txt needs no registry manifest or automatic resolution | Build offline with explicit component paths, opt-in adapter separately |
| E/T CMakeLists.txt dual mode, A/M component roots | adapt 29 | [onewireeeprom_sources](../CMakeLists.txt) feeds native and IDF. Keep A's ESP32 source outside auto-built core | Compare source and link maps for one portable core |
| A/E/M/T platformio.ini, E platformio-pins.ini | adapt 29,32 | Add only tested example environments when ready, pin platforms under D024 | Check exact S3/S2 tools and no unreviewed download |
| A/E/T examples/esp_idf/basic CMake and sdkconfig.defaults, E nested platformio.ini, M examples/espidf_basic CMake | adapt 31 | Local example plus explicit backend, no inherited board defaults | Check target config and linked image independent of Arduino |
| T tools/check_idf_sdk_compile | adapt 31,36 | Native IDF jobs must also link beyond header compilation | Missing component fails link |
| A/E/M/T scripts/pio.cmd | adapt 29,32 | Managed Windows wrapper honors PLATFORMIO_CORE_DIR then user profile. Peer scripts hardcode user profile | Test missing installation, space in path and child exit code |
| A/E/M/T scripts/generate_version.py and Version.h | adapt 29 | library.json sole authority, deterministic Version.h. A uses --check, retain E/M/T sync, check, set and bump grammar extended for prereleases | Preserve 0.1.0-dev.1 across sync and bump, reject stale bytes |
| A examples/esp_idf/basic/main/GenerateBuildIdentity.cmake, E examples/esp_idf/basic/version_metadata.py, E/M/T VERSION_FULL | adapt 29,34 | Separate packaged SourceRevision.h replaces build timestamps and consumer Git lookup | Packed client and CLI agree on full commit, reject dirty claim |
| M tools/check_metadata_consistency.py, E tools/check_contracts.py | adapt 2,29,60 | Check version and policy across manifests, docs and generated headers | One stale version fails without mutating checkout |
| A tools/check_package.py, E/M tools/check_package_contents.py | adapt 29,61 | [verify_archive and prepare_client](../scripts/check_package.py) compare bytes and links, isolate consumer and test support | Missing, additional, linked or altered member fails, clean packed client runs |
| E/T examples/README.md and docs/README.md, A/E/M/T README.md | adapt 2,35,60 | Public start guide separates offline host, board and owner instructions | Compile shipped commands with only stated inputs |
| A/E/M/T Doxyfile | adapt 2,38 | Strict Doxygen 1.13.2 following E CI | Fail missing enum, parameter or member docs and check example page |
| A docs/ESP_IDF.md and example README, M docs/IDF_PORT.md, E/T docs/integration.md | adapt 31,32,35,60 | Document lease, bindings and per-backend integration | Compile both shells, test shutdown on failure |
| E docs/field-helpers.md | adapt 27,35 | Document codecs, synchronous lifetime and skipped units | Compare examples with helper vectors |
| A docs/MIGRATION.md | adopt 26,60 | Document compatibility and unsafe substitutions | Rebuild original CRC/ROM callers |
| A docs/AT21CS01_AT21CS11_complete_driver_report.md, M docs/DEVICE_REFERENCE.md, E docs/provenance.md | adapt 3,60 | Per-profile primary sources and implementation limits | Check revision, command and power evidence independently |
| A docs/IRREVERSIBLE_OPERATIONS.md | adapt 20,40,50,51,60 | Document each permanent change and denied path | Trace uncertain lock and unsupported simulation to tests |
| A docs/HARDWARE_VALIDATION.md, E/T docs/hardware-validation.md and validation.md | adapt 55–60 | Record exact fixtures and untested configurations separately | Reconcile measurements with approved captures |
| E/T docs/library-comparison.md | adopt 1,4 | This checkout-only comparison supersedes dated peer assumptions for local planning | Recheck both directions against pins |
| A/E/M/T CHANGELOG.md | adopt 60,61 | Match release history to implemented scope | Reconcile version, breaking changes and unsupported claims |
| M docs/RELEASE_CHECKLIST.md | adapt 60–62 | Candidate ledger covers metadata, CI, package, security and qualification | Withhold readiness for missing jobs or unsupported claims. Publication requires owner permission |

## Workflow jobs and reconciliation

All job names below resolve to `.github/workflows/ci.yml` at the named
pin. Follow [CI ownership](prompts/VERIFICATION.md#ci-ownership) and
the [local workflow](../.github/workflows/ci.yml). Stages 38 and 61
reconcile terminal results on the exact candidate. Pins supply precedents
only, including M's legacy compatibility build.

| Peer job | Decision and producer | Local owner and reason | Acceptance case |
| --- | --- | --- | --- |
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
Only the foundation and existing checkout, native and packaging paths have
local implementation evidence here. No peer supplies Dallas copy authority,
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
