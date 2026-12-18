# TEDS memory budget

| Ordinary memory | Physical pages | Unit used for edits |
| --- | --- | --- |
| [DS2431 Rev 16, pp. 7–12](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=7) | 4 × 32 bytes (128 bytes) | One aligned 8-byte row |
| [Original DS24B33 Rev 6, pp. 8–10](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=8) | 16 × 32 bytes (512 bytes) | Full 32-byte page under [OWE-D026](decisions.md#p1-engineering-decisions) |

Count only [ordinary regions](device-protocol-reference.md#memory-regions).
Keep controls and the DS2430A application register separate. For logical
capacity, overhead and template limits use the [TEDS budget](https://github.com/janhavelka/TEDS/blob/b4ef8dcf364088f1d353530f66a6d3352cd159ad/docs/teds-memory-budget.md).
