# Prompt 13 — Audit transport, discovery and power handling

| Field | Value |
| --- | --- |
| Stage | 13 |
| Status | COMPLETE |
| Revision | b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f |
| Outputs | `audit-bus` |
| Checks | PASS |

## Evidence

### Reopened and restored on 2026-12-31

The descriptor lifetime guard and responder changes reopened the bus audit.
waveforms, sampleUncertainty, sdkWaits and returnedStorage exercise timing,
lock and late-access refusals. The fake mutations, interrupted search and
autonomous power cases recheck extra transfers, loss, duplicate release and
truncated holds.

Previous checkpoint 526cc25ca2d3f7717a848d3baf7096d27de19a32 used 5 at
526cc25, 6 at 526cc25, 7 at 526cc25, 8 at 526cc25, 9 at 526cc25, 10 at
526cc25, 11 at 526cc25, 12 at 526cc25.

At b4bd0e9 the lead's strict Windows GCC 15.2 Release suite passed 49/49
including `master_conformance`, `search_conformance`, `transport_contract`,
`power`. See [shared verification](prompt_6.md#shared-verification) for
Debug and source equivalence.

### History at 2026-12-26 (526cc25)

Reopened 2026-12-26 during the review of stages 13 and 14 at 2c74a01.
Prior acceptance at 37d4639 is retained below.
Recheck the shared callbacks, the independent final-slot trace and
clock bounds on wait and storage evidence.
Revalidated at 526cc25 in the [integrated checks](prompt_14.md#integrated-recheck).
Passed `master_conformance`, `search_conformance`, `transport_contract`.
The [independent reviews](#review) rechecked the
shared transport and simulator changes. The product verdict remains partial.

Reopened 2026-12-26 during the review of stages 11 and 12 at a201a2d.
Prior acceptance at 0a71cd1 is retained below.
The bus audit covers these callbacks, the fake and session cleanup.
Revalidated at 37d4639 in the [integrated checks](prompt_12.md#integrated-recheck).
Passed `master_conformance`, `search_conformance`, `transport_contract`.
The two [independent reviews](prompt_12.md#review) rechecked the
shared transport and simulator changes. The product verdict remains partial.

Reopened 2026-12-26 during the review of stages 9 and 10 at 7935aca.
Prior acceptance at ab4c3ab is retained below.
The audit covers both the worksheet and the shared search path.
Revalidated at 0a71cd1 in the [integrated checks](prompt_10.md#integrated-recheck).
Passed `master_conformance`, `search_conformance`, `transport_contract`.
The host audit passes. The product verdict remains partial.

Started on clean synchronized main at 577b30f on 2026-12-26. Opened
the stage 5–12 prompts, reports, implementations and tests at the
original revisions listed here. Reopened stages 6–12 and this review
for the shared transport repair. The ledger below applies to ab4c3ab,
the clean integrated revision used to revalidate all seven handoffs.
Stage 5 behavior and evidence remain current. No alternative inputs.

| Producer | Original revision | Current path and repeat check |
| --- | --- | --- |
| [5](prompt_5.md) | 74d8a24 | [Types.cpp](../../src/Types.cpp) adds transfer counts to the original status and unit accounting. `status_results` and `power` check a single debit for a possible trigger and none for a proven refusal. |
| [6](prompt_6.md) | 93f1d90 | [Transport.cpp](../../src/Transport.cpp) now also handles envelopes, required ROM and timed power. `transport_contract` checks matching evidence and safe cleanup. |
| [7](prompt_7.md) | 9833fb7 | [FakeBus.cpp](../../tests/support/FakeBus.cpp) gained timing, Match ROM and cutoff evidence. Compare `fake_bus` with independent scripted traces below. |
| [8](prompt_8.md) | dd59cb3 | [Bus.cpp](../../src/Bus.cpp) integrates reset, claims and powered sessions. `session_lifecycle` covers both lease types and explicit recovery. |
| [9](prompt_9.md) | 3c2147e | [LineWorksheet.h](../../tests/support/LineWorksheet.h) and [LineTiming.h](../../tests/support/LineTiming.h) feed [LineEnvelope](../../include/OneWireEEPROM/Transport.h). Repeat `worksheet`, `timing`, `reset` and `transfers`. |
| [10](prompt_10.md) | 7b259db | [Search.cpp](../../src/Search.cpp) shares searchPass with target verification. `search` and `search_conformance` cover branch choice and interruption. |
| [11](prompt_11.md) | d22c847 | `target` and `selection` check full ROM participation, Match and owner assurance through cleanup. Stage 12 added authorization under that session. |
| [12](prompt_12.md) | 1c53077 | No subsequent source changes before this audit. `copy_limits`, `power_timer` and `power` check timing, timer independence, faults and recovery. |

### audit-bus handoff

The [master comparison](../master-conformance.md) records source editions,
pages, seven master candidates, the two checks and the callback and
ownership traces for [stage 63](../prompts/63_master-mapping.md).
Checked the [stage 3 evidence](../first-profile-evidence.md) against
DS2431 Rev 16 and original DS24B33 Rev 6, AN187 v1.1 and AN4255
[source:DS2431] [source:DS24B33] [source:ADI-AN187] [source:ADI-AN4255].
Reread [requirements](../requirements.md), [architecture](../architecture.md)
and [test provenance](../../tests/README.md#master-conformance).
This audit covers the transport portions of R001, R002, R006–R009
and R012. It authorizes no chip commands.

- [search_conformance](../../tests/test_search_conformance.cpp) uses
  literal D and B ROMs with a single split at bit 2. FIRST takes zero
  to D. NEXT takes one to B. Targeting follows the requested bit.
  `Replay::next` compares every callback and budget across wrap.
  Both callers use `resetLine`, `sendRomFrame`, `transferBlock` and
  `TransportCall::searchBit`. Removal after the split gives 11 on
  software and 111 on the bridge. Neither stores an observation.
  An extra write and second unlock are rejected in `rejectExtras`.
- Interrupt the bit 2 direction. Both callers retain Transport −31 in
  Select, index 0 on slots or 2 on a triplet, one transmitted byte
  and one release. Acquire 10, reset 1100, F0h 600 and six slots of
  75 consume 2160 µs. The four one-pass budgets at 1200 µs per callback
  leave 241440 µs on slots, 233040 with TX block only, 87840 with
  triplet only and 79440 with both at unlock.
- [poweredTrace](../../tests/test_transport.cpp) checks the selected
  final zero independently of FakeBus. From release of the 62 µs low,
  add 1 µs latest edge, 5 µs offset and 10000 µs duration, then 5 µs
  recovery. A 10005 µs hold is short. Preserve cancellation as primary,
  record failed cleanup separately, charge Possible and bar unlock.
  [power_timer](../../tests/test_power_timer.cpp) rejects armed reset
  and peer channel switch. `descriptors` rejects host-only termination.
- [master_conformance](../../tests/test_master_conformance.cpp) and
  [MasterConformance.h](../../tests/support/MasterConformance.h) supply
  the two independent checks. `queuedReads` injects cancellation and
  timeout at each sequential wait. A 32 µs callback includes two
  separately rounded queue waits and 8 µs for abort, quiescence and
  release. Reject a one-tick overrun, indefinite lock and late access
  to returned storage. No dangling pointer is dereferenced.

### Capability ledger

The following rows use the Windows x64 GCC 15.1.0 host configuration
below, with no board, firmware or electrical equipment. Each result
applies separately to Release and analysis Debug. Synthetic fixtures
use [TestLine.h](../../tests/support/TestLine.h) with standard timing.
The [ledger](../prompts/ASSURANCE.md#capability-ledger) stops at
**code path bounded** for these test operations.

| Silicon timing row | Operation | Backend and electrical fixture | Evidence |
| --- | --- | --- | --- |
| DS2431 Rev 16 A1 | Read slot | Scripted Probe, testLine | qualifiedCallbacks and sampleUncertainty |
| DS2431 Rev 16 A2+ | Read slot | Scripted Probe, testLine | Same standard read limits |
| Original DS24B33 Rev 6 | Read slot | Scripted Replay, searchLine | D and B mixed inventory and target |
| DS2431 Rev 16 A1 | Timed final zero | FakeBus continuous, copyLine at 3.3 V and 625 Ω | copy_limits, 12505 µs ideal |
| DS2431 Rev 16 A2+ | Timed final zero | Probe switched, copyLine at 3.3 V and 300 Ω | poweredTrace, 10006 µs hold |
| Original DS24B33 Rev 6 | Timed final zero | FakeBus continuous, copyLine at 3.4 V and 300 Ω | copy_limits, 5000 µs ideal |
| Original DS24B33 Rev 6 | Timed final zero | FakeBus continuous, 3.3 V and 300 Ω | Refused at 2.7 V under 2 mA |

Real masters remain unavailable for reads and copies. D051 withholds
switched original B at both speeds and switched overdrive D. Overdrive
and the 3 µs switched zero-offset experiment are synthetic only.
Discovery and selection cannot prove physical uniqueness or authorize
memory access without exact profile and owner evidence.

### Ownership and portability

The public headers and core use C++17 without framework types, allocation
or exception requirements, hidden tasks, board pins or process-wide bus
state. The caller serializes access and owns the job and buffers.
`Session` opens and closes once. `checkpoint` observes one master
generation and one assist state. `budget` applies `remaining` to the
original job and this call. No independent production copy of the
deadline, generation or power state logic was found. Test clocks and
scripted expectations are separate observations.

Compared the [peer matrix](../peer-api.md) with pinned AT21CS11
7c940041 Bus.h, 24Cxx 104dd7e3 Config.h and MB85RC af1aba71 Config.h.
Clean local tips were 5ba8ab7c, d298f177 and 3c8cad61. Preserve borrowed
ownership and terminal buffers. Full ROM claims replace address masks.
There is no I²C ACK polling, FRAM write assumption or elapsed-time
clearance of a failed power release.

### Checks

Initial 16-suite baseline passed. The integrated diff over 577b30f
passed 18/18 in fresh strict Release and analysis Debug. Repeated the
checks in new directories under `build/p13/accepted` on clean ab4c3ab.
Used Windows, Python 3.12.10, CMake 4.0.1, Ninja 1.12.1 and GCC 15.1.0.

- PASS for `cmake -G Ninja -S . -B <dir>` with tests and examples on,
  C++17 without extensions, [workflow flags](../../.github/workflows/ci.yml)
  including no exceptions or RTTI and `-fanalyzer` on Debug.
  `cmake --build <dir> --parallel 3` and
  `python -B scripts/run_host_tests.py <dir> -C <config>` passed
  18/18 in each configuration. Both ROM examples reported a valid
  family 02 CRC.
- PASS for `python -B scripts/check_package.py <dir>/package` with
  PlatformIO 6.1.19. Independently compared the 22 extracted paths
  and every byte with Git at ab4c3ab. The standalone Release client
  passed 1/1 with `ctest --test-dir <dir>/packed -C Release --output-on-failure --no-tests=error`.
  The packed example passed.
- PASS for `python -B scripts/check_doxygen.py` in a fresh input copy.
  Doxygen 1.13.2 verified seven headers, 387 declarations, both links
  and nine negative cases. PASS for `python -B scripts/check_repository.py`,
  `python -B scripts/check_promptset.py --next`, `git diff --check`,
  `git diff --cached --check` and `python -B scripts/test_check_promptset.py`
  with registration, package, sources and 269 prompt cases.
- Local sanitizer configuration BLOCKED. MinGW failed to link libasan
  and libubsan. Repeat the workflow sanitizer commands on Linux with
  those runtimes. Remote native, native-debug, sanitizer, package and
  doxygen jobs NOT RUN under D052.

## Review

2026-12-31. Two independent concurrent reviewers passed the full
bus prompt against fef1e23..b4bd0e9 and the supplied native results.
These were separate bus reviews during restoration, independent of
the two broader reviews used for 21, 25 and 26.

- Source and requirements reconstructed the AN187 bit 2 split, 2D
  then 23, and the DS2431 A2 rise allowance. A 10,005 us hold from
  release with 1 us rise falls short. Cancellation still drains.
- Implementation and consumer traced search and targeting through
  Session::searchPass and TransportCall::searchBit. Interrupted direction
  retains the first error and releases once. The powered eighth bit
  quarantines uncertain ownership. Named descriptors remain valid.

No new findings. Both used the lead runs. Neither measured a bus.

### History at 2026-12-26 (526cc25)

### 2026-12-26 independent audit

Reread both original prompts and the changes from 577b30f to d8edb5b
and d8edb5b to 63c0a8b against clean 2c74a01. Concurrent reviews
covered source requirements and client behavior separately. Rechecked
the pinned sibling headers, stage 3 timing notes and both original
datasheets. The [master mapping](../master-conformance.md) and the
[capability ledger](#capability-ledger) remain host evidence only.

- The source replay selected 2Dh then 23h at the bit-2 fork. Failing
  that direction produced the same first error and 2128 µs elapsed
  on inventory and targeting. The separate consumer trace and
  `search_conformance` checked basic and accelerated budgets, lost
  responders, unexpected calls and duplicate unlock. The independent
  A1 replay drained once on cancellation and retained the lease on a
  short hold. For A2+, `poweredTrace` now releases at 61 µs. Its
  1 µs rise completes the 62 µs effective low. The release timer
  still needs 10006 µs plus 5 µs recovery.
- Both reviewers found an unexplained hold could vanish before
  cleanup. `unsafeOpen` now covers acquired and borrowed admission,
  refused acquisition, recovery and peer ownership. `TransportCall`
  preserves the first error, latches unsafe power on the matching
  master and requires explicit recovery. A pre-dispatch refusal on
  a quarantined loan leaves driver health unchanged.
- The consumer replay lost authority at unlock. `read_blocks` retains
  two received bytes and clears credit on source loss. A generic
  transport failure preserves the checked prefix. `FakeBus` can now
  report the callback cause independently of passive snapshots.
- The conformance helpers accepted a reversed tick with UINT32_MAX
  bounds. Both now use `remaining` to validate the two clock limits.
  The source review also found conflicting copy limits, covered by
  the [profile review](prompt_14.md#review).

Reproduced failures before 36df6c1. The client recheck there exposed
simultaneous stale generation or missing loan and active power, plus
lost authority hidden by a malformed reply. The corresponding fixes at
0b135fe preserve StaleBinding, Busy or Protocol while preventing
unsafe reuse and invalidating prior read credit. The stale-generation
probe now sees only quarantine before recovery, down from 69 callbacks
including reset. A malformed fourth frame also invalidates the first
row in `ds2431_evidence`.

A new pair of concurrent reviews at 0b135fe found two more paths.
A refused recovery lock could clear an earlier Uncertain observation,
and an unreserved hold seen at preflight or teardown could be lost.
Reproduced both before c84198c. Now `open` preserves both observations
around lock acquisition. Live access checks, bind and shutdown share
`inspectIdleMaster`. It can quarantine the unreserved backend without
wire traffic. `refusedRecovery` includes the healthy refusal control.
`unreservedPower` verifies neutral health, blocked probes, repeated
shutdown refusal and explicit recovery. The independent preflight
replay went from 140 callbacks and one F0 frame to one quarantine
and zero frames. See the [final checks](prompt_14.md#integrated-recheck).

At c84198c, the source reviewer independently checked the sustained
and transient voltage limits for each device and the latch at bind.
The client reviewer also observed an intermittent competing key during
a refused recovery. That snapshot could erase the original uncertainty.
Reproduced the ordinary reset before the fix. At 526cc25 the original
hold survives a competing snapshot and `finish` checks current
ownership. The rebuilt client blocked resets for no peer, a transient
peer and a persistent peer. The persistent peer kept its reservation.
An independent review of the final change confirmed the ownership
guard and refusal tests. No host software blocker remains in this scope.

Reread the [full prompt](../prompts/13_audit-bus.md). Two independent
reviewers started concurrently on clean 577b30f. Each derived separate
expectations and ran direct callbacks without the simulator. Reproduced
all four findings before fixing them.

| Scope | Failure at 577b30f | Repair and regression |
| --- | --- | --- |
| Source and requirements | Raw callbacks admitted a different or invalid copy speed. | `interval` now requires matching supply speed on both paths. `electrical` rejects all three mismatches before acquisition. Use a continuous zero-offset overdrive control. |
| Source and requirements | Increasing receiver uncertainty made a rejected sample pass. | `validateWorksheet` reserves the upper required margin. `sampleUncertainty` tests both sample types at the limit and 1 ns beyond. |
| Source and requirements | A 75 µs slot sampled low at 12 could claim idle since 11. | `command` uses the earliest low sample as a lower bound before idle. `qualifiedCallbacks` tests bits and final bytes. Never inspect failed block data. |
| Implementation and consumer | An unexpected Armed, Active or Uncertain snapshot followed by Off could permit reuse. | `checkpoint` retains the unsafe state through finish. `unexpectedAssist` verifies no unlock and explicit recovery on both lease paths. |

Both independent reruns passed on Transport.cpp 7953f89, Transport.h
c4bc2c6, test_transport.cpp 36dec3b and LineWorksheet.h 5e4eb47.
Both ran fresh strict Release 18/18. The source review matched 264816
timing cases, including 208740 refusals, 24 search and 24 power cases.
The consumer review passed 150 cases covering six unexpected assist
observations, 32 search comparisons, 16 powered cases, 64 idle and
sample cases, 12 speed variants and 20 margin boundaries. The additional
review probes ran in disposable local builds. No outstanding software
finding in this scope.

## Next action

Use the refreshed host handoff for stages 63 and 26. Hardware qualification
remains open.

### History at 2026-12-26 (526cc25)

[Stage 14](../prompts/14_exact-profiles.md) supplies the exact device
limits. Rerun the timing, search and power cases with those profiles.
Stage 63 owns the SDK source traces and complete mapping. Stages 31–32
and 36–37 must replay the cases per build. The native audit is complete.
The product verdict remains partial pending target, physical and
interoperability evidence. Implementation synchronized with origin/main.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {
    "5": "526cc25ca2d3f7717a848d3baf7096d27de19a32",
    "6": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f",
    "7": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f",
    "8": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f",
    "9": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f",
    "10": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f",
    "11": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f",
    "12": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"
  },
  "reopened": null,
  "evidence": [
    {"reference": "b4bd0e9 strict Release host 49/49 including master_conformance, search_conformance, transport_contract, power", "result": "PASS"},
    {"reference": "b4bd0e9 independent source and implementation rechecks of search, faults and power", "result": "PASS"},
    {"reference": "Independent rechecks of power and ownership through 526cc25", "result": "PASS"},
    {"reference": "Transient assist and ambiguous clock bounds at 2c74a01", "result": "FAIL"},
    {"reference": "2026-12-26 integrated retest at 526cc25 including master_conformance search_conformance transport_contract", "result": "PASS"},
    {"reference": "2026-12-26 integrated retest at 37d4639 including master_conformance search_conformance transport_contract", "result": "PASS"},
    {"reference": "2026-12-26 integrated retest at 0a71cd1 including master_conformance search_conformance transport_contract", "result": "PASS"},
    {"reference": "Speed mismatch and transient unexpected assist at 577b30f", "result": "FAIL"},
    {"reference": "Sample uncertainty and overlapping idle evidence at 577b30f", "result": "FAIL"},
    {"reference": "Two independent native reviews after repairs on Transport.cpp 7953f89", "result": "PASS"},
    {"reference": "Clean strict native, packed client, documentation and repository checks on ab4c3ab", "result": "PASS"},
    {"reference": "MinGW sanitizer configuration requires libasan and libubsan", "result": "BLOCKED"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": "partial"
}
~~~
