# Prompt 8 — Implement caller-owned bus sessions and teardown

| Field | Value |
| --- | --- |
| Stage | 8 |
| Status | PARTIAL |
| Revision | a71d16d8ffd27adc973769b8bcda51221669741a |
| Outputs | `session-lifecycle` |
| Checks | NOT RUN |

## Evidence

Started on clean main at the base above, matching local origin/main.
AgentCore owns Git writes and synchronization. Tested the working diff.
No alternative input. Recomputed the 21-file stage 6 digest at c4678cd
and both 12-file [stage 7](prompt_7.md) digests at 9833fb7 and a71d16d.
All matched. Rechecked the accepted phase and shorted-hold changes
in tests/support/FakeBus.cpp and tests/test_fake_bus.cpp and the
tests/fake_client.cpp call path. The fixture is unchanged.

Compared AT21CS11 [Bus.h and README ownership](../prompts/SOURCE_MAP.md)
at 7c94004 with clean local 5ba8ab7. Both files match. Retain the single
stationary Bus, silent binding and reverse shutdown. Adapt three-bit
claims to full ROMs, and per-wire high holds to the shared backend
interlock per [consumer admission](../consumer-integration.md#bounded-operations)
and [checked callbacks](../architecture.md#checked-callbacks).
The [parity rows](../peer-api.md#lifecycle-transport-and-identity)
remain split with stages 9, 12 and 15. No timing constants or protocol
commands adopted from the sibling.

The [Bus API](../../include/OneWireEEPROM/Bus.h),
[session](../../src/Session.h) and [implementation](../../src/Bus.cpp)
deliver the host lifecycle path for R001, R006 and R012. Bus::recover
uses Session::openSession and finishSession around the stage 6
TransportCall. It confirms safe release and performs one reset.
The new [session_lifecycle](../../tests/test_session.cpp) suite runs
with the stage 7 bridge. Strict Release passed all six suites and the
ROM example. The first run exposed test assumptions about reusing a
released token, actual reset time and the quarantine after bad readback.
Cleared the released token for fresh acquisition, charged three ticks
per successful fake reset and asserted the quarantine event.

## Review

Independent reviews and final checks pending. Remote jobs unverified
under D052. Host evidence only.

## Next action

Finish local checks and review the integrated stage 8 diff.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"7": "9833fb793011951459204f876527a5d7db470a14"},
  "reopened": null,
  "evidence": [
    {"reference": "Stage 6 and 7 input fingerprints", "result": "PASS"},
    {"reference": "Initial strict Release, six host suites", "result": "PASS"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
