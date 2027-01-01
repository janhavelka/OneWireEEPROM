# Chip documents, commands and memory layouts

Review date: 2026-12-14. This is a source-backed implementation reference for the
[device catalogue](device-support.md). Every memory-I/O profile remains planned.
The linked manufacturer documents define the complete protocols; the tables here
identify the differences that must survive a common library interface.

## Datasheet inventory

Each link opens the manufacturer's document. Revisions identify the copy reviewed,
not an assurance that the same URL will always return that revision. Full public
datasheets are available for the entries marked complete below. Their publication
does not grant this repository permission to redistribute them under MIT.

| Device or exact variants | Manufacturer document / revision reviewed | Access and implementation scope |
| --- | --- | --- |
| DS2431 | [Datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf), Rev 16, May 2021 | Complete; memory resources, function flowcharts, CRC, timing, ordering and package drawings |
| DS24B33 / DS24B33A | [Datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf), Rev 6, September 2024 | Complete; retain separate electrical/startup/reliability profiles |
| DS2430A | [Datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2430A.pdf), revision March 2026 | Complete; separate EEPROM, application-register and status commands |
| DS2433 | [Datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2433.pdf), October 2010 | Complete legacy document; cover still says preliminary and not recommended for new designs |
| DS28E07 | [Datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E07.pdf), Rev 7, April 2022 | Complete; page controls, power and timing; its revision-byte location conflicts with its Read Memory flowchart |
| DS28EC20 / DS28EC20A | [Datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28EC20.pdf), Rev 10, January 2024 | Complete; block controls, two voltage/temperature windows, separate A variant |
| DS28E04-100 | [Datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E04-100.pdf), December 2011 | Complete; memory, address inputs, PIO and conditional-search behavior |
| DS28E05 | [Datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E05.pdf), Rev 3, February 2017 | Complete; distinct two-byte programming protocol and overdrive-only interface |
| DS2432 | [Abridged datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2432.pdf), September 2012 | Full function documentation must be obtained before authenticated operations |
| DS28E54 | [Datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/ds28e54.pdf), Rev 2, September 2024 | Public legacy-command description; separate Security User's Guide required for security functions |
| TMF0008 | [TI datasheet](https://www.ti.com/lit/ds/symlink/tmf0008.pdf), SLVSIV3, July 2025 | Complete; 960-byte FRAM data area and separate status map |
| TMF0020 | [TI datasheet](https://www.ti.com/lit/ds/symlink/tmf0020.pdf), SLVSJQ4, May 2026 | Complete; 2,560-byte data area; do not inherit DS28EC20 controls |
| TMF0064 | [TI datasheet](https://www.ti.com/lit/ds/symlink/tmf0064.pdf), SLVSJQ6A, June 2026 | Complete; 8,096-byte data area and separate status map |
| DS2502 | [Datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2502.pdf), March 2015 | Complete; add-only EPROM, status/redirection and high-voltage programming |
| DS2505 | [Datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2505.pdf), document stamp 071107 | Rechecked 2026-12-17, 24 pages. See pp. 5–7, 11–14 and 23–24 for sparse status, commands and pulse limits. Programming withheld |
| DS2506 | [Datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2506.pdf), document stamp 062100 | Complete legacy document; 8,192-byte EPROM and status memory |
| GX2431, including GX2431D | [GXCAS V7.3, distributor-hosted original](https://atta.szlcsc.com/upload/public/pdf/source/20260312/2CC4646DCC0C6C9D54242D62C8219CCC.pdf) | Complete 29-page manufacturer document; current V7.4 public download is abbreviated; see the [compatibility review](gx2431-compatibility.md) |

GXCAS's [memory catalogue](https://www.gxcas.com/en/prolist.html?cid=21) also lists
GXE00, GX28E07, GX28EC20 and GX2505. Only the
[April 2023 GXE00 V2.0](https://doc.chipmall.com/datasheet/rev_2503080505_gxcas-gxe00_c50598354.pdf)
[source:GXE00-V20] and July 2022 GX2505 V2.0 below supply
[read profiles](optional-profiles.md#optional-gxcas-reads).
The public [GXE00 V2.1](https://www.gxcas.com/uploads/files/202509/GXE00_datasheet_V2.1_20250919171913.pdf),
[GX28E07 V6.3](https://www.gxcas.com/uploads/files/202509/GX28E07_datasheet_V6.3_20250919172537.pdf)
and [GX28EC20 V1.5](https://www.gxcas.com/uploads/files/202509/GX28EC20_datasheet_V1.5_20250919172917.pdf)
links identify documents to obtain in full. An abbreviated download or product
name is insufficient to fill a command/register profile. Besides the GX2505
[V2.0 public summary](https://www.gxcas.com/uploads/files/202509/GX2505_datasheet_V2.0_20250919172433.pdf),
a [full 33-page V2.0, July 2022](https://cdn.semikey.com/upload/pdfs/35/ce/35cea9ab91da2951abe9b85aea1de186.pdf)
matches the [recorded digest](references/sources.json) for the earlier
LCSC C2980324 download. It gives family `0x0B`, shared with DS2505,
and a 7–8 V programming window with a +8.0 V absolute maximum on any pin (pp. 4, 23);
its manufacturer provenance still needs authentication. This inventory does not
imply these devices implement ADI parts' commands unchanged.

## Family 23 EEPROM comparison

[DS2433 19-5581 preliminary 10/10](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2433.pdf)
[source:DS2433] pp. 6-10, 12-13, 17-21 and
[DS24B33 / A 19-5759 Rev 6](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf)
[source:DS24B33] pp. 2-4, 9-13, 16-22 specify standard and overdrive.
Only standard speed is enabled here. The
[ADI migration note](https://www.analog.com/en/resources/design-notes/transitioning-from-the-ds2433-to-the-ds24b33-4kb-1wirereg-eeprom.html)
[source:ADI-B33-MIGRATION] describes the original replacement. Use Rev 6
for present limits. No Resume on DS2433, no identification by silence.
An unresolved ROM could even be TMF0008. Permit inventory alone.

| Exact part | Supply and startup | Read Memory F0h | Copy supply at the chip |
| --- | --- | --- | --- |
| DS2433 | 2.8-6 V. Note 6 gives 5 us for charging at 5 kohm. Require separate line settling and presence exclusion. | Replaces TA, leaves E/S alone | 2.8 V floor for 5 ms. Fig. 7 requires assist within 3 us of the end of the last zero low, or idle high at VPUP >= 4 V and RPUP <= 2.2 kohm. Neither route supplies a maximum ILPROG. 500 uA is typical only. |
| Original DS24B33 | 2.8-5.25 V. Power-up presence ends within 2 ms, note 15. | Replaces TA and loads pages into scratchpad | 2 mA maximum, 2.8 V from last E/S rise for 5 ms |
| DS24B33A | 2.8-5.25 V. Note 25 requires 2 ms from reaching 2.8 V. Initial 220 nF is typical only, input load up to 30 uA. | Same page loading as original | 2 mA maximum, 2.8 V from last E/S rise for 6 ms |

All three copy 1-32 bytes from T through E inclusive. For each optional
part the full-page policy follows the migration note's programming
guidance and D034. Preserve neighbors with paired reads and obtain
the inverted CRC-16 at E=31. DS2433 AA is undefined at power-up.
Check the entire scratchpad response after fresh staging. Require
AAh completion and paired readback. The [stage report](reports/prompt_41.md)
details the synthetic DS2433 copy limit and the DS24B33A hold tests.
No D036 recovery for either part. Keep interrupted copies uncertain.

## Memory regions

All addresses below are hexadecimal. Capacity excludes the ROM ID, scratchpad,
control pages, secrets and reserved bytes. The chip page size is not necessarily
its programming unit, and neither is the TEDS logical record size.

| Profile | Ordinary data addresses | Data page / scratchpad | Other regions or access rules |
| --- | --- | --- | --- |
| DS2431 | `0000–007F` | 32 B / 8 B | Controls and ID at `0080–0087`; reserved `0088–008F`; aligned full 8-byte rows for copy |
| Original DS24B33 / A | `0000–01FF` | 32 B / 32 B | Address/status verified copy; no DS2431-style page-protection register bank |
| DS2433 | `0000–01FF` | 32 B / 32 B | Legacy 32-byte scratchpad protocol; electrical behavior differs from DS24B33 |
| DS2430A | `00–1F` | 32 B / 32 B | Separate 8 B application register and status; one-byte addresses; EEPROM copy writes all 32 bytes |
| DS28E07 | `0000–007F` | 32 B / 8 B | Page controls in register area; the map lists a revision byte at `00FF` (Rev 7 pp. 8, 13), but Fig. 7b (p. 12) returns 1s from `0090`; unresolved |
| DS28EC20 / A | `0000–09FF` | 32 B / 32 B | Control page starts `0A00`; protection covers eight data pages per block |
| DS28E04-100 | `0000–01FF` | 32 B / 32 B | Control page `0200–021F`; volatile PIO registers `0220–0225` |
| DS28E05 | `0000–006F` | 16 B / separate protocol | Administrative page starts `0070`; writes use two-byte segments, not the scratchpad-copy sequence; protection nibbles are `0` open, `A` EPROM mode and any other value write-protected, permanent once non-zero (Rev 3 p. 7) |
| DS2432 | 128 B (four 32 B pages); address map not in the abridged source | 32 B / 8 B | Secret and control regions are separate; authenticated writes require a valid MAC |
| DS28E54 legacy area | `0000–007F` | 32 B / 8 B | Configuration at `0080–009F`; security regions require their own documented capabilities |
| TMF0008 | `0000–03BF` | 32 B / 32 B | Status map `03C0–03D3`, including reserved byte; seven four-page protection blocks and one two-page block |
| TMF0020 | `0000–09FF` | 32 B / 32 B | Status map `1FA0–1FC5`, including reserved addresses; ten protection bytes at `1FA0–1FA9`, not `0A00` |
| TMF0064 | `0000–1F9F` | 32 B / 32 B | Status map `1FA0–1FC5`, including reserved byte; 32 protection bytes at `1FA0–1FBF`; final data block has five pages |
| DS2502 | `0000–007F` | 32 B / byte programming buffer | Separate status memory; add-only writes and redirection |
| DS2505 | `0000–07FF` | 32 B / byte programming buffer | Separate sparse status map; add-only writes and redirection |
| DS2506 | `0000–1FFF` | 32 B / byte programming buffer | Separate status map; add-only writes and redirection |
| GX2431 | `0000–007F` | 32 B / 8 B | DS2431-like control map; retain an explicit GXCAS profile and source revision |

For DS2431-family protection registers, values `55` and `AA` can select permanent
write protection and EPROM emulation. They are not ordinary application data.
The exact register-lock and copy-protection rules belong to each profile. Never
extend an application write past the data boundary to reach an advertised total
memory size.

## Command families

ROM selection precedes memory commands. Common ROM opcodes include Read ROM `33`,
Match ROM `55`, Search ROM `F0` and Skip ROM `CC`. Resume `A5`, overdrive Skip `3C`
and overdrive Match `69` are supported only by the profiles that document them.
The same byte can mean a different command at a different protocol level.

| Family | Commands to implement and verify | Distinction that prevents one universal driver |
| --- | --- | --- |
| DS2431, DS28E07, GX2431 | Write Scratchpad `0F`, Read Scratchpad `AA`, Copy Scratchpad `55`, Read Memory `F0` | Eight-byte rows; TA1/TA2 and E/S authorization; part-specific power, protection and timing |
| DS2433, DS24B33/A | Same four common memory opcodes | 32-byte scratchpads; read side effects and programming intervals differ |
| DS28EC20/A, TMF0008/0020/0064 | Common four memory opcodes plus Extended Read Memory `A5` | 32-byte scratchpads; extended reads add page CRC-16; capacities, controls and status behavior differ |
| DS2430A | `0F`, `AA`, `55`, `F0`; application write `99`, application read `C3`, status read `66`, copy-and-lock `5A` | One-byte addresses; ordinary copy uses validation key `A5`; application lock is irreversible |
| DS28E04-100 | Common four memory opcodes; PIO Read `F5`, Write `5A`, Pulse `A5`; Reset Activity Latches `C3`; Write Register `CC` | Memory-level `A5` changes outputs; it is not Extended Read Memory. PIO read includes CRC-16 after each 32 samples |
| DS28E05 | Read Memory `F0`; Write Memory `55` | Page/segment parameter, two data bytes and release handshake; overdrive only |
| DS2432 | Full memory/SHA-1 command source required before implementation | Copy authorization additionally requires a 160-bit MAC; the abridged source omits the memory-command specification |
| DS28E54 | Legacy four-command subset plus separate security command family | Shared family `2D` does not expose all security storage through the legacy mapping |
| DS2502 | Read Memory `F0`, Read Status `AA` and Read Data/Generate CRC `C3` check command and address CRC-8 first. Data CRC-8 occurs at memory end, status end or each 32-byte page end respectively. Write Memory `0F`, Write Status `55` (Rev 3/15 pp. 10–13) | EPROM-specific programming. The meanings of `0F`, `55` and `AA` differ from EEPROM scratchpad operations |
| DS2506 | Read Memory `F0` (CRC-16 only at the end of memory), Read Status `AA` (CRC-16 per 8-byte status page), Extended Read Memory `A5`, Write Memory `0F`, Write Status `55`; Speed Write `F3`/`F5` skip the CRC before the pulse and are prohibited by policy (062100 pp. 7–13) | CRC-16 framing, page redirection and EPROM-specific programming |
| DS2505 | Read Memory `F0` (CRC-16 at end of memory), Read Status `AA` (CRC-16 per eight-byte page), Extended Read Memory `A5` (separate redirection and page CRCs), Write Memory `0F`, Write Status `55` (071107 pp. 7–14, 22) | Require the pre-pulse CRC-16. Forbid Speed Write `F3` and `F5`. Below 3.0 V the first read byte is suspect (p. 24 note 2). Withhold this range pending independent validation of the TA2 workaround |

This command index is not a byte-complete implementation specification. Each
implementation must extract argument order, valid lengths, status bits, CRC
coverage and inversion, power handoff and completion behavior from its source.
The [profile contract](device-profile-contract.md) defines the required record.

For TMF0008 SLVSIV3, TMF0020 SLVSJQ4 and TMF0064 SLVSJQ6A
(each pp. 10–11, 15–16, 20–21), Read Memory `F0` runs through the last status byte
(TMF0008 `03D3`, TMF0020/0064 `1FC5`) and then returns 1s. Extended Read `A5` sends
a CRC at a 32-byte page end, but the final status page is partial (TMF0008
`03C0–03D3`, TMF0020/0064 `1FC0–1FC5`) and no CRC is documented for it. For
TMF0020/0064 the extended-read text also names `1FC4` as its endpoint while the
flowchart tests `1FC6`. Do not expose `A5` on the final partial status page. Base
protection decisions only on documented, non-reserved status fields read with `F0`
under the [evidence rules](prompts/EVIDENCE.md). TI's text says an out-of-range
address loses its six most significant bits, which conflicts with the flowcharts'
`TA ≥ 1FC6` rule. Treat out-of-range behavior, including the undocumented TMF0020
range `0A00–1F9F`, as unresolved and check every returned address.

## Cross-device details that require explicit handling

**Scratchpad integrity.** Verify target address, ending offset, partial-byte flag,
authorization state and returned data as applicable. A command accepting bytes
does not establish that a later copy will accept or preserve them. DS2431 requires
an aligned complete row. DS2430A copies its whole scratchpad. DS24B33 reads can
overwrite scratchpad/address state. DS28EC20 memory reads set its bad-sequence
flag and prevent copying until restaged. TMF documentation also forbids memory
reads between staging and copy. Keep these sequences uninterrupted.

**Programming power.** Keep the bus reserved and supply the specified current for
the entire copy interval. Datasheet maxima, startup delays and silicon revisions
belong in the profile. A deadline reached during programming leads to bounded
completion handling and verification, not premature power removal.

**Read integrity.** ROM CRC-8, returned command CRC-16 and the TEDS storage checksum
cover different data. An ordinary Read Memory response does not universally carry
a CRC. Do not invent a trailing CRC because another device supplies one.
DS2505/6 extended reads also transmit page-redirection bytes and separate CRCs;
their `A5` framing differs from DS28EC20/TMF extended reads.

**Identity.** Family `23` covers different capacities and technologies; family `2D`
covers multiple manufacturers and security variants. Use an explicit profile or
documented conclusive ROM-only identification. A family byte alone cannot authorize memory access.
DS28E54 Rev 2 (p. 10) documents bit 7 of `008E` as a flavor bit: 1 on DS28E54 and 0
on DS2431/DS28E07. Those datasheets list `008E` only as reserved, and nothing is
documented for other `2D` manufacturers. A set bit can therefore only support
rejecting a DS28E54 selected as another part; a clear bit never identifies DS2431 or
DS28E07. Do not probe address `008E` on an ambiguous device. OWE-D031 allows ROM
inventory only until the profile is resolved.
DS28E04-100 also needs a special ROM-validation rule: its factory CRC assumes all
seven external address inputs are high. Validate that fixed portion with those
bits normalized and check the received external address separately; an ordinary
CRC over the unmodified ROM bytes is insufficient.

**EPROM.** Apply the [pulse table and mismatch rules](prompts/SILICON.md#add-only-programming).
Keep physical reads separate from programming and optional TMEX resolution.
DS2505 071107 pp. 5–6 place protection at `000–007` and `020–027`, usage
at `040–047` and redirection at `100–13F`. Only software follows redirection.
Never use a logical address for pulse accounting. No ordinary EEPROM write
can select programming voltage.

## Companion application notes and reader evidence

| Reference | Why it is needed |
| --- | --- |
| [ADI CRC application note](https://www.analog.com/en/resources/technical-articles/understanding-and-using-cyclic-redundancy-checks-with-maxim-1wire-and-ibutton-products.html) | CRC polynomials, published vectors and complemented CRC handling |
| [DS2433 to DS24B33 migration](https://www.analog.com/en/resources/design-notes/transitioning-from-the-ds2433-to-the-ds24b33-4kb-1wirereg-eeprom.html) | Timing, pull-up and electrical changes despite software compatibility |
| [DS2431 to DS28E54 migration](https://www.analog.com/en/resources/app-notes/an-7645.html) | Changed timing/power and explicitly incompatible legacy adapters |
| [1-Wire master device configuration](https://www.analog.com/en/resources/technical-articles/1wire-master-device-configuration.html) | Historical TEDS-oriented description of per-device command configuration |
| [ADI Class 1 MMI circuit](https://www.analog.com/en/resources/technical-articles/ieee-14514-class-1-mmi-smart-transducer-digital-driver-circuit.html) | Hardware example and family-code discussion near Figure 4 [source:ADI-CLASS1] |
| [TI family overview](https://www.ti.com/lit/pdf/SLAT160) | Scope of TMF single-wire FRAM; individual datasheets control the limits |

For reader transfers and storage examples see PCB-TEDS-TRANSFER and
MMF-STORAGE in the [TEDS register](https://github.com/janhavelka/TEDS/blob/b4ef8dcf364088f1d353530f66a6d3352cd159ad/docs/references/sources.json).
Reader documents establish only their named models and described operations. A
library profile, successful CRC check, or matching command list does not certify
every transducer/reader pairing.

## Completion record for each implemented profile

Before enabling writes, record the exact part, document revision, permissible
regions, full command traces, timing/power requirements, protected-state behavior
and failure outcomes. Attach independent fixtures and then measured hardware
results. Keep inaccessible documentation and unresolved contradictions visible.
The source inventory is development material, not a declaration of hardware or
standards qualification.
