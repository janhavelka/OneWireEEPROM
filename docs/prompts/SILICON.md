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
| [DS2431 Rev 16, pp. 3–4, notes 19–21](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=4) | Budget the specified `tREHMAX` offset from the last E/S slot rising edge before `tPROG`. Units branded A1 need 12.5 ms and A2 or later 10 ms. The brand is a package marking that no ROM, register or memory byte reports, so it is caller-declared provenance. An unresolved marking keeps programming refused; a longer hold is not a substitute. The AEC-Q100 DS2431-A1 (19-8224 Rev 2, 4.5–5.25 V) is a different ordering part outside the original profile. |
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
| DS28E07 Rev 7, pp. 2–4, 13 | 1.2 mA max | 3.0 V (`VPUPMIN`) | 12 ms | `tREHMAX` after the trailing rising edge of the last E/S slot |
| DS2430A March 2026, pp. 6, 8–9, 16–17 | 0.5 mA max | 2.8 V (`VPUPMIN`) | 10 ms | `tREHmax` after the trailing rising edge of the last validation-key slot |
| DS28E04-100 December 2011, pp. 2–4 | 1 mA max | 2.8 V (`VPUP(min)`) when not VCC-powered | 10 ms | `tREHmax` after the trailing rising edge of the last E/S slot |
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

## Programming master

OWE-D023 selects an ESP32-S3 open-drain backend with an external switched
PFET bypass at nominal 3.3 V as the first candidate. The backend must own
the last E/S slot and the transition to assist. Prove a glitch-free
handoff without contention. Budget switch latency and the part-specific
timing origin in the table above. Require a timed hold with autonomous
bounded release even during a caller stall. A host release command alone
cannot provide this bound. Test cancellation, timeout, reset and failed
release. No slot or reset while assist is armed, active or uncertain.

Measure far-end voltage, aggregate current, timing and release on the
actual board, load, cable and supply corners. Bind capability to the
qualified profile and configuration. Until this evidence exists refuse
programming. Permit reads only within their separately established limits.

## Reset, speed and startup limits

- In overdrive, a reset low time of at least 480 µs returns a device to standard speed and
  one of at most 80 µs keeps overdrive. Strictly between 80 and 480 µs the device resets but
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
- DS24B33A (Rev 6 pp. 2, 4) and DS28EC20A (Rev 10 pp. 3–5) specify a typical initial `CIO` of
  220 nF when `VPUP` is first applied (original parts: 2000 pF typical), `IL` up to 30 µA and
  `tOSCWUP` 2 ms: no 1-Wire communication for at least 2 ms after `VPUP` reaches `VPUPMIN`.
  The 220 nF is a typical initial charge, not a maximum or a steady cable load. Inserting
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
  prescribe the >5 ms "hard" reset of p. 27 as an ordinary reset. The final status page is
  partial and no Extended Read `A5` CRC is documented for it: never issue `A5` there, and base
  protection decisions only on documented, non-reserved status fields read with `F0`.
- Family `0x0B`: the full [GX2505 V2.0](https://datasheet.lcsc.com/datasheet/pdf/9fb40127d52d6c74dfda2d4d2efe979c.pdf?productCode=C2980324)
  (distributor-hosted, pp. 4, 23) gives family code 0BH, `VPP` 7–8 V at 10 mA and an
  absolute maximum of −0.5 to +8.0 V on any pin. ADI's DS2505 shares the family code; the
  repository records its programming pulse as 11.5–12 V, and its document was not
  re-verified in the 2026-12-16 audit. No read-only distinction is documented. Issue no
  programming pulse unless the exact part is caller-declared, every participant on the line
  is known to tolerate the configured voltage and the configured supply window is verified.
  The full per-profile voltage gate is pre-promptset work (OWE-A001).

## Source discrepancies

Keep these visible. Stage 3 records a conservative interpretation for each item that
affects the first two profiles; later profile stages do the same for theirs. Restrict
unresolved behavior rather than inventing a trace for it.

Contradictions within one source:

- DS2431 Rev 16, Read Scratchpad CRC: p. 12 and Fig. 7a (p. 10) place it after
  `E[2:0] − T[2:0] + 1` data bytes, while pp. 19–20 and the p. 21 example send it only when
  reading continues through the end of the scratchpad. They agree only for a full row.
- DS24B33 Rev 6, legacy rates: p. 14 states them for `VPUP` ≥ 4.75 V, while the p. 3 table
  conditions use `VPUP` ≥ 4.5 V.
- DS28E07 Rev 7, revision byte: pp. 8 and 13 list a chip revision code at `00FF`, while
  Fig. 7b (p. 12) returns 1s from `0090`.
- TMF0020 and TMF0064, status end: the Extended Read text names `1FC4` while the flowcharts
  test `1FC6`, and the text's masking of out-of-range addresses conflicts with the
  flowcharts' `TA ≥ 1FC6` rule. The out-of-range behavior is unresolved.
- GX2431 V7.3, copy to a write-protected page: p. 7 allows it as a refresh, p. 13 refuses
  it (see the [compatibility review](../gx2431-compatibility.md)).

Missing diagram qualification:

- DS2431 Rev 16 Fig. 9b (p. 15) lacks the note of DS24B33 Rev 6 Fig. 9b (p. 17) that the OD
  flag stays 1 if the device was already in overdrive before Overdrive-Match ROM. The DS2431
  p. 16 text agrees with that note.

Values that differ between documents:

- DS24B33 `CIO`: ADI's DS2433-to-DS24B33 migration note quotes 200 pF typical, while Rev 6
  p. 2 gives 2000 pF typical. The current datasheet governs.
