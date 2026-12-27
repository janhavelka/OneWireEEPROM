# Prompt 19 — Program and verify DS2431 data across rows

| Field | Value |
| --- | --- |
| Stage | 19 |
| Status | PARTIAL |
| Revision | 88b00b627da3609e4a02cfc6ed316dbd53e52a31 |
| Outputs | `ds2431-program` |
| Checks | NOT RUN |

## Evidence

On 2026-12-27 the clean main checkout matched local origin/main at
88b00b6. AgentCore owns Git writes and synchronization. Reviewed all
14 changed paths from 8de5e9d, including the saved review edits.
[Stage 18](prompt_18.md) already recorded both independent rechecks
at 737453e plus fixes. Memory.cpp, Session.h and the scratchpad suite
matched SHA-256 prefixes `549cd226`, `d44d2627` and `643e138e`.
The original stage 17 inspection correction is included. Rebuilt strict
Release before editing in `build/prog19/Release`. CTest passed 30/30,
the ROM example passed and `git diff 8de5e9d --check` passed. The
scratchpad handoff remains valid. No alternative input.

Rechecked [stage 3 traces](../first-profile-evidence.md),
[stage 12 power](prompt_12.md), [planning](prompt_14.md),
[paired reads](prompt_16.md) and [controls](prompt_17.md).
The local [DS2431 data sheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=11)
[source:DS2431] matched 19-4675 Rev 16, May 2021, 27 pages, SHA-256
`17faab651646bde679172e60068bcfe7b4471cda3bcb4e0f59b1bb5cb2141e98`.
Checked the revision history and pp. 2–4 notes 19–21, Fig. 7b
and pp. 12, 21–22 with PyMuPDF 1.27.2.2. E/S 07h ends with a zero
slot. From its trailing rising edge reserve tREHMAX (5 µs standard,
zero overdrive) and 12.5 ms for A1 or 10 ms for A2 and later at up
to 0.8 mA. Recovery is separate. The first eight completion slots
must give AAh before reset. Use full Match and fresh targeted reads.

## Review

Integration of the uncommitted write path and host fault suite is in progress.

## Next action

Finish local host, package, documentation and independent review checks.
Remote CI remains unverified under D052. No physical or external evidence.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"18": "737453e06609e3fe42655ca8bf8692ef008db8ce"},
  "reopened": null,
  "evidence": [
    {"reference": "Reviewed stage 18 handoff through 88b00b6 and Release 30/30", "result": "PASS"},
    {"reference": "Integrated host tests and independent reviews", "result": "NOT RUN"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
