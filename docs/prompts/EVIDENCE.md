# Protocol evidence

Start with the [source inventory](../references/sources.json), [reference
policy](../references/README.md) and manufacturer documents linked in
[device protocols](../device-protocol-reference.md). Record the applicable
revision, part and document hash, the exact page, command diagram, timing table,
conditions and exceptions. Preserve the prior revision when an upstream URL changes.

Derive literal traces independently for reset, selection, reads, staging, copy,
power hold, readback and failed cleanup. Annotate byte order, address, bit count,
CRC parameters and coverage. State what a callback can actually observe.
Use the [test provenance](../../tests/README.md) for existing helper vectors.
An implementation and its own simulator can share the same bug.

Separate datasheet guarantees, derived bounds, typical examples and measured
conditions. Missing command documentation restricts only that profile or function.
Never store restricted PDFs, secret values or third-party sensor dumps in Git.
