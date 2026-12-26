# Prompt 9 — Implement reset, presence and ordered bit transfers

| Field | Value |
| --- | --- |
| Stage | 9 |
| Status | PARTIAL |
| Revision | 3b430630462e13838f035001dfe6ecf6dc415494 |
| Outputs | `reset-slots` |
| Checks | NOT RUN |

## Evidence

Started 2026-12-26 on clean main at the revision above, synchronized
with origin/main. The [stage 8](prompt_8.md) implementation, tests and
packed client match dd59cb3. Only the checkpoint files changed afterwards.
No alternative input. Rechecked the [timing evidence](../first-profile-evidence.md#electrical-boundaries)
and the [source inventory](../device-protocol-reference.md).

First checkpoint on the base plus the worksheet and timing diff.
[LineWorksheet.h](../../tests/support/LineWorksheet.h) and
[LineTiming.h](../../tests/support/LineTiming.h) validate engineering
inputs before handing off [LineEnvelope](../../include/OneWireEEPROM/Transport.h).
`deriveEnvelope` checks the [test rows](../../tests/support/TestLine.h)
and calls `LineEnvelope::valid` in src/Transport.cpp. Added the matching
owner, dispatch and reply fields for the session integration.
Strict Release and analysis Debug with GCC 15.1.0, CMake 4.0.1 and Ninja 1.12.1 passed
8/8 including worksheet, timing and the original lifecycle suite.
The ROM example reported family 02 with a valid CRC. Python 3.12.10
passed repository, promptset and 269 regression cases. PlatformIO 6.1.19
matched all 21 archive members and the isolated client and example
passed. Doxygen 1.13.2 passed seven headers and 325 declarations.

## Review

Inspected Bus::recover, Session, TransportCall and the stage 7 bridge
with their tests. Integrated review pending.

## Next action

Complete the line admission, reset and transfer tests and independent
review. Host scope only. Remote CI deferred under D052.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"8": "dd59cb37e060604e5be4a330b0b53f05b5244d34"},
  "reopened": null,
  "evidence": [{"reference": "Stage 8 implementation compared to dd59cb3", "result": "PASS"}],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
