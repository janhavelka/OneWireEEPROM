# P1 — Apply decisions to the plan

Requires no earlier package. Follow the [package rules](README.md).
Work on the plan and its checks. Leave numbered implementation stages
and physical operations untouched.

## Recheck the evidence

Read the [audit and its independent verification](../../audit-2026-12-16.md#independent-verification),
[decision register](../../decisions.md#p1-engineering-decisions),
[pinned peers](../SOURCE_MAP.md), [profile contract](../../device-profile-contract.md)
and [verification rules](../../verification.md). Compare the actual files
with the decisions. A proposal or a previous report alone cannot close a
gap. Reuse accepted choices. Do not request approval again for them.

## Apply the decisions

- A066, A075 and A076. Keep OWE-D020 through D022 consistent across
  [review](../DELEGATION.md), [execution](../COMMON.md), bench stages
  55–58 and the root instructions. Verify author independence, separate
  reviews and the limits of each bench grant. Keep restricted data private.
- A040, A041, A045, A049 and A119. Apply D023–D025 to programming power,
  the build matrix and distribution in stages 12, 29, 31, 32 and 57.
  Distinguish a target from a qualified backend. Preserve the existing
  export checks until P3 migrates the policy and tests together.
- A007, A015 and A113. Apply D026, D027 and D031 to the profile contract
  and stages 14, 18–21 and 23–25. Cover affected neighbors, CRC limits,
  preparation evidence, ambiguity and refusal before any unsafe command.
- A093 and A101. Apply D028 and D032 to [conventions](../CONVENTIONS.md)
  and stages 5, 11 and 15. Require bounded recovery, bus-wide selection
  invalidation, passive snapshots and independent evidence of uncertain writes.
- A112 and A114. Apply D029 and D030 to stage 35, the consumer contract and
  bench evidence. Recheck the pinned TEDS decisions, including D037, D054,
  D056 and D058. Leave TEDS and other consumer repositories unchanged.

## Verify and close

Run the package checks and inspect the resulting diff. Record the decision
IDs, changed contracts, test results and outstanding implementation owners
in the [report](../../reports/pre/P1.md). Update matching audit rows and
[package progress](PROGRESS.md). Close only the decision work here.
P2–P6 still own their detailed corrections.

If a newly discovered fact contradicts a decision, document the specific
conflict, affected scope and evidence needed. Continue independent work.
During a runner session report any required change to pinned inputs for
separate maintenance. Leave P1 partial if that change is necessary to close it.
