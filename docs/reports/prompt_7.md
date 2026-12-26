# Prompt 7 — Build a deterministic native bus simulator

| Field | Value |
| --- | --- |
| Stage | 7 |
| Status | PARTIAL |
| Revision | c4678cdde463f2dd9b05e9dea06a979d0507e67e |
| Outputs | `fake-bus` |
| Checks | NOT RUN |

## Evidence

2026-12-26. AgentCore working diff over clean main at local origin/main.
No prior stage 7 report, no alternative. Rechecked [stage 6](prompt_6.md)
from 93f1d90 through its final integrated changes. Recomputed its 21-file
digest at HEAD and matched `756ed775b0729401662df9e9285164317bbfc894d690e656b6c1fd19aff15d5f`.
Reviewed Transport.h, Transport.cpp and test_transport.cpp including
`Reply::index`, software slot budgeting and `poweredBit` timing.

## Review

Integration review pending.

## Next action

Verify the fixture and standalone client.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"6": "93f1d90dbe373046c76d2883e90e2ac59d744fd3"},
  "reopened": null,
  "evidence": [{"reference": "Stage 6 final digest and descriptor inputs", "result": "PASS"}],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
