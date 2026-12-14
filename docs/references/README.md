# Sources and distribution

The [source register](sources.json) records primary references and their role.
Device-specific links and limits are in [device support](../device-support.md);
standard editions are in [standards and conformance](../standards-and-conformance.md).
Review date: 2026-12-14. Links may later serve revised documents: implementation must
record the actual edition/revision it uses.

## Code and normative material

The foundation uses original C++ implementations of published CRC polynomials and
small fixed numerical test vectors. No third-party driver or reference firmware is
adopted. The CRC-8 vector is identified in [test provenance](../../tests/README.md).
There are no third-party runtime dependencies. CI uses the reviewed
actions/checkout v4.2.2 commit 11bd71901bbe5b1630ceea73d27597364c9af683; it is build
tooling, not linked library source.

Public catalogue entries, tutorials and application notes inform scope. Full
licensed normative TEDS text was not obtained for this foundation. Clause-level
implementation and conformance need authorized access. Public downloadability does
not establish redistribution rights. Store restricted PDFs and proprietary images
outside the public tree; .reference-cache is ignored for local research.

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
