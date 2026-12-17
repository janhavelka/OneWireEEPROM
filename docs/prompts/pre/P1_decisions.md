# P1 — Record owner decisions and execution policy

Apply the [pre-promptset rules](README.md). Requires: none.
Resolves the decision parts of OWE-A007, A015, A040, A041, A045, A049,
A066, A075, A093, A101, A112, A113, A114 and A119.

## Why

Several findings cannot be fixed by text alone: the plan leaves a choice open
or an executor would have to guess the owner's intent. Later packages need
these answers. Without them the first audit stage (4) can block on reviewer
availability, stage 57 has no programming-capable master, and the backend,
package and blank-state boundaries stay ambiguous.

## Read first

The [audit record](../../audit-2026-12-16.md), its independent verdicts, the
[decision register](../../decisions.md), [COMMON](../COMMON.md),
[DELEGATION](../DELEGATION.md), [CONVENTIONS](../CONVENTIONS.md), stages 12,
15, 23, 31, 32, 35 and 57, and the TEDS decisions D037, D038, D054–D056 at the
[pinned TEDS revision](../SOURCE_MAP.md).

## Decisions to propose

Record each as OWE-D021 onwards with status Proposed, the options, the
recommended default below and its evidence. Ask the owner to accept, amend or
reject each one. Record the answer in the register.

1. **Reviewer independence (A066).** Define what satisfies "independent
   reviewer": a separate agent session or person that did not write the change,
   receives the original sources rather than the author's conclusions and
   reports before comparison. Recommend: two concurrent separate sessions
   qualify; an external model reviewer may be one of them. Self-review never
   closes an audit.
2. **Hardware authorization record (A075).** Define the grant: board, route,
   participants, operations (discovery, flash, observation, ordinary mutation,
   irreversible), scratch extent, cycle budget, expiry and revocation. A new
   grant is needed outside its scope. Keep private identifiers out of reports.
3. **Commit and push model (A076).** Settled by OWE-D020 (owner instruction,
   2026-12-17): the sibling-library Git workflow in AGENTS.md applies, and
   COMMON and VERIFICATION already follow it. Record nothing further.
4. **Programming-capable master (A041) and assist release (A040).** Name at
   least one master and assist for the 3.3 V initial target, for example GPIO
   with a switched low-impedance PFET driven inside the final-slot critical
   section, or a bridge with an external strong pull-up. State whether a
   host-commanded assist release is allowed and which bounded recovery makes
   it safe. Recommend: keep the bounded-release requirement of stage 12; a
   host-commanded master qualifies only with a backend-owned timer or a
   separately specified recovery path. A backend without a qualified assist
   stays read-only.
5. **SDK, board and dependency matrix (A045).** Name the ESP-IDF versions (the
   consumers pin v6.1.1; the siblings use 6.0.1), the PlatformIO platform pin,
   example boards, target list and the handling of preview targets such as
   ESP32-S31. State whether `espressif/onewire_bus` may be used as a reviewed,
   vendored dependency. Recommend: no build-time fetch (OWE-D012).
6. **Backend packaging (A049) and package policy (A119).** Decide whether the
   ESP32 backends ship in the package outside the portable core (as AT21CS11
   does) or stay example code (as 24Cxx and MB85RC do), and whether the
   package keeps exporting the promptset, scripts and agent files (TEDS-D055
   excludes them). Recommend: ship backends as separate, optional targets with
   their own include directory; keep the portable-core checks unchanged.
7. **DS24B33 partial copies (A007).** Choose between staging the full page
   from a verified preimage so the write CRC is always checked, and keeping
   minimal partial copies with the documented CRC limitation. Account for wear,
   authorization extent and deadline in either case.
8. **DS2431 EPROM-mode preconditioning (A015).** Choose between withholding
   the transition unless the page was programmed to FFh under this library,
   and accepting a corroborated all-FF read as equivalent. Recommend: withhold
   until manufacturer clarification or an explicit owner-authorized
   preconditioning copy.
9. **Probe, recover and OFFLINE (A093).** Keep health-neutral `probe()`.
   Define how the owner detects disappearance, whether OFFLINE blocks ordinary
   I/O, and whether `recover()` sends a reset that affects every device on the
   line.
10. **Blank-state ownership (A112).** Recommend: the driver reports the
    documented erased value of each exact profile, its evidence status and the
    corroboration of each read; the TEDS adapter defines a logical blank image
    from those facts; the product owner decides whether to initialize.
11. **Bench evidence ownership (A114).** Decide whether OneWireEEPROM stages
    55–57 cover any TEDS or SensorCore bench configuration, or whether each
    consumer measures its own electrical setup.
12. **Common-subset read path (A113).** The audit found no requirement for
    it. Decide whether an evidence-gated, read-only path for ambiguous family
    codes is wanted. If so, P2 or a new stage specifies it.
13. **Status factory and settings getter (A101).** Defer to stages 5 and 15
    unless the owner wants one convention across all sibling libraries now.

## Work

- Add the Proposed rows and present them to the owner.
- After acceptance, update AGENTS.md, COMMON, DELEGATION, CONVENTIONS and the
  affected stage text for decisions 1, 2 and 9. Leave the other decisions to the
  packages that implement them.

## Verify and exit

- Repository and promptset checks pass.
- Every decision above is Accepted, amended or explicitly deferred by the
  owner, with a recorded date. Mark P1 complete only then.
