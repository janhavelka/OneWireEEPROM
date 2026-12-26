# Prompt 10 — Enumerate multidrop ROMs with bounded search

| Field | Value |
| --- | --- |
| Stage | 10 |
| Status | PARTIAL |
| Revision | 69776efe9a2b7f7f5922ab3952318eb56868653a |
| Outputs | `rom-search` |
| Checks | PASS |

## Evidence

Started on clean main at 69776ef on 2026-12-26, synchronized with
origin/main. Checked [stage 9](prompt_9.md) against 3c2147e. Only its
checkpoint documents changed. No alternative input.

Reviewed [AN187 v1.1](https://www.analog.com/en/resources/app-notes/1wire-search-algorithm.html)
[source:ADI-AN187], 16 May 2003 correction to F0h, Tables 1–3 and
First/Next. Checked Search ROM and Fig. 9a in the stage 3
[DS2431 Rev 16 pp. 13–14 and DS24B33 Rev 6 pp. 14, 16](../first-profile-evidence.md).
The [bridge contract](../prompts/ENGINEERING.md#master-conformance)
agrees with DS2482-100 Rev 11 pp. 8, 14 and 21 on the second sample,
the direction slot after 11 and completion polling.

The working diff adds [Bus::search and estimateSearch](../../include/OneWireEEPROM/Bus.h)
and [Session::searchPass](../../src/Search.cpp). Reused `resetLine`,
`transferBlock` and `TransportCall::triplet`. The [search vectors](../../tests/test_search.cpp)
cover the wire order, capacity, duplicate responders, CRC failures and
the 1 and 64 boundaries. [RomId.cpp](../../src/RomId.cpp) still uses
the existing [CRC](../../include/OneWireEEPROM/Crc.h) over seven bytes.
An all-zero path can pass that check and still fails discovery.

Initial local checks on Windows used GCC 15.1.0, CMake 4.0.1, Ninja
1.12.1 and Python 3.12.10. Strict Release and analysis Debug each
passed 11/11 and the example. PlatformIO 6.1.19 matched 22 members
and the packed client passed. Doxygen 1.13.2 checked seven public
headers and 350 declarations. Repository, promptset and 269 regression
cases passed. MinGW lacks libasan and libubsan. Remote CI deferred
under D052.

## Review

Compared the input implementation, original reset and transfer tests,
and new caller. Independent integrated reviews pending.

## Next action

Finish fault injection, topology and ownership tests. Review the
integrated changes and repeat verification at the candidate revision.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"9": "3c2147e370ca91a0cf1e750d473756dd7f335340"},
  "reopened": null,
  "evidence": [
    {"reference": "Stage 9 implementation and tests at 3c2147e", "result": "PASS"},
    {"reference": "Initial strict Release, 11 host suites and ROM example", "result": "PASS"},
    {"reference": "PlatformIO, packed client and Doxygen", "result": "PASS"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
