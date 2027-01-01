# Prompt 39 — Audit readiness of the initial memory driver

| Field | Value |
| --- | --- |
| Stage | 39 |
| Status | COMPLETE |
| Revision | efe2458799d22b1a3007e56eaef6e7fdc0c3b310 |
| Outputs | `baseline-review` |
| Checks | PASS |

## Evidence

**2027-01-01 · Partial product verdict.** The local audit is complete. The
two original profiles have reproducible host evidence at the report
revision. Withhold release readiness. Neither firmware review accepts a
row yet, CI is deferred under D052 and no bench or independent reader
result is available.

Later on 2027-01-01 [36](prompt_36.md) and [37](prompt_37.md) accepted
56 and 16 read rows at their producer revisions. The programming rows
stay rejected. The statements below keep the state at this review.

### Claim matrix

Standard speed, [DS2431 Rev 16 and original DS24B33 Rev 6](../first-profile-evidence.md#source-and-applicability).
Target counts are earlier linked routes per profile. No image equivalence
to this candidate has been established under D050.

| Part and operation | Implemented | Host tested | Target built | Measured | Reader tested |
| --- | --- | --- | --- | --- | --- |
| DS2431 A1, A2+, unmarked, inventory and ordinary read/verify (128 B) | Yes | `search`, `selection`, `ds2431_read`, `ds2431_evidence` | 14 IDF + 4 Arduino reads each | No | No |
| DS2431 control inspection | Yes | `ds2431_controls` | No separate row | No | No |
| DS2431 A1 and A2+ ordinary 8 B row edits | Yes | `ds2431_scratchpad`, `ds2431_program` | 4 IDF + 2 Arduino S3 hooks each | No | No |
| DS2431 A1 and A2+ protection, emulation, user bytes and copy lock | [Separate permit](prompt_20.md) | `ds2431_protection` | No dedicated route | No | No |
| DS2431 unmarked programming | Refused | `profiles`, `core_client` | None | No | No |
| DS24B33 inventory and ordinary read/verify (512 B) | Yes | `target`, `ds24b33_read`, `read_blocks` | 14 IDF + 4 Arduino reads | No | No |
| DS24B33 ordinary 32 B page edits | Yes | `ds24b33_scratchpad`, `ds24b33_program` | None, Q023 handoff unresolved | No | No |
| DS24B33 interrupted page recovery | Separate D036 operation | `ds24b33_recovery`, `owner_recovery` | None | No | No |

Both backend families delivered. Every structured key below matches its
producer, review scope and two corresponding CSV builds by setup and SHA.

- [31](prompt_31.md) · [48 links](idf-31.csv) at `fde20b8`, IDF 6.0.1/6.1.1
  S3, S2, P4 and 6.1.1 S31 only, default and PM. [36](prompt_36.md)
  PARTIAL, 0/56 reads and 0/8 programs accepted.
- [32](prompt_32.md) · [20 links](arduino-32.csv) at `2c77ef9`,
  pioarduino 55.03.311 S3/S2 packed basic and multi. [37](prompt_37.md)
  PARTIAL, 0/16 reads and 0/4 programs accepted.
- SDK owners must repeat structural checks and shell identity swaps,
  review timing, shutdown and reproducibility, and prove D023 power for
  S3. Other targets lack programming rows. Neither baseline includes overdrive.
- The fixes below change shared example and public transport code. Build
  one new image series on the final candidate before any firmware claim.

### Requirements and parity

Checked [R001–R014](../requirements.md) against the [portable evidence](prompt_26.md#requirements-and-remaining-gates),
the traces below and the [pinned matrix](../peer-api.md#source-key).
Read-only tree, declaration, command, test, tool and workflow comparisons
used A/E/M/T pins (97/186/62/75 files, 13/5/5/3 jobs). Later local heads
`beb82c6`, `c5e3f61`, `d0df5e5`, `04c73cd` were excluded. No matrix
additions, deletions or changes since 26. All 341 decisions retain owners
and cases (29 adopt, 289 adapt, 23 omit). Both reviews found commitments
without an implementation. They are delivered now (see the findings below),
and review 1 reconciled all 341 rows again at `eb12483`. Optional profiles,
including [42](prompt_42.md), and [simulated speed transitions](prompt_45.md)
stay outside this verdict.

| Matrix lines | Recheck and remaining scope |
| --- | --- |
| 258–302 (45) | R001–003, R009, R012. CRC/ROM, bounded search, claims, health, deadlines and power in [26](prompt_26.md#sibling-parity). Family alone grants no memory access. Optional integration stays with 64/65. |
| 319–360 (42) | R004–008. [Helper routes](prompt_34.md), `helperLimits`, `codecs`, `helperReads`, `helperWrites`, `typedEdit`, `longFill` and `helperMutationFailures` cover units, CRC32, outputs, skips and faults. See matrix above for special regions. |
| 375–389 (15) | R010, R012. [35](prompt_35.md#phase-d-comparison-on-2026-12-31) covers request IDs, bounds, stale results and reconciliation outside the core. |
| 395–417 (23) | Retain [all omissions](../peer-api.md#specific-omissions). E/M pointers and wrap lose explicit targeting. M sleep, wake and I²C speed codes have no baseline operation. E/M WP and ACK cannot prove storage or powered completion. A dumps, A/E confirmation alone and E/M unchecked writes violate disclosure, grant or verification rules. E/M implicit restore, relocated scratch, continuation after failure and embedded recovery lose authority or replay unresolved work. |
| 442–514, 523–542 (93) | [CLI](prompt_30.md), [runner](prompt_33.md) and host shell tests cover aliases, stepping, identity, diagnostics, denied and authorized maintenance. Firmware acceptance remains with 36/37. |
| 554–621 (68) | Fake faults, replay, guards and negative controls below. Flash tooling and physical soaks remain open. |
| 650–689, 701–715 (55) | R011, R013–014. [Template and distribution](../peer-api.md#template-distribution-and-release), [29](prompt_29.md) and workflow registration checked. Documentation, CI and release gates below. |

### One failed edit through three callers

Lost completion on DS2431 bytes 0–7 in disposable host probes. Each staged
once, released power, reported one possible copy and zero verified bytes.
No automatic retry. [Memory.cpp](../../src/Memory.cpp) routes `Driver::write`
and `writeOnce` through `runWrite`, `Session::writeRange`, `writeUnit` and
`stageAndCopy`. `finishSession` preserves cleanup separately.

- Direct `Mixed::write` with expected bytes used four F0 frames (control
  and data pairs), timed out and unlocked cleanly.
- [Console](../../examples/common/Console.cpp) manual `maintenance(true)`
  reached [stepJob](../../examples/common/Job.cpp) and conditional
  `writeOnce` under the borrowed lease. Same four frames. The retained
  backup and failed step barred the second unit and restore.
- Extracted [Owner::before](../../examples/owner/Maintenance.cpp) with
  `Fixture(0)`, byte 0 and `Incident::Lost` counted 36/40/44/44 frames
  at reserve, driver entry, copy and return. After durable reservation
  it rechecked controls and used `verifyOnce` on the saved unit. The driver
  still needs its own final control and D045 data pairs. No extra readback
  after loss. One unresolved debit remained pending.

On success only changed units add the driver's verification pair. Page
and final image checks protect publication. [Owner cases](prompt_35.md#phase-c-independent-review)
cover synchronous borrowed raw reads across boundaries, two full captures,
one unit per admitted step, stale local/remote delivery, single take,
rollback and quarantine. A matching reread cannot close missing completion.
No private driver headers, SDK or TEDS imports in these clients.

### Findings and fixes

Two independent reviews of `abd3823` found no defect in the driver's memory
paths. All findings concern the shared simulator, the example console and
owners, or the bench runner. Each was reproduced, fixed with a regression
test and retested by its reviewer.

| Commit | Correction |
| --- | --- |
| `eb12483` | Public `checkControlReply` and `checkOwner` reject malformed control replies and stop before selection once authority is lost. The simulator no longer loses the seventeenth DS2431 update. Added the missing neutral probe, unit query, callback budget and idle statistics commands, and an authorized fill in the offline timeout sweep. |
| `53ad797`, `e8afe01` | A disputed reservation stays held for recovery. Live checks count toward the callback bound. A console `set` or `timeout` cannot rebind a replaced connection. |
| `7bf993a` | Unexplained power and a key left by a failed acquisition survive rollback. A failed release quarantines the master. |
| `efe2458` | Unexplained power is quarantined before a stale return. A fresh owner check precedes selection. A clock that steps back is a timeout. Release reports a lost generation or route. |

`disputedLease`, `leaseBounds`, `leaseEvidence` and `staleReconfiguration`
in [test_console.cpp](../../tests/test_console.cpp) fail on the code before
each fix. No command to a chip, CRC, geometry or programming hold changed.

### Local reproduction

All results at the report revision unless another one is named.

- Windows, Python 3.13.12, CMake 4.2.1, Ninja 1.13.2, MinGW GCC 15.2.
  Release with [strict native flags](../../.github/workflows/ci.yml), tests
  and examples. `python scripts/run_host_tests.py` passed 50/50 with the
  default profiles, 51/51 with DS28E07, 51/51 with simulated overdrive and
  52/52 with both. `check_console_replay.py` passed for each.
- Linux, GCC 13.3.0, address and undefined-behavior sanitizers. The host
  suite, the independent native client 4/4, `cross_profile --full`
  (94,591 ordinary and 5,574 diagnostic cases) and the console replay passed.
- Doxygen 1.13.2 with all negative controls. `test_check_idf.py`,
  `test_check_arduino.py`, `check_promptset.py`, `check_repository.py` and
  `git diff --check` passed. No SDK run at this revision.
- At `abd3823`, fresh-process comparisons of all console commands and
  aliases passed. Changing the first expected DS2431 write CRC byte 49h to
  48h in a copy failed as expected (13,297 failures). `crossingEdit` loses
  the second completion at 31/32, retaining one verified byte and both debits.
- At `eb12483` a reviewer failed each of 23,409 transport events once. No
  duplicate acquisition, selection, stage, copy, debit or unlock.

### Consumer release candidate checklist

[OneWireEEPROM](../../library.json) 0.1.0-dev.1, MIT, [default sources](../../cmake/OneWireEEPROMSources.cmake).
PlatformIO 6.1.19 offline packer, `python scripts/check_package.py P --offline --candidate SHA`
at the report SHA. The [35](prompt_35.md) archive predates the fixes above
and no longer matches. Refresh it from the final candidate before release.

| HEAD payload | Members SHA-256 | Contents SHA-256 |
| --- | --- | --- |
| Consumer (82) | `5a1fd8ba647c56466a3409692f3a767396f9b0db98d025af051422a9a119a1c1` | `b1e92b8acf65d2d2ccccb185907efe3d9622838614ffd6d29768bcc69eeb9c7f` |
| Native support (13) | `1dfe8b5e702993f120053bc52992261f28f187b3225c9f6ef61b4b229cd4aefa` | `95e282c042320ea596339267ed4a2dab9596f09255954a4cfd42efc813d368cc` |

Every step of `python scripts/test_distribution.py P --candidate-pack PACK`
passed at the report revision with PlatformIO 6.1.19 offline. A first run
stopped at the candidate steps on a package made without `--candidate`.
Those and the later steps then ran on the archives above. They cover direct,
composed, relocated and single-provider clients, the packaged owner and
console, version and conflict refusals, and packaging drift. At `abd3823`
two crossed revisions stopped at the version check with zero bus traffic.
No online manifest validation.

Hand all [consumer rows](../consumer-integration.md#release-candidate-checklist)
to 60–62. [Comparison pins](prompt_35.md#consumer-comparison) establish
no downstream adoption. TEDS `b4ef8dcf364088f1d353530f66a6d3352cd159ad`
is the callback reference only. No tested adapter revision was supplied.

| Owner | Delivered locally | Open check |
| --- | --- | --- |
| TEDS host | Read callback and fake edits | Test both originals, replacements, per-ROM reads and powered writes with one pinned provider. DS2430A remains separate. |
| TEDS bench | Simulated traces only | Match tag to host SHA, test both classes, node loss, permitted scratch recovery and independent readers. |
| SensorCore port | Read-only owner, contention and cancellation | Pin tag, board and backend, test port and power lifetime. |
| SensorCore discovery | Generation rejection | Match tagged adapter and provider, test selected/omitted products and acquisition load. |
| SensorCore provisioning | Simulated maintenance and interruption | Resolve layout, enrollment and permissions, verify board power, protection and editor round trips. |
| FieldCore | Package controls | Pin manifest and test generated builds with/without binding, reads and allowed writes. |
| MachineCore | Stale remote results rejected | Pin local backend, bound maintenance outside control deadlines and verify remote freshness. |

## Review

Reread [39](../prompts/39_baseline-review.md) against the integrated tree.
Two reviewers, independent of the authors and of each other, worked on
`abd3823` and retested every fix through the report revision.

- Review 1, source and requirements. R001–R013 passed at `abd3823`. R014
  failed on two parity gaps and a simulator defect. After four focused
  retests it accepts the software baseline at the report revision with no
  open finding.
- Review 2, implementation and consumers. The direct driver passed at
  `abd3823`. Lease handling in both example routes and the missing probe
  failed. After four focused retests it accepts both original parts at the
  report revision. One observation remains. On unexplained power the example
  helper returns `Busy` where the driver returns `PowerUnavailable`. Both
  quarantine the master.

## Next action

Complete [36](prompt_36.md) and [37](prompt_37.md), then build one new
image series. Bench owners 55/66 prepare and rehearse, 67 runs
authorized observation (56), programming (57), extensions (58) and review
(59). Documentation owner 60 must reconcile qualification and the stale
[architecture overview](../architecture.md) with the shipped adapters.

CI owners 38/61 · NOT RUN under D052 for `native`, `native-debug`,
`sanitizer`, `runner`, `doxygen`, `package`, `package-windows` and every
`idf` and `arduino` variant below. After restoration at 67 verify the exact
candidate, archives and reviewed images. Final audit 62 must refresh each
claim and require 54 for extensions. Only the owner may authorize a tag
or publication. Recheck release commits, tag SHA and tag CI.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {
    "34": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "35": "2c77ef9917e35a75dc36f2195a11adfbd123790b"
  },
  "reopened": null,
  "evidence": [
    {
      "reference": "Strict Release host suites 50/50, 51/51, 51/51 and 52/52 with console replay in four configurations at the report revision",
      "result": "PASS"
    },
    {
      "reference": "Linux address and undefined-behavior sanitizer suites, native client 4/4, full cross_profile sweep and Doxygen 1.13.2 at the report revision",
      "result": "PASS"
    },
    {
      "reference": "Offline candidate package with 82 consumer and 13 support members and test_distribution.py at the report revision",
      "result": "PASS"
    },
    {
      "reference": "Two independent stage 39 reviews of abd3823, all findings fixed and retested through the report revision, 341 parity dispositions reconciled",
      "result": "PASS"
    },
    {
      "reference": "Exact candidate CI deferred under D052, SDK builds of this revision, SDK acceptance and physical evidence outstanding",
      "result": "NOT RUN"
    }
  ],
  "scope": {
    "31:idf601-s3-default/ds2431.a1/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s3-default/ds2431.a1/standard/program": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s3-default/ds2431.a2plus/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s3-default/ds2431.a2plus/standard/program": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s3-default/ds2431.unmarked/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s3-default/ds24b33/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s3-pm/ds2431.a1/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s3-pm/ds2431.a1/standard/program": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s3-pm/ds2431.a2plus/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s3-pm/ds2431.a2plus/standard/program": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s3-pm/ds2431.unmarked/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s3-pm/ds24b33/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s2-default/ds2431.a1/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s2-default/ds2431.a2plus/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s2-default/ds2431.unmarked/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s2-default/ds24b33/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s2-pm/ds2431.a1/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s2-pm/ds2431.a2plus/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s2-pm/ds2431.unmarked/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-s2-pm/ds24b33/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-p4-default/ds2431.a1/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-p4-default/ds2431.a2plus/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-p4-default/ds2431.unmarked/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-p4-default/ds24b33/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-p4-pm/ds2431.a1/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-p4-pm/ds2431.a2plus/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-p4-pm/ds2431.unmarked/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf601-p4-pm/ds24b33/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s3-default/ds2431.a1/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s3-default/ds2431.a1/standard/program": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s3-default/ds2431.a2plus/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s3-default/ds2431.a2plus/standard/program": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s3-default/ds2431.unmarked/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s3-default/ds24b33/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s3-pm/ds2431.a1/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s3-pm/ds2431.a1/standard/program": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s3-pm/ds2431.a2plus/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s3-pm/ds2431.a2plus/standard/program": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s3-pm/ds2431.unmarked/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s3-pm/ds24b33/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s2-default/ds2431.a1/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s2-default/ds2431.a2plus/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s2-default/ds2431.unmarked/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s2-default/ds24b33/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s2-pm/ds2431.a1/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s2-pm/ds2431.a2plus/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s2-pm/ds2431.unmarked/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s2-pm/ds24b33/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-p4-default/ds2431.a1/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-p4-default/ds2431.a2plus/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-p4-default/ds2431.unmarked/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-p4-default/ds24b33/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-p4-pm/ds2431.a1/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-p4-pm/ds2431.a2plus/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-p4-pm/ds2431.unmarked/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-p4-pm/ds24b33/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s31-default/ds2431.a1/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s31-default/ds2431.a2plus/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s31-default/ds2431.unmarked/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s31-default/ds24b33/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s31-pm/ds2431.a1/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s31-pm/ds2431.a2plus/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s31-pm/ds2431.unmarked/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "31:idf611-s31-pm/ds24b33/standard/read": "fde20b89178c012c05b583103718d0aa09af58c9",
    "32:arduino-s3-basic/ds2431.a1/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s3-basic/ds2431.a1/standard/program": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s3-basic/ds2431.a2plus/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s3-basic/ds2431.a2plus/standard/program": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s3-basic/ds2431.unmarked/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s3-basic/ds24b33/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s3-multi/ds2431.a1/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s3-multi/ds2431.a1/standard/program": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s3-multi/ds2431.a2plus/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s3-multi/ds2431.a2plus/standard/program": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s3-multi/ds2431.unmarked/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s3-multi/ds24b33/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s2-basic/ds2431.a1/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s2-basic/ds2431.a2plus/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s2-basic/ds2431.unmarked/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s2-basic/ds24b33/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s2-multi/ds2431.a1/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s2-multi/ds2431.a2plus/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s2-multi/ds2431.unmarked/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b",
    "32:arduino-s2-multi/ds24b33/standard/read": "2c77ef9917e35a75dc36f2195a11adfbd123790b"
  },
  "archive": null,
  "ci": {},
  "verdict": "partial"
}
~~~
