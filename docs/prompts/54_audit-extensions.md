# 54 — Audit optional profiles and unresolved capabilities

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Independent review**. Type: **audit**.
Prerequisites: [26](26_audit-core.md).
One of: [40](40_ds2430a.md), [41](41_family-23-eeprom.md), [42](42_ds28e07.md), [43](43_ds28ec20.md), [45](45_overdrive.md), [46](46_ds28e05.md), [47](47_ds28e04-100.md), [48](48_tmf-fram.md), [49](49_eprom-read.md), [50](50_eprom-program.md), [51](51_authenticated-memory.md), [52](52_gx2431d.md), [53](53_gxcas-candidates.md), [64](64_profile-integration.md), [65](65_overdrive-integration.md).
Produces: `audit-extensions`.
Consumes: `audit-core`, `profile-selection`.

## Objective and boundaries

Review every available extension against the portable core. Reopen this audit when an
additional profile or capability becomes eligible.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R003, OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R011, OWE-R012, OWE-R013

## Source audit

Reread prompts 40–53, 64–65, their available reports, docs/device-support.md and the applicable
primary tables. Identify unavailable features explicitly before assigning coverage.

## Complete implementation work

- Include all completed extension and integration rows at their producer
  revisions in [scope](../reports/index.md#conditional-scope). Put only
  passing rows in `accepted`. An accepted integration needs all its
  reviewed inputs to pass. Verify stage 50 simulator isolation separately.

- Independently repeat the [selection matrix](CONVENTIONS.md#static-profile-selection).
  Require the exact producer and [64 integration](64_profile-integration.md)
  for each optional profile claim. For **every** overdrive claim, including
  baseline devices, review [65](65_overdrive-integration.md), 45 and the
  matching backend changes independently. Reconstruct transition, recovery,
  wait, waveform and power bounds and challenge each denied combination.
  Record verdicts by profile revision, mode, operation, backend, configuration
  and tested build. An alternative opens review only for its own scope.
  For core-only work run the portable matrix, record the missing consumer
  paths and withhold integrated claims. Reopen for the full matrix when
  integrations arrive or inputs change.

- Cross-check family collisions, speed transitions, special ROM handling and opcode collisions
  across enabled profiles. Review privileged operations, fault cleanup and secret handling
  separately.
- Build baseline-only and extended selections. Correct any unguarded path and update each
  profile’s source, implementation and test status. Keep missing sources and physical tests
  open.

## Verification and exit criteria

With one reviewed profile, substitute an unreviewed variant, mode or
backend. Prove none can pass to 58. A stage 45 trace without 65 cannot
qualify overdrive.

For each selected path, challenge [read counts and physical authority](EVIDENCE.md),
[loaded power and pulse bounds](SILICON.md) and its [open questions](../open-questions.md#silicon-questions).
Test ambiguity, a stale generation, a partial grant and an unqualified
mode. For EPROM verify both 0Bh refusals, lost ledger state and the
same-address correction bound. No disabled feature may emit a trigger.

Replay independent boundary and fault traces, including same-family substitutions. Verify no
optional code is required by baseline consumers. List exact tested revisions and uncovered
combinations. An audit cannot close a blocked implementation stage.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Use independent reviewers to check original evidence and integrated behavior. Reproduce
findings before fixing them. Rerun the affected stage checks and record unresolved claims
separately.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_54.md` with the tested revision, source references,
delivered `audit-extensions` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
