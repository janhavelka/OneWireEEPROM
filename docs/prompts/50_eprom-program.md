# 50 — Isolate add-only EPROM programming and test its failure states

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Additional memory profiles**. Type: **software**.
Prerequisites: [49](49_eprom-read.md).
Produces: `eprom-program`.
Consumes: `eprom-read`.

## Objective and boundaries

Implement a separately selected irreversible programming capability using only a simulated
programming transport for this stage.

[Requirements](FULL_COVERAGE.md) · OWE-R003, OWE-R004, OWE-R006, OWE-R007, OWE-R008, OWE-R009, OWE-R012

## Source audit

Verify per-part pulse requirements, bus restrictions, status protection, permitted bit
transitions and verification sequences in docs/device-protocol-reference.md and the linked ADI
datasheets.

## Complete implementation work

- Require explicit authorization, compatible bus population, an exact target and a dedicated
  programming capability distinct from ordinary strong pull-up. Preflight every requested
  transition against current data and protection.
- Separate data programming from status and redirection changes. Verify each authorized unit
  and retain incomplete or uncertain results without automatic replay.
- In simulation record each physical pulse attempted, its target, the last definitely verified
  byte and any ambiguous outcome. Check identity generation, allowed transitions and power
  capability immediately before every trigger. An unknown bus participant invalidates
  admission.
- Apply an independent per-part status-map review to every control or redirection operation.
  Keep the programming backend out of ordinary transports, discovery and the general CLI.

## Verification and exit criteria

Test a swapped target just before the pulse, one unsupported peer, an apparently successful
trigger with conflicting readback and a failed power release. Require explicit reconciliation
rather than an implicit repeat.

Use host traces for denied transitions, unsupported power, wrong target, cancellation around
the trigger and failed verification. Confirm ordinary writes can never enter this path. Leave
all physical programming unqualified.

Apply [verification](VERIFICATION.md) to the changed paths. Record every unavailable
check with its exact missing input and a reproducible way to resume.

## Documentation and delegation

Check the integrated diff against this prompt. Update affected API documentation, tests,
coverage and packaging. Delegate disjoint reviews where available. Keep shared interfaces and
Git with the lead.
Follow [conventions](CONVENTIONS.md), [engineering](ENGINEERING.md), the
[source map](SOURCE_MAP.md) and [review guidance](DELEGATION.md).

## Checkpoint and report

Write `docs/reports/prompt_50.md` with the tested revision, source references,
delivered `eprom-program` artifacts, checks and remaining evidence.
Update the [report index](../reports/index.md) and [progress](PROGRESS.md).
Reread this prompt and follow [COMMON.md](COMMON.md) for the commit and sync checkpoint.
