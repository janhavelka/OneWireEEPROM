# Native test provenance

The native suites exercise CRC and ROM helpers, results,
transport callbacks and simulated memory operations. They open no hardware.

## Public slot client

[core_client](core_client.cpp) links the public CMake target with
[FakeBus](support/FakeBus.h) and [synthetic lines](support/TestLine.h).
No private headers. `registry` checks the stable IDs and compiled operations.
The client compiles its own selection, including a test-only unavailable
ID 250, a duplicate and a different speed. Both binds must reject mismatches
before any queries, including replacement and compound begin.

`emptyEdit` compares planning, storage, access and execution at capacity
for all four declarations, including the read-only DS2431. `captures`
checks full images, crossings and a failure after one credited slice
with only slots. Compare
[the independent bounds](../docs/consumer-integration.md#standard-speed-call-bounds)
with `core_client` output. `rawFailure` distinguishes a short transfer
from a full transfer that fails its closing target check. Both leave
zero valid bytes. `secondAcquisition` interrupts the second response,
changes a neighbor, loses the responder to idle high after a matching
all-FF first frame or changes the connection generation.
`conditional` checks a final precondition
before skip and before staging. It then loses the second completion byte
after two powered slots. Both simulators require one lease and cleanup.
The [recovery test](test_ds24b33_recovery.cpp) checks the persistence
gap with the original master reservation and no active power interval.

## Independent native client

Run the [stage 28 procedure](../docs/reports/prompt_28.md#reproduce) to
copy the portable library and fixtures into a fresh client directory.
The build compiles all public headers individually and together, links
`native_minimal` against the portable target alone, and checks GNU archive
dependencies. `native_slots` and `native_faults` link the separate stage 7
fixture. The latter runs the full matrix in each external configuration.
`--peers` copies pinned AT21CS11 and 24Cxx sources for the optional
`native_peers` link check. It uses local Git objects and needs no downloads.
The client makes an out-of-line query in each library so all three
archives contribute code. Use [run_host_tests.py](../scripts/run_host_tests.py)
with `--suite client` for the standalone GNU build or `--suite peers`
for the coexistence build. The runner checks actual execution, including
the dependency audit and full fault sweep, and rejects skipped tests.

## Mixed-line faults

[cross_profile](test_cross_profile.cpp) uses the [0027h vectors](../docs/first-profile-evidence.md#ordinary-edit-at-0027)
for original DS2431 A2+ and original DS24B33. Both ROMs answer the
same reset. The first discrepancy is bit 1 counting from zero. Each
targeted pass is Reset, F0h and 64 triplets. Each Match transmits all
eight ROM bytes. One F0h memory acquisition takes 136 callbacks with
block transfers, including a complete search at each end.

[CrossProfileCases.h](support/CrossProfileCases.h) builds the expected
trace without the planner or fake. A5h at byte 39 exposes bytes 32–39
or 32–63. Only DS2431 reads controls and returns a Read Scratchpad CRC.
Both require the write CRC and exact echo, seven ordinary E/S bits and
one powered bit, safe release, AAh and two full readbacks. See the
[source editions and hashes](../docs/first-profile-evidence.md).

- Run `cross_profile` for the native regression or `cross_profile --full`
  for the sanitizer sweep. `cross::cases` expands each raw read,
  corroborated read and edit by profile, phase, dispatch and fault.
  Both modes refuse every individual dispatch in turn. Full mode also
  injects excess counts, cancellation, disconnect and same-family exchange
  at every dispatch. The owner signals both connection changes. A
  replacement invisible to the owner cannot be ruled out.
- `matrix` runs the same table against each applicable helper and its
  explicit operation. Expect 20,787 cases by default and 94,591 in full
  mode. `helperLimits`, `helperReads`, `helperWrites` and `typedEdit`
  check partition boundaries, publication, drift and independent bytes.
  `longFill` starts at byte 1, skips an equal middle unit and checks
  progress and cleanup after losing the final completion at byte 64.
- `diagnostics` uses the same fault table for inventory, targeted checks,
  begin, initialize, probe, both recoveries and DS2431 control inspection.
  Inventory checks triplet preferences, returned directions and completed
  observations even when cleanup fails. `checkTraffic` compares the wire
  prefix and byte counts in both the diagnostic and ordinary sweeps.
  `shortBlock` reports one byte in the second acquisition and then loses
  unlock. It checks the original protocol failure, separate cleanup detail
  and zero published prefix on both profiles.
- `Capture` streams the complete operation through `Trace::observe`
  into a bounded array. `one` checks the prefix, wire data, reported
  counts, effect, cleanup suffix and both memory images. Disarm faults
  follow a refused final slot. A disputed refusal can cost a possible
  copy even with no simulated edge. Quarantine is a local latch without
  a reply. `Interrupted` during Complete records a synthetic supply loss.
  The reservation runs through the autonomous timer and recovery. The
  fake stores bytes at the edge, so persistence after real loss is unknown.
- `crossingEdit` edits bytes 31–32. Reject missing workspace or a
  conflicting second preimage before either staging. After the second
  copy, distinguish a missing completion, a timeout despite AAh,
  conflicting verification and a consistent wrong neighbor. A separate
  unlock error must preserve the timeout and both backend details.
  After a lost completion or interrupted supply, `reconcile` checks the
  other port and reacquires identity. A replacement stops the search at
  serial bit 55. For the original target, read the whole affected unit
  twice and reject a conflicting neighbor. The original debit survives.
- `executor` reverses two masters sharing a clock and upstream lease.
  `timing` prices each callback at 50,000 µs, one extra disarm, a 10 µs
  arm window and 10,011 µs maximum release. Compare these bounds to
  actual timestamps. While the timer runs, keep 4 µs for the master's
  upstream transaction. Reject a peer recovery bounded at 250,000 µs
  before any peer traffic. With two-byte blocks and 1,500 µs callbacks
  on the reconfigured peer, the five callbacks fit in 7,500 µs. Check
  the observed reset inside each hold and the disjoint upstream uses.
  Competing claims on the active bus still fail. The synthetic current
  limit is 2,500 µA. Test peer loads at the remaining 1,700 or 500 µA
  and one µA higher. Configuration changes require fresh limits.
- `replacementAndReuse` binds a new responder in one claim slot, refreshes
  the surviving claim and interleaves an independent master. Both ports
  use the same caller workspace in sequence. It checks guard bytes at
  the planned boundaries and refuses a one-byte shortage before callbacks.
  Read and write evidence survive overwriting and dropping the borrowed
  buffers and unit record, then calling the driver again.

## DS2431 protection

[test_ds2431_protection.cpp](test_ds2431_protection.cpp) shares the
[programming fixture](support/Ds2431Fixture.h) with the ordinary suite.
Enable `CopyScript::modelProtection` for a slot-driven responder. It
loads fixed bytes, applies emulation AND and computes separate input and
scratchpad CRCs. The ordinary suite retains independently scripted replies.
[Stage 3 vector D](../docs/first-profile-evidence.md#d-controls-and-ff-preparation)
supplies the four FFh pairs and activation pair for `preparation`.
`continuity` removes each row in turn and checks changed binding,
counter, page evidence and incomplete register or page grants.
`interrupted` loses completion at each row, including a full AAh with
a timeout on equal FFh data. Only preceding rows earn verified credit.
`liveRevision` changes the shared counter at
each callback from the staging search through release and verification
on both lease modes, including unlock on the acquired lease.
`memory_bounds` and `memory_access` check callback budgets and disjoint
storage for the dedicated operations. `settings`, `oneWay`, `admission`, `faults` and
`isolation` check the [guide](../docs/irreversible-operations.md)
against final lock order, AND behavior, denied transitions, uncertain
copies and ordinary entry points. All permanent changes are simulated.

## DS2431 ordinary writes

[ds2431_program](test_ds2431_program.cpp) uses the [stage 3 traces](../docs/first-profile-evidence.md)
and [DS2431 Rev 16 Fig. 7b and pp. 4, 12, 21–22](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=11)
[source:DS2431]. The fake's optional `CopyScript` supplies literal scratchpad
replies, the completion byte and the row visible on subsequent reads
independently. It advances the scripted image on the final authorization
slot so a lost completion can leave matching bytes queued. It does not
predict physical persistence after a power fault.

- `boundarySweep` uses the slot-driven responder for all pairs of offsets
  and lengths from 0 through 129. Check raw reads, paired reads and edits
  against a byte ramp and its complement. Calculate full rows, grants
  and caller progress independently. Refuse overruns before traffic.
- `scratchpadBits` flips each bit of both CRCs and all returned fields.
  For TA, E/S and data, `updateReplyCrc` shifts the normal 8005h
  polynomial left to provide a matching CRC for the altered reply.
  Every case must stop before Copy Scratchpad.
- `literal` checks full Match, 55h, TA, seven ordinary bits of 07h and
  the powered zero. With the synthetic rise and timer error of 1 µs
  each, A1 needs 12,507 µs and A2+ needs 10,007 µs. The separate
  5,001 ns recovery rounds up to 6 µs. [copy_limits](test_copy_limits.cpp)
  also checks the zero overdrive offset with synthetic callbacks.
- `refusals` and `liveBudget` test the complete grant, marking,
  power, storage, control history, expected neighbors and deadline
  before either row can be copied. `progress` separates accepted
  bytes, equal skips and confirmed copies across failures.
- `dispatch`, `completionEvidence`, `verification` and `lostAtClose`
  exercise both lease modes, cancellation, lost replies, malformed
  counts, a failing hold and replacement through unlock. Reusing the
  first arm ID on a later row must disarm before the final slot, even
  after intervening skips and a second valid copy. Only AAh
  opens readback. Two identical wrong rows establish a mismatch.
  Conflicting reads or a missing target leave the whole row uncertain.
- Check the reported phase for protection and history comparisons,
  scratchpad replies and power release. A failed release after a lost
  trigger must preserve the original Copy failure.
- `failedRelease` pairs final-slot faults with failed or contradictory
  release reports for both markings and both lease modes. After a lost
  release, a probe must send no traffic. Explicit simulated recovery
  must use the retained lease and leave the earlier copy uncertain.

## DS2431 scratchpad staging

[ds2431_scratchpad](test_ds2431_scratchpad.cpp) uses literal replies derived
from [DS2431 Rev 16 Fig. 7a and pp. 19–21](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=19)
[source:DS2431] and the [stage 3 traces](../docs/first-profile-evidence.md).
The Write CRC covers `0F TA1 TA2` and eight transmitted bytes. The Read CRC
covers `AA TA1 TA2 E/S` and eight echoed bytes. Both are complemented and
returned low byte first. The fake supplies literal CRCs and echo bytes
independently of the request. The test checks the transmitted bytes against
independent literals, including preserved neighbors and both rows of an edit
at a page boundary. Empty edits, invalid control history ranges and
inadequate reservations must stop before any memory command. The suite
also checks field, CRC, short-frame, preimage and session faults, including
deadline expiry after verification. This fixture has no copy script
and never issues Copy Scratchpad.

## DS2431 control row

[ds2431_controls](test_ds2431_controls.cpp) uses literal register images
from the rules in [Rev 16 Fig. 5 and pp. 7-8](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=7)
[source:DS2431]. Two complete F0 80 00 frames with four searches and
two full Matches account for 28 TX and 16 RX. The fake supplies eight
register bytes verbatim. It does not decide which edits are allowed.
Check each page, both factory settings, both lock codes, joint page
coverage, mismatched history and absence after the second response.
Reject an empty or incomplete inspection and a job one microsecond
short of the paired budget. Flip every bit and truncate at every byte
in each acquisition. At unlock distinguish source loss from diagnostic
credit. Recheck D027 with open controls and a corroborated FFh page.

## DS2431 ordinary reads

Use [stage 3](../docs/first-profile-evidence.md) D and image P with
[DS2431 Rev 16 Fig. 7b, pp. 11–12 and 21](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=11)
[source:DS2431]. A responder with a `ReadImage` accepts F0h, TA1 and TA2
after Match ROM or a completed Search ROM (Fig. 9a, p. 14). It returns
LSB-first data. A disconnected responder releases the line. There is no
model of staging, protection or persistence.

- [ds2431_read](test_ds2431_read.cpp) checks literal frames and target
  branches, 0000h, 007Fh, 31/32, full images, authority and unplug
  with a live peer. A raw flipped bit can pass both target checks.
  `immutableSource` rejects a destination overlapping the request or
  grant ROM before either raw or paired traffic.
- [read_blocks](test_read_blocks.cpp) crosses 7/8 under a loan with
  two one-byte blocks. Count 2 × 66 search callbacks, reset and
  Match, one header and two receives. Fail the second block, closing
  search, owner check and acquired unlock independently.
- [ds2431_evidence](test_ds2431_evidence.cpp) checks the full paired
  extent, stale buffers, all 64 single-bit disagreements, first-row
  credit on a later failure and source loss at cleanup. Two matching
  FF images give no factory or preparation evidence.

## Original DS24B33 ordinary reads

[ds24b33_read](test_ds24b33_read.cpp) uses the [stage 3](../docs/first-profile-evidence.md)
B target, D peer and the original [Rev 6 Figs. 5, 7b and 9a](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=12)
[source:DS24B33]. `silicon` drives the responder directly to distinguish
the masked TA, page reload on the last byte and idle ones after 01FFh.
`interrupted` tests the underlying selection and simulated staging flag.
`literal`, `slotOrder` and `allHigh` check both address bytes, all pages,
short transfers, target loss and each of 32 independently framed reads.
`paired`, `disagreement`, `incompletePair` and `staleEvidence` cover changed
neighbors, missing Match, stale buffers and loss of the source at cleanup.
`independentImages` checks the internal profile and address gates, one
byte of overlap between pages and aliases with the expected image.
`unitEvidence` uses synthetic completion records for readback comparisons.
It issues no staging or copy command. [read_blocks](test_read_blocks.cpp)
repeats the 7/8 case at 31/32, including preflight, lost lease and failed cleanup.

## Original DS24B33 scratchpad staging

[ds24b33_scratchpad](test_ds24b33_scratchpad.cpp) uses the independent
[stage 3 vectors](../docs/first-profile-evidence.md#independent-checks-and-refusals).
`protocolLengths` checks Write Scratchpad ending at 30 or 31, including
one byte at 31, partial-byte PF, and a CRC over the supplied address
before the responder masks TA. `edits` stages the whole corroborated page
for every starting offset and covers crossings, the last byte and all 16
pages. `readSlots` counts exactly 280 Read Scratchpad slots.
`preflight`, `damagedFrames` and `lifetime` check no-traffic refusals,
second-preimage conflicts, truncated fragments and every bit of the
write CRC, TA/E/S and echoed page. They also retire evidence after F0,
reset, loss of authority or session, cancellation, a prior take or an
extra read of two idle bytes. `missingEvidence` and DS2431
[`malformed`](test_ds2431_scratchpad.cpp) use `Fault::OmitRx` to leave
one zero-valued byte unstored despite a complete count. For the passing
control, the stage 3 bit recurrence gives wire CRC `00 00` over
`0F 20 00`, bytes `00` through `1D`, then `A4 4C`. Every fixture
checks for zero Copy commands and an unchanged EEPROM image.

## Original DS24B33 writes

[ds24b33_program](test_ds24b33_program.cpp) uses the [0027h trace](../docs/first-profile-evidence.md#ordinary-edit-at-0027)
and [shared responder](support/Ds24b33Fixture.h). `responder` checks TA
and E/S rejection, F0 reload, spent staging and repeating AAh. `edits`
moves the trace window across the sixteen page copies. Each changed page
has four F0 acquisitions of 14 TX and 32 RX bytes each. Staging,
inspection, Copy and completion add 68 TX and 38 RX, including another
search and three full Matches. At offset 7 the two bytes 34h and 12h
need one page copy versus two [DS2431 rows](test_ds2431_program.cpp).

`authorization` checks the five ones, two zeros and final powered zero.
With a continuous supply, 1 µs latest rise, 5 ms hold and 5 µs recovery,
safe idle is 5,006 µs after release of that final low. `dispatch` and
`completionEvidence` check the lease, debit and first eight read slots.
Failed or reversed alternation leaves the pair unread. `verification`
injects count, status, target and adjacent-byte faults. Both profiles
reject an omitted A5h edit byte despite a full reported count.

[ds24b33_recovery](test_ds24b33_recovery.cpp) starts with a simulated
interrupted ordinary copy. The [D036 vectors](../docs/first-profile-evidence.md#b-interrupted-programming)
require fresh staging even on equality. Only a first confirmed mismatch
with a complete, stable page can continue. Check the effect of lost
acknowledgements, contradictory history, duplicate sequences, outside
traffic, expiry, cancellation and second-stage faults. Restart tests
restore the durable count without the live guard. Revocation during
readback must retain the original cause in both result and unit record.
Owner persistence is simulated.
`secondPowerLoss` retains three charges across the original interruption,
the confirmed mismatch and a second interruption. No third recovery
copy is admitted even after bus recovery.

## Passive memory plans

[Stage 3](../docs/first-profile-evidence.md) supplies independent original
D and B targets. [profiles](test_profiles.cpp) checks marking, CRC
boundaries, read side effects and standard waveform limits.
[units](test_units.cpp) enumerates every nonempty span against three
independently specified unit widths. [memory_access](test_memory_access.cpp)
keeps ambiguous targets visible in inventory, then checks that planning,
owner scope, storage and preparation refusals issue no traffic.
[memory_bounds](test_memory_bounds.cpp) prices the fixed command traces
using both individual slots and block transfers with triplets. The
closing search consumes its observation, so each staging sequence
needs another search before the first scratchpad Match. Only the
later two commands may reuse the selection under the same reservation.
The power and bus fixtures provide synthetic conditions only.

[driver_claims](test_driver_claims.cpp) checks both profiles, failed
claim moves, reset scope and passive copies across replacement and end.
[driver_health](test_driver_health.cpp) checks admission without traffic,
targeted probe neutrality, threshold edges and counter saturation. It
feeds semantic mismatches to the internal accounting function directly.
[driver_recovery](test_driver_recovery.cpp) expects one reset, F0h and
64 directed triplets through cleanup. A synthetic final slot loses release
confirmation. A second failure retains the reservation without reset.
Successful recovery leaves the earlier possible copy chargeable.

## Reusable host bus

Compile [FakeBus.cpp](support/FakeBus.cpp) with C++17, add `tests/support`
to the include path and link the core. [fake_client.cpp](fake_client.cpp)
is a complete standalone example. In a checkout with tests enabled,
linking `fake_bus_support` supplies those inputs. The fixture never ships
in the production target or PlatformIO archive.

Keep the [FakeBus](support/FakeBus.h), Time, Upstream, descriptor and
lease key alive through cleanup. Share Time for comparable timestamps
and Upstream for contention. Ports 0 and 1 share one master. Set
`devices[i]` to a ROM and presence flag before reset. Equal ROMs still
have separate positions and participation. A shorted wire fails the
observation. `Wire::slot` handles ROM commands 33, 55 and F0.
Attach a `ReadImage` and optional scratchpad or copy replies for
scripted DS2431 memory traffic after selection.

In [fake_bus](test_fake_bus.cpp), `wireOrder` clocks F0 and all 64 ROM
bits least significant first. The ROM comes from the fixed AN27 Table 1
vector below. The conflicting 01 family bit is synthetic. Read ROM 33
uses the command from [DS2431 Rev 16 p. 13](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=13)
[source:DS2431]. The standalone example assumes a single responder.
`readCollision` deliberately violates that precondition to observe two
devices driving the line. A collision cannot identify either device.
The `afterSearch` case makes accidental memory commands visible even
when the driver skips reselection. The driver requires full Match ROM.
These vectors assign no chip identity. They require no CRC computation.

- [AN187 v1.1 Tables 1–2](https://www.analog.com/en/resources/app-notes/1wire-search-algorithm.html)
  [source:ADI-AN187] supplies the two wired-AND samples and direction filtering.
- [DS2482-800 Rev 6 pp. 6–10, 12–15](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2482-800.pdf#page=12)
  [source:DS2482-800] supplies the selector pairs F0/B8 and E1/B1,
  configuration, reset and busy semantics. The first poll of a triplet
  has fresh SBR. The second adds TSB and DIR, still busy. The last
  follows the direction slot, including a one on 11. Update flags are
  simulator evidence. A real backend must prove fresh status itself.
- Timing is synthetic. One tick is one virtual microsecond. A successful
  bridge transfer uses one upstream tick per poll (one for unpolled
  controls) and one free return tick. A block models one bounded
  callback, without byte-level bridge framing. Host-only pull-up lacks
  copy capability. `ExternalCutoff` models the [synthetic row](../docs/first-profile-evidence.md#final-slot-and-power)
  with 5 + 10,000 ticks from the final edge. Advance Time with
  `stalled=true` to stop caller progress alone. Physical cutoff and
  confirmation of release under the master lease are distinct.
  `cleanupBounds` checks the independent callback cap even with zero
  job time left. Unlock costs one tick, Disarm two and Complete two
  plus any remaining hold. A short cap preserves the lease and timer.

### Fault cases

Set a free `faults` entry to `{event, Fault::name, index}`. The first
match wins. Event zero starts the modifying callbacks across both lines,
including failed attempts and quarantine. Passive queries have separate
counters. The optional index selects a byte or responder. Reuse these
injections and ordinary C++ assertions with each new caller.
Check `trace.compare` before using individual observations. It rejects
lost order, gaps and overflow beyond the configured capacity (maximum
256 events). Each event preserves the injected index and the line's
protocol mode at return. `transferred` counts actual slots or block bytes even if
`reply.count` disagrees. Each successful Final records one possible
attempt against the unit captured at Arm. No case confirms memory data.
The fake checks each [callback phase](../docs/architecture.md#proposed-transport-boundary)
before dispatch. The lease holder can observe a short at callback
boundaries. During a hold that observation invalidates the power
guarantee even if the request is refused and the short clears before
confirmation. The cutoff continues independently.

All rows use the two-line bridge. Ordinary calls start with Acquire and
Select, end with Unlock and leave the copy unsent unless stated otherwise.
Numbers are callback indices in the named test.

| Case and profile | Phase and injection | Expected calls, effect and cleanup |
| --- | --- | --- |
| WrongChannel, port 0 | Select 1 reads B1 | Refuse before reset, unlock |
| Remove, ROM search | After reset and F0, remove slot 0 at 4 or 5 | Surviving peers respond. With none, hardware sends 111, software stops at 11. Unlock |
| Remove, ROM collision | After reset, 33 and one byte, remove slot 1 at 5 | Two reads yield 00 then 1C, unlock |
| StaleTriplet, ROM search | Second triplet 5 returns prior 01 | Three physical slots, reject stale result, no replay, unlock |
| StuckBusy, ROM search | Triplet 5 never clears busy | Stop at four polls, release upstream, retain master |
| Partial, block | Write 3 after wait, or read 4 after reset and 33 | Stop at byte 1 or 2 respectively, keep prefix count, unlock |
| Excess, ROM read | Read 4 reports five bytes for four | Four transferred, protocol error, unlock |
| Cancel, Replace, Configure, Revoke, Stall, shorted | Reset 2 changes owner state, stalls the clock or sees low | Reject sample, suppress following bit, unlock |
| BridgeReset, both lines | Configuration lost on write in resetScopes | Invalidate both selections, retain key, Recover and Select before unlock |
| Fail, reservation | Unlock 2 fails | Quarantine with lease |
| Cancel, external cutoff | Arm 2 changes owner state | Disarm without Final, unlock. Fail at Disarm 3 retains the lease |
| Fail, external cutoff | Final 3 refused | Unsent, disarm then unlock even with expired caller budget |
| wrongPhase, external cutoff | Reset 2 in Select, Arm 3, Final 5 and Disarm 6 in Read | Reject each without traffic. Only Arm 4 succeeds before cleanup. Disarm 7 and unlock, unsent |
| shortedHold, external cutoff | Short after Final 3, observed at Complete 4 | Possible, drain to cutoff, no guaranteed time. Unlock refused. Recover fails until clear, then recover, select and unlock |
| shortedHold, transient | Complete 4 sees short with too little time or wrong phase, retry 5 sees high | Possible, cutoff unchanged. No hold credit, unlock refused, recover, select and unlock |
| Cancel or Excess, external cutoff | Final 3 sets cancellation or changes count | Possible, Complete after cutoff, unlock with primary failure |
| Stall or BridgeReset, external cutoff | Final 3 loses timing or configuration | Possible, drain through cutoff, retain lease for recovery |
| LostRelease, external cutoff | Complete 4 loses confirmation | Possible, physical cutoff still occurs, block siblings through recovery |

## Programming interval

[copy_limits](test_copy_limits.cpp) uses the [stage 57 rows](../docs/prompts/57_hil-programming.md)
at both speeds. The standard path uses `copyLine` and the stage 9
worksheet. Overdrive uses synthetic raw callbacks with a 6 µs final
zero and 2 µs recovery. Test each continuous and switched case on
and outside the current, path loss, voltage and
time bounds. The 300 Ω pull-up at 3.3 V and 2 mA leaves only 2.7 V.
The separate synthetic bypass reaches the floor within 3 µs. A missing
or late handoff fails. Only [BusTest](support/TestSession.h) can
supply this test limit.

On the standard path, the fake models one case with the latest rise.
`Event::lowNs` runs from the receiver's falling threshold to master
release. Adding the rise gives the effective low. The fake puts any
fractional tick padding before the falling threshold. See DS2431 Rev 16
p. 3 note 17 [source:DS2431] and DS24B33 Rev 6 p. 4 note 16 [source:DS24B33].

[power_timer](test_power_timer.cpp) drives a two-line master directly.
Advance backend time while the caller remains frozen. Inspect `armed()`,
`powered()`, `cutoff()` and `safeAt()` without sending any command.
An expired arm loses dispatch permission and retains the interlock.
In continuous mode the cutoff ends the reservation for programming
power while the ordinary supply stays connected.

[power](test_power.cpp) tests the selected session under both lease
types. Check seven ordinary bits at events 70–76, Arm 77, Final 78
and Complete or Disarm 79. The expected wire bits are 11100000 for
07h and 11111000 for 1Fh. A missing final report can leave zero
credited E/S bytes and one possible copy. A proven refusal costs zero.
Inject cancellation at cutoff, bridge reset, timer expiry races,
stalled clocks and lost release. Early, late and interrupted supply
cases challenge the returned evidence. The fake never drives a board.

`authorizationBudget` tests the exact remaining time and one tick less
after selection. `lostPowerRoute` injects a wrong channel at dispatch and
release. In [transport_contract](test_transport.cpp), `lostPowerState`
changes one master snapshot. `disputedSlot` checks the elapsed low when
the final reply says unsent and the master reports active power.

## Master conformance

With native tests enabled, run the complete suite through
`python scripts/run_host_tests.py <build> -C Release`. To replay the
independent cases without the simulator use
`ctest --test-dir <build> -R "^(master_conformance|search_conformance|transport_contract)$" --output-on-failure --no-tests=error`.
See the [source comparisons and callback traces](../docs/master-conformance.md).

- [master_conformance](test_master_conformance.cpp) isolates invalid
  reset, write-one and read lows, sample uncertainty and silent peers.
  `candidateEdges` substitutes bridge and UART extrema into independent
  DS2431 and original DS24B33 timing envelopes. It checks both ends of
  the receiver sample window, loaded recovery and an unchanged reset
  echo despite a valid presence pulse. It includes a DS2484 Table 7
  control and the DS2480B flexible offset conflict within a byte.
  `sdkWaits` checks synthetic
  bounds for delayed GPIO return, baud changes, RMT queue depth,
  fragmented UART RX and repeated I²C waits against the
  [pinned SDK paths](../docs/master-mapping.md#sdk-source-and-access-record).
  [MasterConformance.h](support/MasterConformance.h) checks worst-case
  wait sums and post-return traces, including stale request IDs after
  buffer reuse. Missing stop evidence or a single late access fails.
- [search_conformance](test_search_conformance.cpp) uses fixed D and B
  responses with a fork at bit 2. Compare FIRST, NEXT and targeted
  passes for all four block and triplet choices. Interrupt the direction
  at bit 2 or remove D at bit 3. Check every dispatch, remaining time,
  first error and release. `rejectExtras` mutates the expected traffic.
- [transport_contract](test_transport.cpp) runs `queuedReads` over a
  wrapping clock. Timeout or cancel at lock, either queue position, TX
  or RX. Allow abort, quiescence and unlock out of the same 32 µs cap.
  `poweredTrace` checks a literal DS2431 A2 hold, a 1 µs truncation
  and cancellation. `unexpectedAssist` forces a misleading Off snapshot
  before finish. The next ordinary request must fail until recovery.
- [reset](test_reset.cpp) exercises `observations` with measured pulses
  on both originals. Accept the inclusive 15 µs delay and 60 µs width
  that the pinned RMT detector can miss. Reject a 59 µs width even
  when the sample is low.
- [cross_profile](test_cross_profile.cpp) uses `bridgeStateLoss` on
  each part. `LostChannelReadback` times out after selection acceptance.
  `BridgeReset` follows a verified selection or completed read. Check
  the first cause, physical byte count, invalid prefix and refusal of
  sibling binding. Recover under the retained key and verify the channel
  before reset. Reject both the offline driver and the other driver's
  stale generation without traffic.

## Foundation vectors

The [transport_contract client](test_transport.cpp) supplies bounded
callback observations. Its literal triplets follow the
[master comparison](../docs/prompts/ENGINEERING.md#master-conformance).
Power cases use the [first-profile windows](../docs/first-profile-evidence.md#final-slot-and-power)
for a standard DS2431 A2 row and an original DS24B33 page. Other
durations, including four microseconds per callback, are artificial
accounting inputs. `powerTiming` measures from the synthetic trailing
edge, including a one-tick shortfall across clock wrap. `lostReservation`
checks conflicting lease observations during recovery and release.
`searches` injects one tick of delay before each software slot.
`blocks` checks observed failure positions independently of counts,
backend detail and cleanup.
The tests exercise capability combinations and
failures, without establishing electrical or backend conformance.

The [status_results client](test_status_results.cpp) uses synthetic
observations from the [unit evidence rules](../docs/prompts/EVIDENCE.md).
The edit at offset 7 spans two eight-byte rows. The edit at 35 exposes
the whole page starting at 32. Repeated attempts are separate calls with
fresh slots. The tests supply the phase outcomes and literal counts.
Protocol, identity and timing checks belong to later drivers.

The fixed ROM bytes and CRC-8 prefix values come from Table 1 of Analog Devices'
[CRC application note](https://www.analog.com/en/resources/technical-articles/understanding-and-using-cyclic-redundancy-checks-with-maxim-1wire-and-ibutton-products.html)
([source:ADI-CRC]).
The same source describes the reflected CRC-16 polynomial and complemented-frame
residue 0xB001. The 123456789 check values are fixed polynomial check vectors,
not values computed by the implementation under test.

Tests check every single-bit corruption of the published 64-bit ROM and fixed
CRC-16 frame, incremental seeds at every split, empty buffers, raw versus
complemented CRC and ROM byte order. Assertions use explicit failure reporting so
Release/NDEBUG builds still run every check.

The all-zero ROM test deliberately demonstrates that mathematical CRC validity
does not establish device presence.

## Search ROM

[test_search.cpp](test_search.cpp) uses the [eight-position test line](support/TestLine.h)
and both triplet paths. The six synthetic leaves use literal CRCs and
expected branches at positions 1, 8, 55 and 56. Flipping bit 64 of the
published AN27 ROM yields a two-leaf tree with one bad CRC. Both
observations consume space and the rejection survives a page boundary.

The [transport tests](test_transport.cpp) check all four sample pairs
and both preferences. `indistinguishable` checks the entire trace for
one and two identical ROMs with distinct storage sentinels. An empty
reset, lost responder and valid ROM all stop before a memory command.
None supplies a blank decision or initialization authority.

`topology` removes the last fork, adds an earlier one and replaces a
device without owner notification. `lowSamples` pins both samples low
on first and resumed pages. The latter echoes a one at the first fork.
`cursorScope` and `corruptFirst` reject inconsistent pending positions
and lost CRC rejection before traffic. `interrupted` cancels at each callback.
`bridgeFailures` checks the on-wire choice even when the reported DIR
is inverted, stale or still busy. `failedPage` keeps a successful prefix
across a failed second pass and separates a final release failure.

## Targeted search and Match ROM

[test_target.cpp](test_target.cpp) uses the [stage 3 traces](../docs/first-profile-evidence.md)
for D and B on the same line. It interleaves probes with enumeration
and places a competing branch, then a forced mismatch, at each of
64 positions. The software path stops before a mismatched write slot.
The bridge reports the direction already sent. Both reject all-low samples.

[test_selection.cpp](test_selection.cpp) changes bit 56 of D and uses
CRC DB for the same-family peer. It checks every branch and Match bit
under one borrowed lease. The simulator filters on the Match bits
from [both Fig. 9a flowcharts](../docs/device-profile-contract.md#standard-rom-command-policy).
`plausibleCollision` in [test_fake_bus.cpp](test_fake_bus.cpp) combines
two complete Read ROM replies into a different CRC-valid value.
`duplicates` requires zero transfer callbacks without owner assurance.
`idleHigh` distinguishes identical FF samples only by the closing probe.
The scratchpad opcodes in `reservedOperation` exercise sequencing only.
These sequencing fixtures supply no read image.

## Bus sessions

[test_session.cpp](test_session.cpp) uses the same two-line fake and
synthetic copy row as [test_fake_bus.cpp](test_fake_bus.cpp). The three
synthetic family 02 ROMs use serials 1 through 3 with fixed CRC bytes 4D, 14 and
23. They identify software owners only. Check the [ownership contract](../docs/architecture.md#session-ownership).

| Case | Expected observations |
| --- | --- |
| claims, binding | No dispatch on claim conflict, stale release, bad descriptor, rebind or epoch exhaustion. Preserve both sides of rejected moves. |
| checkpoints | Reject nested reset and finish during selection checks. A tick inside the owner query cannot hide a clock reversal under either kind of lease. |
| admission, borrowing | Failed acquisition ends immediately. Failed recovery retains ownership. Two clients under one lease consume the original deadline across wrap. |
| exclusion | A second master uses the upstream bus between slots. A sibling and a dependent wait both fail without dispatch. |
| releaseFaults | Lost completion retains the lease and possible effect. Only safe recovery permits a reset and the acquirer's unlock. Configuration change prevents stale recovery. |
| generations | A bridge reset invalidates stamps on both channels. Wrong selector readback prevents reset. Recheck speed, APU and route after recovery. |

## Route admission

[LineWorksheet.h](support/LineWorksheet.h) is host support for an owner or
qualification harness. In [test_worksheet.cpp](test_worksheet.cpp) the
numbers are synthetic. Record each reviewed choice and each measured
quantity with its corners, tolerance, uncertainty and evidence references.
Record initial and steady loads, including disconnected branches that
can become connected during operation. The owner must bound the entire
permitted configuration and check each power mode and branch. No example
distance from [AN148](../docs/prompts/SILICON.md#line-envelope) is a rating.
Advance the configuration even for an in-range change. Retire the old
envelope before calling `WorksheetOwner::update`.

[LineTiming.h](support/LineTiming.h) intersects all applicable rows for
each allowed participant, then returns one portable `LineEnvelope`.
Use effective waveform values after edge compensation. Include the
worst error of every path, including block transfers and abort, and
account for propagation at the sample. The timer must represent the
requested waveform. A missing row, unqualified peer or empty intersection
rejects the route. Bind only the immutable result and publish its ID
with the current configuration. Zero withdraws approval.

[test_timing.cpp](test_timing.cpp) uses [literal test rows](support/TestLine.h)
from the [first two timing tables](../docs/first-profile-evidence.md#electrical-boundaries)
and [DS28E04-100 December 2011 pp. 2–3](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E04-100.pdf#page=2).
`electricalLimits` expands resistance, temperature and master low voltage
through their uncertainties. Every participant must accept those corners,
even when the owner approves a wider range. The independent load review
still applies to the pull-up and recovery on multidrop lines.
The conditional reset limits, startup, recovery, sample margins and
legacy timing refusals establish host behavior only. The table entries
are test vectors. Stage 14 owns the first device profiles.

[test_reset.cpp](test_reset.cpp) exercises the [session contract](../docs/architecture.md#qualified-wire-operations).
The timed fake uses an independent clock, a 240 µs presence pulse and
an optional pulse measurement. Check both early reset returns, lost
speed, idle recovery and retained quarantine. The callback-only suites
still use their original synthetic time units without an envelope.

[test_transfers.cpp](test_transfers.cpp) uses literal bit strings for
the published AN27 ROM above and the [stage 3 Match ROM frame](../docs/first-profile-evidence.md).
The fake returns the published ROM on 33h. The transmit probe checks
wire order alone. Inject failure at each of 72 outgoing and 64 incoming
bits and each block prefix. Check independent physical totals, guard
bytes, primary failure and release. A failed destination is unusable.
