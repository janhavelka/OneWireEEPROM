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
| DS28E07 | [Datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E07.pdf), Rev 7, April 2022 | Complete; revision byte, page controls, power and timing |
| DS28EC20 / DS28EC20A | [Datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28EC20.pdf), Rev 10, January 2024 | Complete; block controls, two voltage/temperature windows, separate A variant |
| DS28E04-100 | [Datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E04-100.pdf), December 2011 | Complete; memory, address inputs, PIO and conditional-search behavior |
| DS28E05 | [Datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E05.pdf), Rev 3, February 2017 | Complete; distinct two-byte programming protocol and overdrive-only interface |
| DS2432 | [Abridged datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2432.pdf), September 2012 | Full function documentation must be obtained before authenticated operations |
| DS28E54 | [Datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/ds28e54.pdf), Rev 2, September 2024 | Public legacy-command description; separate Security User's Guide required for security functions |
| TMF0008 | [TI datasheet](https://www.ti.com/lit/ds/symlink/tmf0008.pdf), SLVSIV3, July 2025 | Complete; 960-byte FRAM data area and separate status map |
| TMF0020 | [TI datasheet](https://www.ti.com/lit/ds/symlink/tmf0020.pdf), SLVSJQ4, May 2026 | Complete; 2,560-byte data area; do not inherit DS28EC20 controls |
| TMF0064 | [TI datasheet](https://www.ti.com/lit/ds/symlink/tmf0064.pdf), SLVSJQ6A, June 2026 | Complete; 8,096-byte data area and separate status map |
| DS2502 | [Datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2502.pdf), March 2015 | Complete; add-only EPROM, status/redirection and high-voltage programming |
| DS2505 | [Datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2505.pdf), document stamp 071107 | Complete legacy document; 2,048-byte EPROM and status memory |
| DS2506 | [Datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2506.pdf), document stamp 062100 | Complete legacy document; 8,192-byte EPROM and status memory |
| GX2431, including GX2431D | [GXCAS V7.3, distributor-hosted original](https://atta.szlcsc.com/upload/public/pdf/source/20260312/2CC4646DCC0C6C9D54242D62C8219CCC.pdf) | Complete 29-page manufacturer document; current V7.4 public download is abbreviated; see the [compatibility review](gx2431-compatibility.md) |

GXCAS's [memory catalogue](https://www.gxcas.com/en/prolist.html?cid=21) also lists
GXE00, GX28E07, GX28EC20 and GX2505. They remain source-acquisition candidates.
The public [GXE00 V2.1](https://www.gxcas.com/uploads/files/202509/GXE00_datasheet_V2.1_20250919171913.pdf),
[GX28E07 V6.3](https://www.gxcas.com/uploads/files/202509/GX28E07_datasheet_V6.3_20250919172537.pdf)
and [GX28EC20 V1.5](https://www.gxcas.com/uploads/files/202509/GX28EC20_datasheet_V1.5_20250919172917.pdf)
links identify documents to obtain in full. An abbreviated download or product
name is insufficient to fill a command/register profile. GX2505 needs a confirmed
complete manufacturer document as well; its [V2.0 public summary](https://www.gxcas.com/uploads/files/202509/GX2505_datasheet_V2.0_20250919172433.pdf)
is the acquisition starting point. This inventory does not imply these devices
implement ADI parts' commands unchanged.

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
| DS28E07 | `0000–007F` | 32 B / 8 B | Page controls in register area; revision byte at `00FF` |
| DS28EC20 / A | `0000–09FF` | 32 B / 32 B | Control page starts `0A00`; protection covers eight data pages per block |
| DS28E04-100 | `0000–01FF` | 32 B / 32 B | Control page `0200–021F`; volatile PIO registers `0220–0225` |
| DS28E05 | `0000–006F` | 16 B / separate protocol | Administrative page starts `0070`; writes use two-byte segments, not the scratchpad-copy sequence |
| DS2432 | `0000–007F` | 32 B / 8 B | Secret and control regions are separate; authenticated writes require a valid MAC |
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
| DS2502 | Read Memory `F0`, Read Status `AA`, Read Data/Generate CRC `C3` | CRC-8 framing and EPROM-specific programming; no EEPROM copy operation |
| DS2505 / DS2506 | Read Memory `F0`, Read Status `AA`, Extended Read Memory `A5` | CRC-16 framing, page redirection and EPROM-specific programming |

This command index is not a byte-complete implementation specification. Each
implementation must extract argument order, valid lengths, status bits, CRC
coverage and inversion, power handoff and completion behavior from its source.
The [profile contract](device-profile-contract.md) defines the required record.

For TMF0020/0064, the status table ends at reserved byte `1FC5`. The extended-read
text names `1FC4` as its endpoint, while the flowchart tests against `1FC6`.
Resolve the final partial-page behavior before exposing status reads that rely on
it. Do not silently substitute the ordinary-read boundary.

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
documented read-only identification. A family byte alone cannot authorize writes.
DS28E04-100 also needs a special ROM-validation rule: its factory CRC assumes all
seven external address inputs are high. Validate that fixed portion with those
bits normalized and check the received external address separately; an ordinary
CRC over the unmodified ROM bytes is insufficient.

**EPROM.** DS2502/5/6 programming requires 11.5–12 V and only changes bits in the
permitted direction. Keep it a separate optional capability, with legacy reading
implemented first. It must never be reached through an ordinary EEPROM write.

## Companion application notes and reader evidence

| Reference | Why it is needed |
| --- | --- |
| [ADI CRC application note](https://www.analog.com/en/resources/technical-articles/understanding-and-using-cyclic-redundancy-checks-with-maxim-1wire-and-ibutton-products.html) | CRC polynomials, published vectors and complemented CRC handling |
| [DS2433 to DS24B33 migration](https://www.analog.com/en/resources/design-notes/transitioning-from-the-ds2433-to-the-ds24b33-4kb-1wirereg-eeprom.html) | Timing, pull-up and electrical changes despite software compatibility |
| [DS2431 to DS28E54 migration](https://www.analog.com/en/resources/app-notes/an-7645.html) | Changed timing/power and explicitly incompatible legacy adapters |
| [1-Wire master device configuration](https://www.analog.com/en/resources/technical-articles/1wire-master-device-configuration.html) | Historical TEDS-oriented description of per-device command configuration |
| [ADI Class 1 MMI circuit](https://www.analog.com/en/resources/technical-articles/ieee-14514-class-1-mmi-smart-transducer-digital-driver-circuit.html) | Shared analog/digital frontend requirements |
| [TI family overview](https://www.ti.com/lit/pdf/SLAT160) | Scope of TMF single-wire FRAM; individual datasheets control the limits |
| [PCB signal-conditioner manual](https://www.pcb.com/contentstore/docs/PCB_Corporate/Electronics/Products/Manuals/483C50_477A06.pdf) | Concrete TEDS page and application-register transfers supported by that reader |
| [MMF TEDS storage note](https://mmf.de/wp-content/uploads/2023/08/an11e-teds.pdf) | Manufacturer examples of actual DS2430A/DS2431 TEDS placement |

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
