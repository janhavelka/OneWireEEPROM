# Driver behavior to preserve

- Require one explicit serialized owner per physical bus. A session covers
  reset, presence, ROM selection, memory command, verification, any powered
  interval and cleanup. Resolve nested owner claims before touching the line.
  Give independent buses independent state.
- Use bounded time, checked conversions and a remaining budget through callbacks.
  Define clock wrap and stopped-clock detection. No hidden task, global bus,
  allocation requirement, automatic retry or library-chosen pins.
- Keep a line fault, device absence, bus-wide presence, ROM integrity and
  exact-device identification distinct. Treat Search ROM discrepancies as bit
  choices. Send and receive in documented wire order. A successful Match ROM
  transmission alone cannot attest to the selected part.
- Preflight the entire requested range, all touched units, permissions, protection,
  power availability and deadline. Merge unchanged bytes at the real unit size.
  Verify scratchpad bytes, address, flags, authorization and applicable CRC before
  copy. Use the documented algorithm for other programming mechanisms.
- Keep the final slot and power transition under backend timing control. A caller
  cancellation cannot release the bus or programming power during an admitted
  hold. Report unknown completion and failed cleanup separately. Confirm readback
  before counting verified bytes. Never automatically replay a possible
  mutation. Preserve the original outcome. A [confirmed EPROM mismatch](SILICON.md#verify-mismatch)
  or [interrupted DS24B33 copy](../device-profile-contract.md#interrupted-copy-recovery)
  has its own bounded operation with fresh evidence, authority and accounting.
  Neither is an ordinary retry or a side effect of reconnecting.
- Distinguish ordinary storage, protection, OTP, secrets, PIO and add-only memory.
  Route irreversible actions through dedicated operations with separate authority.
  Keep image layouts, calibration, authentication policy and application scheduling
  outside the chip library.

Review [transport design](../architecture.md), the [exact profile
contract](../device-profile-contract.md) and [ownership](../consumer-integration.md).

## Transfer evidence

Use one time budget across contention, I/O, powered intervals and cleanup.
Authorize and report [whole units at risk](EVIDENCE.md#mutation-evidence-by-physical-unit)
separately from caller bytes. Apply the [read counts](EVIDENCE.md#read-integrity-and-preservation)
before preservation, skip or verification. A skipped equal ordinary unit
consumes no programming cycle. Never skip required preparation or recovery
on equality. A callback error and a successful byte count
cannot establish success together. Require the exact profile’s completion and
readback evidence. Under [OWE-D029](../consumer-integration.md#blank-state-and-bench-ownership)
report the exact profile's sourced erased value or unknown separately
from actual read evidence. The TEDS adapter compares complete captures
and classifies logical blank state. Only the product authorizes initialization.
The application owns the durable backup, off-device pending record,
authorization and any explicit recovery.
Reconcile an uncertain result only after fresh identity and state checks.
Use the [profile reference](SILICON.md) for per-chip exceptions.

## Master conformance

Stages 13 and 63 use these comparison cases. Recheck the [source editions](../references/sources.json)
and record exact pages for each result. In 63 also record the SDK commit,
file and lines.
These are candidates for the contract. No row grants a capability.

| Master | Evidence to map | Restriction |
| --- | --- | --- |
| GPIO bit-bang | [AN126, 30 May 2002, Tables 1–2 and Fig. 1](https://www.analog.com/en/resources/technical-articles/1wire-communication-through-software.html), reset, low, release and sample edges | Prove actual execution and interrupt bounds. Only the [D023 candidate](SILICON.md#programming-master) with separate timed assist enters the initial copy review. |
| RMT | [Espressif 1.1.2, lines 24–52, 102–155, 206–244, 260–349 and 402–558](https://github.com/espressif/idf-extra-components/blob/6b172553fdd4021ac79210fece111dc1b7e75b29/onewire_bus/src/onewire_bus_impl_rmt.c#L22) | Check symbol timing, refill, mutex, queue and TX waits. No copy hook in that callback table. |
| UART | [ADI, 10 Sep 2002, Figs. 1–10](https://www.analog.com/en/resources/technical-articles/using-a-uart-to-implement-a-1wire-bus-master.html) | Bound baud error, echo decoding, framing faults and turnaround. No assist inferred from TX completion. |
| DS2482-100 | [Rev 11 pp. 6–9](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2482-100.pdf#page=7) | Check configuration, status and triplet. External switch control alone lacks a release deadline. |
| DS2482-800 | [Rev 6 pp. 6–10, 12, 19](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2482-800.pdf#page=8) | Arbitrate one master and configuration across eight channels. Check channel readback before traffic. |
| DS2484 | [Rev 3 pp. 6–10](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2484.pdf#page=8) | Recompute adjustable timings. Invalidate stale port and power settings. |
| DS2480B | [Apr 2015 pp. 7–8, 18–21](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2480B.pdf#page=18) | Separate finite and host-terminated modes. Require per-bit evidence for a triplet. Evaluate timed pull-up and external programming supply separately. |

For the three I²C bridges, preserve single-bit result, triplet second
bit and actual direction (SBR, TSB, DIR). Compare with [AN187 v1.1,
Tables 1–3](https://www.analog.com/en/resources/app-notes/1wire-search-algorithm.html).
For command 78h, samples 00 select the requested bit, 01 force zero,
10 force one and 11 still emit a one despite no responders. DIR updates
at the second sample. Confirm the whole command finished before accepting
the result. See [DS2482-100 Rev 11 p. 14](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2482-100.pdf#page=14),
[DS2482-800 Rev 6 p. 15](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2482-800.pdf#page=15)
and [DS2484 Rev 3 p. 18](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2484.pdf#page=18).

The bridges' host-ended strong pull-up alone cannot meet D033. Reject host-only
shutoff on every master. All listed configurations lack an admitted
[D035 pulse path](SILICON.md#add-only-programming), including DS2480B.

Apply two independent tests to every proposed operation.

1. For each phase, expand guaranteed extrema by clock, conversion,
   interrupt, propagation and load uncertainty. Require the **whole**
   reset, presence, read/sample, write-zero, write-one and recovery
   ranges inside every applicable [participant window](SILICON.md#reset-speed-and-startup-limits)
   before traffic. Include command writes during a read. Reject a nominal
   pass with one endpoint outside. Test each refusal independently.
   The [pinned RMT component](https://github.com/espressif/idf-extra-components/blob/6b172553fdd4021ac79210fece111dc1b7e75b29/onewire_bus/src/onewire_bus_impl_rmt.c#L102)
   also uses the nominal 2 µs write-one low for bit and byte read clocks
   (lines 102, 140–145, 261–265, 473–481, 493–501 and 545). At standard
   speed this misses the 5 µs minimum `tRL` of both
   [DS2431 Rev 16 p. 3](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=3)
   and [original DS24B33 Rev 6 p. 3](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=3).
   Test DS2431 alone with valid command slots to isolate this failure.
   Also reject the 2 µs write-one against original DS24B33 (5 µs minimum)
   and a 500 µs reset against DS28E04-100 Rev 12/11 p. 3 at 4.5 V (504 µs minimum).
2. Sum acquisition, contention, sequential SDK waits, hold, abort and
   cleanup under one deadline. Include tick rounding, fixed timeouts
   and queue depth. Challenge the RMT indefinite mutex take and fixed
   RX/TX waits. Refuse paths lacking independent termination bounds.
   Inject timeout and cancellation at each wait, busy hardware and late
   completion. Require peripheral, DMA and callback quiescence with
   respect to borrowed buffers before return. No reuse by a later request.
