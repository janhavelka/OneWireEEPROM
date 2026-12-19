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
- Implement the [line envelope](SILICON.md#line-envelope) shared with stage 55.
  Bind master and channel, speed, population and power modes, cable length
  and capacitance, topology and stubs, total load, pull-up source, voltage,
  rise and recovery to the configuration generation. Require a reviewed
  range for every field. AN148 lengths are examples. Decline legacy timing
  shortcuts and TMF hard reset under [Q022 and Q015](../open-questions.md#silicon-questions).
- Model conditional limits as constraints, not one flat window. Intersect every applicable
  minimum and maximum for the declared population, `VPUP` and preceding recovery.
  Expand the predicted waveform by the backend's uncertainty and require
  that entire range to fit the intersection. The DS24B33 `tRSTL` maximum is 640 µs after a 5 µs
  recovery and 960 µs after a 10 µs recovery, and its standard write-1 low minimum is 5 µs
  (Rev 6 pp. 2–3). A DS28E04-100 needs a standard `tRSTL` of at least 504 µs at
  `VPUP` ≤ 4.5 V (Rev 12/11 p. 3, note 17). Apply no universal reset or recovery width.
- A reset low time strictly between 80 and 480 µs leaves a DS2431, DS24B33, DS28E07, DS28EC20,
  DS28E04-100 or DS28E54 that was in overdrive at undetermined speed. When the observed or
  guaranteed duration is inconclusive, invalidate speed and selection and require a full
  standard reset within the [intersected limits](SILICON.md#reset-speed-and-startup-limits)
  only if the entire population permits it. Otherwise block traffic.
- Model line release and idle-high recovery after an interrupted slot. Distinguish the
  physical reset that clears current selection from the generation that identifies a
  connection.

## Verification and exit criteria

Reject an unqualified master or speed, an extra branch or peer, excessive
capacitance at a valid length, changed pull-up and insufficient recovery
above threshold. Add a second device and reject reuse of the single-device
pull-up and recovery limits alone before reset.
Test a delay uncertainty straddling a limit, a stale
envelope, DS24B33 legacy rows at 4.5 V and a requested TMF >5 ms low
with no fallback traffic.
With a guaranteed 5 µs preceding recovery, reject a DS24B33 reset
predicted at 640 ± 1 µs. A 639 ± 1 µs pulse passes this upper bound alone.

Test an early power-up pulse, slow rise, invalid presence width, incompatible mixed timing,
marginal recovery and a release that never returns high. Only report timing details the
backend can actually observe.

Test the 480 µs endpoint and a stretched reset anywhere in 81–479 µs, a DS24B33 reset above
640 µs after only 5 µs recovery, a 480 µs reset with a DS28E04-100 at 4.5 V and a write-1 low
below 5 µs with a DS24B33 admitted. Check that an inconclusive duration invalidates speed and
selection and that an unsatisfiable constraint is rejected before traffic.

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
