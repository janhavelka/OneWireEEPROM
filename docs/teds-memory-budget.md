# TEDS memory budget

Research baseline: 2026-12-14. These are storage calculations from public primary
sources, not results from an implemented TEDS encoder. OneWireEEPROM currently
implements CRC and ROM helpers only. [TEDS](https://github.com/janhavelka/TEDS) owns encoding and physical storage mapping. Its [memory-budget document](https://github.com/janhavelka/TEDS/blob/main/docs/teds-memory-budget.md) is the maintained copy; this note retains the original chip-selection research. See [scope](teds-scope.md) and [conformance evidence](standards-and-conformance.md).

**For a bridge sensor using the largest published Template 33 branch, the standard
identification and sensor fields occupy 40 logical bytes. A DS2431 then has 84
payload bytes left; a DS24B33 has 456.** These figures include the TEDS page
checksums in the chip budget and exclude additional calibration tables and text.

## 1. Physical capacity and usable payload

Use bytes, not kilobits, when comparing encoded images. The
[DS2431 datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf)
specifies four 32-byte user pages; the
[DS24B33 datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf)
specifies sixteen. ROM identification, scratchpad and control registers are
separate resources. Do not subtract them from user capacity or count them as
additional TEDS storage.

The [IEEE interface tutorial](https://standards.ieee.org/wp-content/uploads/import/documents/tutorials/1451d4.pdf)
(pages 7–10) describes an 8-bit checksum for each 256-bit memory section and
removes those checksums when assembling the logical bitstream.
[MMF AN11E](https://mmf.de/wp-content/uploads/documents/an11e-teds.pdf)
(page 8) gives a concrete DS2431 mapping: byte 0 of each page is its checksum;
bytes 1–8 of the first page hold Basic TEDS; subsequent payload continues through
the remaining page bytes.

| Budget | DS2431 | DS24B33 |
| --- | ---: | ---: |
| Raw user EEPROM | 128 B / 1024 bits | 512 B / 4096 bits |
| 32-byte pages | 4 | 16 |
| Reserved TEDS checksum bytes | 4 B | 16 B |
| Logical bitstream capacity | **124 B / 992 bits** | **496 B / 3968 bits** |
| Basic TEDS | 8 B | 8 B |
| Capacity after Basic, before selectors/templates | **116 B / 928 bits** | **488 B / 3904 bits** |

The DS24B33 column applies the IEEE per-page rule to its sixteen pages. It is a
single-node planning profile, not a verified image from a DS24B33 reader. Both
columns assume one sensor, all user pages available, and no application-specific
partition or node list. Multi-node arrangements need their own node-list budget.
No additional per-page link byte is assumed by this mapping.

The legacy DS2430A differs: its separate 8-byte application register holds Basic
TEDS, while its 32-byte EEPROM contributes 31 payload bytes after its checksum.
Its logical stream is therefore **39 B**, not 31 B or 40 B. That exception must
not be applied to DS2431 or DS24B33.

## 2. Sensor records and selector branches

The [IEEE template tutorial](https://standards.ieee.org/wp-content/uploads/import/documents/tutorials/teds.pdf)
provides public field widths. Its Figure 1 uses 64 Basic bits, a 2-bit selector
before each IEEE template, and a final 3-bit selector for the open user area.
Tables below reserve that final selector but allocate no user characters.

These are budgets for the listed fields and selectors. Fit counts assume that
an empty user area requires no additional bits. Any required text termination,
padding or other framing must be added after normative review. In particular,
the 98-point DS24B33 case below has only four spare bits and is not a qualified
production image. The practical examples with five or ten points have ample
room for such framing.

For one sensor template containing `T` bits **including its 8-bit template ID**:

```text
record_bits = 64 + 2 + T + 3 = T + 69
record_bytes = ceil(record_bits / 8)
free_whole_bytes = floor((payload_capacity_bits - record_bits) / 8)
```

Fields pack continuously; rounding happens after the complete record, not after
each field or template. An assigned constant consumes zero stored bits. A selector
stores one chosen branch, so mutually exclusive branches must not be added
together.

The following are calculated maxima of the branches shown in that public
tutorial, for one sensor template with no additional calibration template.

| Template | Sensor | Template maximum, bits | Fields + selectors, bits / rounded B | Free whole B: DS2431 / DS24B33 |
| --- | --- | ---: | ---: | ---: |
| 25 | IEPE acceleration/force | 194 | 263 / 33 | 91 / 463 |
| 27 | Microphone with preamplifier | 193 | 262 / 33 | 91 / 463 |
| 30 | Voltage output | 253 | 322 / 41 | 83 / 455 |
| 31 | Current loop | 238 | 307 / 39 | 85 / 457 |
| 32 | Resistance | 222 | 291 / 37 | 87 / 459 |
| 33 | Bridge | 251 | 320 / 40 | 84 / 456 |
| 34 | LVDT/RVDT | 259 | 328 / 41 | 83 / 455 |
| 35 | Strain gauge | 237 | 306 / 39 | 85 / 457 |
| 36 | Thermocouple | 121 | 190 / 24 | 100 / 472 |
| 37 | RTD | 251 | 320 / 40 | 84 / 456 |
| 38 | Thermistor | 263 | 332 / 42 | 82 / 454 |
| 39 | Potentiometric divider | 220 | 289 / 37 | 87 / 459 |

These are twelve of the sixteen published sensor templates. The tutorial directs
**26, 28, 29 and 43** to normative Annex A without giving their field tables.
Their maxima remain unverified here. Consequently **42 B is the largest record in
this checked subset, not a maximum for every IEEE 1451.4 sensor template**.
No licensed complete normative edition or authoritative complete TDL collection
was available for this calculation.

### Bridge example

[FUTEK's programming guide](https://media.futek.com/content/futek/files/pdf/Manuals_and_Technical_Documents/FUTEK_TEDS_Manual.pdf)
(pages 11–13) independently gives Template 30 as 154–253 bits and Template 33 as
209–251 bits. For Template 33, the three electrical precision branches use
22, 38 or 64 bits for the pair of electrical limits. The other fields total
187 bits, including the template ID:

| Electrical limit encoding | Template bits | Fields + selectors, bits / rounded B | Free whole B: DS2431 / DS24B33 |
| --- | ---: | ---: | ---: |
| Two 11-bit values | 209 | 278 / 35 | 89 / 461 |
| Two 19-bit values | 225 | 294 / 37 | 87 / 459 |
| Two 32-bit values | 251 | **320 / 40** | **84 / 456** |

For the largest branch, `64 + 2 + 251 + 3 = 320` bits exactly. Its first
40 logical bytes span two physical pages, crossing two checksum positions.
The 84/456-byte free-space figures already reserve checksum positions in every
available page. Raw subtraction of 40 from 128 or 512 overstates reusable payload.

## 3. Calibration tables and curves

The public tutorial's Tables 16–18 give bounded array counts. Let `n` be the
number of stored points, `s` the number of segments, and `m_i` the number of
power/coefficient pairs in segment `i`. All formulas include each template ID.
[NI's calibration explanation](https://www.ni.com/en/support/documentation/supplemental/06/sensor-calibration-with-teds-technology.html)
confirms that each polynomial segment has its own starting value.

| Calibration template | Public count limits | Template size, bits | Calculated maximum, rounded B |
| --- | --- | --- | ---: |
| 40: calibration points | `1 <= n <= 127` | `16 + 37*n` | 590 |
| 41: polynomial segments | `1 <= s <= 255`; `1 <= m_i <= 127` | `17 + sum(20 + 39*m_i)` | 158,517 |
| 42: frequency response | `1 <= n <= 127` | `15 + 36*n` | 574 |

Template 41 uses 13 segment-start bits, 7 term-count bits, and 39 bits per
power/coefficient pair. Its large maximum is the **field-count bound implied by
the public summary**, with every segment and term count set to its stated maximum.
It is not a verified valid all-maxima record under the full normative standard.
Sparse polynomials store their specified terms; a polynomial's degree alone does
not determine its encoded size.

Adding one calibration template to the largest bridge record costs another
2-bit selector. Therefore:

```text
bridge_plus_40_bits = 338 + 37*n
bridge_plus_41_bits = 339 + sum(20 + 39*m_i)
bridge_plus_42_bits = 337 + 36*n
```

### Concrete bridge configurations

Free space below means additional whole payload bytes. Partial spare bits remain
available to a bit-level encoder but are not counted as whole bytes.

| Configuration | Total bits / rounded B | DS2431 free B | DS24B33 free B |
| --- | ---: | ---: | ---: |
| Bridge only | 320 / 40 | 84 | 456 |
| Plus 5 calibration points | 523 / 66 | 58 | 430 |
| Plus 10 calibration points | 708 / 89 | 35 | 407 |
| Plus 16 calibration points | 930 / 117 | 7 | 379 |
| Plus 17 calibration points | 967 / 121 | 3 | 375 |
| Plus 20 calibration points | 1078 / 135 | Does not fit | 361 |
| Plus 64 calibration points | 2706 / 339 | Does not fit | 157 |
| Plus 98 calibration points | 3964 / 496 | Does not fit | 0 |
| Plus one linear segment, 2 terms | 437 / 55 | 69 | 441 |
| Plus one quadratic segment, 3 terms | 476 / 60 | 64 | 436 |
| Plus one cubic segment, 4 terms | 515 / 65 | 59 | 431 |

Under the stated mapping and empty-user-area assumptions, the maximum counts
that fit the calculated field budget are:

| Bridge plus one calibration template | DS2431 | DS24B33 |
| --- | ---: | ---: |
| Template 40 | **17 points**, 25 spare bits | **98 points**, 4 spare bits |
| Template 42 | **18 points**, 7 spare bits | **100 points**, 31 spare bits |
| Template 41, one segment | **16 terms**, 9 spare bits | **92 terms**, 21 spare bits |

At the public count maxima, complete bridge records require **630 B** with
Template 40, **614 B** with Template 42, or a calculated **158,557 B** with
Template 41. None fits either chip. One occurrence of all three at those maxima
would calculate to **159,720 logical bytes**. This last number is an illustrative
sum, not a universal TEDS limit or a validated encoder output.

## 4. What has no single fixed maximum

The IEEE interface tutorial permits successive templates while memory remains.
User text, manufacturer templates and multi-node storage change the total.
Consequently the chip's capacity and the chosen record contents are separate
limits. The optional storage adapter must calculate the complete image before
programming and report the required bits and available mapped bits.

IEEE 1451.0 uses a different record format. The
[IEEE 1451 Playground general-format documentation](https://iml.ubi.pt/playground/docs/ieee1451/teds/gereral-teds/)
for the 2024 edition describes a 4-byte length, a variable type/length/value
data block, and a 2-byte checksum. That is a **6-byte outer envelope**, before
identification tuples or the record's actual fields. Its
[Meta TEDS](https://iml.ubi.pt/playground/docs/ieee1451/teds/meta-teds/) and
[optional TEDS descriptions](https://iml.ubi.pt/playground/docs/ieee1451/teds/optional-teds/)
include variable lists, text and application/manufacturer content.

A 32-bit unsigned field can represent at most **4,294,967,295**. That is a
field representation bound, **not an established maximum valid TEDS record**:
length semantics, reserved values, individual tuple constraints, required content
and implementation limits still matter. The
[IEEE standard page](https://standards.ieee.org/ieee/1451.0/11001/)
links an [official schema project](https://opensource.ieee.org/1451/1451.0-schema/),
whose contents were not accessible during this review. A full normative 2024
record-size audit remains open.

Do not apply the 8-byte Basic TEDS or the 40-byte bridge example to 1451.0.
Nor should 1451.4 page checksums be added automatically to a 1451.0 file or
network record. A physical storage profile must specify any such mapping.

## 5. Design consequence

**DS2431 is ample for the checked sensor records and modest calibration data.**
For the bridge example, five points leave 58 B and one cubic segment leaves
59 B. **Original DS24B33 is the more flexible first-party option** for longer
tables, user data or additional templates; even it cannot hold every maximum-size
standard configuration. Preserve an offline/file path and independently bounded
record processing instead of making 128 B or 512 B a universal codec limit.

Before a conformance claim, validate the selected edition's normative field
definitions, every supported selector branch, count semantics, final user-area
encoding, checksum mapping and independent-reader fixtures. These calculations
establish a useful engineering budget; they do not complete that verification.
