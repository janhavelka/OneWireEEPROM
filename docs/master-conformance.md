# Master conformance cases

This is the [stage 13 native audit](reports/prompt_13.md) input to
[stage 63](prompts/63_master-mapping.md). It covers the callbacks in
[Transport.h](../include/OneWireEEPROM/Transport.h). All physical
combinations below are **unavailable**. The host examples exercise
acceptance and refusal. They cannot establish real timing, buffer
lifetime or power guarantees.

## Two independent checks

Run both checks even for a read-only implementation. A read includes
command writes. Use the complete declared population, including silent
peers, and the same setup for both checks.

1. Use [the worksheet](../tests/support/LineWorksheet.h) and
   [deriveEnvelope](../tests/support/LineTiming.h) with effective edges
   at each receiver. Bound the timer grid, interrupt latency, conversion,
   propagation, loaded rise, fall and threshold errors without counting
   one error twice. Reject an uncovered supply corner or an uncertain
   endpoint outside the common window. Repeat for blocks and aborts.
2. Fit each callback within both the remaining job time and its local
   cap. [fitsCallback](../tests/support/MasterConformance.h) sums worst
   sequential contributions, rounding each wait up before multiplying
   by queue depth. Include lock contention, hold, abort and return.
   Require both bounds to be positive and below half the wrapping
   clock period for a passing trace. Reject an unbounded semaphore
   take or any unavailable guarantee
   before submitting work. Prove autonomous cleanup even after caller
   expiry. A timeout alone gives no evidence that a buffer is free.

### Waveforms

The [DS2431 Rev 16](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=3)
pp. 2–4, 16–18 [source:DS2431] and [original DS24B33 Rev 6](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=3)
pp. 2–4, 14, 18–19 [source:DS24B33] give these standard limits in µs.
Apply the [stage 3 conditions](first-profile-evidence.md#electrical-boundaries)
and disable legacy shortcuts. Use the worst required receiver guard on
each side of a sample.

| Phase | DS2431 A1 and A2+ | Original DS24B33 |
| --- | --- | --- |
| Reset low | 480–640 | 480–640 with 5 to under 10 preceding recovery, 480–960 with at least 10 |
| Presence | Delay 15–60, width 60–240, sample 60–75 | Same |
| Reset high | At least 480 on a mixed line, cover latest release and recovery | Same |
| Write-zero / one low | 52.1–120 / 1–15 | 60–120 / 5–15 |
| Read low / sample | At least 5, sample after low plus rise and by 15 | Same |
| Slot / recovery | At least 65 / 5 for the single-device row, extend under load | Same |

Use the common range, including the 640 ceiling with both present.
For original B use the 5 µs row until the full 10 µs is guaranteed.
The [DS28E04-100 Rev 12/11](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E04-100.pdf#page=3)
p. 3, note 17 [source:DS28E04-100] needs 504–640 and a 67–75 sample
at 4.5 V or below. Above that boundary use 480–640 and 64–75. Apply
both when the supply straddles the boundary. This is a timing comparison
only. See `waveforms` and `sampleUncertainty` in
[master_conformance](../tests/test_master_conformance.cpp).

### Candidate comparisons

Values below are µs unless marked otherwise. Each row still needs
bounded contention, completion, cancellation and quiescence. Leave
the SDK and configured firmware traces to stage 63.

| Master and source | Slot or command evidence | Release and refusal |
| --- | --- | --- |
| GPIO, [AN126](https://www.analog.com/en/resources/technical-articles/1wire-communication-through-software.html), 30 May 2002, Tables 1–2 and Fig. 1 [source:ADI-AN126] | The standard example samples at 6 + 9 = 15. Reset 480 and write-zero 60 sit on lower limits for the mixed line. Positive two-sided error fails. Use two reads and a conditional write for search. | Bound pin release, critical sections and interrupt delay. Only the [D023 candidate](prompts/SILICON.md#programming-master) with separate timed bypass enters the initial switched review. |
| RMT, [Espressif component 1.1.2](https://github.com/espressif/idf-extra-components/blob/6b172553fdd4021ac79210fece111dc1b7e75b29/onewire_bus/src/onewire_bus_impl_rmt.c#L94) [source:ESP-ONEWIRE-RMT] | Lines 45–46, 94–98, 118–135, 241–244, 431–458 and 488–496. The 2 µs read low fails both parts, even with valid writes. The 2 µs write-one separately fails original B. Reset 500 fails the 4.5 V peer. | Lines 313–318 and 373–503. No powered slot hook. Reject indefinite mutex acquisition and fixed TX or RX waits without a proof for all chunks, queue service, abort and returned storage. |
| Raw UART, [ADI UART](https://www.analog.com/en/resources/technical-articles/using-a-uart-to-implement-a-1wire-bus-master.html), 10 Sep 2002, Figs. 1–10 [source:ADI-UART] | Five bit periods at 9600 give 520.83 reset low. At 115200 a start bit takes 8.68 and the ideal first data centre is 13.02. Recompute with baud error, echo, line delay and the full frame. | Bound turnaround, FIFO and framing errors. Reject ambiguous presence, stale echoes and TX completion as proof of assist. |
| [DS2482-100 Rev 11](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2482-100.pdf#page=7) pp. 2–3, 6–9, 14 [source:DS2482-100] | Read and write-one 7.6–8.4, sample 13.3–15, zero 60–68, recovery 5–5.6, reset 570–630 and presence sample 66.5–73.5. No late sample margin on either original. | Read back settings and bound busy polling. SPU and external switch control lack independent shutoff. |
| [DS2482-800 Rev 6](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2482-800.pdf#page=8) pp. 3–4, 6–10, 12, 15, 19 [source:DS2482-800] | Same standard bounds and margin refusal. Select and verify the channel before traffic. One reservation covers eight channels and the configuration. | A reset of the bridge retires every channel's route evidence. Reject SPU with host termination. |
| [DS2484 Rev 3](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2484.pdf#page=13) pp. 2–3, 6–10, 13 Table 7, 18 [source:DS2484] | Recompute adjustable timings with ±5%. A 500 reset can reach 475. A 60 write-zero can reach 57, outside original B. A 5.25 recovery can reach 4.9875. Read sample 11.4–12.6 still requires the loaded rise check. | Invalidate port timing and power settings after reset or loss of state. Reject host-ended SPU. |
| [DS2480B Apr 2015](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2480B.pdf#page=9) pp. 7–10, 16–21 [source:DS2480B] | Standard 60 slot and 3 recovery fail both. Zero low 57 also fails original B. The search accelerator can report the same discrepancy and selected one for 00 and 11. Require independent samples or use slots. | Evaluate finite pulse timing and loaded voltage separately. Reject indefinite pulses. A programming supply requires the separate D035 contract. |

For the three I²C devices, command 78h updates SBR at the first sample
and TSB and DIR at the second. Require completion of all three slots and
fresh status with 1WB clear. Under [AN187 v1.1](https://www.analog.com/en/resources/app-notes/1wire-search-algorithm.html)
Tables 1–3 [source:ADI-AN187], 00 takes the requested direction, 01
forces zero and 10 forces one. For 11 the bridge emits one and software
stops after the second read. Both report absence. An upstream ACK or a
pair of samples before completion cannot confirm the third slot.

## Callback and ownership traces

Use [TransportCall](../src/Transport.cpp) and [Session](../src/Bus.cpp).
Clocks, deadlines, waits and hold durations use µs. Wire edges, idle
and reset evidence and `CopyCircuit::edge` use ns.
The caller owns buffers and job deadlines. The backend owns the physical
lease, current route and single assist state. The Bus owns the binding
epoch and selection counter. Only the outer session opens and finishes.

| Entry or exit | Required trace | Rerun |
| --- | --- | --- |
| `estimate`, `owner`, `master`, `nowUs` | Passive checks, live generation and authority. `remaining` covers both job and call across wrap. A bad descriptor or short admission issues no slots. | `transport_contract` bounds, deadlines, descriptors |
| `acquire`, `select`, `unlock` | Acquire once, select under the same key. On setup failure finish only the reservation acquired. The borrower never unlocks. Refuse a foreign key or unsafe release and preserve the original error. | `session_lifecycle`, `transport_contract` shared and lostReservation |
| `reset`, `speed`, `apu`, `recover` | Every wire reset attempt invalidates that wire's selection. Bridge state loss increments the master generation, invalidates route, speed and APU, retains the key and blocks sibling traffic. Confirm safe idle before restoration and reset. | `reset`, `selection`, `fake_bus` resetScopes |
| `readBit`, `writeBit`, `readBlock`, `writeBlock` | Exact phase, ordered slots or whole bytes. A low final sample limits the possible idle. Count interrupted prefixes once and discard failed RX. Never replay a dispatched block. | `transfers`, `transport_contract` qualifiedCallbacks and blocks |
| `search` or software slots | [searchPass](../src/Search.cpp) uses resetLine, sendRomFrame and searchBit for inventory and target. No hidden retries, cursor advance on a targeted pass or invented response after Match. | `search_conformance`, `target`, `fake_bus` bridgeFaults |
| `wait` and internal blocking | Round explicit waits. Keep queue, RX, TX, abort and quiescence inside one cap. Finish even on error. | `transport_contract` queuedReads and deadlines, `master_conformance` waitBounds and returnedStorage |
| `arm`, `disarm`, `finalSlot`, `complete` | Only the reserved slot can use Armed. Prove disarm on non-dispatch. For a possible trigger drain through cancellation, then check hold, release and idle. Active and Uncertain block all lines. | `power_timer` blocked, expired and lostHost, `power` releaseFailures, `transport_contract` poweredTrace |
| `quarantine`, recovery and teardown | An unexplained non-Off observation survives a later passive Off, including during setup. No reset, unlock, switch or teardown on unsafe power. Use explicit recovery under the right key. A subsequent finish cannot release twice. | `transport_contract` unsafeOpen and unexpectedAssist, `power` recover, `session_lifecycle` |

## Backend handoff

Stages 31 and 32 must bind the cases above to actual callback captures,
including peripheral, DMA and completion activity tagged with the request
that owned the buffer. [quiescent](../tests/support/MasterConformance.h)
checks final access, confirmed stop and return on a common wrapping clock.
Reject missing stop evidence, a busy peripheral, a late access or a
completion from the previous request even at the same address. No host
check can force a blocked SDK call to return.

Stages 36 and 37 independently repeat the [native cases](../tests/README.md#master-conformance)
and both checks on the exact build, settings and declared population.
Stage 63 must expand each row against the final descriptor, exact SDK
sources and stage 25 fault table. Keep unsupported combinations disabled.
See the [stage 63 matrix and rerun list](master-mapping.md).
No master here supplies an admitted EPROM pulse. Hardware authorization,
captures and acceptance remain with stages 55–59.
