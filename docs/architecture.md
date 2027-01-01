# Architecture and transport design

The portable core implements CRC and ROM-ID helpers,
[synchronous results](../include/OneWireEEPROM/Types.h), a
[transport contract](../include/OneWireEEPROM/Transport.h) and
[Bus sessions](../include/OneWireEEPROM/Bus.h) with standard reset,
presence, ordered byte transfers, bounded Search ROM and Match ROM.
The programming power path accepts synthetic requests in host tests.
[Exact profiles and passive planning](device-profile-contract.md#passive-planning)
and [driver checks](#driver-health) cover the two originals.
The host suites exercise raw and corroborated DS2431 data reads,
paired control reads, [ordinary writes](#ordinary-ds2431-writes)
and [separate protection operations](irreversible-operations.md).
They also exercise original DS24B33 reads, [page writes](#original-ds24b33-writes)
and interrupted programming recovery on the simulator.
Platform implementations remain planned.

## Responsibilities

~~~mermaid
flowchart TD
  PC["Offline tool"] --> TEDS["TEDS codec and storage mapping"]
  TEDS --> FILE["File or RAM image"]
  FW["Local port owner"] --> TEDS
  TEDS --> STORE["Optional adapter in TEDS"]
  STORE --> MEM["OneWireEEPROM exact chip driver"]
  FW -->|Chip access only| MEM
  MEM --> BUS["Caller-owned 1-Wire transport"]
  REMOTE["Remote client"] --> DATA["Published results from the port owner"]
~~~

Arrows show possible calls. Select one source for a TEDS read. Only the
optional adapter depends on both libraries. A local owner can start with
chip reads alone. Offline tools and remote clients need no driver. See
[consumer integration](consumer-integration.md) for admission and publication.

## Portable core

Use one synchronous call path from a serialized owner. Keep each piece of
mutable state in one place. A captured generation is a check against its
owner's current value.

| Owner | State and lifetime |
| --- | --- |
| Firmware | Physical port, connection and configuration generations, buffers, scheduling, authority and durable records. |
| Backend | Hardware, shared master generation, route, speed and power state across its lines. |
| Bus | Borrowed backend, line binding epoch, bounded driver claims in caller storage and transient wire selection. A session holds or borrows the reservation and carries one absolute deadline. |
| Driver | Borrowed bus, configured ROM and exact profile, health and diagnostics. Several drivers can use one bus in turn. |

Bind without traffic. Under [D053](decisions.md#foundation-audit) use one
Bus per physical route. A claim excludes competing software bindings.
Memory access also needs independent assurance of unique responders or
controlled isolation, an exact profile and current permission.
Before any initialization traffic check admission,
port readiness and lease ownership. For a read on an initialized target,
check the range and budgets, acquire or borrow the lease, select and read,
then finish cleanup and return evidence. Only the acquirer releases a
lease. A firmware owner already executing a request calls directly without
queuing to itself. Optional bridge commands, faster speeds and programming
power add no prerequisites to a standard read that does not use them.

The [exact-profile contract](device-profile-contract.md) defines device semantics.
Do not force devices with different command state machines into a single table of
capacity constants. Share proven protocol operations and keep variant behavior
explicit. Alternative silicon may share a family code without sharing write rules.

### Memory planning

[planMemory](../src/Memory.cpp) reads the bound descriptor through
`Session::transport` without opening a session. It shares `searchPlan`
with inventory and directed probes. The private `estimateJob` extends
the [transport estimate](../src/Transport.cpp) to count every power
interval in one call. It charges setup and exit once per call, sums
the independently bounded arms, holds and releases, and retains the
longest single power interval. A borrowed lease spans any job gap.
Raw transport calls permit one powered slot. A memory session admits
the whole edit with `estimateJob`. Before staging and through each
trigger it reserves all pending rows, including verification and exit.
An equal skip retires that row's allowance without a power dispatch.

`checkGrant` reuses `checkOwner` from the transport checkpoints.
Serialize these checks with route and permission changes. The owner
keeps permission, copy history and its envelope record current.
`Driver::read` shares the passive binding and grant checks and performs
the live checks inside the opening budget before acquisition. Keep
caller claims, authority and fresh wire evidence distinct through release.

### Session ownership

Start backend, Bus and drivers in that order. Serialize all access,
including passive checks and changes to either end of a claim move.
Dedicate the caller's slot array to the Bus. The full ROM identifies a
software claim within that route. A fresh serial distinguishes even the
same owner reclaiming the same slot. A successful Bus replacement retires
the old epoch and claims. Exhausting the epoch permits final shutdown
only. A stale driver must discard its old token before a fresh bind.

[Session](../src/Session.h) is internal. Open once, pass by reference
and return through `finishSession` even on failed admission. Selection
expires at session exit or a reset attempt. Check cursor stamps against
the live connection, configuration, binding and shared master generation
on use. A cursor can span wire resets. Use `Session::wait` only with
independent resources. Callers must also exclude indirect wait cycles.

For a borrowed job the owner reserves and verifies the route first.
Pass the original deadline including gaps and the remaining work plan.
The owner alone can release the reservation after confirmed safe cleanup.
With library acquisition the stationary Bus supplies the private key,
which survives the call. Explicit recovery uses that key if retained.
For a borrowed recovery retain the owner's key. Recovery may restore
a reset master under the same reservation. Refresh the master generation
before further ordinary work. With a new job window the owner must
explicitly admit recovery and account for the entire outstanding hold.

If the owner's configuration changes during a failed release, the old
reservation cannot authorize traffic under the new configuration.
Preserve the possible effect, keep the backend alive and the master
blocked. The backend owner must independently establish safe idle and
resolve the old reservation before rebinding. Never force a reset,
replay a write or change a generation back to regain access.

Shut down drivers, then end each Bus and finally stop the backend.
Release borrowed reservations before shutdown. Keep contexts, slots
and keys alive through successful teardown. Destruction does no I/O.
Standalone recovery uses one checked reset. Driver recovery keeps
the session open for the targeted search to supply that reset.

### Driver health

The [Driver](../include/OneWireEEPROM/Driver.h) borrows one Bus. Its
[Config](../include/OneWireEEPROM/Config.h) includes a full ROM, a proven
part and marking class, a reviewed operating window, owner assurance and
a nonzero fault threshold (default three). Bind checks the profile and
window before moving the claim. It makes no transport queries. Connectors,
debouncing, reconnection, backoff and admission belong to firmware.
Calls are synchronous. Never re-enter a callback or run another operation
on a shared resource during a call.

| Tracked outcome | Health and eligibility | Accounting |
| --- | --- | --- |
| New binding or end | Uninit, no target evidence | Clear counters and times |
| Target verified through cleanup | Ready, initialized, present | Increment success and clear streak |
| Confirmed absence, including a lost branch | Offline, uninitialized, absent | Increment absence and clear streak |
| Dispatched transport failure | Degraded below threshold, otherwise Offline. Clear initialization and presence evidence | Increment faults and streak |
| Failed cleanup or unavailable power during dispatch | Offline, no reusable evidence | Charge one failure even with another primary error |
| Trustworthy read with different data | Keep health and report semantic failure | Good transport, reset streak, retain error |

Repeated bind to the same route and ROM retains history and cannot
lift Offline. Changing the evidence, window or assurance clears the
observation and requires another check. Changing the threshold applies
to the existing streak. Only explicit successful
`recover` restores an Offline binding. `initialize` and `recover` update
health once after session cleanup. `begin` calls bind then initialize.
Probe, caller validation, pre-dispatch refusals, cancellation, denied
authority and contention stay neutral unless cleanup fails or a dispatched
setup leaves the master quarantined.
`recordHealth` counts calls, including a dispatched bridge failure during
acquisition. Every counter saturates at UINT32_MAX. Status retains the
latest tracked result and last error separately. Optional times are
the last bounded transport samples in microseconds modulo 2³². A zero
sample is valid. The DS2431 tests include mismatched readback.

`getSettings()` copies cached state. With no valid claim, including a
retired Bus epoch, it returns an empty unavailable value. A live claim
reports configuration and epoch from bind. Connection and master generation
describe entry to the last tracked session or zero when unknown. Supply a
nonzero owner connection for each active Driver check.
`isCurrent` passively compares that source and generation, excluding
the independently managed content revision. No getter polls the backend.
A positive observation can become stale as soon as the lease ends.

`checkAccess` rejects uninitialized or Offline drivers before querying
the owner. It binds the request to this claim and exact declaration,
requires configured uniqueness or isolation plus live assurance under
`checkGrant`, and compares the master generation and power state.
A successful preflight supplies no reservation or command permission.
The read session pins the same source through cleanup. A bus-wide
presence pulse alone cannot identify a target.

After an inconclusive probe, withhold ordinary authority even if all
generations match. On absence or replacement, advance connection and
retire old permissions. Admit a fresh check separately. Recovery confirms
safe release, restores the route and uses one standard reset for Search
ROM. It keeps the lease through generation checks. Borrowed leases stay
with their owner. Save earlier write evidence outside the driver across
recovery, end and rebind. A possible copy remains chargeable.

### Qualified wire operations

The owner reviews the [electrical worksheet](../tests/README.md#route-admission)
once per configuration. Share one immutable `LineEnvelope` per route
through teardown. The owner vouches for all inputs and the match between
the qualification and backend. Keep the record and these limits alive
while a reservation is retained. Before changing the setup, withdraw
approval and retire the binding safely. Increment the configuration even
for an in-range change. Discovery cannot narrow the permitted population.

The backend must receive the configured envelope in `Dispatch` and
deliver its entire waveform on every path. Include the longest block,
abort, line release and recovery in `callbackUs`. A successful callback
guarantees all unmeasured edges are in range. If a guarantee is lost,
report failure. Include measurements only for edges actually observed,
with their uncertainty. A bridge with a presence bit alone must leave
the pulse measurements absent. `idleNs`, `beforeResetNs` and
`resetHighNs` are lower guarantees. No timestamp accuracy is inferred
from them. The elapsed clock check is an additional lower bound.
When the last read sample is zero, final idle cannot predate that
sample. For a successful block use bit seven of the final byte. Ignore
failed RX data. The worksheet reserves the maximum required receiver
margin, including uncertainty, at each end of the sample window.

1. Recheck owner identity, envelope ID, supply age, route and settings at
   the callback boundary. The owner supplies a conservative saturating
   age since minimum supply, accounting for initial charging. Wait out
   spontaneous power-up presence and any oscillator startup. A premature
   request returns Busy. The caller schedules any later attempt.
2. `Session::resetLine` drops selection and participant speed knowledge
   before each attempt. Require `beforeResetNs` above threshold before
   driving low. Reserve `resetHighNs` after the rise, even on failure
   or clean absence. Effective reset low ends at the threshold. Allow
   an additional rise after presence releases, before final idle starts.
   For example, 60 µs delay, 240 µs presence, 1 µs rise and 5 µs recovery
   require 306 µs in total. Overlapping pulses can keep a mixed line low
   longer than any individual pulse. Check the latest release too.
   The [standard timing constraints](first-profile-evidence.md#electrical-boundaries)
   include the mixed-population rule. An inconclusive low pulse requires a
   fresh, admitted full reset. A verified bridge clock setting alone says
   nothing about participant speed. A wire reset leaves connection and
   master generations unchanged. No legacy shortcut, hard reset or
   overdrive transition is admitted.
3. Use the presence output only on success. A false sample allows
   standalone recovery to finish cleanly and prevents a following command.
   A closed or failed session has no known participant speed. Stuck
   lines, malformed replies, timeout and transport errors keep their
   distinct causes. If release, reset high or idle recovery cannot be
   confirmed, quarantine the master until explicit safe recovery.
4. `Session::transferBlock` takes exactly one buffer and a positive
   length. Plan one callback if the whole block fits in that direction,
   otherwise eight per byte. Send bytes in caller order, bit zero first.
   Every software slot reserves the entire remaining block and cleanup.
   Preserve physical whole-byte counts, including the eighth slot if
   cancellation arrives at its return. A failed transfer stops the
   session. Discard the whole destination on error. No prefix is replayed.

### ROM inventory

`Bus::estimateSearch` and `Bus::search` use the same plan. One page holds
one acquired or borrowed session. Capacity bounds both output and passes.
Reserve one reset, one block or eight slots for F0h, and 64 triplets or
192 slots per pass. The deadline covers the whole page including release.
The owner accounts for gaps and remaining pages within the original job.
No retry or extra pass is needed to distinguish exact fit from overflow.

[Session::searchPass](../src/Search.cpp) implements
[AN187 v1.1 Tables 1–3](https://www.analog.com/en/resources/app-notes/1wire-search-algorithm.html)
[source:ADI-AN187]. Inventory, targeted search and the public
`TransportCall::triplet` share the `searchBit` decision.
At a discrepancy, try zero first. On the next pass follow the
previous path up to the last zero choice, take one at that position,
then prefer zero again. Positions are one-based. Zero in the cursor
means no pending choice. The last pending choice within bits 1–8 is
the family discrepancy. Search stops after bit 64, before any memory
command. Only the F0h byte contributes to the byte counters.

Use a fresh cursor for a fresh scan. Only unfiltered, standard-speed
F0h inventory can resume. Retain the same Bus, epoch, connection and
master generation. Before resuming, check both pending positions
against the previous ROM and its discrepancy mask. A previous bad
CRC requires the rejection flag. Keep the whole cursor intact since
earlier pages cannot be reconstructed. A changed pair along the common
prefix invalidates the scan, including a vanished fork even when the
remaining bit agrees.
This keeps a duplicate path from appearing as progress. Changes in
unvisited subtrees and indistinguishable replacements can escape
detection. The owner must advance generations on observed changes.

- A clean first reset without presence ends an empty scan. A missing
  responder on a pending path or an 11 pair ends an incomplete scan.
  Stale, busy or failed callbacks cannot commit the affected pass.
- `stored` counts raw paths and `valid` counts accepted ordinary ROMs
  in this page. If all 64 pairs read 00, even a nonzero ROM with a
  matching CRC can be an echo of the master's choices. Retain the raw
  observation, report a line fault and stop without committing that pass.
  Otherwise a bad CRC consumes space, advances the path and keeps
  `complete` false through later pages. The [DS28E04-100 exception](prompts/47_ds28e04-100.md)
  needs separate profile evidence. With a good CRC a zero family stops
  the search as a line fault, including the all-zero pattern.
- Only `canResume` signals a full page with a pending branch and
  successful exit. A borrowed lease has no unlock result. Continue
  with the unchanged cursor and fresh space. A backend can report
  `BufferTooSmall` even after sending a branch. On any transfer failure,
  keep returned bytes for diagnostics only and discard the cursor.
  Even a complete scan cannot establish uniqueness, authorize a target,
  or supply erased-value, blank-state or initialization evidence.

### Target participation and selection

`Bus::checkTarget` is a standalone probe. Its in-session equivalent
`Session::checkTarget` uses one fresh standard-speed F0h pass with a
local path. Check the full ROM and ordinary CRC before addressing.
At each split choose the supplied bit, including bit 64. On a forced
mismatch or 11, software stops after two samples. A bridge may already
have sent the third slot. Stop without replay in either case. All 64
pairs low would echo even a fictitious target and fail as a line fault.
See [AN187 VERIFY](https://www.analog.com/en/resources/app-notes/1wire-search-algorithm.html)
and the [fixed traces](first-profile-evidence.md).

Under [D028](prompts/CONVENTIONS.md#ownership-and-hot-plug-behavior)
the owner advances the connection generation on absence or replacement.
Each reset attempt invalidates the wire's selections before dispatch.
Only a successful check followed by `selectRom` for the same ROM gives
an initial `Selection`. This helper consumes the observation, calls
`resetLine` and uses `transferBlock` for 55h and all eight ROM bytes
LSB first. Allow one reset and one block or 72 slots. Match transmission
has no acknowledgement. A token records the observed ROM, Bus epoch,
connection, master generation and current selection number. The session
also checks lease, route, speed and owner configuration. A fault or
session exit makes earlier tokens unusable.

For each read acquisition under [D034](prompts/EVIDENCE.md#read-integrity-and-preservation)
check the target, Match, transfer the frame with `transferSelected`, then
use `confirmTarget` for another fresh targeted pass. The closing check
consumes the selection. Never publish a failed call. A cleanup error
alone preserves previously checked bytes for diagnostics. A lost
reservation, authority or generation invalidates even that prefix.
Recheck the binding and authority before use.
Within a reserved scratchpad sequence only, `reselectRom` can consume a
still-current token to reset and Match that same target without inserting
a probe. A separate reset loses that option.

A read session or the first guarded operation pins `OwnerState::exclusiveRom`
through cleanup. Require the owner's live assurance of uniqueness or
controlled isolation on both sides of each callback. One inventory
path, a software claim and two identical Match responders are consistent
with different physical memories. Never infer assurance from wire traffic.
Different targets can use successive sessions under a borrowed lease.
These are internal transport gates. Exact profile and operation admission
remain mandatory before any memory command.

### Ordinary DS2431 reads

[Rev 16 Fig. 5 and Fig. 7b](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=11)
[source:DS2431] bounds ordinary data to 0000h–007Fh. In
[Memory.cpp](../src/Memory.cpp), `readRange` uses one raw acquisition
for the whole checked interval. `Session::readFrame` sends F0h, TA1,
TA2 and clocks exactly the requested bytes without a trailing CRC.
Splitting RX for a block limit leaves the frame open. Only a complete
acquisition with a successful closing search can earn prefix credit.
An unlock failure preserves that credit unless it reports a lost
binding or authority. Either loss invalidates the source through
cleanup, even in a malformed reply or if a later sample appears current.

For corroboration, `readEvidence` compares two fresh acquisitions per
eight-byte row before copying the requested slice. One mismatch stops
the call. The comparison index is relative to that row. The destination
prefix may span earlier rows. Scratch can expose authorized neighbors.
The backend must actually acquire and store each byte it reports.
A replaying backend, repeated identical corruption and a disconnect
invisible to both target checks and the owner can evade detection.
Keep the content revision current separately from the master generation.

The dedicated [control inspection](device-profile-contract.md#ds2431-control-inspection)
uses the same `Driver::runRead` session, cleanup and health accounting.
It acquires exactly 0080h through 0087h into the result and comparison
buffer. Only a successful paired read through cleanup can supply decoded
fields. A failed unlock may leave a checked raw prefix for diagnostics.

### Ordinary DS24B33 reads

The original part shares the [DS2431 acquisition](#ordinary-ds2431-reads)
and one-session cleanup. [Rev 6 Fig. 5, Fig. 7b and p. 13](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=12)
[source:DS24B33] specify 0000h–01FFh and a nine-bit start address.
`checkRange` rejects 0200h before transmission. The chip would silently
address zero. Reading the last byte of a page loads the next page into
the scratchpad. No later page is documented after 01FFh. Keep the
original target address separate from the advancing stream counter.

Before attempting F0h, `Session::readFrame` invalidates the selection
held by any earlier staging or address evidence. Only the current read
continues under the same Match, even across a block split. A failed
read cannot revive that evidence. The driver never caches chip staging.
Under [D026 and D034](prompts/EVIDENCE.md#read-integrity-and-preservation)
corroborate every full 32-byte page independently, then return its
requested slice. The shared preimage and verification helpers each
require a fresh pair. For both parts, `readEvidence` primes the first
destination with the complement of any expected image, then the second
with the complement of the first acquisition. An omitted byte cannot
match a known reference by default. Keep the backend obligation to
store every byte, including on reads with no expected image.

The [migration note](https://www.analog.com/en/resources/design-notes/transitioning-from-the-ds2433-to-the-ds24b33-4kb-1wirereg-eeprom.html)
[source:ADI-B33-MIGRATION] explains the changed read-low and recovery
limits. Use the original Rev 6 pp. 2–4 full-range standard rows, including
the 2 ms power-up presence allowance, under [Q022](open-questions.md#silicon-questions).
Reject both DS2433 and DS24B33A declarations.

### Original DS24B33 scratchpad staging

`Session::preparePages` checks the grant for every affected 32-byte page
before traffic. It uses two independently selected reads per page and
merges each caller slice into the corroborated image. `Session::stagePage`
starts at page offset zero and writes all 32 bytes. The write CRC covers
0Fh, the transmitted TA and the data. A shorter write reaching offset 31
can also return a CRC, and silicon can copy 1–32 bytes within a page.
D026 requires the complete page for ordinary edits.
[Rev 6 pp. 9–12, 20 and 22](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=10) [source:DS24B33]

After reset and Match for AAh, check both raw TA bytes, E/S 1Fh and
all 32 echoed bytes. The response ends at byte 31 with no CRC.
For both parts the receiver initializes each scratchpad response byte
to a value that would fail its check. This catches a backend leaving
an output byte untouched even if it reports the full count. The backend
still has to acquire fresh data and store every reported byte.
`takeStagedPage` consumes the private authorization once under the
live reservation. A read, reset, intervening transfer or lost
reservation invalidates it.

### Original DS24B33 writes

The four-argument [Driver::write](../src/Memory.cpp) shares `runWrite`,
`writeRange` and `writeUnit` with DS2431. It takes no control history.
Under one lease, `readPreimages` checks two independent reads per
32-byte page and compares every supplied expected byte before merging
or skipping. A changed page uses `stageAndCopy` with the page overload
of `stageUnit`. Consume the private token and issue reset, Match ROM,
55h and the three verified fields without intervening probes or reads.

`finishPoweredSlot` sends E/S 1Fh once. Allow the full 5 ms after
the trailing rise of the final zero slot at 2 mA maximum load
([Rev 6 pp. 2–4, notes 18–19](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=4)
[source:DS24B33]). Require the [continuous path](#programming-admission)
under [D051](decisions.md#dispatch-and-evidence-rules). After safe
release require AAh before reset. Only then does `verifyUnit` compare
two new page acquisitions with the entire intended image. On failure
stop with the caller progress and page effects observed so far.

[D036 recovery](device-profile-contract.md#interrupted-copy-recovery)
has a dedicated `Driver::recoverPage` entry. It reuses `readPreimage`,
`stageAndCopy` and `verifyUnit`, always with the original intended page.
Only `finishPage` can expose the first paired mismatch after closing
checks. The owner persists it and the next reservation between calls.
The first debit is consumed on the stationary `InterruptedPage` so two
sequences created before reservation cannot spend it twice. The durable
reservation count independently prevents resumption after restart.
Continuation checks the original evidence, prior result, lease, selection
generation, deadline, owner counter and all 32 newly corroborated bytes.
An owner must invalidate continuity on outside traffic or lost ownership
even if the bus cannot observe it.

### Ordinary DS2431 writes

[Driver::write](../src/Memory.cpp) opens one session for the entire edit.
`Session::writeRange` calls `readPreimages` to check the control pair and
retain all affected eight-byte rows in caller storage. Every pair must
agree and match any owner precondition before `writeUnit` merges a slice.
An equal row needs no staging or wear. For a changed row, `stageUnit`
checks both scratchpad CRCs, TA, E/S and all eight bytes. `stageAndCopy`
consumes that evidence once. Between commands use reset and full
Match ROM on the same reservation, with no intervening search or read.

The master must issue a fresh arm ID for every copy. Within one edit,
`poweredBit` also rejects reuse of any earlier ID before sending the
final slot. It stores each ID in the caller's scratch after merging
the corresponding row. At eight bytes per ID, even a full edit fits
in the consumed preimage space. Equal skips consume no ID. The backend
remains responsible for uniqueness across calls.

For [DS2431 Rev 16 Fig. 7b and pp. 4, 12, 21–22](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=11)
[source:DS2431], send 55h, TA1, TA2 and the verified 07h. The powered
zero slot ends E/S. Apply the [marking and speed limits](prompts/SILICON.md#programming-power)
from the trailing rise. Keep recovery separate. After safe release,
require AAh in the first eight slots before reset. Only then can
`readEvidence` acquire two new full rows for comparison with the
intended image. Losing completion or either acquisition leaves the row
uncertain. See the [write contract](#write-contract) for cancellation.

### DS2431 provisioning

Only the dedicated Driver entries construct a private `Provision`.
`runWrite` spends a noncopyable permit before opening a session and
shares ordinary sizing, admission and cleanup. Under that lease
`readPreimages` checks both register images against the approved row.
`checkTransition` restricts the operation to one field or data page.
Only activation of an open page adds two full page reads. The
[D027 record](device-profile-contract.md#first-two-profiles) also
requires the owner's shared page revision and the same master generation.
The permit must cover exactly the planned physical rows. The transport
samples the live permit and any required revision through the final
slot and cleanup. It disarms on loss before dispatch and finishes a
possible hold before reporting uncertainty.

`writeUnit` always stages each preparation row. A register change merges
one fixed control code or the permitted user slice. Emulated data must
already satisfy the device AND rule for every byte before any staging.
All copies follow the same verified frame, grant, power and readback
sequence above. Firmware owns durable exclusion after uncertainty.

## Proposed transport boundary

The [stage 26 review](reports/prompt_26.md) settles the portable
standard-speed contract for the two original parts. The
[master mapping](master-mapping.md) records the remaining backend
conditions and unsupported modes.

| Operation/capability | Required meaning |
| --- | --- |
| Acquire/release a bus session | Serialize the entire reset, ROM selection, memory command and programming interval; the existing owner may already hold the lease. |
| Reset and presence observation | Return observed presence separately from transfer/line faults; never infer a chip type. |
| Read/write bit slots and byte blocks | Preserve least-significant-bit order and exact speed/timing requirements; support ROM search without guessing byte-only behavior. |
| Optional search triplet | Take a preferred direction. Return both sampled bits and the direction actually sent, with completion evidence. |
| Owner state | One passive, bounded query returns the connection and configuration generations, cancellation and authority. The core may call it at any checkpoint, including during a hold. |
| Shared master and route | Reserve the master across channel selection, configuration, wire traffic, power and cleanup. Bound upstream bus occupancy separately. |
| Select standard/overdrive speed | Advertise supported modes and switch only with the documented bus/device transition. |
| Monotonic time and bounded delay | State units, wrap rules and callback completion semantics; propagate a finite deadline. |
| Write final bits and enable programming power | Allow the backend to perform the time-critical transition atomically with respect to scheduling, then hold required power for the exact profile. |
| Release programming power and recover | Reach a documented safe bus state; distinguish known cleanup from lost power/unknown state. |
| Optional EPROM pulse | Separate voltage-specific arm, trigger, autonomous shutoff, return to read supply and verify delay. Kept in test support from [stage 50](prompts/50_eprom-program.md), outside the ordinary descriptor. |

Transport callbacks are borrowed. Their context must outlive the driver and every
in-flight operation. Byte buffers remain valid through each synchronous call.
Instances and transports are not internally thread-safe or ISR-safe; the caller
serializes access. No transport may silently make an unbounded retry.
Even on timeout, hardware must have stopped using caller storage before
return. Apply the [master checks](prompts/ENGINEERING.md#master-conformance)
to discovery and reads as well as writes.

The physical backend owns GPIO, hardware bridge, level shifting, pull-up switching
and electrical mode changes. It must state whether it can deliver the required
voltage/current and preserve timing on the selected cable and load. A simple
write-byte callback followed by a delayed GPIO change may not satisfy the chip's
programming-power transition. The firmware owner controls the entire
[Class 1 mode window](consumer-integration.md#reading-a-coherent-image).

### Checked callbacks

The [implementation](../src/Transport.cpp) checks one invocation at a time.
Use a fresh `TransportCall` in the same serialized owner. Never retain a
callback argument, even on timeout. A callback owns all of its internal
waits, abort and DMA quiescence. It must terminate without relying on the
caller clock advancing. Changes to live owner state come through `owner`
alone. Make cancellation sticky and never reuse a generation or lease key
while an earlier observation could still be accepted.

| Callback | Successful reply |
| --- | --- |
| Acquire, select, recover, speed, APU | Select phase, zero count. Verify reservation and route before slots |
| Reset | Reset phase, zero count, explicit presence sample |
| Read and write bit | Select phase, one slot. Only reads return a sample |
| Read and write block | Read or Stage phase respectively, exact byte count, LSB first. Limits include framing |
| Search | Select phase, three completed slots and both samples plus actual direction from this command. Clear stale results before submitting |
| Wait | None phase, zero count, elapsed time at least the rounded delay |
| Arm and final slot | Copy phase. Zero count for arm and one slot with Possible for final |
| Disarm, complete, unlock | Cleanup phase, zero count. Only complete reports the guaranteed powered interval |

Report the actual count on error. Omit samples on failure and use Unsent
outside the final callback. Report clean absence through samples. The
core reserves `NoDevice` for validated absence and rejects it in a callback.
Memory comparisons, stale preimages and verification mismatches belong
to the caller. Only a final slot with Possible can report `Uncertain`.
When the backend knows the failed byte or slot, report its zero-based
`Reply::index` within the callback. It must fall within the requested
length and cannot follow the first uncompleted position. Leave it absent
on success, on control operations and when only the count is known.
The first failure keeps this position in `Transfer::index` through cleanup.
`Transfer` counts whole block bytes. The
caller composing bytes from slots accounts for those bytes once.
The Bus chooses block acceleration before dispatch. A dispatched prefix
or triplet is never retried. The
[search cases](prompts/ENGINEERING.md#master-conformance) distinguish
hardware's third one on 11 from the software path stopping after two samples.
Before each software slot reserve time for all remaining slots, including
the direction slot until both samples establish absence, and for safe exit.

The backend supplies a worst-case callback bound in microseconds that
includes tick conversion, owner and master checks, clock error, contention,
sequential waits, abort and return. Include the explicit rounded wait or
powered interval separately. Use only a clock with observable progress
across successful wire slots and waits. The job and each observation gap
must stay below half the 32-bit clock period. Discard expired jobs before a
full wrap. A callback gets both the remaining time and its own cap. The
original job deadline also covers subsequent calls. Pass the remaining
call count on each admission. Budget contiguous work in one call.
The [passive calculation](consumer-integration.md#bounded-operations)
charges the whole call to CPU, wire and master, including cleanup. A
borrowed lease also spans the gaps. Its opening and closing checks each
reserve one callback bound without upstream traffic. Upstream use must
end between callbacks.

The backend stores the live `MasterState`. Reserve the exact line and
lease before selecting a shared channel. `invalidate` preserves this
reservation across configuration loss. `recover` confirms safe idle
without forcing power off or resetting the wire. Use the same key and
borrowed flag for retained ownership. If configuration was lost while
idle, acquire in recovery mode before confirming release. Restore and
verify configuration before traffic. An acquirer retains its key
through failed cleanup. A conflicting snapshot blocks unlock even if a
later one shows the original key again. Never change a foreign reservation.
Overdrive reserves a command and time for the approved return to standard
mode. Perform that transition explicitly before finishing. If it is
missing, retain the lease and use explicit recovery to restore and
verify standard timing before new traffic.

### Declared line population

The [optional profile guide](optional-profiles.md#standard-speed-line-limits)
describes the owner records. At standard speed a mixed declaration needs
at least 480 us of reset high even if `singleTiming` was set. With more
than one position, allow a presence pulse up to 285 us. The earliest
participant can pull low at 15 us and the last can release at 300 us.
See the [reset timing rules](prompts/SILICON.md#line-envelope).

A declaration must be consistent before even a master snapshot or
inventory request. A copy circuit on a route with writable parts must
be able to account for all peers of at least one potential target.
A typed copy excludes exactly one input of the selected type from
peer current. A raw copy must cover the largest peer load among all
writable targets. Both require controlled insertion, and the total
current must fit the line, circuit and backend guarantees.
For profiles without an applicable input maximum, multiply the reviewed
`LinePart::idleUa` by the position count. A declared supply must cover
idle load even without a programming circuit. When a circuit is present,
the loaded supply range must fit its floor and ceiling, the loaded
minimum cannot exceed the source maximum, and the source peak must
respect both ceilings. The switch mode must agree with the transport.

### Programming admission

For each physical unit, the profile supplies the target maximum current,
permitted voltages, speed, offset and maximum duration in `CopyRequirement`.
The backend declares independent bounds in `CopySupply`. Every copy
plan, including raw callback tests, requires an immutable `CopyCircuit`
for the same line, configuration, speed and live envelope ID. Changing
any guarantee requires a new owner record.
Match the requested speed to the supply even for raw callbacks.
Refuse typical-only limits, host-controlled shutoff and out-of-range
voltages. Raw calls and ordinary profiles require 2.8–5.25 V.
Only a typed copy with a [DS28EC20/A residual-voltage proof](optional-profiles.md#ec-programming-and-locks)
can use a lower loaded floor. The owner must still bound that floor and
keep the common rail within every declared participant's supply table.
The driver has no programming-voltage or EPROM pulse control.

The [copy admission calculation](prompts/SILICON.md#copy-admission)
adds peer, charging and board currents to the target maximum and checks
both source and drive capacity. `loaded` subtracts fixed loss and droop
from the minimum source headroom. It divides the remaining millivolts
times 1,000,000 by aggregate microamps, rounding down to the allowed
milliohms. Compare against source, loop and either the ordinary pull-up
or the bypass in series. Check maximum source plus overshoot against
the tightest participant ceiling. No transient can support the
guaranteed minimum. Reject disjoint circuit and backend voltage
ranges before rounding. Even with a bypass, the declared
ordinary pull-up must lie within the [published range](first-profile-evidence.md)
of 0.3–2.2 kΩ (DS2431 Rev 16 pp. 2, 12 [source:DS2431] and original
DS24B33 Rev 6 pp. 2, 14 [source:DS24B33]). The owner separately proves the
normal resistor range under tolerance, sink, startup, slot timing,
handoff under load and freedom from low-drive overlap. A continuous
path must meet the floor without assistance. Neither an APU setting
nor successful communication qualifies a supply.

Time zero is the backend's release of the final low. Include measurement
and propagation error in `edge`. For a positive offset, reach the floor
by the earliest device edge plus offset. Reserve through the latest
edge plus offset plus duration. For zero offset, use the rise to the
floor as the edge. For a switched zero-offset test use the entire
release-to-floor bound and start the full duration there. Only the
checkout fixture can supply that synthetic limit. [D051](decisions.md#dispatch-and-evidence-rules)
withholds switched original DS24B33 at either speed and switched
overdrive DS2431 on hardware.

Add the worst early timer error, round up to a backend tick and check
the timer capacity. The safe return bound must cover this setting
plus late error and recovery. Use the longer of `CopyCircuit::settleUs`
and the line recovery rounded up to whole microseconds. Reserve the
unused arm lifetime, safe return bound and four callbacks covering arm,
final slot, disputed disarm and completion. `estimate` and execution
share `interval`. Recheck the circuit and remaining budget before
arming and again before dispatch.

### Programming dispatch and results

Under one acquired or borrowed session, use
[`Session::finishPoweredSlot`](../src/Bus.cpp) after selection and
profile authorization. Count seven ordinary write slots in the plan.
Before each ordinary slot, reserve all remaining authorization slots,
power and cleanup against the live deadline. The helper sends the
first seven bits LSB first and hands only bit eight to
[`TransportCall::poweredBit`](../src/Transport.cpp). The backend owns
the timed transition from the low slot to power. The returned arm ID
must be fresh per master and must match final, disarm and completion.
An independent timer expires an unused arm. Require proof of refusal
and disarm before reuse. If expiry and dispatch race, protect and
charge a possible trigger.

After possible dispatch, drain the independent timer even on a lost
reply, cancellation, timeout or generation change. `complete` can
wait with zero remaining caller budget and cannot interrupt the hold.
Return `floorUs` for switched floor attainment (zero for continuous),
`heldUs` for the earliest end and `safeUs` for latest safe idle,
all relative to final low release. Confirm recovery before any read.
As a conservative cross-check, allow at least the reported safe interval
between trigger return and completion return. A stalled or reversed
clock cannot establish safe return. A disputed refusal still requires
enough time for a possible final low, allowing for the rise after release.
If the reserved route, master configuration or assist evidence is lost
during dispatch, a later Off report alone cannot authorize reuse.
Quarantine until explicit recovery.
Keep an independent release error even when the primary clock failed.

`PoweredSlot::sent` credits one whole E/S byte only on a consistent
completed slot count. `effect` feeds the same `UnitResult::recordAttempt`
even when the count is lost. Both sent and possibly sent cost one
possible copy. Only the part's completion response can confirm programming. Keep
`release` and the final `finishSession` result. Recovery cannot resolve
the old unit or authorize replay.

## Shared masters and power states

Identify the upstream bus, master and physical line separately. With a
shared master, serialize channel changes and all clients on one master
lease. A wire reset invalidates that wire's selection. A bridge reset or
lost configuration invalidates the master generation, channel, speed,
active pull-up (APU), assist state and dependent cursors and selections
on **all** its lines. Reconfirm safe release, then restore and verify
configuration before any new transaction. Preserve possible effects.

For switched copy power, distinguish off, armed, active and uncertain.
Arming reserves one backend-controlled final slot for that operation.
Abort before dispatch requires confirmed disarm. Permit no other slots,
route changes or resets while armed. Active or uncertain power excludes
all slots and resets, including recovery resets. Use the backend's own
clock for a bounded hold and autonomous shutoff even if the owner stalls.
Confirm release and recovery before unlocking. A failed cleanup quarantines
the shared resource. An unexpected arm, active hold or uncertain state
during admission, borrowed setup or ordinary traffic also requires
explicit recovery, even if a later passive snapshot reports off.
The live preflight, bind and shutdown checks also latch unexplained
unreserved power without wire traffic. A refused lock cannot clear it.
Respect another key's reservation. Wire traffic cannot serve as a
release mechanism. See the [master comparison and cases](master-conformance.md) and
[separate EPROM rules](prompts/SILICON.md#add-only-programming).

## Admission and recovery

Use the [same passive calculation](consumer-integration.md#bounded-operations)
for caller estimates and execution. Check the duration of a complete
synchronous call against the owner's blocking limit, each resource against
its own window and the entire job against its deadline. A longer deadline
cannot compensate for an overlong call. Refuse before dispatch if any
required bound is unknown or does not fit.

The [lifecycle contract](prompts/CONVENTIONS.md#ownership-and-hot-plug-behavior)
defines owner-driven detection, passive diagnostics and explicit recovery.
An OFFLINE driver refuses ordinary I/O before touching the wire. Recovery
resets a shared resource, so every selection on that wire becomes invalid.
A recovered connection does not settle a pending write.

The first [programming target](prompts/SILICON.md#programming-master)
requires board support and measured timing. Keep power capability separate
from read capability and from authorization to change data.

## Write contract

1. Preflight the [entire physical exposure](prompts/EVIDENCE.md#mutation-evidence-by-physical-unit)
   before staging. Retain the checked preimages under the lease. Apply the
   [profile policy](device-profile-contract.md#first-two-profiles) to every
   unit, including neighbors and repeated edits.
2. For ordinary writes compare the final corroborated preimage to any
   expected bytes, merge, then skip if equal. For scratchpad parts check
   the complete staged frame before copy. Other protocols own their trigger
   and effect rules.
3. Finish the required powered interval and safe release even on cancellation.
   On cancellation alone finish the current unit's completion check and
   readback within the reserved budget. Start no further unit and report
   cancellation with the actual outcome. Unsafe release, lost identity
   or missing completion stops verification and leaves the unit uncertain.
   Require profile-specific completion and verification. Preserve phase,
   verified progress, uncertain ranges, cause and cleanup. Never replay a
   possible mutation automatically.

The [owner's durable handoff](consumer-integration.md#durable-handoff-by-physical-unit)
surrounds individual calls. No persistence or scheduling hook belongs inside
the command sequence.

Protection and OTP programming use explicit separate operations. Authentication,
secret provisioning and add-only EPROM programming require further reviewed APIs.
They cannot be reached by crossing the end of ordinary user memory.

## Dependency and integration rules

The core has no adopted third-party runtime dependency. Backend libraries, if
selected, need exact versions, license review and capability evidence. Do not make
an Arduino OneWire library or one ESP32 SDK mandatory for every consumer.

Keep library instance, physical port, memory ROM and logical measurement channel
as separate concepts. Firmware binds them and invalidates outstanding results on
replacement/configuration generation changes. See [consumer integration](consumer-integration.md).
