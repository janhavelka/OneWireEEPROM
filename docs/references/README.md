# Sources and distribution

The [source register](sources.json) records primary references, versions and their
role. Use the following original engineering notes with the linked source documents.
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
| [TEDS memory budgets](../teds-memory-budget.md) | Checksum overhead, sensor fields, calibration count limits and remaining space |
| [TEDS standards catalogue](../teds-standards-catalog.md) | Published editions, ISO adoptions, companions, projects, public supporting documents and acquisition gates |
| [Conformance process](../standards-and-conformance.md) | Evidence needed before claiming an implemented standard or qualified interface |

Review date: 2026-12-14. Links may later serve revised documents: implementation must
record the actual edition/revision it uses.

## Code and normative material

The foundation uses original C++ implementations of published CRC polynomials and
small fixed numerical test vectors. No third-party driver or reference firmware is
adopted. The CRC-8 vector is identified in [test provenance](../../tests/README.md).
There are no third-party runtime dependencies. CI uses the reviewed
actions/checkout v4.2.2 commit 11bd71901bbe5b1630ceea73d27597364c9af683; it is build
tooling, not linked library source.
The separate package job uses [PlatformIO Core 6.1.19](https://pypi.org/project/platformio/6.1.19/)
([Apache-2.0](https://github.com/platformio/platformio-core/blob/v6.1.19/LICENSE))
for archive generation and manifest validation. The [packer](https://github.com/platformio/platformio-core/blob/v6.1.19/platformio/package/pack.py)
applies include and exclude filters and adds default manifest and
documentation files. Inspect the resulting archive independently.
Using the extracted portable library requires no packaging tools.

Public catalogue entries, tutorials and application notes inform scope. Full
licensed normative TEDS text was not obtained for this foundation. Clause-level
implementation and conformance need authorized access. Public downloadability does
not establish redistribution rights. Store restricted PDFs and proprietary images
outside the public tree; .reference-cache is ignored for local research.

Full public manufacturer datasheets are linked for the established ADI and TI
profiles and the GX2431 V7.3 comparison. DS2432's public source is abridged;
DS28E54 security functions need the separate guide; several current GXCAS
downloads are short extracts. Those gaps are explicit in the inventory. IEEE
supplemental downloads and standard templates also need individual access and
redistribution review. A catalogue of documents is not a claim that every full
normative document has been obtained.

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
