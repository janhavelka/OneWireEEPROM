# Pre-prompt progress

| ID | Package | Requires | Status |
| --- | --- | --- | --- |
| [P1](P1_decisions.md) | Owner decisions and execution policy | — | PARTIAL — awaiting owner decisions on [OWE-D021–D032](../../decisions.md#p1-owner-review) |
| [P2](P2_silicon-electrical.md) | Silicon, programming-voltage and electrical contracts | P1 | NOT_STARTED |
| [P3](P3_transport-backends.md) | Transport contract, real masters and backends | P1 | NOT_STARTED |
| [P4](P4_plan-gates-checkers.md) | Plan structure, capability gates and checkers | P2, P3 | NOT_STARTED |
| [P5](P5_parity-tooling.md) | Sibling feature parity and tooling | P1, P4 | NOT_STARTED |
| [P6](P6_teds-consumers.md) | TEDS and firmware consumer alignment | P1 | NOT_STARTED |

## P1 owner review

The draft in the [decision register](../../decisions.md#p1-owner-review)
covers twelve open choices. Record the owner's disposition and date for
each proposal there. Apply the accepted changes and check the matching
[audit entries](../../audit-2026-12-16.md) before closing P1. A proposal
alone cannot authorize hardware access or change the execution policy.

Keep this table separate from [numbered stage progress](../PROGRESS.md).
See the [package guide](README.md) for run order and checks.
