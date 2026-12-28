# Prompt 28 — Exercise public API and fault handling from an external client

| Field | Value |
| --- | --- |
| Stage | 28 |
| Status | PARTIAL |
| Revision | 436b816345d7e0549bcc1bc7c04184a21d5e4bea |
| Outputs | `native-qualification` |
| Checks | NOT RUN |

## Evidence

Started from the clean stage 27 review. The previous checkpoint's scalar
refusals now retain their planned chip coordinates and the reviewed tests
cover more CRC splits and long fills.

## Review

Stage 28 is software. The dispatched reviewer audits the integrated diff.

## Next action

Run the external client, fault matrix, coexistence build and resource checks.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {
    "26": "612d98c48da7320d881361e37b03f6e1886b83c3",
    "27": "37214efa31c2b66425ec47ebf21103cc80d7caf2"
  },
  "reopened": null,
  "evidence": [{"reference": "External native verification", "result": "NOT RUN"}],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
