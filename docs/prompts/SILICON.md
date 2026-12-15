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
| [DS2431 Rev 16, pp. 3–4, notes 19–21](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=4) | Budget the specified `tREHMAX` offset from the last E/S slot rising edge before `tPROG`. A1 has a longer programming limit than A2 and later. |
| [DS2431 Rev 16, pp. 7–9](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=8) | Verify all 32 bytes are 0xFF before activating EPROM emulation. The emulated write combines existing and supplied bits by AND. Distinguish page protection, refresh and final copy lock. |
| [DS2431 Rev 16, pp. 9–12](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=12) | The transmitted and staged rows can differ on protected areas. Check each scratchpad CRC against its own frame. Require copy completion and full-row readback. |
| [DS24B33 Rev 6, pp. 3–4, notes 18–19 and 25](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=4) | The programming interval starts at the last E/S slot rising edge. Check the separate DS24B33A startup limit. |
| [DS24B33 Rev 6, pp. 9–13, Fig. 7](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=10) | Write Scratchpad offers a CRC at ending offset 31. Read Scratchpad has no trailing CRC. Read Memory masks upper address bits and changes the scratchpad. Verify the alternating completion pattern and the entire updated page. Interrupted programming may require two same-data copies at the original address. |
| [DS24B33 Rev 6, pp. 14–17, Fig. 9](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=15) | Match, Search, Skip, Resume and overdrive commands have different selection and speed effects. Verify state transitions before allowing shortcuts. |

For both initial parts, prove the available supply holds the specified voltage at the chip
for the whole programming interval under load. A qualified continuous supply and a switched
assist need different transport evidence. A successful ordinary read establishes neither.

## Additional profile checks

- [DS2430A, March 2026, pp. 5–8](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2430A.pdf#page=8)
  ties application data provenance to lock status. Before lock the register read returns
  volatile scratchpad data. After lock it returns the permanent register.
- [DS28E07 Rev 7, pp. 8–10](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E07.pdf#page=9)
  documents the page controls and full-page precondition for one-way mode.
- [DS28E04-100, p. 30](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E04-100.pdf#page=30)
  distinguishes the ROM CRC treatment of external address inputs and the scope of each
  PIO sample CRC.
- [DS28E05 Rev 3, pp. 7–9](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E05.pdf#page=7)
  specifies protection nibbles, segment framing, release and completion.
  [Pages 10–11](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28E05.pdf#page=11)
  define read addressing and explicitly exclude standard-speed or dual-speed devices
  from the same segment.
- [DS28EC20 Rev 10, pp. 19–22](https://www.analog.com/media/en/technical-documentation/data-sheets/DS28EC20.pdf#page=19)
  limits overdrive to the applicable supply range. Check each revision independently.
