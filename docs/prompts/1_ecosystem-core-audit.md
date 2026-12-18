# 1 — Compare memory APIs and single-wire ownership

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Ecosystem and evidence**. Type: **software**.
Prerequisites: None.
Produces: `ecosystem-core-audit`, `sibling-parity`.
Consumes: None.

## Objective and boundaries

Map all sibling features to the plan and preserve the portable foundation.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R006, OWE-R007, OWE-R009, OWE-R010, OWE-R012, OWE-R014

## Source audit

Inspect the actual AT21CS11, 24Cxx and MB85RC paths in SOURCE_MAP.md, then compare
docs/architecture.md and include/OneWireEEPROM at the checked-out revision.

## Complete implementation work

- Produce `docs/peer-api.md` as the OWE-R014 adopt, adapt or omit table
  under [PARITY.md](PARITY.md). Cover public API, helpers, CLI, examples,
  tests, documentation, tooling, CI, packaging and release for each peer.
  Trace initialization, discovery, geometry, byte and block access,
  verification, errors and recovery. Justify every omission individually,
  including current-address reads, sleep, the write-protect pin and ACK polling.
- Compare the [historical TMP1x2 scaffold used by 24Cxx](SOURCE_MAP.md#tooling-and-project-files)
  and the three pinned memory trees. Record which repository and revision
  support each template convention. Explain each deviation
  in formatting and editor files, ownership and contribution
  policy, security, ignores, reference material, manifests and build layout.
  Do not import personal settings, ownership assignments or restricted files.
- Register the matrix in the checkout inventory and test that it stays
  out of consumer packages. Require a producer and acceptance case for
  each applicable feature even if the corresponding stage is optional.
- Trace one read and a failed multi-unit write per peer. Record which methods perform traffic,
  the lifetime of borrowed storage and what reset invalidates. Check the existing CRC and ROM
  helpers as public compatibility inputs.
- Map cooperative requests to the stage 35 owner example over the
  synchronous API. Keep the three peers read-only.

## Verification and exit criteria

Record each inspected SHA and header symbol. Walk through two ROMs sharing one bus, two
independent buses and a timeout after Copy Scratchpad. Identify exactly where AT21CS and I²C
semantics cease to apply. Reconcile all three trees against the table
in both directions. Hand the matrix to 2 and require rechecks at 26, 39 and 62.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_1.md` with the tested revision, source references,
delivered `ecosystem-core-audit`, `sibling-parity` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
