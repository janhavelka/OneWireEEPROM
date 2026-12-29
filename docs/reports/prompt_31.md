# Prompt 31 — Implement a borrowed ESP-IDF transport and example

| Field | Value |
| --- | --- |
| Stage | 31 |
| Status | PARTIAL |
| Revision | 7f6d12cc2bf8db0d82a8481890545d3e8dbc18c2 |
| Outputs | `idf-backend` |
| Checks | NOT RUN |

## Evidence

Working diff on the reviewed console. The first checkpoint linked and
ran `idf_transport` in strict native Release. The read-only master ran a
201-slot Search ROM path and rejected stale, cancelled, expired and
unpowered operations. ESP-IDF v6.1.1 S3 compiled all six example and
backend translation units with `-fsyntax-only` using SDK build flags.
See `build/p31/read.log` and `build/p31/probe.log`.

## Review

The reviewed console uses live route checks on each poll, driver probes
and owner admission and release. The board owns the clock and GPIO setup.

## Next action

Finish the switched assist checkpoint, packed clients and target checks.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {
    "26": "612d98c48da7320d881361e37b03f6e1886b83c3",
    "29": "12335b1f7c5add1c364b06b810e20fffc6626962",
    "30": "217a83233e8b99f36f47c6dc468ade7c81d0ea32"
  },
  "reopened": null,
  "evidence": [
    {"reference": "build/p31/read.log and probe.log, read checkpoint", "result": "PASS"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
