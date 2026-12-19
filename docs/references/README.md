# Sources and distribution

The [source register](sources.json) records chip and transport references.
Its `teds_sources` link points to the [TEDS format register](https://github.com/janhavelka/TEDS/blob/b4ef8dcf364088f1d353530f66a6d3352cd159ad/docs/references/sources.json).
Update that pin, the four format pages, question referrals, consumer
and chip references and [current comparison](../prompts/SOURCE_MAP.md#consumer-comparison)
together after review. Preserve historical pins. The checker compares
links offline. Verify paths and anchors in the selected Git tree.
Use the following Markdown form to cite a register entry. The repository
checker verifies each citation against the register.

~~~markdown
[source:ID]
~~~

| Document | Contents |
| --- | --- |
| [Chip documents and protocols](../device-protocol-reference.md) | Datasheet revisions, access gaps, memory maps, commands and profile-specific hazards |
| [Device selection](../device-support.md) | Coverage plan, capacities and temperature-qualified lifetime limits |
| [GX2431D review](../gx2431-compatibility.md) | Exact requested component, V7.3/V7.4 evidence, timing, power and footprint |
| [Memory budgets](../teds-memory-budget.md) and [scope](../teds-scope.md) | Chip capacity, adapter boundary and links to TEDS |
| [Catalogue](../teds-standards-catalog.md) and [conformance](../standards-and-conformance.md) | TEDS edition, access and evidence records |

## Source coverage

These are the register entries needed for the planned comparisons.
Entries include access gaps and excluded variants. A citation alone
cannot support a capability.

| Scope | Sources |
| --- | --- |
| Initial profiles and distinctions | [source:DS2431] [source:DS2431-A1] [source:DS24B33] [source:ADI-B33-MIGRATION] [source:ADI-CRC] |
| Additional EEPROMs | [source:DS2430A] [source:DS2433] [source:DS28E07] [source:DS28EC20] [source:DS28E04-100] [source:DS28E05] |
| Authenticated memory | [source:DS2432] [source:DS28E54] [source:ADI-E54-MIGRATION] |
| Add-only memory | [source:DS2502] [source:DS2505] [source:DS2506] |
| FRAM | [source:TI-TMF-OVERVIEW] [source:TI-TMF0008] [source:TI-TMF0020] [source:TI-TMF0064] |
| GX2431 comparison | [source:GX2431-PRODUCT] [source:GX2431-V73] [source:GX2431-V74] [source:JLC-GX2431D] |
| Other GXCAS candidates | [source:GXCAS-CATALOGUE] [source:GXE00] [source:GX28E07] [source:GX28EC20] [source:GX2505] [source:GX2505-V20-MIRROR] [source:GX2505-V20-FULL] |
| Master mapping and search | [source:ADI-AN126] [source:ESP-ONEWIRE-RMT] [source:ADI-UART] [source:ADI-AN187] [source:DS2482-100] [source:DS2482-800] [source:DS2484] [source:DS2480B] |
| Electrical setup | [source:ADI-MASTER-CONFIG] [source:ADI-AN148] [source:ADI-AN4255] [source:ADI-CLASS1] |

The [P6 review](../reports/pre/P6.md) separated the registers on 2026-12-18.
Links may later serve revised documents. Record the actual edition used.

## Code and normative material

The foundation uses original C++ implementations of published CRC polynomials and
small fixed numerical test vectors. No third-party driver or reference firmware is
adopted. The CRC-8 vector is identified in [test provenance](../../tests/README.md).
There are no third-party runtime dependencies. CI pins
[actions/checkout v7.0.1](https://github.com/actions/checkout/tree/3d3c42e5aac5ba805825da76410c181273ba90b1)
([MIT](https://github.com/actions/checkout/blob/3d3c42e5aac5ba805825da76410c181273ba90b1/LICENSE))
for source checkout on Node.js 24 with credential persistence disabled.
The separate package job uses [PlatformIO Core 6.1.19](https://pypi.org/project/platformio/6.1.19/)
([Apache-2.0](https://github.com/platformio/platformio-core/blob/v6.1.19/LICENSE))
for archive generation and manifest validation. The [packer](https://github.com/platformio/platformio-core/blob/v6.1.19/platformio/package/pack.py)
applies include and exclude filters and adds default manifest and
documentation files. Inspect the resulting archive independently.
Using the extracted portable library requires no packaging tools.

TEDS records normative access and rights in its
[acquisition gates](https://github.com/janhavelka/TEDS/blob/b4ef8dcf364088f1d353530f66a6d3352cd159ad/docs/teds-standards-catalog.md#acquisition-and-release-gates).
Public downloadability does not establish redistribution rights.
Store restricted PDFs and proprietary images
outside the public tree; .reference-cache is ignored for local research.

Full public manufacturer datasheets are linked for the established ADI and TI
profiles and the GX2431 V7.3 comparison. DS2432's public source is abridged;
DS28E54 security functions need the separate guide; several current GXCAS
downloads are short extracts. Those gaps are explicit in the inventory.

Do not copy private consumer firmware or unrelated product documents into this
repository. Consumer architecture patterns are described in original generic prose.
The MIT license applies to original project files, not to externally linked
standards, datasheets, code or trademarks. Review all licenses and transitive
dependencies before adopting external code at an exact revision.

## Identity and certification

A memory chip's ROM identity is separate from TEDS manufacturer/model/serial fields.
Use the standard's assigned manufacturer-ID rules for production records. CRC and
format validation do not authenticate a device, prove calibration or certify an
implementation. See the [conformance process](../standards-and-conformance.md).
