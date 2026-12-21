# Prompt 2 — Map build and test conventions to this package

| Field | Value |
| --- | --- |
| Stage | 2 |
| Status | PARTIAL |
| Revision | fd123ec7dc4f1985d85fe81ac0a34765048ef3c3 |
| Outputs | `tooling-peer-audit` |
| Checks | NOT RUN |

## Evidence

2026-12-21 • Inspected main at the base above, matching local origin/main.
The [stage 1 report](prompt_1.md) supplies `ecosystem-core-audit` and
`sibling-parity`. Only its report, the index and progress changed since
the recorded input. Rechecked the [matrix](../peer-api.md), original
prompt, CRC and ROM helpers, their callers and native tests. Retain the
two independent stage 1 reviews and their corrected matrix.

Before inventory edits, `python scripts/check_promptset.py --next`
selected 2 and `python scripts/test_check_promptset.py` passed the
checkout, export and archive controls and 242 prompt checks.

## Review

No prior stage 2 review. Integrated review pending.

## Next action

Check the working diff locally. AgentCore owns Git writes and the lead
verifies exact-SHA CI after push.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"1": "b89d9b8885a65f57c9edd350bd861c6b89c61c7b"},
  "reopened": null,
  "evidence": [
    {"reference": "Pre-change checkout and archive controls and 242 prompt cases", "result": "PASS"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
