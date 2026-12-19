# 65 — Integrate overdrive by exact profile and backend

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Additional memory profiles**. Type: **software**.
Prerequisites: [26](26_audit-core.md), [29](29_distribution.md), [30](30_shared-console.md), [33](33_bench-runner.md), [45](45_overdrive.md).
One of: [31](31_idf-backend.md), [32](32_arduino-backend.md).
Produces: `overdrive-integration`.
Consumes: `audit-core`, `profile-selection`, `distribution`, `shared-console`, `bench-runner`, `overdrive`.

## Objective and boundaries

Connect the stage 45 transitions to each supported profile and backend without enabling other combinations.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R002, OWE-R003, OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R011, OWE-R012, OWE-R013, OWE-R014

## Source audit

Check [speed limits](SILICON.md#reset-speed-and-startup-limits),
the [master mapping](63_master-mapping.md), actual stage 45 traces,
pinned backend sources and exact profile tables. Require completed
[64](64_profile-integration.md) evidence for each selected optional
profile. The two baseline parts can proceed independently.

## Complete implementation work

- Produce one row per exact profile revision, mode, backend, board,
  build configuration and operation. Require its own profile producer,
  selected 31 or 32 backend and static options. Reopen for new inputs.
  Keep unsupported and untested combinations disabled. No family,
  alternative backend or related profile inherits an enabled row.
- Connect entry, speed-specific bounds, selection, search, data transfer,
  exit and recovery to the actual adapter. Recheck [master conformance](ENGINEERING.md#master-conformance)
  and [copy power](SILICON.md#copy-admission) at speed. Distinguish
  dual-speed entry from dedicated overdrive-only lines. Keep read and
  programming decisions separate.
- Match the stage 45 trace to the [report scope](../reports/index.md#conditional-scope).
  In `uses` pair each overdrive route with its transition, one exact
  backend row and, for an optional profile, the matching 64 operation.
  Refresh 31 or 32 for new routes. Reopen affected reviews 36 or 37,
  38, 39 and downstream claims when the producer changes.
  For a part without an entry in the checker's `TRANSITIONS` table,
  add the mapping and refusal tests only after reviewing its exact
  source and limits. Leave unmapped combinations disabled.
- Integrate explicit speed selection and reporting in the shared CLI,
  runner, replay and examples. Update packages and CI for the selected
  targets. Bind requests to the negotiated build and session. Never
  silently substitute another speed or enable automatic startup traffic.

## Verification and exit criteria

Build isolated enabled and disabled clients. Compare slot and transition
traces, SDK waits and cleanup with stage 45. Reject an unsupported peer,
wrong backend, stale speed, insufficient clock resolution, interrupted
entry, failed return, standard-only assist and an overdrive-only device
on a mixed wire. Assert no unauthorized command or reset. Record
refusals for all unavailable paths.

Require independent [54](54_audit-extensions.md) review of each integrated
row and a current matching 36 or 37 review of the final image before
[58](58_hil-extended.md). Retest changed backend inputs. No bench access
or qualification follows from a successful link.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_65.md` with the tested revision, source references,
delivered `overdrive-integration` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
