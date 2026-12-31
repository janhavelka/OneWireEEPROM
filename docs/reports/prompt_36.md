# Prompt 36 — Review ESP-IDF callback timing and shutdown

| Field | Value |
| --- | --- |
| Stage | 36 |
| Status | PARTIAL |
| Revision | 665eb926975dc2524957601f12a7c387b8228c9d |
| Outputs | `audit-idf` |
| Checks | FAIL |

## Evidence

Resumed the interrupted audit on 2026-12-31. Both interrupted work
checkpoints have the tree of `a302880`. The stage 31 inventory includes
56 read and eight program rows. Repacked the inspected revision for
offline SDK and controlled console checks in `build/q36`. All 48 builds
passed. A controlled replay of the packed app found a board lifetime
error after a successful shutdown. Neither target execution nor a
physical claim is implied.

## Review

Two independent reviews examined the IDF sources and firmware caller.
The first three polls after shutdown made six more calls to the retired
clock. Later diagnostic requests called the retired telemetry hook.
The working IDF shell now checks the bus binding before each call.
The new retiredBoard test passes both successful and failed platform
cleanup. The structural checker now validates CPU affinity, tick interrupt
selection and the effective optimization level. Seven new negative controls
failed before the change and passed afterwards. No physical access or
programming evidence. Hosted CI deferred under OWE-D052.

## Next action

Finish the SDK and shell checks, reconcile both reviews and record
the verdict for every row before passing evidence to the next owner.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {
    "31": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "33": "5100174a5af054fa447e8fb16d9a91f833258346"
  },
  "reopened": null,
  "evidence": [
    {
      "reference": "Local package at 665eb92 and offline consumer extraction with PlatformIO 6.1.19",
      "result": "PASS"
    }
  ],
  "scope": {
    "31:idf601-s3-default/ds2431.a1/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf601-s3-default/ds2431.a1/standard/program": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf601-s3-default/ds2431.a2plus/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf601-s3-default/ds2431.a2plus/standard/program": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf601-s3-default/ds2431.unmarked/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf601-s3-default/ds24b33/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf601-s3-pm/ds2431.a1/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf601-s3-pm/ds2431.a1/standard/program": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf601-s3-pm/ds2431.a2plus/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf601-s3-pm/ds2431.a2plus/standard/program": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf601-s3-pm/ds2431.unmarked/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf601-s3-pm/ds24b33/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf601-s2-default/ds2431.a1/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf601-s2-default/ds2431.a2plus/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf601-s2-default/ds2431.unmarked/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf601-s2-default/ds24b33/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf601-s2-pm/ds2431.a1/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf601-s2-pm/ds2431.a2plus/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf601-s2-pm/ds2431.unmarked/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf601-s2-pm/ds24b33/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf601-p4-default/ds2431.a1/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf601-p4-default/ds2431.a2plus/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf601-p4-default/ds2431.unmarked/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf601-p4-default/ds24b33/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf601-p4-pm/ds2431.a1/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf601-p4-pm/ds2431.a2plus/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf601-p4-pm/ds2431.unmarked/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf601-p4-pm/ds24b33/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-s3-default/ds2431.a1/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-s3-default/ds2431.a1/standard/program": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-s3-default/ds2431.a2plus/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-s3-default/ds2431.a2plus/standard/program": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-s3-default/ds2431.unmarked/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-s3-default/ds24b33/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-s3-pm/ds2431.a1/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-s3-pm/ds2431.a1/standard/program": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-s3-pm/ds2431.a2plus/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-s3-pm/ds2431.a2plus/standard/program": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-s3-pm/ds2431.unmarked/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-s3-pm/ds24b33/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-s2-default/ds2431.a1/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-s2-default/ds2431.a2plus/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-s2-default/ds2431.unmarked/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-s2-default/ds24b33/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-s2-pm/ds2431.a1/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-s2-pm/ds2431.a2plus/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-s2-pm/ds2431.unmarked/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-s2-pm/ds24b33/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-p4-default/ds2431.a1/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-p4-default/ds2431.a2plus/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-p4-default/ds2431.unmarked/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-p4-default/ds24b33/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-p4-pm/ds2431.a1/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-p4-pm/ds2431.a2plus/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-p4-pm/ds2431.unmarked/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-p4-pm/ds24b33/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-s31-default/ds2431.a1/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-s31-default/ds2431.a2plus/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-s31-default/ds2431.unmarked/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-s31-default/ds24b33/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-s31-pm/ds2431.a1/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-s31-pm/ds2431.a2plus/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-s31-pm/ds2431.unmarked/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7",
    "31:idf611-s31-pm/ds24b33/standard/read": "e7cdbd799d9504e8d0ab825873a7f96f5c7c10e7"
  },
  "accepted": [],
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
