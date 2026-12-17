# P6 — Align with TEDS and the firmware consumers

Apply the [pre-promptset rules](README.md). Requires: [P1](P1_decisions.md).
Resolves: OWE-A110, A111, A112, A114, A115 and A118, and the package policy of
A119 decided in P1.

## Why

TEDS and SensorCore plan to consume this driver. TEDS bench stages pin a tag no
stage here defines. Stage 35 does not yet serve the TEDS decisions on durable
per-unit records and page ordering. The format documents copied here diverge
from TEDS, which asks that they become links (TEDS-D056).

## Read first

Read stage 35, the [consumer contract](../../consumer-integration.md),
the [source map](../SOURCE_MAP.md) and its pinned TEDS revision. Check
TEDS-D037, D054–D057 and D058, which refines D038, plus the TEDS P6
package and [OWE-D029 and D030](../../decisions.md#p1-engineering-decisions).
Inspect consumer repositories read-only and record their revisions.

## Work

1. **Release-candidate checklist (A110).** Add a checkpoint after 39, refreshed
   at 62, listing each consumer's required capabilities, the immutable source
   and package identity, required CI and hardware scope, and the rule for
   carrying evidence to a tag. Tagging stays behind owner instruction.
2. **Durable per-unit handoff (A111).** In stage 35 show how an owner records
   a possible attempt durably before each physical unit using the single-unit
   path of stage 27, outside any non-interruptible interval, and how a 32-byte
   TEDS page maps onto four DS2431 rows and one DS24B33 page. Test record
   failure, budget exhaustion, replacement and uncertain dispatch. Reference
   the TEDS ordering and lock ownership; do not implement format policy here.
3. A112. Apply [OWE-D029](../../consumer-integration.md#blank-state-and-bench-ownership)
   to stages 10, 16, 22, 26 and 35. Keep logical blank detection in the
   TEDS adapter and initialization authority with the product.
4. A114. Apply OWE-D030 to stages 55–59. Keep each consumer's evidence
   separate. For A119 check the OWE-D025 boundary against TEDS. If P3
   has not landed, leave the packed-client tests with P3.
5. **Format documents (A115).** Reduce `teds-memory-budget.md`, `teds-scope.md`,
   `teds-standards-catalog.md` and `standards-and-conformance.md` to short pages
   that keep the chip facts and link a pinned TEDS revision. Prune
   `sources.json` entry by entry, move OWE-Q003 and OWE-Q012 to TEDS by
   reference, and update the repository checker's required list, links and
   package inventory in the same change. Do not edit TEDS from here.
6. **External conflicts (A118).** Record the SensorCore commit-state field and
   the TEDS no-marker rule for their owners after checking whether they apply
   to the same layout. The driver stays format-neutral.

## Verify and exit

- Stage 35 and the consumer documentation state the handoff with tests.
- No duplicated format document remains; links resolve; checks pass.
- Report the TEDS follow-up separately; it does not gate stage 1.
