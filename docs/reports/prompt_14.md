# Prompt 14 — Encode exact DS2431 and original DS24B33 profiles

| Field | Value |
| --- | --- |
| Stage | 14 |
| Status | PARTIAL |
| Revision | d8edb5bf6a5c940e08b5577abe953de2c3eb803d |
| Outputs | `exact-profiles` |
| Checks | PASS |

## Evidence

Started on clean synchronized main at d8edb5b on 2026-12-26. Opened
[stage 13](prompt_13.md), its prompt, [master comparison](../master-conformance.md),
transport, search and conformance cases at ab4c3ab. Only checkpoint
documentation changed before this work. No alternative inputs.

Compared [stage 3](../first-profile-evidence.md), the [profile contract](../device-profile-contract.md)
and [collision list](../device-support.md) with ADI DS2431 Rev 16 and
DS24B33 Rev 6 [source:DS2431] [source:DS24B33]. The working diff adds
[Profile.h](../../include/OneWireEEPROM/Profile.h) and
[Memory.h](../../include/OneWireEEPROM/Memory.h). No memory commands.

The first checkpoint covers resolveProfile, fitsProfile and scratchpadFrame
in [Profile.cpp](../../src/Profile.cpp). The frame check uses nextUnit and
checkRange in [Memory.cpp](../../src/Memory.cpp). The profiles and units
suites exercise 21,728 scratchpad candidates and 418,752 first slices.
The strict Release build ran all 20 suites and the example. Doxygen
1.13.2 checked nine headers. The isolated PlatformIO 6.1.19 client
passed. Prompt and repository checks passed. Remote CI deferred under D052.

## Review

Checked silicon rows and geometry against the stage 3 vectors. Integrated
admission and independent review remain open.

## Next action

Finish passive bounds, grant and evidence checks before the stage 15 handoff.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"13": "ab4c3ab3bbcd4c41275c2daa13b334b6183a016c"},
  "reopened": null,
  "evidence": [{"reference": "Reviewed stage 13 handoff at ab4c3ab", "result": "PASS"}],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
