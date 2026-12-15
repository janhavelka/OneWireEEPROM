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
