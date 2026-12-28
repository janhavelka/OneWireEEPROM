# Portable transport mapping

[Stage 63](prompts/63_master-mapping.md) maps the provisional
[descriptor and replies](../include/OneWireEEPROM/Transport.h) to candidate
masters. Every cell inherits the evidence rules below. A named primitive is
a way to implement a callback conditional on those rules. Every physical
configuration remains unadmitted.

## Callback matrix

The inventory follows every field of `struct Transport` in declaration order,
grouped only where a flag, bound or borrowed input belongs to a callback.
The last four rows cover estimation, call outputs and lifecycle without a
dedicated callback. The function links point to the existing [reuse routes](prompts/REUSE.md#portable-core).
The [stage 13 cases](master-conformance.md#callback-and-ownership-traces)
and [stage 25 table](reports/prompt_25.md#cross-profile-faults-handoff)
supply independent tests. Use the named test cases with both timing gates
below. A fixed route still needs master and upstream arbitration if
the physical resource is shared by other clients.

Read each column with its [waveform and occupancy limits](#two-conformance-gates),
[SDK wait sites](#sdk-source-and-access-record) and the shared
[failure rules](#dispatch-completion-and-failures). The [primary source review](#primary-source-review) fixes the comparison
inputs. Every candidate still needs a qualified line and execution bounds.

| Descriptor fields or contract event | Core route and conformance case | GPIO bit-bang | RMT | Raw UART | DS2482-100 | DS2482-800 | DS2484 | DS2480B |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `line`, `context`, `ownerContext` | [openSession](../src/Bus.cpp#L129), `session_lifecycle` | Pin and timer owner | TX/RX pair and pin owner | UART and open-drain route owner | Dedicated bridge address and IO | One bridge, eight routes, channel-specific envelope | Dedicated bridge address and port | UART, bridge and IO owner |
| `owner` | [ownerStatus](../src/Transport.cpp#L317), `unexpectedAssist`, `cross_profile` | Owner epochs and authority | Same | Same | Same | Same, include channel topology in configuration | Same, include port settings | Same, include mode and baud configuration |
| `master` | [checkpoint](../src/Transport.cpp#L348), `resetScopes` | Local pin/timer state | Cached channel, request and timer state | Cached UART/pin state | Cached verified bridge settings | Cached channel readback and shared generation | Cached verified config and timings | Cached verified baud, mode, speed and pulse state |
| `nowUs`, `tickUs` | [remaining and budget](../src/Transport.cpp#L240), `deadlines` | Local monotonic timer | Local timer, convert RMT ticks outward separately | Local timer, convert baud and SDK ticks separately | Host timer, include I²C granularity | Host timer, include I²C granularity | Host timer, include I²C granularity | Host timer, include UART granularity |
| `callbackUs`, `upstreamUs` | [estimate](../src/Transport.cpp#L254), `bounds`, `waitBounds` | Pin/CPU exclusion, zero upstream | TX/RX/refill/queue/drain, zero upstream | Baud changes, FIFO/shift/RX/drain, zero upstream for direct IO | I²C command/pointer/status/poll/abort | Same plus channel select and verification | Same plus port setup/readback | Upstream UART command/response/abort |
| `acquire` | [open](../src/Transport.cpp#L416), `session_lifecycle`, `bridgeConflict` | Reserve pin and timing resources | Reserve both channels and buffers | Reserve UART, pin and RX state | Reserve the bridge address | Reserve whole bridge across ports | Reserve bridge and port config | Reserve bridge and host UART |
| `unlock` | [finish](../src/Transport.cpp#L911), `lostReservation` | Release key after pin/timer stop | Release after TX/RX, ISR and DMA stop | Release after TX/RX stop and pin safe | Release after idle and power proof | Same across all ports | Same, preserve timing provenance | Release after UART and bridge idle proof |
| `quarantine` | [quarantine](../src/Transport.cpp#L410), `unsafeOpen` | Latch local, keep cutoff | Latch TX/RX owner, keep cutoff | Latch local, keep cutoff | Latch bridge independently of I²C | One latch for all eight | Latch bridge independently of I²C | Latch independently of UART |
| `recover` | [open and cleanup](../src/Transport.cpp#L416), `resetScopes`, `refusedRecovery` | Confirm released pin and timer idle | Confirm channels drained and pin idle | Confirm shift/RX stop and pin idle | Independent release proof, verify standard configuration | Same, leave channel selection to verified setup | Same, verify port timing | Confirm pulse/line idle before mode and baud resync |
| `reset` | [resetLine](../src/Bus.cpp#L206), `reset` | Drive, release, presence sample and idle | TX reset symbol plus RX capture; pinned component refused | 9600 8N1 F0 echo plus line observer | B4h, fresh 1WB/PPD/SD plus idle proof | Same on verified channel | Same with selected port timing | Reset command and correlated response plus idle proof |
| `readBit` | [slot](../src/Transport.cpp#L584), `qualifiedCallbacks` | Read initiation then receiver sample | TX read symbol plus RX capture; pinned 2 µs refused | 115200 8N1 FF echo, fresh sample | 87h with one then fresh SBR | Same on verified channel | Same, port-specific sample/rise | Single-bit command with read initiation |
| `writeBit` | [slot](../src/Transport.cpp#L584), `transfers` | Timed low then release | TX symbol and terminal drain; pinned one fails B | 115200 8N1 00/FF plus release and echo checks | 87h with requested bit and terminal status | Same on verified channel | Same with selected port timing | Single-bit command, correct response and idle |
| `wait` | [wait](../src/Transport.cpp#L712), `deadlines`, `queuedReads` | Rounded local delay | Local delay, queue drained | Local delay, UART drained | Local delay outside I²C occupancy | Same under retained master lease | Local delay outside I²C occupancy | Local delay outside upstream UART occupancy |
| `maxTxBytes`, `maxRxBytes`, `writeBlock`, `readBlock` | [transferBlock](../src/Bus.cpp#L223), `blocks`, `transferFaults`, `cross_profile` | Omit, core uses slots | Optional encoded symbols/RX buffer with exact prefix; pinned path refused | Optional eight frames per wire byte; qualify stop/echo per frame | Optional A5h/write or 96h/read per byte | Same on verified channel | Same with port timing | Optional data-mode byte with escape handling; disable until prefix proven |
| `triplet`, `search` | [searchPass](../src/Search.cpp#L93), `search_conformance`, `bridgeFaults` | Omit, use slots | Omit, use slots when timing qualifies | Omit, use slots when timing qualifies | 78h, all three slots and fresh SBR/TSB/DIR | Same on verified channel | Same with port timing | Accelerator unsupported for this contract; independent slots required |
| `shared`, `select` | [open](../src/Transport.cpp#L416), `shared`, `bridgeConflict` | Fixed pin, omit | Fixed pair and pin, omit | Fixed route, omit | Fixed channel, omit | C3h and exact channel readback under one lease | Fixed port, omit | Fixed IO route, omit |
| `overdrive`, `speed` | [setSpeed](../src/Transport.cpp#L690), `resetScopes` | Separate timed waveform, disabled | Separate encoding, disabled | Baud and turnaround transition, disabled | 1WS config/readback, disabled | 1WS config/readback shared, disabled | 1WS and port timings, disabled | Speed control and response, disabled |
| `activePullup`, `apu` | [setApu](../src/Transport.cpp#L701), `shared`, `resetScopes` | No intrinsic APU | No intrinsic APU | No intrinsic APU | Separate APU config/readback | APU shared, config/readback | APU config/readback bound to timing | Slew/shaping separate from pulse; configurable APU callback unsupported here |
| `switched`, `autonomous`, `supply` | [estimate](../src/Transport.cpp#L254), `descriptors`, `copy_limits` | D023 timed bypass or proven continuous supply | Pinned API lacks powered handoff | No assist inferred from transmit | SPU/PCTLZ host release insufficient | SPU host release insufficient | SPU host release insufficient | Finite pulse candidate requires independent proof; indefinite disabled |
| `arm` | [poweredBit](../src/Transport.cpp#L783), `power_timer` `expired` | External edge sequencer, unique ticket | No supported arm | No supported arm | SPU before Single Bit or Write Byte, disabled | Same, all ports excluded | Same, port excluded | Reserve locally, no dummy pulse, disabled |
| `disarm` | [cleanup](../src/Transport.cpp#L732), `refusedSlot`, `cross_profile` | Confirm unused timed arm cancelled | Unsupported | Unsupported | Verify SPU clear only with proven no trigger; disabled | Same | Same | Confirm no pending pulse/slot independently; disabled |
| `finalSlot` | [finishPoweredSlot](../src/Bus.cpp#L242), `poweredTrace` | One reserved slot, autonomous edge-triggered hold | Unsupported | Unsupported | Next supported slot could trigger SPU; denied | Same | Same | Single Bit with pulse flag, association unproved, disabled |
| `complete` | [poweredBit and cleanup](../src/Transport.cpp#L783), `lostHost`, `releaseFailures` | Confirm ticket, floor, hold, cutoff and idle | Unsupported | Unsupported | No autonomous SPU-release evidence | Same | Same | Finite pulse needs cutoff/settle observation; stop command insufficient |
| `envelope`, `circuit` | [estimate](../src/Transport.cpp#L254), `waveforms`, `sampleUncertainty`, `copy_limits` | Pin/clock/load record, separate timed power | Clock/filters/refill/load record | Divider/echo/threshold/load record | Fixed slots and IO threshold/load record | Same per channel, all peers | Configured port extrema/load record | Host and wire timing separate; pulse/load record missing |
| `TransportPlan`, `TransportBounds` | [estimate](../src/Transport.cpp#L254), `bounds`, `waitBounds` | Passive, include CPU exclusion and pin/timer lease | Passive, include queues and TX/RX lease | Passive, include UART and pin lease | Passive, include I²C per call and bridge through cleanup | Same, add route setup and keep sibling ports excluded | Same, include verified port settings | Passive, include upstream UART per call and bridge through cleanup |
| `Dispatch`, `Reply`, `Transfer` | [command, block, finish](../src/Transport.cpp#L530), `qualifiedCallbacks`, `cross_profile` | Pin/edge completion | Request-tagged symbol completion | Request-tagged shift and echo | Fresh status after accepted I²C command | Same plus matching channel | Same plus matching port config | Matching command/response and proof of bridge completion |
| Cancellation and late completion | [prepare, poweredBit](../src/Transport.cpp#L506), `queuedReads`, `returnedStorage`, `lostHost` | Release or finish timer | Abort/drain RX, TX, DMA and ISR | Stop/finish frame, fence FIFO and IRQ | Bound polling, quarantine on missing terminal evidence | Same, block siblings on lost state | Same, retire port settings on loss | Drain upstream response and prove wire idle, pulse stays independent |
| Teardown | [Bus::end and finishSession](../src/Bus.cpp#L58), `session_lifecycle`, `lostReservation` | End after safe pin/timer release | End only after all request activity stopped | End only after UART and line quiescent | Idle, safe unlock, no outstanding I²C | All ports idle under the same master latch | Idle, safe unlock, no outstanding I²C | UART and bridge idle with confirmed power release |

## Dispatch, completion and failures

The record inventory below applies to all seven columns. The
[repository check](../scripts/check_repository.py) regenerates the
descriptor and these lists from [Transport.h](../include/OneWireEEPROM/Transport.h)
and [Types.h](../include/OneWireEEPROM/Types.h) and compares them in order.

| Record | Fields in declaration order |
| --- | --- |
| `TransportPlan` | `calls`, `gapUs`, `commands`, `waitUs`, `copy`, `borrowed`, `recovery` |
| `TransportBounds` | `jobUs`, `blockingUs`, `wire`, `master`, `cpu`, `upstream`, `power` |
| `Occupancy` | `totalUs`, `longestUs` |
| `OwnerState` | `connection`, `configuration`, `cancelled`, `authorized`, `envelopeId`, `poweredUs`, `exclusiveRom` |
| `MasterState` | `identity`, `generation`, `lease`, `route`, `speed`, `apu`, `assist`, `reserved` |
| `Dispatch` | `line`, `lease`, `phase`, `remainingUs`, `limitUs`, `envelope`, `circuit`, `supply`, `armId` |
| `Reply` | `status`, `phase`, `count`, `copy`, `sample`, `bits`, `heldUs`, `index`, `idleNs`, `beforeResetNs`, `resetHighNs`, `resetLow`, `presenceDelay`, `presenceWidth`, `armId`, `floorUs`, `safeUs` |
| `Triplet` | `first`, `complement`, `direction` |
| `Transfer` | `primary`, `cleanup`, `phase`, `index`, `txBytes`, `rxBytes`, `txOverflow`, `rxOverflow` |

Apply these rules to every matrix cell. The backend snapshots are bounded
local reads. An occasional bridge status poll belongs to its modifying
callback, with upstream and clock costs charged there. The owner maintains
connection, configuration, authority, envelope ID, powered age, unique ROM
assurance and cancellation. The backend tracks one identity, generation,
lease and reserved route, selected route, verified speed and APU, and
`Off → Armed → Active → Off` or `Uncertain`. A passive query never initiates
I/O or clears uncertainty.

For `Dispatch`, verify the line, key, phase and immutable envelope
before touching hardware. Use the same `remainingUs` horizon and
independent `limitUs` including release. Check the admitted circuit,
supply and `armId` for powered calls. Return `Reply.status` with
backend detail and matching phase, completed count and known failure
index. Only reset and a read slot return a boolean sample. Only a
complete triplet returns both samples and direction. Report guaranteed
final `idleNs` even on failure. Reset also needs `beforeResetNs`
and `resetHighNs`; give low, presence delay and width windows only
when observed. Omit samples and triplet bits on any error. Follow the
[phase, count and index rules](architecture.md#checked-callbacks) in
[`checked`](../src/Transport.cpp#L187). Reserve `NoDevice` for validated
absence above the backend. A reply with `Uncertain` is legal only for
a possible final trigger. Echo the ticket throughout the power sequence.
Only `complete` supplies `heldUs`, `floorUs` and `safeUs`, and only the
final slot can report `Possible`. At the API boundary, `Transfer` preserves physical TX/RX
counts and overflow separately from trusted read prefixes and verified
writes. `Confirmed` comes from profile completion handling. An accepted
write to a FIFO, bridge or driver queue cannot establish a completed
wire byte. For a failed read, retain counts and discard that callback's
data. Loss of the source also invalidates earlier read prefixes.

| Observation | Evidence required at the callback boundary |
| --- | --- |
| Contention, cancellation, deadline before dispatch | No wire action. Preserve foreign ownership. Report `Busy`, `Cancelled` or `Timeout`; return zero completed units and the matching phase. Mandatory cleanup remains possible after job expiry under its independent cap. |
| GPIO edge, RMT enqueue, UART FIFO acceptance, I²C command acceptance | Treat the first possible hardware action as dispatch. I²C ACK, UART TX-empty or a queued RMT transaction supplies acceptance evidence only. A timeout or NACK late in a multi-transfer exchange cannot erase earlier acceptance. Return `Transport` or `Timeout` with backend detail unless generation, evidence or line checks supply the primary cause first. |
| Interrupted or partial transfer | Return only the proven completed prefix in slots or in whole LSB-first wire bytes as requested. Index identifies the first incomplete unit when known. A partial byte contributes zero bytes. Keep observed progress once. Failed receive data is unusable, and there is no fallback replay after dispatch. |
| Missing samples, malformed result or stale completion | The backend must reject stale request IDs before forming a reply. The core can check the phase, count, samples and effect, but has no ordinary request ID field. Report `Protocol` for conflicting evidence, `Transport` for a failed exchange or `Timeout` for missing status at the bound. Prove idle before release. |
| Busy or low remains after timeout | Poll only up to the reserved abort and drain bound. A low short or malformed presence is `LineFault` and clean absence is a successful reset with false presence. An unproved pin release, bridge stop or residual queue prevents unlock. Refuse the backend if it cannot terminate independently of the caller and return storage safely. |
| Reset or state loss after possible dispatch | `MasterState::invalidate` retires the bridge generation, route, APU and speed on every line and preserves the reservation. Return `StaleBinding` when this is the first cause. Keep verified counts and possible copy exposure. A wire reset retires just the wire selection. Independent release and idle proof under the right key precede configuration reinitialization and verification. |
| Late or cancelled completion | Tag observations with request identity. Prove last access and stop of peripheral, DMA and callback before return. After possible final-slot dispatch preserve power even with cancellation, then report exposure and cleanup separately. A memory edit may finish the current unit's completion and verification under live authority after cancellation. It stops before the next unit. |
| Cleanup loss | Latch `Uncertain` on the owned master, preserve the first error and attach cleanup separately. Retain the key and context through explicit safe recovery. Never change a foreign lease. If unlock already dropped the key, reacquire for recovery. No ordinary traffic, channel change, power retrigger or teardown. A later passive `Off` or elapsed wall time alone cannot clear the latch. |

DS2482-800 channel write/readback pairs for channels 0 through 7
are F0/B8, E1/B1, D2/AA, C3/A3, B4/9C, A5/95, 96/8E, 87/87,
from the channel command table (Rev 6 p. 12). Validate the chosen pair
and the current generation under the same lease before ordinary
commands. Serialize command/pointer/status transactions against other
clients of that bridge. Release upstream occupancy between callbacks
while retaining the master reservation. For the I²C parts, inspect fresh
status when 1WB clears and read the appropriate pointer for received
data. Check SD first at reset. A short forces PPD low on both DS2482 parts,
but can set **both** SD and PPD on DS2484 (status registers on pp. 8,
9 and 9 respectively). Reject either short as `LineFault` with no sample.
LL records one level and cannot establish the duration of final idle.
Where the bridge cannot distinguish a malformed waveform, a pin held
low after status, or a stale internal state, require independent
observation or qualified bounds covering that condition.

A recovery callback confirms safe idle under the retained key and never
issues a 1-Wire reset. Verify standard speed and APU before traffic.
If the backend needs a bridge reset that changes its generation, invalidate
the whole master and fail the current request. A fresh explicit recovery
uses the new generation, still with the reserved route and key. A
successful recovery can then select and read back the route. An ordinary
operation starts with fresh binding and selection evidence.

The [stage 7 fake](../tests/support/FakeBus.cpp) models channels 0 and 1.
Before acceptance, `bridgeConflict` leaves the contending upstream lease
untouched. A wrong readback in `bridgeFaults` retires the route. An
accepted selection with no readback and no proof of retained configuration
in `bridgeStateLoss` times out and invalidates the master. A reset after a
valid selection or read instead first fails the generation check. All three
losses require recovery under the original key, fresh route readback,
then a separate wire reset and unlock. [Bus recovery](../src/Bus.cpp#L267)
leaves the affected driver offline. Another driver with the old generation
fails before acquisition. All eight codes match p. 12. Exercise the six
additional routes in a backend that implements them.

For 78h, wait for the full three-slot command even though DIR updates
at the second sample. Under [AN187](master-conformance.md#candidate-comparisons),
software sends the requested bit on 00, zero on 01 and one on 10.
Software stops after two reads on 11, while the I²C triplet sends one
before returning absence. A forced wrong target branch also stops
software before write and terminates the bridge pass after its forced
slot. DS2480B's accelerator result cannot always distinguish 00 from
11. Keep acceleration disabled for it. Verify exact cursor/ROM results,
counts, interrupted prefixes and the different remaining times with
`search_conformance`, `searches` and `bridgeFaults`.

## Two conformance gates

Run the [stage 13 waveform and lifetime checks](master-conformance.md#two-independent-checks)
independently. Values below are in µs unless marked otherwise. Let an edge
interval be `[earliest − early error, latest + late error]`. Bound the
timer grid, execution or bridge clock, propagation and effective receiver
threshold without counting shared error twice. Require each receiver
sample after worst rise and before its data or presence limit. A full
slot must include recovery above threshold even when the last sample
was low. The delay after a reset must cover the latest presence release
and required reset-high interval. The stage 13 common standard limits
apply to the whole permitted population. The original B 960 ceiling is
available only with at least 10 of preceding recovery and no DS2431 peer.

| Candidate and primary locator | DS2431 A1 and A2+ waveform gate | Original DS24B33 waveform gate | Callback, occupancy and independent evidence |
| --- | --- | --- | --- |
| [AN126 GPIO, 30 May 2002, Tables 1–2 and Fig. 1](https://www.analog.com/en/resources/technical-articles/1wire-communication-through-software.html) [source:ADI-AN126] | 480 reset and 15 read sample leave zero lower and upper error budget respectively. Adjust waveform and include both fall and rise at the receiver. | Same, and nominal zero low 60 sits on the lower limit. | Sum owner/lease, dispatch, maximum low/sample/release, masking or scheduler delay, final recovery and stop. Charge the whole synchronous call to CPU. Need an independent cutoff for switched power and a bounded execution model for reads. |
| [RMT 1.1.2, 6b17255, lines 49–52, 102–155, 261–265, 473–508, 535–555](https://github.com/espressif/idf-extra-components/blob/6b172553fdd4021ac79210fece111dc1b7e75b29/onewire_bus/src/onewire_bus_impl_rmt.c#L102) [source:ESP-ONEWIRE-RMT] | 2 read low fails the 5 minimum irrespective of the command write-one. | Same, plus 2 write-one fails the 5 minimum during commands in a read. | Lines 317–349 and 402–558 expose indefinite locks, fixed waits and no powered slot. Add refill and RX filter, clock changes, queue depth, TX/RX stop, ISR and DMA lifetimes to any redesigned path. A 500 reset also fails the DS28E04-100 comparison at or below 4.5 V. |
| [ADI UART, 10 Sep 2002, Figs. 1–10](https://www.analog.com/en/resources/technical-articles/using-a-uart-to-implement-a-1wire-bus-master.html) [source:ADI-UART] | For ideal 8N1 at 9600, F0 gives 5 low and 5 high bit periods (520.833 each). At 115200, 00 gives 9 low periods (78.125), FF gives 1 (8.681), initial data centre 13.021, total slot 86.806. Nominal reset, slots and sample fit if all guard, recovery and presence bounds hold. | Same nominal check, including the 5 minimum for command write-one and read low. | Use actual TX and RX divider corners for each interval, with the RX start recognition delay. Nominal sample leaves less than 1.980 after rounding up to ns. A zero frame leaves at most 3.680 of nominal margin above 5 recovery before rise and error. The first reset data centre is still in the low part of F0. Decode the whole echo in tolerance and prove receiver presence and idle independently if echo is ambiguous. Charge baud switching, frame (10 bit periods at slowest baud per slot), FIFO/IRQ and abort/drain. SDK UART waits below fail admission until bounded. |
| [DS2482-100 Rev 11 pp. 2–4, 6–14](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2482-100.pdf#page=7) [source:DS2482-100] | Reset 570–630, presence sample 66.5–73.5, write/read low one 7.6–8.4, write zero 60–68, read sample 13.3–15, recovery 5–5.6. Latest sample leaves zero late guard and earliest recovery leaves zero margin for loaded rise if measured from release. | Same, with zero downward write-zero margin. | Sum upstream acquire, address/frame/STOP, bounded stretch, command and finite status polls, internal slots, data pointer/read and drain. Require fresh status plus independent receiver timing and safe release evidence. |
| [DS2482-800 Rev 6 pp. 3–5, 6–15, 19](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2482-800.pdf#page=8) [source:DS2482-800] | Same published standard extrema and late guard refusal. | Same limits and zero downward write-zero margin. | Same plus channel command/readback and shared lease. Test timeout between channel acceptance and readback and retire route on lost state. |
| [DS2484 Rev 3 pp. 2–4, 6–18, Table 7](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2484.pdf#page=13) [source:DS2484] | With ±5%, 500 reset gives 475–525, 5.25 recovery gives 4.9875–5.5125. Both fail. Read sample 11.4–12.6 leaves at most 2.4 late guard and still needs an early rise check. | Same, and a 60 zero gives 57–63, failing B. A 57 low alone meets D. | Require settings readback, reset and recovery before any transfer. Before extra uncertainty a mixed-line reset setpoint must be in [480/0.95, 640/1.05], zero setpoint ≥60/0.95, recovery ≥5/0.95. Choose only actual discrete table settings when the complete envelope and sequential I²C wait proof are available. |
| [DS2480B Apr 2015 pp. 3–13, 16–22, 30–31](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2480B.pdf#page=9) [source:DS2480B] | Standard 60 slot and 3 recovery fail 65 and 5 respectively. | Same, plus 57 zero fails 60. | Count mode switches, escaped frames, bounded RX, shift and bridge execution. Correlate the response by command class. Reset does not echo the speed. No ordinary read or pulse admitted from these settings. |

For DS2482-100 and DS2482-800, run the same extrema case independently
against each profile. The matching numbers in the two published rows
share a test vector. A configured DS2484 setting or a separate
DS2480B host exchange needs its own bounds and stop evidence. For raw
UART, cover both the reset and data baud paths, including a failed
reconfiguration between them. For GPIO include a delayed release and
the scheduler or interrupt contribution to stop time. `waitBounds` and
`returnedStorage` exercise unknown wait bounds, excess elapsed time and
late access independently of the waveform fixtures. `queuedReads`
injects timeout and cancellation at each wait. For all three I²C
candidates `bridgeFaults` models upstream failure and stale or nonterminal
triplet status, and `bridgeStateLoss` checks selection and read completion
against the shared generation. These fixtures encode required refusals
for both original profiles. Actual SDK return traces belong to 31 and 32.

For a read with effective low maximum `L`, loaded rise `R`, sample
window `[a,b]` and combined propagation and receiver guard `G`, both
originals require `L + R + G ≤ a` and `b + G ≤ 15`. The two DS2482
windows require `R + G ≤ 4.9` **and** `G ≤ 0`. DS2484 has `L = 8.4`, so
`R + G ≤ 3` and `G ≤ 2.4`. In a separate synthetic test with variable `L`,
require `L + R + G ≤ 11.4`. With a 1 rise and 0.55 guard the latest low
is 9.85. `candidateEdges` accepts this endpoint and rejects 9.851.
Raw UART with the outward-rounded ideal
endpoints needs `R + G ≤ 4.339`, `G ≤ 1.979` and a rise of at most
3.680 for the zero frame with 5 recovery. Loaded recovery above 5
reduces the last allowance one for one. The independent reset sample
must meet `60 + R + G ≤ a` and `b + G ≤ 75`.

For a budget use
`T = sum(ceil(wait_i / tick_i) × tick_i × count_i) + execution + abort + drain + return`.
Compare with both the original job time left and independent callback
cap, without double counting an overlapped interval. For blocks multiply
by the maximum actual frame, command or refill count, and include
terminal RX plus bounded drain even on late completion. For I²C use the
slowest qualified clock, all address/ACK and pointer frames, maximum
stretch and contention. An unbounded term rejects, including an
unproved hardware busy or stop bound. Charge wire and master over the
lease, CPU conservatively over the synchronous call, upstream for each
bounded callback's upstream portion, and power from arm through safe idle.
Upstream UART occupancy applies to DS2480B because it hosts a separate
master. Direct UART frames occupy the wire and local UART.

Use [`estimateJob`](../src/Transport.cpp#L260) before dispatch. With
callback cost `C`, count open and finish, one recover when requested,
one select on a shared route unless already borrowed without recovery,
each ordinary command and one callback for a nonzero wait. Charge
one command per accelerated triplet or three on slots. Charge the full
number of blocks or eight slots per byte. Add the rounded wait once.
Each potential copy adds `4C + armUs + releaseUs` for arm, final,
disputed disarm and complete including autonomous time. Count the
seven preceding bit writes separately. Reject overflow or a job or
observation gap reaching half of the 32-bit clock period. Apply the
call cost to each call, add the gaps to the job and to borrowed leases,
and exclude the two passive borrower checks from upstream use.
Compare total and longest uninterrupted occupancy independently.

For a qualified descriptor the [initial timing check](../src/Transport.cpp#L27)
also requires `C × 1000` in ns to cover preceding idle plus maximum
reset low, rise and reset high, the maximum slot (three for a triplet),
and eight maximum slots per byte of the larger declared block. Those
are lower bounds on the required callback budget. Add every host and
upstream term not already covered. Require positive remaining time for
ordinary work. [Mandatory cleanup](../src/Transport.cpp#L732) still runs
after expiry under its independent limit and preserves the timeout.

## Primary source review

The waveform table links the [registered originals](references/sources.json).
See the [edition and digest record](reports/prompt_63.md#source-identity)
for access details. The [slave limits](master-conformance.md#waveforms)
come from the two original parts. [AN187 v1.1](https://www.analog.com/en/resources/app-notes/1wire-search-algorithm.html)
[source:ADI-AN187] Tables 1–3 and its 16 May 2003 correction supply the
search reference. Times below are in µs unless specified.

### Direct masters

- **GPIO.** AN126 Tables 1–2 and Fig. 1 assume uninterrupted generation,
  open drain and repeatable 1 µs delays. Standard low/high pairs are
  6/64 for one, 60/10 for zero and 480/480 for reset. Read releases at
  6, samples at 15 and ends at 70. Presence is sampled 70 after release.
  The example adds no preceding reset idle. Prove that idle separately.
  A candidate with the synthetic worksheet's 1 rise and 0.55 guard
  already fails the read sample. Zero recovery needs rise plus loaded
  idle within 10. Reset high has no shortening margin on a mixed line.
- **RMT.** At 1 MHz the pinned file defines reset 500/480, zero 62/5
  and one 2/65 (24–31, 49–52, 102–155). The zero leaves no rise margin
  with 5 recovery. Both read paths send ones through the bit symbol or
  LSB-first byte encoder (261–265, 473–508, 535–555). RX filters at
  1 and stops on a long pulse at 980. Decoding compares captured low
  duration with 15. It cannot certify a sample aperture or exact count
  from an RX event alone (225–244). `onewire_rmt_check_presence_pulse`
  (206–221) requires delay **above** 15 and width **above** 60 and
  omits upper limits. A legal 15/61 or 16/60 can be missed. Never
  translate line 419's `ESP_ERR_NOT_FOUND` directly to clean absence.
- **RMT lifetime.** `onewire_new_bus_rmt` (246–350) allocates storage,
  configures open drain differently across IDF 6, queues an initial
  release and installs six methods without power control. TX depth
  is four. The ISR sends to a one-entry RX queue without checking
  delivery (165–173, 317–328). Reset and bit reads wait up to 1000 ms
  by SDK parameter, as does each byte-read chunk. S2 uses up to eight
  bytes per chunk, S3 submits one buffer with 48-symbol channel
  memory. Bound refill service on long transfers. Writes pass 50 ms
  to TX wait-all (402–558). All five paths first take a mutex with
  `portMAX_DELAY`. A timeout and mutex release prove neither TX stop
  on caller or stack data nor absence of a stale RX event. Require
  request correlation, exact symbol counts, stop and drain before
  reuse or destroying encoders and channels (362–396).
- **UART.** Apply ADI Figs. 1–10 with a qualified open-drain interface,
  RX observing the bus, one correlated 8N1 echo per frame and an
  independent reset observer. For FF read clocks, require the qualified
  first data sample and consistent subsequent levels. A later low after
  release, missing echo, framing error or overrun invalidates the
  affected byte. Compare writes against their echo. Preserve only
  preceding complete bytes on an incomplete frame. Drain before each
  divider change. The [baud calculation](#uart-sampling) bounds the
  sample even when extra idle is allowed between frames.

### I²C bridge execution

Apply the command tables on DS2482-100 pp. 9–14, DS2482-800 pp. 10–15
and 19, and DS2484 pp. 10–18 under the bridge reservation.

1. After power-up allow 100 µs before I²C on the DS2482 parts and 2 ms
   on DS2484, also 2 ms on DS2484 wake (electrical tables pp. 3–5).
   Device Reset F0h ends wire activity and sets RST. It is required
   after DS2484 power-up. Respect the 525 ns command maximum. Do this
   setup with safe power before binding. During service an unexpected
   RST invalidates the whole generation even when 1WB reads clear.
   DS2482-800 reverts to IO0. DS2484 loses port settings. Its PDN
   removes slave power even outside sleep (p. 7 Table 2). Invalidate
   powered age on supply loss and recheck startup before any reset.
2. With 1WB clear write D2h with upper nibble complementing the lower.
   Read back the low nibble with high zero and require RST clear.
   Keep bit 1 zero (PDN on DS2484), SPU clear and 1WS standard.
   C3h selects a channel on the -800 but **adjusts a port parameter**
   on DS2484. Verify all eight DS2484 port codes in order, including
   both speeds, recovery and pull-up. E1h sets the read pointer.
   Pointer values are F0h status, E1h data, C3h configuration, D2h
   channel on -800 and B4h port configuration on DS2484.
3. For an idle bridge, bound possible dispatch from the falling SCL
   edge of the command ACK for B4h/96h, the parameter **MSB** for
   87h/78h and data **LSB** for A5h. The latter three can start before
   parameter ACK. Losing that ACK cannot establish non-dispatch.
   Add up to 262.5 ns from that edge to wire start. Poll fresh status
   with a finite bound. Require 1WB clear and no reset before taking
   the sample or changing the pointer to fetch a byte. A failed data
   fetch cannot supply a trusted byte even after eight proven clocks.

Both DS2482 parts specify slot 65.8–72.8 and reset high 554.8–613.2.
Conservative internal maxima rounded up from the specified SCL edges
are 1244 for reset, 74 for one slot, 219 for triplet and 583 per byte.
Budget all additional I²C work. The descriptor uses independent endpoints,
so `65.8 < 68 + rise + 5` also rejects a tight block. This combines
bounds conservatively. The timings share a generator (p. 4 note 5 and
p. 5 note 15), so these extremes need not occur together. Even with
correlation the 15 sample leaves no positive late guard. Observe the
1 nF standard load guidance and use the tighter participant limits.

For DS2484, `candidateEdges` uses Table 7 standard codes 7, 6, 6, A
for reset, presence, zero and recovery. Applying ±5% to 580, 68, 64
and 15.25 gives 551–609, 64.6–71.4, 60.8–67.2 and 14.4875–16.0125.
Slot is zero plus recovery, 75.2875–83.2125. Reset spans twice the low,
leaving at least `2 × 551 − 609 = 493` high even with independent
bounds. The corresponding internal maxima are 1219, 84, 250 and 666.
This is a passing **synthetic timing** control on both originals. Code 8
for presence alone reaches 75.6 and fails. Require loaded rise, fall,
short sampling (7.6–8.4 on all three bridges), clock and threshold
checks again for any actual port. No I²C SDK path here passed both gates.

### DS2480B execution

Follow pp. 3–7, 11–13, 16–17, 22 and 31. After a confirmed master
reset the first 9600-baud Reset byte calibrates without wire traffic
or response. A subsequent standard C1h initiates reset. Track command,
data (E1h) and check mode (E3h in data mode, doubled for literal E3h).
Correlate one transaction at a time despite the one-byte buffer.
On a framing fault or lost mode retire state before any mode-dependent
byte. Verify parameter readback including baud. Require the exact reset
class and revision, ignoring reserved bit 5. Low bits 00 indicate short,
01 presence, 10 alarm and 11 absence. Reject short or unexpected alarm.
Single Bit uses bit 4 for requested value and returns two equal low
bits for the sample. Reject mismatches and stale replies.

Nominal reset is 512 low and 584 high with short sample at 8 and
presence sample at 72. A low short sample instead adds a 4096 wait
before retesting. Reserve the alarm path too (p. 31 note 14 gives
5130 for activity). Include host frames and response latency. Do not
apply the device UART bit tolerance to the wire waveform. At standard
speed read low is 8 and sample 11. Within a flexible-speed byte, zero
low stays 57. Reaching slot 65 needs recovery at least 8. This same
parameter offsets the read sample, making it at least 16 even at the
shortest read low. Extra idle between individual commands requires
separate proof and cannot repair B's zero low. No flexible mode admitted.

## SDK source and access record

Inspected the two clean native SDK revisions below, the committed
reference blobs of IDF 5.5.5 and installed Arduino 3.3.11 sources
offline. The listed line numbers are in the indicated revision, with
paths relative to `components` for IDF and `cores/esp32` for Arduino.
IDF 5.5.5 has local changes, including in UART, GPIO headers and timer.
The line review used the Git object and gives no claim about those
changes or the Arduino prebuilt library's exact build provenance.

| Source path and symbols | IDF v6.0.1 `8c19b156084a0753687347cca1f5355782893533` | IDF v6.1.1 `051e4c4eb20346e043cdd47bc388fde75ff8af63` | IDF v5.5.5 `b774170ff46c393eeb5e495ea37936038d3f4f4f` | Evidence consequence |
| --- | --- | --- | --- | --- |
| `esp_driver_gpio/src/gpio.c`, `gpio_set_level`, `gpio_reset_pin` | 248, 468 | 249, 496 | 245, 462 | GPIO level and mux operations require actual open-drain setup, register-to-pin latency, threshold crossing, clock and ISR bounds. |
| `esp_timer/src/esp_timer_impl_systimer.c`, `esp_timer_get_time` | 75 | 75 | 75 | Use one monotonic microsecond domain for host checks. That timer read gives no bound on a preempted host delay or an autonomous cutoff. |
| `esp_driver_rmt/src/rmt_tx.c`, `rmt_transmit`, `rmt_tx_wait_all_done`, `rmt_tx_disable` | 517, 576, 806 | 521, 580, 812 | 525, 584, 810 | TX retains payload through queue/encoding, queue acquisition can block by default, waits apply per inflight transaction. Nonblocking submission still requires stop, completion and permanent end of argument use. |
| `esp_driver_rmt/src/rmt_rx.c`, `rmt_receive`, `rmt_rx_disable` | 345, 527 | 351, 529 | 363, 526 | RX owns the submitted buffer while armed. Bound stop and carry request identity through ISR and DMA callbacks. |
| `esp_driver_uart/src/uart.c`, `uart_wait_tx_done`, `uart_write_bytes`, `uart_read_bytes` | 1547, 1691, 1727 | 1645, 1789, 1825 | 1485, 1629, 1665 | TX has unbounded lock/FIFO paths and TX-done waits can take both a lock and a completion semaphore. RX takes a mutex and can wait again for data. A wrapper with a timeout parameter does not prove a global cap. |
| `esp_driver_i2c/i2c_master.c`, synchronous lock, transmit, transmit-receive | 1004, 1294, 1305 | 1019, 1305, 1316 | 1012, 1305, 1316 | A lock wait precedes transaction execution. Host controller reset after error cannot establish the bridge's wire completion or assist state. Keep async mode disabled until argument lifetime and queue/abort bounds are proved. |
| Arduino 3.3.11 `esp32-hal-gpio.c` 109–197, `esp32-hal-misc.c` 204–228 | — | — | 55.03.311 platform family | Trace GPIO periman ownership and the timer-backed busy delay before assuming deterministic pin service. |
| Arduino 3.3.11 `esp32-hal-rmt.c` 43–48, 340–435 and `HardwareSerial.cpp` 132–136, 581–590 | — | — | 55.03.311 platform family | Both mutex macros use `portMAX_DELAY`. RMT RX timeout returns from an event wait without proving the submitted buffer stopped. Serial write forwards to the UART HAL. Refuse these blocking wrapper paths without independent bounds. |

For the same three Git objects, in the same column order, the wait
sites below determine the compositions used in [`sdkWaits`](../tests/test_master_conformance.cpp).
Repeated uses of a timeout need separate charges unless the SDK
subtracts time already spent. Converting milliseconds to SDK ticks
does not guarantee elapsed time at return. Bound tick phase, scheduling
and return latency separately.

| Path in the files above | 6.0.1 | 6.1.1 | 5.5.5 | Consequence |
| --- | --- | --- | --- | --- |
| RMT TX submit and wait-all | 528–536, 580–585 | 532–540, 584–589 | 536–544, 588–593 | Default submit can wait indefinitely. Multiply the completion wait by the maximum in-flight count. |
| UART baud set/get | 376–415 | 489–528 | 373–412 | Drain both directions before changing baud. Verify the setting and clock source. On failure retire the configuration, reject delayed echoes, prove idle and reinitialize before traffic. |
| UART TX-done, transmit and RX | 1554–1600, 1635–1664, 1735–1739 | 1652–1698, 1733–1762, 1833–1837 | 1492–1538, 1573–1602, 1673–1677 | TX-done subtracts elapsed ticks before the completion wait. The write path still uses indefinite waits. Charge RX mutex and each receive fragment separately. Apply this to both direct UART and DS2480B. |
| I²C synchronous transaction and `s_i2c_send_commands` | 1003–1028, 675–719, 534–594 | 1018–1043, 679–723, 538–598 | 1011–1036, 683–725, 542–602 | The same timeout can recur for the bus lock, each command semaphore and the event. Include NACK busy polling through the tick beyond timeout and controller reset. Repeat for each transfer including status and readback. |

Installed pioarduino 55.03.311 and core 3.3.11 match the package
manifests. The S2 and S3 library `versions.txt` line 2 both identify
IDF v5.5.5 `b774170ff46`. The two `sdkconfig` files show HAL locks
enabled, RMT TX/RX cache safety and UART ISR in IRAM unset, and a
1000 Hz tick (S2 lines 528, 1033–1040, 1086, 1655 and S3 lines 632,
1761–1768, 1814, 2424). Handler placement alone cannot bound service
through flash or clock changes.

- `esp32-hal-uart.c` lines 122, 1704 and 1762–1777 add a blocking
  lock and delegate to IDF. A write call provides no echo or shift proof.
- `libraries/Wire/src/Wire.cpp` lines 423, 445–458 and 482–539 and
  `esp32-hal-i2c-ng.c` lines 19, 237–275, 295–321 and 341–372 add
  indefinite lock paths before IDF transmit, receive or combined transfer.
  Refuse these paths without an independent bound even for a status read.

The native cases use synthetic bounds. With 4200 µs left, four
independently bounded 1 ms waits and 200 µs for exit fit. A fifth
wait fails despite a local cap of 6200 µs. A 1100 µs reset cap leaves
100 µs for GPIO overhead in the 520 + 480 control, or 58 µs after
the ideal UART frame rounded up to 1042 µs. Neither control supplies a
firmware timing guarantee.

## UART sampling

The nominal 9600-baud F0 echo has its first two post-release centres
at 52.083 and 156.250 µs. A permitted 60–120 µs presence pulse falls
between them. An unchanged echo therefore cannot prove clean absence
for either original across the admitted timing windows. Require a
separate timed sample or capture at the receiver before admitting reset.

With qualified transmit baud extrema `bTX,min` and `bTX,max`, the ideal
duration for an edge at bit boundary `n` lies in
`[n/bTX,max, n/bTX,min]` seconds. Expand it by the receiver threshold and
edge uncertainties. With receive baud extrema and start recognition
delay `d`, the first data centre is bounded by
`[dmin + 1.5/bRX,max, dmax + 1.5/bRX,min]` from the transmitter's start.
Apply the same computation to each echo bit, include the receiver's
sampling aperture, and compare the latest sample with the participant
limit and the earliest sample with the latest release and loaded rise.
Compute preceding idle and recovery from the latest low release to the
earliest subsequent falling edge. A nominal fixed frame time supplies
neither an actual baud tolerance nor an SDK callback bound.

## Power and admission

Apply [D033](prompts/SILICON.md#copy-admission) to each candidate, even
if its ordinary slots qualify. Prove aggregate current and
`Vsource,min − Iload × (Rsource + Rdrive + Rloop) − Vloss ≥ Vfloor`
at the device, with overshoot below every peer's ceiling. Separate
APU edge shaping from resistive supply and from switched copy assist.
DS2431 A1/A2+ needs up to 0.8 mA at 2.8 V for 12.5/10 ms starting
5 µs after the standard-speed trailing edge. Original DS24B33 needs
up to 2 mA at 2.8 V for 5 ms starting at that edge. Even with ideal
3.3 V and 300 Ω, 2 mA leaves 2.7 V. Keep switched zero-offset copies
withheld on hardware under D051/Q023. A separately proven continuous
supply can hold the floor without a switch handoff.
The native `handoff` and `rawPulse` cases in `copy_limits` check
refusal for the missing handoff limit and unsupported pulse voltage.

`arm` reserves the final bit and a never-reused ticket. Prove unused
arm expiry and disarm without a slot. If trigger cannot be excluded
after an error, report `Possible`, preserve the whole hold and
observe release and recovery with the same ticket. The timer or
external circuit must run through a host stall or host reset within
the stated limits. Report latest floor attainment, earliest possible
loss of adequate power and latest safe idle from final low release.
A program completion byte after return and paired readback remain
separate profile evidence. No hardware supplies admissible power from
this mapping. GPIO with the D023 independent bypass is the initial
switched candidate. RMT and UART would need a separate bounded
handoff/cutoff implementation. DS2482-100, DS2482-800 and DS2484
host-ended SPU, including an external switch slaved to it, lacks that
release bound. DS2480B finite pulse needs guaranteed loaded floor,
duration, trigger association and release through loss of host and
bridge state. Its host-ended option is withheld. All seven lack the
complete voltage-specific [D035](prompts/SILICON.md#add-only-programming)
interface. A resistive `CopySupply` and a host stop command cannot
admit any EPROM pulse.

- DS2482-100 p. 7, DS2482-800 p. 8 and DS2484 p. 8 arm SPU immediately
  before Single Bit or Write Byte. Verify it clear before ordinary work,
  especially reset. The last slot can start a hold even if status is lost.
  A subsequent wire command, SPU clear or Device Reset can end that hold,
  all dependent on the host. Never issue traffic to establish release.
  PCTLZ on the -100 tracks the hold. On DS2484, APU selection changes
  the turn-on threshold. Neither supplies an autonomous deadline.
- DS2480B pp. 6–8, 13 and 18–21 distinguish a pulse, automatic
  after-byte operation and Single Bit with bit 1 set. The latter starts
  assist at slot end and returns a second response on pulse completion.
  It cannot by itself prove power from the required low-release edge.
  Do not use the after-byte dummy pulses for arm or disarm. Table 4's
  5 V duration codes 000–101 span 16.4–1048 ms. Exclude forbidden 110
  and indefinite 111. F1h needs a live host. The separate 12 V option
  supplies no D035 authorization, voltage envelope or exposure control.

## Reruns and observation handoff

For 31 and 32 repeat all [matrix cases](#callback-matrix) including
`session_lifecycle`, `transfers`, `master_conformance` (`waveforms`,
`sampleUncertainty`, `candidateEdges`, `sdkWaits`, `waitBounds`, `returnedStorage`),
`reset` (`observations`, `failedReset`), `search_conformance`,
`transport_contract` (`qualifiedCallbacks`, `shared`, `queuedReads`,
`poweredTrace`, `lostReservation`, `searches`, `unexpectedAssist`),
`fake_bus` (`bridgeFaults`, `resetScopes`, `transferFaults`),
`power_timer` (`expired`, `lostHost`, `lateReturn`), `power` (`releaseFailures`),
`copy_limits` (`handoff`, `rawPulse`) and `cross_profile --full`
including `bridgeConflict` and `bridgeStateLoss` before and after
channel readback and at the first returned memory byte. Check sibling
refusal, explicit recovery and rejection of the old generation.
`lostHost` freezes caller time while the simulated hardware clock
continues through cutoff and recovery, including lost bridge state.
Repeat the two gates with actual callback captures for each implemented
route and profile, including read-only requests. Keep the fixture expectations
separate from backend implementation. Retain the matrix refusal for
omitted acceleration, power and other unproved optional operations.

[Stage 56](prompts/56_hil-observation.md) needs the **matching**
[36 IDF](prompts/36_audit-idf.md) or [37 Arduino](prompts/37_audit-arduino.md)
acceptance for the exact standard-speed read row. Match its linked
binary, SDK/component revisions, target, settings, channel, line
generation and exact profile with the [55 worksheet](prompts/55_bench-protocol.md).
Use the stage 31 or 32 producer row and revision from the review's
`accepted` subset in 56's `uses` and name the matching review in `inputs`.
Check the stage 33 shell, linked objects, interrupt placement, clock
changes, flash stalls and SDK configuration on that target. The review
must repeat the two gates with traces and bounds for admission,
reset/presence, reads and command writes,
search, failure drain, cancellation, recovery and safe teardown.
Verify no reachable programming, lock, secret or restoration path in
that run. The worksheet must define topology and silent peers, supply
and temperature corners, loaded rise, fall, idle and guard intervals
at the receivers, instrument uncertainties, occupancy and workload
limits. Bind them to route and configuration. Include changed topology,
capacitance, recovery, ambiguous identity, absent target with a peer,
stale evidence and disagreeing reads in offline replay. Preserve trace
coverage of boot, inventory and bracketed paired reads, and include the
read-only soak, initial/final image comparison and workload margin in
the later evidence. Freeze the stage 33 workload, duration, sample and
heap limits and stop conditions in 55. Use its offline validator for
the transcript and captures, including equipment uncertainty and
missing or clipped intervals. Reject a mismatch before observation. The accepted
row links, actual data and private permission belong to those stages.
