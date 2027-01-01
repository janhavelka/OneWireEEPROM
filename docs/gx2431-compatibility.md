# GX2431D compatibility assessment

Assessment date: 2026-12-14. The [optional V7.3 read profile](optional-profiles.md#optional-gx2431)
has host simulation coverage only. Physical qualification and independent-reader results remain open.

**GX2431D is a credible DS2431-protocol candidate for a TEDS design.** The full
manufacturer-authored V7.3 document supports the requested retention and endurance
on paper. Its package and some timing limits differ from DS2431. Qualification
therefore needs an exact GXCAS profile and the actual reader/board combination.

## Sources and revision scope

| Source | Evidence available |
| --- | --- |
| [Exact JLCPCB listing: GX2431D, C2758004](https://jlcpcb.com/partdetail/GXCAS-GX2431D/C2758004) | Manufacturer/part identity, DFN-6, SMT assembly, Economic and Standard PCBA; datasheet download |
| [GXCAS V7.3 full datasheet, distributor-hosted copy](https://atta.szlcsc.com/upload/public/pdf/source/20260312/2CC4646DCC0C6C9D54242D62C8219CCC.pdf) | 29-page manufacturer-authored Chinese document; commands, limits, pin table and package drawing |
| [GXCAS V7.4 public download](https://www.gxcas.com/uploads/files/202509/GX2431_datasheet_V7.4_20250919171626.pdf) | Two-page English extract containing printed pages 1 and 31; features, package and ordering information |
| [GXCAS product page](https://www.gxcas.com/en/prodetail.html?id=383) | Native 1-Wire description and general operating envelope |
| [ADI DS2431 Rev 16](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf) | Comparison device's full command, electrical and package specifications |

The V7.3 document was reached from the exact JLCPCB part's datasheet link; the
stable URL above provides the same identified revision. It is manufacturer
documentation, rather than a deduction from retailer specification fields. The
retrieved stable PDF's SHA-256 is
`5faca98eb6d59ab45db259bc1ec1f5f29cac6ac5ad4cb8b72b33da0e6e0619dc`.
Only original assessment text is stored here.

The public V7.4 file omits its detailed electrical and protocol sections. Confirm
the applicable full revision and supplied silicon before production qualification;
do not label V7.3's detailed limits as independently checked V7.4 limits.

## Protocol and memory evidence

GXCAS describes standard and overdrive 1-Wire operation. Its product description
specifies four 32-byte pages and an 8-byte scratchpad. V7.4 identifies family
`0x2D`, matching DS2431's family byte. This supports a common access model, while
the [exact-profile contract](device-profile-contract.md) remains necessary.

The full V7.3 command/register comparison is:

| Item | GX2431 behavior matching the DS2431 access model |
| --- | --- |
| Ordinary memory | `0x0000–0x007F`; aligned 8-byte programming rows |
| Read / write scratchpad | `0xAA` / `0x0F`; TA1, TA2, E/S and complemented CRC-16 verification |
| Copy / read memory | `0x55` with TA1, TA2, E/S authorization / `0xF0` with address |
| Protection | `0x0080–0x0083` page controls; `0x0084` copy protection |
| Other registers | `0x0085` factory byte; `0x0086–0x0087` user/ID; `0x0088–0x008F` reserved |
| CRC | ROM CRC-8: x^8+x^5+x^4+1; transfer CRC-16: x^16+x^15+x^2+1 |

A shared implementation may reuse demonstrated protocol mechanics. Its profile
must still constrain ranges, verify returned address/status/data, preserve
unmodified row bytes and keep irreversible protection separate. A family-code
match alone cannot establish that the device is ADI silicon or select its limits.

## Reliability and electrical limits

V7.3 page 22 places **200,000 writes at +25°C**, **50,000 at +85°C**, and **40-year
retention over -55°C to +85°C** in the **minimum** column. These limits were checked
visually against the PDF table. They match the initial project's relevant
endurance/retention targets on paper. ADI's DS2431 specifies the same write counts
at those temperatures and 40-year retention at +85°C.

GXCAS specifies 2.5–5.5 V operation and -55 to +125°C general operation. Retention
must not be extrapolated to +125°C. A wider operating range is not a longer
retention guarantee.

| Material difference or ambiguity | Engineering consequence |
| --- | --- |
| V7.3 standard write-zero minimum: 60 microseconds; DS2431: 52.1 microseconds | A transport optimized for the ADI minimum needs adjustment |
| V7.3 overdrive write-zero/recovery minima: 7/5 microseconds; DS2431 at 3.3 V: 6/2 | Qualify overdrive independently; start with standard speed |
| V7.3 write time: 8 ms typical, 10 ms maximum | Use the maximum and programming-power margin |
| V7.3 copy-command text requires at least 2.8 V during programming | Preserve this floor despite the 2.5 V general headline |
| V7.3 pp. 7 and 13 disagree on protected-page refresh and AA | Withhold protected copies and any assumption about AA pending a GXCAS correction (OWE-Q016) |
| V7.3 pp. 6, 13, 22 do not establish the reference edge for tWR | Withhold programming until GXCAS confirms the timing and current for this revision and supply ([OWE-Q017](open-questions.md#silicon-questions)) |

V7.3's programming discussion also contains differing current/duration figures
across prose and tables. Its DC table gives a 0.8 mA maximum dynamic current at
5 V. Use controlled programming power and resolve the exact 3.3 V requirement
before freezing an electrical profile. Do not copy a typical value or a retailer's
single current field into a guaranteed limit.

## Exact package is different

V7.4 lists **GX2431D-T&R**, 4-by-4 mm DFN-6 with 0.95 mm pitch. Its drawing and
the V7.3 pin table show **pin 1 GND, pin 2 DQ, pins 3–6 NC**. The D and T suffixes
have different pitches; DVS and other ordering variants also need explicit
identification.

ADI **DS2431Q+T&R** uses a 3-by-3 mm TDFN-6 with **pin 3 GND and pin 2 IO**.
GX2431D therefore needs its own symbol/footprint review. Logical memory
compatibility does not make it a replacement on a DS2431Q PCB footprint. Check
the exposed-pad treatment against the approved package drawing too.

## TEDS conclusion and qualification plan

The evidence supports evaluating GX2431D as storage for correctly encoded
DS2431-style TEDS images. The manufacturer lists IEEE P1451.4 sensor calibration
among applications in V7.3. This is not a certificate, a programmed TEDS image or
a result from every commercial reader. The library must distinguish physical
memory access, TEDS image validity and reader interoperability.

For prototype evaluation:

1. Record the exact ordering code, markings, source revision and received lot.
2. Read ROM/data with standard timing and verify CRC/address behavior without
   changing protection.
3. Only after resolving the relevant source gaps and meeting the
   [bench requirements](verification.md#bench-authorization), exercise
   aligned rows, partial-row preservation, page boundaries and readback
   with the intended 3.3 V bus and programming-power circuit.
4. Encode known valid TEDS images through the standard layer and compare decoded
   results with an independent reader. Include unplug/replacement and invalid-image
   cases.
5. Test intended temperature/cable conditions and failure handling. Keep locking
   and EPROM-emulation tests on dedicated specimens.

Retain an explicit candidate status until these results exist. The documented
lifetime figures justify testing this part; they do not justify silently adding
it to a product's qualified component list. Current procurement quantity and lead
time should be checked on the linked JLCPCB listing when ordering.
