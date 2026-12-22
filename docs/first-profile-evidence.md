# First profile evidence

These are independent host expectations for [stage 3](prompts/3_first-profile-evidence.md).
No device support, board rating or interoperability claim follows. Page numbers
are printed pages. Hex bytes appear in bus order, least significant bit first.

## Source and applicability

Compared the complete documents and the ADI listings for
[DS2431](https://www.analog.com/en/products/DS2431.html) and
[DS24B33](https://www.analog.com/en/products/DS24B33.html) on 2026-12-22.
No applicable correction surfaced in the revision histories or ADI errata
search. Keep [Q018 and Q022](open-questions.md#silicon-questions) open.
Hashes identify complete cached manufacturer PDFs checked against the
linked editions. Live PDF text was available, without a binary comparison.

| Key and primary source | Revision check | PDF SHA-256 in the [register](references/sources.json) |
| --- | --- | --- |
| [D, DS2431](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf) | 19-4675 Rev 16, May 2021, 27 pages. History pp. 26–27 updates electrical pp. 3–4 | `17faab651646bde679172e60068bcfe7b4471cda3bcb4e0f59b1bb5cb2141e98` |
| [B, DS24B33](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf) | 19-5759 Rev 6, September 2024, 24 pages. History p. 24 adds A at Rev 4 and revises ordering at Rev 6 | `4864c10c7f1d2d251faa78f01a0003981a331ba0d18f5ffb5d3e666a7e07a952` (archived ADI copy, no byte equality assumed for live URL) |

D and B below mean **original parts only**. Require owner provenance for
exact part, package, revision and route, consistent ROM and a unique target
or isolation. No electronic discriminator is established by these sources.
Ambiguity permits only ROM inventory on an admitted line (D031).

| Identity | Ordinary bytes and exposure | Distinction |
| --- | --- | --- |
| D, family 2D (pp. 6–9) | 0000–007F, four 32-byte pages, aligned eight-byte rows | Require package brand A1 or A2 and later for programming. [DS2431-A1](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431-A1.pdf) is a separate automotive ordering part, excluded |
| Other 2D, including DS28E07, DS28E54 and GX2431D | No D access | [Family collisions](device-support.md) survive a valid ROM CRC |
| B, family 23 (pp. 7–10) | 0000–01FF, sixteen 32-byte pages, 32-byte scratchpad | No D control bank. Refuse control operations |
| DS24B33A, also 23 (B pp. 1–4, 24) | Separate profile, excluded | Different startup, load, slots and 6 ms copy. Also exclude DS2433 and TMF0008 |

Both originals specify minimum 200k cycles at +25 °C, 50k at +85 °C
and 40 years retention at +85 °C (D pp. 3–4, B p. 4). B's A variant
lists 100k minimum (no row-specific temperature) and 25 years at +85 °C.
Keep wear, retention and product qualification separate.

## Selection and search vectors

D pp. 6–7, 13–16, 19 and B pp. 7–8, 14–17, 20 give ROM format,
commands and CRC. Use [AN187](https://www.analog.com/en/resources/app-notes/1wire-search-algorithm.html)
v1.1, 16 May 2003, Tables 1–4, FIRST, NEXT and VERIFY. Synthetic targets
are D = `2D 01 02 03 04 05 06 57` and B = `23 01 02 03 04 05 06 28`.
For each, start at zero and clock the family and six serial bytes through
x⁸ + x⁵ + x⁴ + 1. Compare byte eight directly, without inversion.

- Reset, require presence and finish reset high, send ROM `F0`.
  Each triplet is true sample, complement sample, chosen bit. The two
  samples are separate wired ANDs. `010` forces zero, `101` forces one.
  `000` and `001` choose a branch. Bit positions start at 1.
- With both present, FIRST starts with cleared cursor. Bits 1–8 are
  `101 000 101 101 010 101 010 010`. At bit 2 D wins, B drops out.
  Expand the remaining seven D bytes with the forced triplets above.
  After 64 directions verify 57. Last discrepancy and family discrepancy
  are 2, last-device false. NEXT repeats the prefix, takes one at 2,
  then takes zero at new discrepancies. Here it sees
  `101 001 010 010 010 101 010 010` followed by the forced B suffix.
  Check 28. No new zero branch remains, last discrepancy 0, last-device true.
- Remove D just after FIRST bit 2. Expect `101 000 11-` and stop
  without a third direction, observation or cursor advance. A bridge may
  have clocked a third slot, never credit or replay it. Incomplete scan,
  start fresh after topology change. AN187 VERIFY compares the resulting
  ROM. [Stage 11](prompts/11_rom-selection.md) stops earlier on a forced
  mismatch. With only B present a targeted D check sees `101 10-`
  and fails at bit 2. Follow all 64 requested bits
  and check CRC for success, without changing enumeration state. Neither
  a successful search nor a Match can distinguish identical ROMs.

## Wire comparison

[Reuse](prompts/REUSE.md#memory-and-profiles) one lease and deadline.
For each memory command below, prefix **M** means fresh standard reset,
presence, reset high, `55` and all eight bytes of the named ROM. No ACK.
Drop selection on every reset or fault. Keep Read ROM (33, proven single
drop), Skip (CC), Resume (A5, RC state) and Overdrive Skip (3C) out of
these traces. Overdrive Match (69) starts at standard speed after standard
reset with the ROM itself sent at overdrive. Re-establish known speed and
selection after disturbance (D pp. 13–16, B pp. 14–18).

| Shared step | D | B |
| --- | --- | --- |
| Reset and M | D pp. 13–17, 55 then **2D** | B pp. 14–18, same shared reset window and 55 then **23** |
| F0 TA1 TA2, low address first, no data CRC | D pp. 11–12, 21. Leaves TA, E/S and staging intact. Silicon reads to 008F | B pp. 10–13, 22. Masks high seven address bits, overwrites TA and staging, loads next page on last byte |
| 0F TA1 TA2 and transmitted data, then inverted CRC-16 at end | D pp. 8–10, 19–21. After byte 8 switch to read slots. Protection can change staged data | B pp. 9–11, 20–22. For a page still **write byte 9** through 32 |
| AA, receive TA1 TA2 E/S then actual staged bytes | D pp. 9–12, 20–22. E/S **07**, eight bytes then inverted CRC-16 | B pp. 9–11, 22. E/S **1F**, 32 bytes, then ones, **no read CRC** |
| 55 TA1 TA2 E/S, uninterrupted high, completion before reset | D pp. 4, 11–12, 21–22. Whole row, offset tREHMAX from last rising edge | B pp. 4, 9–12, 22. Silicon can copy 1–32 bytes, zero stated delay. D026 always edits a page |
| Fresh M and F0 after completion | Compare whole row including neighbors | Compare whole page including neighbors |

B Fig. 7b (p. 12) labels the copy authorization as master Rx.
Follow the explicit master transmission in pp. 9–10 and the successful
sequence on p. 22. Never substitute another read for these three writes.

Reject out-of-region or wrapping ranges **before traffic**, including
D 007F + 2 bytes and B 0200. Never use an aliased TA, all ones beyond
memory or a successful short read to infer capacity. An all-FF payload
is possible with a present target.

### Ordinary edit at 0027

Use these literal blocks. O and N are the first eight bytes of P and Q
respectively. C is a synthetic open D control row. Each arrow points in
time from transmitted bytes to received bytes.

~~~text
P = 00 01 02 03 04 05 06 07 08 09 0A 0B 0C 0D 0E 0F
    10 11 12 13 14 15 16 17 18 19 1A 1B 1C 1D 1E 1F
Q = 00 01 02 03 04 05 06 A5 08 09 0A 0B 0C 0D 0E 0F
    10 11 12 13 14 15 16 17 18 19 1A 1B 1C 1D 1E 1F
C = FF FF FF FF FF 55 12 34

D   M F0 80 00 -> C                    twice
    M F0 20 00 -> O                    twice
    M 0F 20 00 N -> 49 49
    M AA -> 20 00 07 N 6E 1E
    M 55 20 00 07 -> [powered hold, safe release] AA
    M F0 20 00 -> N                    twice

B   M F0 20 00 -> P                    twice
    M 0F 20 00 Q -> 9C 6F
    M AA -> 20 00 1F Q
    M 55 20 00 1F -> [powered hold, safe release] AA
    M F0 20 00 -> Q                    twice
~~~

Every F0 **memory** line here and below expands per
[D034](prompts/EVIDENCE.md#read-integrity-and-preservation).
One acquisition is a fresh complete targeted search, M and F0 with a
fresh response, then another complete targeted search. Recheck binding,
route, owner epoch, generation, authority and deadline around each acquisition
and before use. A pair repeats the entire sequence, four searches.
No shared stream, vote or third read. Raw reads take one acquisition and
cannot justify preservation, skip or verification. Each scratchpad step
is a single frame with M. No extra search or F0 from staging to copy.

Preflight all units and keep both corroborated preimages and required
control evidence under the lease. Compare any D045 expected **whole**
unit before merge or skip. One caller byte exposes D 0020–0027 or
B 0020–003F. A grant covering only 0027 fails preflight. If expected
neighbor 0026 differs, refuse even an equal caller byte before skip or
staging. Retain the planned extent on either refusal, zero attempts.
D uses 2 control + 2 preimage + 2 verification acquisitions,
B uses 2 + 2. Equal ordinary data skips staging and verification with zero
copies after the initial pairs. Otherwise each success verifies one caller
byte with one copy. At 003F + 2 bytes preflight both D rows 0038 and 0040
or B pages 0020 and 0040. If only the first verifies and the second trigger
is uncertain, report one verified caller byte, two exposures and the entire
second unit uncertain. Never reissue the first.

### Independent checks and refusals

Reproduce the CRC bytes from D pp. 19–21, B pp. 20–22 and
[ADI CRC guidance](https://www.analog.com/en/resources/technical-articles/understanding-and-using-cyclic-redundancy-checks-with-maxim-1wire-and-ibutton-products.html).
For each frame clear the register. For each low-first input bit, XOR it
with bit zero, shift right and XOR A001 on feedback one (8C for ROM).
The 16-bit polynomial is x¹⁶ + x¹⁵ + x² + 1. Complement once and send
low byte first. Raw D accumulators are B6B6 for `0F 20 00 N` and E191
for `AA 20 00 07 N`. B gives 9063 for `0F 20 00 Q`. Including the two
wire CRC bytes gives B001. Exclude M and include the memory opcode.
Copy has no CRC.

- Check full TA, E/S and data independently of CRC. PF = 20, AA flag =
  80, fixed zeros mask 58 on D and 40 on B, ending mask 07 or 1F.
  D `M AA -> 20 00 27 N F7 DF` has a valid CRC but PF set. Reject it,
  B `M AA -> 20 00 9F Q` (already accepted), changed TA, fixed bit,
  stale tail, count error or bad CRC. Discard authorization, zero copies.
  A matching read cannot rescue a failed mandatory write CRC.
- **Q018** stays open. D Fig. 7a and p. 12 use the ending counter
  (E−T+1), pp. 19–21 describe reaching scratchpad end (8−T).
  No inferred short CRC position. Misalignment blocks copy even when
  the end is reached. Admit only aligned complete rows.
- **B boundary probes**, separate sessions starting at 003E.
  `M 0F 3E 00 A5` then reset ends at 30, no write CRC. A subsequent
  `M AA -> 3E 00 1E A5 xx` includes an untrusted final byte.
  `M 0F 3E 00 A5 5A -> 5D 7D` ends at 31,
  `M AA -> 3E 00 1F A5 5A`. Even `M 0F 3F 00 5A -> 4C DC`
  reaches 31. An incomplete byte sets PF. None qualifies for D026.
  A masked 0200 returning 0000 cannot authorize copy either.

## Separate operations

### D controls and FF preparation

D pp. 7–12, Figs. 5–7. Read 0080–0087 separately, twice. Each page
control 80–83 freezes on 55 (write protect) or AA (EPROM mode).
Other values leave the page open. At 84 either code locks copies to
0080–008F and refresh of write-protected pages. Finalize settings first.
Preserve factory 85. Its 55 permits user edits to 86–87, AA freezes them.
Reject unknown factory pattern, uncertain lock history and reserved 88–8F.
Never change controls, refresh or program emulation by ordinary edit.

For a protected row containing O, sending N still gives write CRC
`49 49` but the returned frame is `20 00 07 O EF A7`. In emulation
the last byte would be `07 AND A5 = 05`. Use the actual returned
image for read CRC. Neither case authorizes the ordinary edit. Before
copy lock a separately authorized refresh can rewrite identical protected
data. After lock even that is blocked.

[D027](device-profile-contract.md#first-two-profiles) requires proof of
programming **every** byte to FF before enabling emulation. In this
independent example start with C and P. Let F be eight FF bytes. The
preparation request covers 0020–003F, exposing all four rows. Obtain
two C reads and two full reads per row before any staging. For each
row run the following template with fresh selections. Do this even if
the initial row already equals F.

~~~text
M 0F a 00 F -> w
M AA -> a 00 07 F r
M 55 a 00 07 -> [hold, release] AA
M F0 a 00 -> F                         twice per row

a    w       r
20   8F 05   A8 52
28   0E EF   82 32
30   8E 90   FC 92
38   0F 7A   D6 F2
~~~

That is 10 initial and 8 final F0 acquisitions, four verified copies.
Record each address, attempt, completion and paired readback tied to
device, page, binding and generation. Missing evidence, uncertainty,
intervening change or lost continuity invalidates preparation. A blank
page alone earns no credit.

With fresh separate authority to change **0081**, prove continuity and
recheck all controls and the entire FF page immediately before staging.
Expose 0080–0087 and the permanent permission change to 0020–003F.
One register copy, six F0 acquisitions, no fifth data copy.

~~~text
K = FF AA FF FF FF 55 12 34
M F0 80 00 -> C                         twice
M F0 20 00 -> F F F F                   twice
M 0F 80 00 K -> A0 65
M AA -> 80 00 07 K 83 B2
M 55 80 00 07 -> [hold, release] AA
M F0 80 00 -> K                         twice
~~~

### B interrupted programming

B p. 10 Copy Scratchpad note and p. 13. After interruption retain the
original uncertain 0020–003F attempt against caller 0027. Ordinary update
and bus recovery cannot resolve it. The note suggests consecutive identical
copies and repetition on failure. [D036 and D045](device-profile-contract.md#interrupted-copy-recovery)
narrow this to at most **two additional** attempts, one synchronous call
each. Require known original full-page operation, backup P, immutable Q,
exact location and device, safe release, owner continuity, no other writer,
fresh authority and a durable budget covering both complete attempts.
Recovery itself requests and exposes all 32 bytes each time.

1. Reserve attempt 1 durably. Acquire the current page twice, including
   when already Q. Replay only the B **frame sequence** above from 0F
   through the two final F0 reads with fresh authorization, never merge
   current bytes or skip. On AA and Q twice stop immediately. Four
   acquisitions, one new attempt. Preserve the earlier uncertainty.
2. Instead suppose AA then P twice. This is a confirmed mismatch.
   Return all 32 bytes P in caller storage after cleanup. Keep exclusive
   lease and original deadline. Only this kind of first outcome permits
   continuation. Require durable acknowledgement, explicit second grant
   and reservation outside the critical interval. Revalidate binding,
   power and both new full-page reads against that immutable mismatch
   before any new staging. On drift stop. Otherwise freshly stage Q at
   0020, verify, copy and check AA and Q twice. This route uses eight
   acquisitions and two new exposures in total. Record success separately
   or quarantine on exhaustion. Never chain a third attempt.

Missing alternation, conflicting reads, release fault, lost authority,
deadline, reboot, broken ownership or lost record blocks continuation.
No reset of the count. Matching bytes alone never repair missing completion.

## Electrical boundaries

D pp. 2–4 (notes 1–21), 16–18 and B pp. 2–4 (notes 1–19, 25), 14,
18–19, Figs. 10–11. The tables give system limits for −40 to +85 °C,
2.8–5.25 V. Apply extrema including design-guaranteed values, never
infer guarantees from typical values or absolute maximum ratings.

| Quantity in µs, standard / overdrive | D | B |
| --- | --- | --- |
| tREC minimum, single device | 5 / 2 at 2.2 kΩ, 5 before OD reset | 5 / 2, before reset 5 for ≤640 low or 10 for longer |
| tRSTL | 480–640 / 48–80 | 480–640 with 5 recovery, 480–960 with 10 / 48–80 |
| tPDH then tPDL | 15–60 then 60–240 / 2–6 then 8–24 | Same |
| tMSP sample | 60–75 / 6–10 | Same |
| tSLOT minimum | 65 / 8 | 65 / 8 |
| tW0L | 52.1–120 / 6–15.5 (5 minimum above 4.5 V) | 60–120 / 6–16 |
| tW1L | 1–15 / 1–2 | 5–15 / 1–2 |
| tRL then tMSR | 5 to 15−δ / 1 to 2−δ. Sample from tRL+δ through 15 / 2 | Same |
| tREH after VTH | 0.5–5 / 0 | No corresponding programming offset |

**Q022.** B pp. 2–3 give accelerated rows (61 / 7 slots and 1 µs
recovery at ≥4.5 V, no speed specified on that recovery row).
Page 14 gives ≥4.75 V for legacy rates. Disable
shortcuts even at high supply. B's A variant has distinct write-one
minimum 1 / 0.25 and read-low minimum 5 / 0.25. Do not substitute them.
A 2 µs standard read low fails both originals and a 2 µs write-one fails B.

Power-up presence may be outside the normal window but ends within 2 ms
after power-up on both originals. Allow charging and this transient to
finish before reset. B's A variant separately requires 2 ms **from reaching
minimum VPUP** before communication (tOSCWUP). Initial D capacitance is
1000 pF maximum (note 4), B 2000 pF typical and A 220 nF typical.
Do not treat these as steady cable capacitance. IL maxima are 6.7, 5
and 30 µA respectively at the specified test voltages. The 0.05 µA
minimum cannot budget the line.

For both originals keep master low ≤0.5 V and recognize VOL ≤0.4 V
at 4 mA. Falling threshold spans 0.5 to VPUP−1.8 V and rising threshold
1 to VPUP−1 V. Include hysteresis (D 0.21–1.70 V, B 0.2–1.7 V).
Near 2.8 V B recommends falling slew ≥15 V/µs. Account for fall time
tF to the device threshold, rise ε from VIL to VTH and δ from VIL to
master input high. Maximum driven write low is tabulated maximum + tF
− ε, read low maximum + tF. Compensate reset low by tF. Allow for
reset rise to VTH before presence delay and sample inside the guaranteed
overlap. Keep tRSTH free even after detection. Single-device minima from
tPDHmax + tPDLmax + tRECmin are 305 / 32. Use ≥480 / 48 for mixed
populations and extend for load. A standard reset exits OD, an OD reset
retains OD. Avoid the indeterminate gap above 80 and below 480.

### Declared load and falsifiable limits

Example population for the search above is exactly one D and one B on
one fixed open-drain line, no insertion, no A variant, nominal 3.3 V.
This is a **constraint calculation only**. Intersect the tables before
adding margins. Standard reset 480–640, W0 60–120, W1 5–15. OD reset
48–80, W0 6–15.5, W1 1–2. Read timing and presence as above.
Thus δ must fit within 10 / 1 before any error. Require whole waveforms
including uncertainty in range. Actual slot length must cover both the
65 / 8 minimum and the latest loaded rise plus qualified recovery above
threshold. Before reset also meet the longer applicable recovery.

0.3–2.2 kΩ is the published pull-up range, with the upper limit and
minimum recovery conditional on one device. Neither establishes the
two-load recovery or resistor limit. Record the [route](prompts/SILICON.md#line-envelope)
including source corners, actual cable, stubs, pin and probe capacitance,
loop resistance, master and other loads. Measure far-end rise, fall,
propagation, sampling, startup, recovery and loaded voltage including
instrument error at corners. No maximum B startup capacitance, measured
load or qualified multidrop recovery is supplied here. Refuse actual
traffic without a bounded envelope. Recheck on configuration change.

### Final slot and power

D p. 4 notes 19–21, B p. 4 notes 18–19. Authorization can take effect
when the last E/S bit is delivered. Charge an attempt as soon as its
dispatch is possible. Let zero be that slot's **trailing rising edge at
the device**, independent of callback return. Maintain idle high from
release. These minimum reserved windows cover maximum programming time.

| Part | Max current | tPROG begins, standard / OD | Earliest end of reserved window from edge, µs |
| --- | --- | --- | --- |
| D brand A1 | 0.8 mA | +5 / +0 µs (tREHmax) | 12505 / 12500 |
| D A2 or later | 0.8 mA | +5 / +0 µs | 10005 / 10000 |
| B | 2 mA | +0 / +0 µs | 5000 / 5000 |

tREC cannot replace tREHmax. A standard D A2 budget of 10004 µs or
B budget of 4999 µs from the edge fails even with ideal clocks. Refuse
before staging when known. If the remaining guarantee shrinks during
staging, disarm before final dispatch, invalidate the token, zero attempts.
Even equality only covers this window. Reserve all other slots, timing
error, handoff, bounded release, verification and cleanup separately.

Apply [D033 and D051](prompts/SILICON.md#copy-admission). Require current
capacity for the target maximum plus all simultaneous peer, board and
charging loads. At the device require source minimum minus total current
times worst source, drive and loop resistance minus fixed losses and
transient droop ≥2.8 V throughout programming. Check upper bound including
overshoot ≤5.25 V. Ideal 3.3 V leaves 0.5 V for all losses. Even alone
D allows at most 625 Ω and B 250 Ω, below the 300 Ω minimum for B.
With an illustrative additional 0.1 mA total load and 0.05 V other loss,
the ceilings fall to 500 Ω and 214.28 Ω (rounded down). These assumptions
supply no board guarantee. Check each real drive phase and sink separately.

Require backend-guaranteed final-slot timing, no low-drive overlap,
bounded rise to floor, autonomous hold and shutoff through owner stalls
and confirmed safe return. Measure edge, switching delay, loaded floor,
capacity, release and first later slot. For standard D bridge the entire
interval and meet the floor by +5 µs. With zero offset no documented
switch delay is available. [Q023](open-questions.md#silicon-questions)
withholds switched hardware copies on B at both speeds and D in OD.
A synthetic handoff bound starts the full hold at floor attainment.
An ordinary path that guarantees the floor needs no switch.

After possible dispatch never shorten the hold, even on cancellation.
Keep ownership, no slots or reset until safe release and recovery. Failed
release quarantines the master with lease held. Otherwise require the
alternating response (first eight slots 01010101 in time, AA) **before**
reset and fresh paired verification. Missing evidence or changed generation
leaves uncertainty. Two identical wrong reads with valid completion
establish mismatch. On cancellation finish current verification where
safe, preserve actual effect and cleanup, start no next unit.

For example, B `M 55 20 00 1F` times out after possible dispatch.
The backend finishes the hold but cannot confirm release. Debit one
possible copy, mark 0020–003F uncertain and credit zero bytes of 0027.
Retain timeout and cleanup failure separately, keep the lease and issue
no AA slots, reset or F0.

## Handoff

Stage 7 can expand M and the literal blocks into independent bus fixtures.
Use the search and envelope cases in 9–12. Stages 16–19 take D reads,
controls, staging and programming respectively, 20 the separate transition.
Stages 22–24 take B reads, staging boundaries and programming including
recovery. Reuse acquisition, merge, dispatch and accounting as described
in [REUSE](prompts/REUSE.md). Keep CRC, protection, read side effects,
timing origin and recovery local to the exact profile.
