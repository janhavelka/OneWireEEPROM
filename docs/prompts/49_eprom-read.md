# 49 — Read DS2502, DS2505 and DS2506 data and redirection maps

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Additional memory profiles**. Type: **software**.
Prerequisites: [26](26_audit-core.md).
Produces: `eprom-read`.
Consumes: `audit-core`.

## Objective and boundaries

Expose read-only access to legacy add-only memories, preserving raw physical addresses and
explicit redirection results.

[Requirements](FULL_COVERAGE.md) · OWE-R003, OWE-R004, OWE-R008, OWE-R009, OWE-R012

## Source audit

Recheck all three EPROM command tables, CRC diagrams, sparse status maps and page redirection
rules in the references linked from docs/device-protocol-reference.md.

## Complete implementation work

- Register bounded [redirection parser fuzz regressions](ASSURANCE.md#parser-and-build-assurance) in native and sanitizer CI.

- Separate DS2502 CRC-8 processing from DS2505 and DS2506 CRC-16 framing. Validate redirection
  information independently from the data it selects.
- Implement bounded traversal with caller-owned state, explicit hop limits and errors for
  malformed destinations. Prevent all ordinary EEPROM write and programming-power paths on
  these profiles.
- Provide physical and resolved views separately. Validate status storage, redirection and
  payload before trusting each hop. Keep the first known-good prefix and the exact failure
  location on traversal faults. Distinguish per-command CRC availability and address framing.
- Gate data reads on each part's own minimum data-valid voltage at the device, not on
  successful communication. DS2502 communicates from `VPUP` 2.5 V, but its EPROM data is
  valid only at 2.8 V or higher (Rev 3/15 pp. 21–22, note 13); a matching device CRC does not
  establish valid data below that level. DS2506 specifies `VPUP` 2.8–6.0 V and overdrive
  timing only from −40 to +70 °C (062100 pp. 24–25). Require a declared device-end voltage
  envelope and refuse reads outside it. DS2505 071107 pp. 23–24 note 2
  gives 2.8–6.0 V but warns about the first byte below 3.0 V. Require
  3.0–6.0 V for this path until the TA2 workaround and CRC inputs are
  independently validated. Use its own sparse map (pp. 5–7).
- Apply the [profile acquisition counts](EVIDENCE.md) to each physical
  data and status read used for decisions. Check header and data CRCs
  separately and bind results to the physical address and generation.
- Page redirection is a TMEX software convention; the hardware makes no decisions based on
  redirection bytes (DS2502 Rev 3/15, DS2505 071107, DS2506 062100, each p. 5). Offer the resolved view only as an optional,
  explicitly selected convention and keep raw physical access. Treat FFh as "not
  redirected", not as a malformed destination. Report whether each hop's redirection byte
  is write-protected where the part documents it (DS2506 status `020–03F`); an unprotected
  byte can still change. Keep file-system policy above the driver.

## Verification and exit criteria

Reject ambiguous 0Bh before memory access, DS2505 just below 3.0 V,
a second partial read that differs and a continuation CRC offered as
first-frame proof. Check the DS2505 020h–027h protection map against
100h–13Fh redirection (071107 p. 5).

Test a self-link, two-node cycle, exact maximum valid chain, malformed target, alias beyond
physical capacity and loss of the device while resolving the last hop.

Test first and last pages for every capacity, corrupt redirection and payload CRCs separately,
and inject cycles, invalid targets and sparse status holes. Assert read and discovery traces
contain no programming pulse. Test a DS2502 read refused below the declared 2.8 V data
floor although communication succeeds, and an unprotected redirection byte reported as
mutable.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_49.md` with the tested revision, source references,
delivered `eprom-read` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
