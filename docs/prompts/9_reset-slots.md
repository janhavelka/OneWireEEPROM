# 9 — Implement reset, presence and ordered bit transfers

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Bus and transport**. Type: **software**.
Prerequisites: [8](8_session-lifecycle.md).
Produces: `reset-slots`.
Consumes: `session-lifecycle`.

## Objective and boundaries

Provide reusable 1-Wire primitives with explicit line observations, exact transfer lengths and
a known speed state.

[Requirements](FULL_COVERAGE.md) · OWE-R002, OWE-R003, OWE-R008, OWE-R012

## Source audit

Use the reset and timing diagrams selected in stage 3, `docs/device-protocol-reference.md` and
`include/OneWireEEPROM/RomId.h`.

## Complete implementation work

- Implement standard-speed reset and presence observation. Report clean absence, line stuck,
  timeout and transport error distinctly. Invalidate prior selection on every reset and failed
  transition.
- Transfer bits least significant first. Match optional block callbacks to the slot path,
  check exact counts, define short-read output and preserve the remaining deadline.
- Represent speed capabilities explicitly. Decline overdrive until the backend and exact
  device transition are supported.
- Before the first reset, require a caller-supplied electrical and timing envelope for the
  permitted bus population. Account for startup after power application, spontaneous power-up
  presence, line rise, clock resolution and recovery under load. Reject an empty intersection
  of timing limits. Avoid assuming discovery has identified all attached devices.
- Model line release and idle-high recovery after an interrupted slot. Distinguish the
  physical reset that clears current selection from the generation that identifies a
  connection.

## Verification and exit criteria

Test an early power-up pulse, slow rise, invalid presence width, incompatible mixed timing,
marginal recovery and a release that never returns high. Only report timing details the
backend can actually observe.

Compare literal asymmetric bytes and ROM vectors on the slot and block paths. Inject a fault
at each bit, absent presence, stuck line, partial success and unsupported speed. Check that no
subsequent command escapes a failed reset.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_9.md` with the tested revision, source references,
delivered `reset-slots` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
