# Device scope and qualification

## Current status

The portable core can [enumerate ROMs](architecture.md#rom-inventory)
and [plan requests](device-profile-contract.md#passive-planning) for
caller-declared original DS2431 and original DS24B33 parts. The
[ordinary DS2431 read path](architecture.md#ordinary-ds2431-reads)
and [control inspection](device-profile-contract.md#ds2431-control-inspection)
have native tests, as do [ordinary writes](architecture.md#ordinary-ds2431-writes)
and [dedicated protection operations](irreversible-operations.md)
for original DS2431 A1 and A2+ at standard speed. The
[original DS24B33 reader](architecture.md#ordinary-ds24b33-reads),
[page writes](architecture.md#original-ds24b33-writes) and
[interrupted copy recovery](device-profile-contract.md#interrupted-copy-recovery)
have native tests at standard speed with a simulated continuous supply.
The [optional family 23 profiles](optional-profiles.md#optional-512-byte-eeproms)
add DS2433 reads and DS24B33A reads and verified continuous-power edits
on the host. D036 remains original-only.
Exact identification remains an owner responsibility.
No device has hardware qualification or independent TEDS-reader qualification in
this repository. These are development targets, not a released compatibility list.

Library coverage and product component selection are separate. A driver may support
a device whose lifetime, voltage or temperature limits make it unsuitable for a
particular product. Firmware chooses its permitted exact parts.

## EEPROM profiles

Capacities below describe ordinary data storage; configuration, identity and secret
regions are separate. Package variants may share a silicon profile only when their
manufacturer specifications establish that equivalence.

| Planned exact profile | ROM family | Data capacity | Geometry and important differences | Development order |
| --- | --- | --- | --- | --- |
| [DS2431](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf) | `0x2D` | 128 B | Four 32 B pages; 8 B scratchpad/program rows; page protection and EPROM emulation | Initial target |
| [Original DS24B33](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf) | `0x23` | 512 B | Sixteen 32 B pages; 32 B scratchpad | Initial target |
| DS24B33A, in the same datasheet | `0x23` | 512 B | Separate electrical, startup, programming and reliability limits | Explicit revision profile |
| [DS2430A](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2430A.pdf) | `0x14` | 32 B + separate 8 B OTP register | One-byte addressing; whole 32 B scratchpad copy; distinct application-register commands | Legacy interoperability |
| [DS2433](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2433.pdf) | `0x23` | 512 B | Sixteen 32 B pages; 32 B scratchpad; predecessor timing and electrical limits | Legacy interoperability |
| [DS28E07](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E07.pdf) | `0x2D` | 128 B | Four 32 B pages; 8 B scratchpad; protection controls; revision byte at `0x00FF` documented but contradicted by the Read Memory flowchart (unresolved) | Broader EEPROM support |
| [DS28EC20](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28EC20.pdf) | `0x43` | 2,560 B | Eighty 32 B pages; 32 B scratchpad; protection by eight-page block | Larger memory |
| DS28EC20A, in the same datasheet | `0x43` | 2,560 B | Separate revision and electrical/reliability qualification | Explicit revision profile |
| [DS2432](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2432.pdf) | `0x33` | 128 B | SHA-1 authenticated writes; secret and control regions | Advanced optional profile |
| [DS28E54](https://www.analog.com/media/en/technical-documentation/data-sheets/ds28e54.pdf) | `0x2D` | 128 B legacy-compatible user area | Additional configuration/security regions; compatible command subset does not expose all memory | Advanced optional profile |
| [DS28E05](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E05.pdf) | `0x0D` | 112 B | Seven 16 B pages; 2 B write segments; overdrive only | Additional EEPROM profile |
| [DS28E04-100](https://www.analog.com/en/products/ds28e04-100.html) | `0x1C` | 512 B | 32 B scratchpad, page protection, address inputs and PIO | Additional EEPROM profile |
| [GXCAS GX2431 / GX2431D](gx2431-compatibility.md) | `0x2D` | 128 B | Four 32 B pages; 8 B scratchpad; DS2431-like commands with distinct timing and package limits | [Optional V7.3 paired reads](optional-profiles.md#optional-gx2431), host simulation only |

DS2432's public datasheet is abridged. Full function documentation is required
before implementing authenticated access. DS28E54 security operations also require
its Security User's Guide. ADI's [family-code table](https://www.analog.com/en/resources/design-notes/1wirereg-extended-network-standard.html)
documents the DS2432 and DS28E04-100 identifiers; it is not evidence that these
devices share memory command semantics.

## Initial product component baseline

The initial product preference is **original DS2431 or original DS24B33**, operating
at 3.3 V and -40 to +85 degrees Celsius. Their datasheets specify minimum 200,000
write/erase cycles at +25 degrees Celsius, 50,000 at +85 degrees Celsius, and
40-year retention at +85 degrees Celsius. These are conditional device limits,
not an unconditional system lifetime guarantee.

| Device | Endurance / retention distinction | Selection consequence |
| --- | --- | --- |
| DS2431 / original DS24B33 | Limits above | Initial preferred components |
| DS2430A | Same stated endurance/retention limits | Legacy capacity and OTP layout need consideration |
| DS24B33A | 100,000 cycles; 25-year retention at +85 degrees Celsius | Do not inherit original DS24B33 acceptance |
| DS2433 | Minimum 50,000 cycles at +25 degrees Celsius and 5.0 V (10/10 p. 20); +85 degrees Celsius endurance and retention not specified (ADI migration note) | Legacy only; never inherit DS24B33 limits |
| DS28E07 | 10,000 cycles; 10-year retention at +85 degrees Celsius | Supported in library roadmap; outside initial product baseline |
| DS28EC20 / DS28EC20A | Original: 200,000 cycles at +25 degrees Celsius, 50,000 at +85, 40-year retention at +85; A: 100,000 cycles, 25-year retention at +85 | Separate electrical and revision assessment |
| DS28E54 | 100,000 cycles; 25-year retention at +85 degrees Celsius | Separate product qualification |
| GX2431 / GX2431D, V7.3 document | Minimum 200,000 cycles at +25 degrees Celsius, 50,000 at +85 and 40-year retention over -55 to +85 | Meets these lifetime targets on paper; full current-revision applicability, electrical details and hardware qualification remain open |

DS28EC20 requires 4 to 5.25 V over -40 to +85 degrees Celsius. Its 3.135 to
3.465 V operating range applies only at 0 to +70 degrees Celsius and standard
speed. DS28E05 operates at 1.71 to 3.63 V, overdrive only, and specifies 1,000 write
cycles. Neither is an automatic substitute for the initial baseline.

## Optional non-EEPROM extensions

| Candidate | Ordinary capacity / family | Required distinction |
| --- | --- | --- |
| [TI TMF0008](https://www.ti.com/lit/ds/symlink/tmf0008.pdf) | 960 B / default `0x23` | FRAM; thirty 32 B pages; separate status map |
| [TI TMF0020](https://www.ti.com/lit/ds/symlink/tmf0020.pdf) | 2,560 B / default `0x43` | FRAM; protection base `0x1FA0`, unlike DS28EC20's `0x0A00` |
| [TI TMF0064](https://www.ti.com/lit/ds/symlink/tmf0064.pdf) | 8,096 B / default `0xC3` | FRAM; 253 data pages and separate status regions |
| [DS2502](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2502.pdf) | 128 B / `0x09` | Add-only EPROM |
| [DS2505](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2505.pdf) | 2,048 B / `0x0B` | Add-only EPROM |
| [DS2506](https://www.analog.com/en/products/DS2506.html) | 8,192 B / `0x0F` | Add-only EPROM |

TI names the interface SDQ. The TMF0020 and TMF0064 datasheets state compatibility
with the 1-Wire protocol; the TMF0008 datasheet (formerly BQF0008, per SLAT160A)
describes only SDQ, which is not proof of incompatibility. The parts specify -10 to
+85 degrees Celsius and separate 3.3 V +/-5% and 5 V +/-5% operating windows.
Overdrive requires the 5 V window. In each current datasheet (p. 6) retention appears
only as a nominal value, 10 years at +80 degrees Celsius and 7 years at +85, and the
1M-cycle endurance only in the maximum column; endurance and `tPROG` are specified by
design or characterization and not production tested. None of these establishes the
initial product baseline.

The [per-part pulse limits](prompts/SILICON.md#add-only-programming) include
the rechecked DS2505 071107 pp. 23–24. Its 11.5–12 V window exceeds the
reported GX2505 +8.0 V absolute maximum (V2.0 pp. 4, 23) despite their
shared family `0x0B`. Both programming paths stay disabled. Reading and irreversible EPROM programming must
be separate capabilities; ordinary EEPROM writes must never enable a high-voltage
programming pulse. Legacy read support precedes programming.

[GXCAS's catalog](https://www.gxcas.com/en/prolist.html?cid=21) lists additional
1-Wire memories, including GX2431, GX2402, GXE00, GX28E07, GX28EC20 and GX2505. Each
remains a candidate requiring its own qualification. GX2431 now has a
[detailed V7.3 comparison](gx2431-compatibility.md), including the exact GX2431D
package; the public V7.4 extract does not replace the missing full current
revision. Full protocol documents for the other GX candidates remain to be
obtained. A claimed replacement or matching family code is not an implemented
profile. The [chip reference inventory](device-protocol-reference.md) records
documents, commands and memory layouts across the catalogue.

The following is summary-only evidence from catalogue entries and two-page extracts.
GX2402 appears only as a 256-bit catalogue entry. GXE00 V2.1 describes a 64-bit
one-time programmable application register, which needs a separately authorized
irreversible-operation gate like DS2430A's before any lock. GX28EC20 V1.5 advertises
2.5–5.5 V at -40 to +85 degrees Celsius, unlike DS28EC20's two windows. Order-code
suffixes such as `-2D`, `-AD`, `-ADTW` and `-2DD` (GX2431 V7.4, GX28E07 V6.3) are
unexplained; treat each as a separate unverified variant.

## Compatibility evidence

Track exact part/revision, datasheet revision, implemented operations, host tests,
target builds, measured hardware behavior and named reader/model/software version.
TEDS image mapping and independent reader compatibility are separate evidence.
ADI's [DS28E54 migration note](https://www.analog.com/en/resources/app-notes/an-7645.html)
explicitly excludes legacy DS9097U and DS9490 adapters despite describing a DS2431
replacement. No generic claim of compatibility with every TEDS reader follows
from a 1-Wire interface or this matrix.
