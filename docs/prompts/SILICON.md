# Silicon and geometry

Use [device support](../device-support.md) and the [protocol reference](../device-protocol-reference.md)
as the profile inventory. Check the original manufacturer revision before coding.

| Initial profile | Ordinary region | Programming geometry | Required distinction |
| --- | --- | --- | --- |
| DS2431 | 128 bytes | Four 32-byte pages, 8-byte rows | Separate controls and EPROM emulation. Family 0x2D is shared. |
| Original DS24B33 | 512 bytes | Sixteen 32-byte pages, 32-byte scratchpad | Family 0x23 also occurs on DS2433 and DS24B33A. Verify electrical limits separately. |

Do not infer write compatibility from a family code, storage size or a successful
read. Track model, manufacturer, package, revision, address range, permissions,
timings, power and read side effects for every additional device. Store the
vendor conditions behind endurance and retention specifications separately.
Only the two original parts are the initial product targets. The
[GX2431D comparison](../gx2431-compatibility.md) records remaining evidence.

## Manufacturer checks for the first two profiles

The following locators anchor the implementation work. Recheck the revision and actual
device at intake. A source comparison supplies no physical qualification.

| Source | Distinctions to preserve in tests |
| --- | --- |
| [DS2431 Rev 16, pp. 3–4, notes 19–21](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=4) | Budget the specified `tREHMAX` offset from the last E/S slot rising edge before `tPROG`. Units branded A1 need 12.5 ms and A2 or later 10 ms. The brand is a package marking that no ROM, register or memory byte reports, so it is caller-declared provenance. By project policy an unresolved marking keeps programming refused, although 12.5 ms would cover both brands. The AEC-Q100 DS2431-A1 (19-8224 Rev 2, 4.5–5.25 V) is a different ordering part outside the original profile. |
| [DS2431 Rev 16, pp. 7–9](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=8) | The page must first be programmed to FFh. Under OWE-D027 require evidence for all four row operations plus a fresh full-page check. The emulated write combines existing and supplied bits by AND. Distinguish page protection, refresh and final copy lock. |
| [DS2431 Rev 16, pp. 9–12](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=12) | The transmitted and staged rows can differ on protected areas. Check each scratchpad CRC against its own frame. Require copy completion and full-row readback. |
| [DS24B33 Rev 6, pp. 3–4, notes 18–19 and 25](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=4) | The programming interval starts at the last E/S slot rising edge. Check the separate DS24B33A startup limit. The datasheet documents no electronic distinction between DS24B33 and DS24B33A, so the variant is caller-declared and an unresolved variant keeps programming refused. |
| [DS24B33 Rev 6, pp. 9–13, Fig. 7](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=10) | Write Scratchpad offers a CRC at ending offset 31. OWE-D026 selects full-page staging for edits to the original DS24B33. Read Scratchpad has no trailing CRC. Read Memory masks upper address bits and changes the scratchpad. Verify the alternating completion pattern and the entire updated page. Interrupted programming may require two same-data copies at the original address. |
| [DS24B33 Rev 6, pp. 14–17, Fig. 9](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=15) | Match, Search, Skip, Resume and overdrive commands have different selection and speed effects. Verify state transitions before allowing shortcuts. |

For both initial parts, prove the available supply holds the specified voltage at the chip
for the whole programming interval under load. A qualified continuous supply and a switched
assist need different transport evidence. A successful ordinary read establishes neither.

## Programming power

These are datasheet limits, not board evidence. The floor is the minimum line voltage at
the chip during `tPROG`; the origin is where `tPROG` begins.

| Part and source pages | Programming current | Floor | `tPROG` | Origin |
| --- | --- | --- | --- | --- |
| DS2431 Rev 16, pp. 2–4, 12 | 0.8 mA max | 2.8 V (`VPUPMIN`) | 10 ms; 12.5 ms branded A1 | `tREHMAX` (5.0 µs standard, 0 overdrive) after the trailing rising edge of the last E/S slot |
| DS24B33 / DS24B33A Rev 6, pp. 2–4, 10 | 2 mA max | 2.8 V (`VPUPMIN`) | 5 ms / 6 ms | The trailing rising edge of the last E/S slot |
| DS28E07 Rev 7, pp. 2–4, 13 | 1.2 mA max | 3.0 V (`VPUPMIN`) | 12 ms | Last E/S rising edge plus `tREHMAX`. Withhold standard-speed copy pending a verified maximum (OWE-Q021). Overdrive offset 0 |
| DS2430A March 2026, pp. 6, 8–9, 16–17 | 0.5 mA max | 2.8 V (`VPUPMIN`) | 10 ms | Last validation-key rising edge plus 5 µs at standard speed |
| DS28E04-100 December 2011, pp. 2–4 | 1 mA max | 2.8 V (`VPUP(min)`) when not VCC-powered | 10 ms | Last E/S rising edge plus 5 µs standard or 0 overdrive. Prove VCC separately if used |
| DS28EC20 / A Rev 10, pp. 3–6, notes 19–20 and 18–19 respectively | 0.9 mA max | Prove the table's residual-voltage guarantee for the actual load. No numeric programming floor inferred | 10 ms | Last E/S rising edge plus 5 µs standard or 0 overdrive. Overdrive only in the 4–5.25 V table |
| DS28E05 Rev 3, pp. 2–3, notes 18–19, pp. 8–11 | 0.4 mA max | 1.69 V during programming | 16 ms per segment | Last Release slot trailing rising edge, overdrive only |
| DS28E54 Rev 2, pp. 4–5, 26 | `iPROG` 1.2 mA max during the copy `tPROG` | 1.71 V (`VSPU` min) | 10 ms | After the Copy Scratchpad sequence; no offset is stated |

DS28E54's strong-pull-up current `ISPU` of up to 3.5 mA (p. 4) covers its strong-pull-up
operation intervals in general, including security operations. Keep it separate from the
1.2 mA copy current. DS2430A states that a 2.2 kΩ resistor with `VPUP` of at least 4.0 V
suffices to write a single device (p. 9).

Engineering inference, not a datasheet statement: from a nominal 3.3 V resistor pull-up,
DS24B33 allows at most (3.3 − 2.8) V / 2 mA = 250 Ω and DS28E07 (3.3 − 3.0) V / 1.2 mA =
250 Ω, below the 300 Ω `RPUP` minimum of both datasheets, before supply tolerance and the
load of other devices. A resistor pull-up within the datasheet range therefore cannot supply
their programming at 3.3 V. Both datasheets suggest a low-impedance bypass of `RPUP` that is
activated during programming (DS24B33 p. 4; DS28E07 p. 4). Admission must calculate the
worst-case supply, aggregate load and path losses for each part; a successful read proves none.

## Line envelope

OWE-D033 requires one bounded record per electrical route and mode, shared by
stages 9 and 55. Record guaranteed ranges, units, tolerances, measurement
uncertainty, source and qualification reference for each applicable quantity.
Use [AN148, 16 Nov 2001](https://www.analog.com/en/resources/technical-articles/guidelines-for-reliable-long-line-1wire-networks.html)
§§ Network Terminology, Network Topologies and Network Limitations (unpaginated)
for terminology. Its example distances confer no cable rating.

| Record | Required fields |
| --- | --- |
| Setup | Master model, revision, backend, clock and worst timing error, channel, switches, board revision, mode and speed, temperature and supply corners |
| Population | Permitted part and revision sets, counts per branch and total maximum, power modes, other loads, insertion policy and isolation. Include silent peers and startup load |
| Network | Topology, total connected cable and longest path in m, branch and stub lengths, cable pF/m and total cable capacitance, pins, fixture, probes and total loaded capacitance in pF, loop resistance in Ω |
| Drive | Pull-up source, voltage range, resistor and tolerance, active pull-up behavior, sink and release bounds, separate programming circuit and current limit |
| Timing | Worst rise to each receiver threshold, fall, sampling and propagation margins, idle recovery after slots and before reset, startup wait, reset, presence and slot windows in µs |

Before any traffic, including inventory, require the actual configuration to
fit one reviewed envelope. Intersect the participants' conditional limits for
every possible population and speed transition with the master's guaranteed
waveforms including error. Require sufficient time **above** the applicable
threshold for recovery after worst rise. See DS2431 Rev 16 pp. 2–3, 16–18
and DS24B33 Rev 6 pp. 2–4, 18–19. Reject unknown loads, empty intersections,
unqualified combinations and missing bounds. Recompute on any route, supply,
population or mode change and invalidate stale evidence. A measured subset
cannot expand a rating. A controlled bench trial needs prior engineering
bounds and a [private grant](../verification.md#bench-authorization).
Only a passing campaign qualifies that combination for normal use.

The 2.2 kΩ pull-up maximum assumes **one** device and minimum recovery.
The tabulated `tREC` also applies to a single device. See
[DS2431 Rev 16 pp. 2–3, notes 3 and 12](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=3)
and [DS24B33 Rev 6 pp. 2–4, notes 4 and 13](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=4).
For additional loads require justified resistance and recovery bounds for
the whole population, including the independent programming load check.

## Copy admission

OWE-D033 applies the [part table](#programming-power) and the additional
profile conditions below. [AN4255, 17 Jun 2008](https://www.analog.com/en/resources/technical-articles/how-to-power-the-extended-features-of-1wire-devices.html)
§§ Available Power, Advanced Considerations and Low-Impedance Bypass
(unpaginated) motivates the load calculation. These are project gates.

1. The board owner supplies guaranteed source voltage extrema under tolerances,
   minimum available current, maximum source impedance, switch on-resistance,
   round-trip path resistance, fixed drops, transient droop and overshoot.
   The backend declares supported modes, drive limits, last-slot timing,
   activation delay, hold and release bounds, including stalls and clock error.
   Bind both declarations to the line record. Evaluate the weakest combination
   over supply, temperature and load, including the handoff itself.
2. In V, A and Ω, bound `Iload = Iprogram,max + sum(other simultaneous loads,max)`
   including leakage, parasitic charging and board loads. Require available
   current ≥ Iload. For a resistive path require
   `Vsource,min − Iload × (Rsource,max + Rdrive,max + Rloop,max) − Vloss,max ≥ Vfloor`
   at the device throughout programming, apart from the two intervals named
   in item 4. For each phase use the actual
   guaranteed drive path for Rdrive, including the pull-up resistor while
   unassisted and switch resistance while bypassed. Include fixed drops
   and droop in Vloss without double counting. Require
   the upper bound including overshoot within every participant's operating
   limits. Bound nonlinear sources with their guaranteed load curves. Check
   normal pull-up, sink and timing limits separately. Round against admission.
3. Use the actual profile, power mode and speed. A typical current, an
   unbounded delay or a missing guaranteed limit cannot pass. For DS2433
   and TMF see [additional checks](#additional-profile-checks). For DS28EC20/A
   prove the complete path meets the selected table's supply, resistance
   and load assumptions or refuse. Do not equate its supply with a chip floor.
4. Require the guaranteed power interval to cover the earliest possible
   programming start through the latest possible end, with continuous
   supply across any switch delay. Only the final slot's own rise, bounded
   by the line envelope, and the handoff in item 5 may be below the floor.
   Bound the latest safe release before
   further traffic. Preflight every unit and recheck the same configuration,
   generation, authority and remaining deadline immediately before the final
   slot. Refuse missing, stale or overflowing inputs before triggering. After
   a possible trigger preserve the hold, charge exposure and mark a lost
   guarantee uncertain. A failed release blocks traffic.
5. A zero timing offset leaves no stated time to switch on a bypass. Both
   original parts start `tPROG` after the trailing rising edge and require
   `VPUPMIN` during it ([DS24B33 Rev 6 p. 4, notes 18–19](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=4),
   [DS2431 Rev 16 p. 4, notes 19–20](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=4)). A switch
   that never overlaps the low slot leaves the line below the floor for a
   moment. Under [OWE-D051](../decisions.md#dispatch-and-evidence-rules)
   bound the time from line release until the device reaches the floor,
   including dead time, rise and target load. Require it within a recorded
   handoff limit for that part and speed. Count the hold from the instant
   the floor is reached. No source states such a limit, so
   [OWE-Q023](../open-questions.md#silicon-questions) withholds switched
   copies on hardware for every row above with a zero or unstated offset
   at the selected speed. Of the original parts these are DS24B33 at both
   speeds and DS2431 in overdrive. The same notes allow an ordinary pull-up
   that holds the floor by itself. It has no handoff and needs only items
   1–4, as does DS28E04-100 with proven VCC power. Host tests use a
   synthetic limit.

For programming trials in 57–58 use the stage 55 worksheet. Apply these
inequalities to worst measured extrema including instrument error,
separately at each speed. Capture the final
rising edge at the device, the loaded voltage throughout, current capacity
under a controlled worst-case load, release and first subsequent slot.
Reject gaps, clipping, early release or contention. A typical specimen may
draw less than the specified maximum. Its current alone cannot prove capacity.

## Programming master

OWE-D023 selects an ESP32-S3 open-drain backend with an external switched
PFET bypass at nominal 3.3 V as the first candidate. The backend must own
the last E/S slot and the transition to assist. Prove a glitch-free
handoff without contention. Budget switch latency and the part-specific
timing origin in the table above. Require a timed hold with autonomous
bounded release even during a caller stall. A host release command alone
cannot provide this bound. Test cancellation, timeout, reset and failed
release. Only the backend's authorized final slot may run while armed.
Block all slots and resets during active or uncertain assist.

Measure far-end voltage, aggregate current, timing and release on the
actual board, load, cable and supply corners. Bind capability to the
qualified profile and configuration. Before a separately authorized scratch
trial prove the power path against the required load without programming.
Until qualification refuse routine programming. Permit reads only within
their separately established limits.

## Reset, speed and startup limits

- For the dual-speed parts below, a reset low time of at least 480 µs returns a device to standard speed and
  a valid overdrive reset of at most 80 µs keeps overdrive. These speed
  thresholds do not relax any reset width or recovery limit.
  Strictly between 80 and 480 µs the device resets but
  its speed is undetermined (DS2431 Rev 16 p. 16, DS24B33 Rev 6 p. 18, DS28E07 Rev 7 p. 18,
  DS28EC20 Rev 10 p. 22, DS28E04-100 p. 27, DS28E54 Rev 2 p. 12). When the guaranteed reset
  duration may fall in that window, treat every dual-speed participant as being at
  undetermined speed and invalidate speed and selection state.
- [DS28E04-100, p. 3](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E04-100.pdf#page=3):
  standard `tRSTL` is at least 504 µs unless `VPUP` > 4.5 V, so the 480 µs minimum applies
  only above 4.5 V. The other highlighted values on that page are also outside the legacy
  1-Wire limits.
- [DS24B33 Rev 6, p. 3](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=3):
  the standard `tRSTL` maximum is 640 µs when the preceding `tREC` is 5 µs and 960 µs when it
  is 10 µs. The standard `tW1L` minimum is 5 µs (DS24B33A: 1 µs). DS2431 allows a 640 µs
  reset maximum (Rev 16 p. 2). Model these as conditional limits and intersect them across
  every admitted profile; no single reset or slot envelope fits all parts.
- After every reset low keep the line free of slots and further resets for
  `tRSTH`, even when presence is already seen. It lasts at least
  `tPDHMAX + tPDLMAX + tRECMIN`, at standard speed 60 + 240 + 5 = 305 µs for
  either original part alone. For a mixed population both datasheets ask for
  at least 480 µs at standard speed and 48 µs in overdrive
  ([DS2431 Rev 16 pp. 2, 16](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=16),
  [DS24B33 Rev 6 pp. 2–3, 18](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=18)). Apply the longer interval
  unless the population is proven to be one of these types.
- The power-up presence pulse of a DS2431 (Rev 16 p. 3, note 15) or original
  DS24B33 (Rev 6 p. 4, note 15) ends within 2 ms after power-up. Keep this
  bound separate from `tOSCWUP` below.
- Wait at least 2 ms after `VPUP` reaches the specified minimum before
  any 1-Wire communication where `tOSCWUP` applies. See [DS24B33A Rev 6,
  p. 4, note 25](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=4).
  [DS28EC20 Rev 10, p. 4, note 26](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28EC20.pdf#page=4)
  labels this limit DS28EC20A only. The [3.3 V table, pp. 5–6, note 25](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28EC20.pdf#page=5)
  gives no variant restriction. Apply the wait to both variants under that table.
  It also applies to the DS28E54 (Rev 2 p. 4, note 19).
- DS24B33A (Rev 6 pp. 2, 4) and DS28EC20A (Rev 10 pp. 3–5) specify
  `IL` up to 30 µA and typical initial `CIO` of 220 nF when `VPUP` is
  first applied (original parts 2000 pF typical). Model initial charging
  separately from steady cable load. No maximum follows from a typical value. Inserting
  such a part on a shared line is still a bus-wide event that can disturb resets, presence
  and another device's programming floor. Require controlled insertion or demonstrated
  isolation during programming, invalidate bus state after a detected disturbance and mark
  affected programming uncertain.

## Additional profile checks

- [DS2430A, March 2026, pp. 5–8](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2430A.pdf#page=8)
  ties application data provenance to lock status. Before lock the register read returns
  volatile scratchpad data. After lock it returns the permanent register.
- [DS2433 10/10, pp. 2, 9, 12–13, 20](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2433.pdf#page=9)
  and the [migration note](https://www.analog.com/en/resources/design-notes/transitioning-from-the-ds2433-to-the-ds24b33-4kb-1wirereg-eeprom.html):
  after a valid copy authorization the strong pull-up has to start within 3 µs after
  `tLOW0` and last 5 ms, unless `VPUP` ≥ 4.0 V and `RPUP` ≤ 2.2 kΩ, when the line may idle
  high for 5 ms instead (Fig. 7 note 3). `ILPROG` is 500 µA typical with no maximum (p. 20);
  derive no guaranteed current from it. The part has six ROM commands and no Resume
  (pp. 2, 12–13); do not use a Resume non-response as identification. Endurance is 50,000
  cycles minimum at +25 °C and `VPUP` 5.0 V (p. 20); the migration note lists +85 °C
  endurance and retention as not specified and the AA flag as undefined at power-up.
- [DS28E07 Rev 7, pp. 8–10](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E07.pdf#page=9)
  documents the page controls and full-page precondition for one-way mode.
- [DS28E04-100, p. 30](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E04-100.pdf#page=30)
  distinguishes the ROM CRC treatment of external address inputs and the scope of each
  PIO sample CRC.
- [DS28E05 Rev 3, pp. 7–9](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E05.pdf#page=7)
  specifies protection nibbles, segment framing, release and completion.
  [Pages 10–11](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E05.pdf#page=11)
  define read addressing and explicitly exclude standard-speed or dual-speed devices
  from the same electrical 1-Wire bus.
- [DS28EC20 Rev 10, pp. 19–22](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28EC20.pdf#page=19)
  limits overdrive to the applicable supply range. Check each revision independently.
- [TMF0008 SLVSIV3](https://www.ti.com/lit/ds/symlink/tmf0008.pdf),
  [TMF0020 SLVSJQ4](https://www.ti.com/lit/ds/symlink/tmf0020.pdf) and
  [TMF0064 SLVSJQ6A](https://www.ti.com/lit/ds/symlink/tmf0064.pdf): `tPROG` is at most
  1 ms, specified by design and not production tested; `tSTARTUP` 10 ms is a nominal value,
  not a guaranteed deadline; standard `tRSTL` is 480–550 µs (p. 6). `RPUP` is 500 Ω typical
  with a tolerance of 1 % or less and `CCABLE` is at most 1.7 nF (p. 5). TI says not to add
  decoupling or bypass capacitors to SDQ (p. 26). Copy Scratchpad copies nothing unless a
  preceding Read Scratchpad verified the address and data (p. 15). The device then sends
  alternating 0s and 1s, and the host may reset only after `tPROG` (TMF0008 p. 15,
  TMF0020/0064 p. 16). TI specifies no programming current or strong pull-up. Do not
  issue the >5 ms "hard" reset. TI describes it for power-on ramp problems
  (each p. 27), outside the p. 6 reset window. Withhold that sequence and
  any startup that depends on it pending OWE-Q015. The final status page is
  partial and no Extended Read `A5` CRC is documented for it: never issue `A5` there, and base
  protection decisions only on documented, non-reserved status fields read with `F0`.

## Add-only programming

OWE-D035. Treat each row as a distinct profile. Current is the required
source capability at the target. Missing limits mean **no pulse**. A pulse
is separate from ordinary pull-up assistance and EEPROM emulation.

| Document and pages | VPP | Current | Pulse width | Cumulative per physical address | Programming temperature |
| --- | --- | --- | --- | --- | --- |
| [DS2502 Rev 3/15](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2502.pdf#page=21) pp. 17, 20–22, notes 10, 12 | 11.5–12.0 V | ≥10 mA | 480–5000 µs | ≤5000 µs | −40 to +50 °C |
| [DS2505 071107](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2505.pdf#page=23) pp. 18–19, 21, 23–24, note 11 | 11.5–12.0 V | ≥10 mA | 480 µs minimum | No limit established, blocked | −40 to +50 °C |
| [DS2506 062100](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2506.pdf#page=24) pp. 20, 22, 24–25, note 11 | 11.5–12.0 V | ≥10 mA | 480 µs minimum | No limit established, blocked | −40 to +50 °C |
| [GX2505 V2.0 extract](https://www.gxcas.com/uploads/files/202509/GX2505_datasheet_V2.0_20250919172433.pdf) p. 1 and [unverified full copy](https://cdn.semikey.com/upload/pdfs/35/ce/35cea9ab91da2951abe9b85aea1de186.pdf#page=18) pp. 4, 18–19, 23–24 | 7.0–8.0 V | ≥10 mA reported | 480 µs reported | Unknown, blocked | −40 to +50 °C |

DS2505 (071107 pp. 2, 4) and GX2505 share `0x0B`. The latter's reported
absolute maximum on any pin is +8.0 V (V2.0 p. 23). No safe ROM distinction
is established. Never share a programming path, voltage setting or enabled
route between them. The DS2505 sheet is now available. Keep **both** disabled
until the full GXCAS document is authenticated and reviewed. Require each
part's own substantiated pulse and aggregate limits ([OWE-Q019–Q020](../open-questions.md#silicon-questions)).
Do not borrow the DS2502 ceiling or treat an absent maximum as unlimited.

For the three ADI parts, the AC tables list a 5 µs minimum for both
`tDP` and `tDV`, while the pulse diagrams mark both delays **>5 µs**.
Compare [DS2502 Rev 3/15 Fig. 12 p. 20 and table p. 21](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2502.pdf#page=20),
[DS2505 071107 Fig. 11 p. 21 and table p. 23](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2505.pdf#page=21)
and [DS2506 062100 Fig. 11 p. 22 and table p. 24](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2506.pdf#page=22).
Use the stricter diagram limits to satisfy both.

1. Require caller-declared manufacturer, exact part and revision, physical
   target and region, uniqueness or isolation, stable generation, current
   protection and explicit irreversible authority. Before the first pulse
   [corroborate](EVIDENCE.md#read-integrity-and-preservation) each target
   byte and relevant controls. Reject `(requested & ~current) != 0` and
   skip equal bytes. Require a dedicated voltage-specific backend and
   verified EPROM-only population. Prove that every branch, peer, master
   and protection component tolerates the complete pulse waveform and
   duration, even at unselected devices. Refuse mixed DS2505/GX2505, unknown participants,
   hot insertion or unverified isolation even with a valid ROM and CRC.
2. Before arming and again at trigger, verify the entire configured and
   previously qualified VPP range at all endpoints including losses, regulation, error
   and overshoot. Require the guaranteed minimum and maximum plateau
   voltages, temperature range and pulse width including timing error to
   fit the selected row. Prove load margin, bounded shutoff and safe
   return to the read supply.
   Verify the actual pulse and return before resuming the protocol. A lost
   or out-of-bounds waveform after a possible trigger consumes exposure
   and leaves the result uncertain. For each ADI part require guaranteed
   `tDP > 5 µs` from the end of communication to the start of the rise and
   `tDV > 5 µs` from the end of the fall to resuming communication, each
   after subtracting worst-case timing uncertainty. Keep rise and fall
   each within 0.5–5 µs per the AC tables. Check the command-specific
   pre-pulse CRC. Forbid speed writes. No traffic during voltage uncertainty.
3. Use a durable caller ledger keyed by physical device, region (data or
   status) and physical byte address, never the redirected logical page.
   Reserve the worst-case pulse duration including error **before** firing.
   Require known lifetime history and `width_max ≤ limit − charged − prior_reservations`
   with checked arithmetic and a separate attempt budget. Retain the full
   debit for sent or possibly sent pulses across interruption, reboot and
   rebind. Release unused reservations only for proven-unsent pulses.
   Unknown duration beyond the bound or lost history blocks more pulses.

### Verify mismatch

DS2502 Rev 3/15 pp. 11–13, DS2505 071107 pp. 12–14 and DS2506 062100
pp. 12–13 describe byte verification. The eight verify slots advance the
address even on mismatch. Restore the read supply and satisfy the
verify delay **before** the eight slots. Then stop the stream, reset,
reselect and [corroborate](EVIDENCE.md#read-integrity-and-preservation)
the original physical address and controls. Even after an apparent match,
require a fresh physical comparison before crediting verified bytes.
A missing slot, uncertain pulse, identity change or inconsistent
evidence leaves the result uncertain. Require the fresh byte to agree
with the verify slots and be reachable from the corroborated pre-pulse
byte. Any apparent zero-to-one change contradicts the documented
add-only behavior. Never continue at the advanced address.

For a confirmed mismatch, `(requested & ~current) != 0` means a required one
was permanently cleared. Stop and report irreversible loss. Equality needs
no pulse. Only a verified missing clear with `(requested & ~current) == 0`
can qualify for **one** separately authorized corrective pulse per failed
byte operation. Bind the correction to the same physical byte, preimage,
intended value and failed attempt in the ledger. Consume that allowance
before the corrective trigger. Require fresh full admission including
unchanged corroborated state, remaining exposure, a new addressed command
and CRC, then verify again. Never reset the allowance by resubmitting
the failed operation. No chain of corrective attempts, implicit replay or
retroactive success. Keep status and redirection authority separate.

## Source discrepancies

Track owners and closure evidence in the [silicon questions](../open-questions.md#silicon-questions).
Stage 3 records a conservative interpretation for each item that
affects the first two profiles; later profile stages do the same for theirs. Restrict
unresolved behavior rather than inventing a trace for it.

Contradictions within one source:

- DS2431 Rev 16, Read Scratchpad CRC: p. 12 and Fig. 7a (p. 10) place it after
  `E[2:0] − T[2:0] + 1` data bytes, while pp. 19–20 and the p. 21 example send it only when
  reading continues through the end of the scratchpad. The counts agree
  when E = 7, even for T = 6 (two bytes). For T = 0 and E = 6 they give
  seven versus eight. Keep Q018 open. Only an aligned full row is
  eligible for copy (p. 9), regardless of that arithmetic.
- DS24B33 Rev 6, legacy rates: p. 14 states them for `VPUP` ≥ 4.75 V, while the p. 3 table
  conditions use `VPUP` ≥ 4.5 V. Use only the full-range timing rows until clarified.
- DS24B33 Rev 6, Copy Scratchpad: Fig. 7b (p. 12) marks the authorization bytes
  as received by the master, while p. 10 has the master send them. Follow p. 10.
- DS28E07 Rev 7, revision byte: pp. 8 and 13 list a chip revision code at `00FF`, while
  Fig. 7b (p. 12) returns 1s from `0090`.
- TMF0020 SLVSJQ4 and TMF0064 SLVSJQ6A, pp. 16, 20–21: the Extended Read text names `1FC4` while the flowcharts
  test `1FC6`, and the text's masking of out-of-range addresses conflicts with the
  flowcharts' `TA ≥ 1FC6` rule. The out-of-range behavior is unresolved.
- GX2431 V7.3, copy to a write-protected page: p. 7 allows it as a refresh, p. 13 refuses
  it. Pages 6, 13 and 22 give no verified common timing origin for `tWR`.
  Withhold protected copies and timed writes (see the [compatibility review](../gx2431-compatibility.md)).

Missing diagram qualification:

- DS2431 Rev 16 Fig. 9b (p. 15) lacks the note of DS24B33 Rev 6 Fig. 9b (p. 17) that the OD
  flag stays 1 if the device was already in overdrive before Overdrive-Match ROM. The DS2431
  p. 16 text agrees with that note.

Values that differ between documents:

- DS24B33 `CIO`: ADI's DS2433-to-DS24B33 migration note quotes 200 pF typical, while Rev 6
  p. 2 gives 2000 pF typical. The current datasheet governs.
