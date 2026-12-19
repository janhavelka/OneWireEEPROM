# 64 — Integrate each selected optional profile into consumers

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Additional memory profiles**. Type: **software**.
Prerequisites: [26](26_audit-core.md), [29](29_distribution.md), [30](30_shared-console.md), [33](33_bench-runner.md).
One of: [40](40_ds2430a.md), [41](41_family-23-eeprom.md), [42](42_ds28e07.md), [43](43_ds28ec20.md), [46](46_ds28e05.md), [47](47_ds28e04-100.md), [48](48_tmf-fram.md), [49](49_eprom-read.md), [50](50_eprom-program.md), [51](51_authenticated-memory.md), [52](52_gx2431d.md), [53](53_gxcas-candidates.md).
Produces: `profile-integration`.
Consumes: `audit-core`, `profile-selection`, `distribution`, `shared-console`, `bench-runner`.

## Objective and boundaries

Connect each completed optional profile to the static registry, package, examples, console and runner.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R003, OWE-R007, OWE-R008, OWE-R009, OWE-R011, OWE-R012, OWE-R013

## Source audit

Inspect the [registry contract](CONVENTIONS.md#static-profile-selection),
[command protocol](CLI_CONTRACT.md), exact profile reports, source
pages, distribution and linked client inputs. Record each selected
producer and revision separately.

## Complete implementation work

- Integrate each available exact ID from 40–43 and 46–53. Require its
  own completed producer. Split multi-part stages by manufacturer, variant
  and operation. Keep unresolved entries unavailable. A completed
  alternative supplies no evidence for another row. Reopen for later
  additions and changes.
  In [`uses`](../reports/index.md#conditional-scope), bind each
  `64:profile/operation` to exactly one matching producer row and
  revision. Include every selected alternative in `inputs`.
- Wire the option, source selection, passive registry query, package
  inventory, standalone client, CLI help and dispatch, runner negotiation
  and replay and both example shells where present. Regenerate packages
  and use the exact selection in native and target builds. Track missing
  firmware evidence by backend. Leave fast-mode routing to [65](65_overdrive-integration.md).
  For an overdrive-only part such as [DS28E05](46_ds28e05.md), test
  profile integration with the stage 45 simulator. Until 65 supplies
  an applicable backend, require firmware to refuse every operation on
  that profile before reset. Never fall back to standard speed.
- Preserve read-only and privilege boundaries. Allow supported read-only
  lock status. Keep lock changes, secrets, OTP and pulses out of the
  console. For DS2430A rerun the [two-region read client](40_ds2430a.md#verification-and-exit-criteria)
  from the extracted package. For 50 verify isolation of the simulator
  and absence of physical or packaged programming routes. Do not enable
  any feature just to produce a positive trace.
- When adding a firmware route, refresh the corresponding 31 or 32
  producer rows and reopen affected reviews 36 or 37, 38, 39 and
  downstream claims under [COMMON](COMMON.md#checkpoint-and-resume-rules).
  Missing firmware remains a gap for that route.

## Verification and exit criteria

Run the [selection matrix](CONVENTIONS.md#static-profile-selection).
Compare per-profile literal native and compiled console traces with
runner results. Substitute a disabled sibling with the same family,
mismatch the client and library, and remove an implementation from a
dirty package. Require explicit rejection before traffic or a build
failure as appropriate. Record exact build inputs, tests and missing
combinations for independent review in 54.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_64.md` with the tested revision, source references,
delivered `profile-integration` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
