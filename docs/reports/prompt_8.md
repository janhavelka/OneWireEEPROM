# Prompt 8 — Implement caller-owned bus sessions and teardown

| Field | Value |
| --- | --- |
| Stage | 8 |
| Status | COMPLETE |
| Revision | b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f |
| Outputs | `session-lifecycle` |
| Checks | PASS |

## Evidence

### Reopened and restored on 2026-12-31

The revised fake and borrowed descriptor feed session setup. claims,
generations, borrowing and releaseFaults still isolate buses, reject stale
ownership and keep one release per acquired lease, including failed unlock
recovery.

Previous checkpoint 526cc25ca2d3f7717a848d3baf7096d27de19a32 used 7 at
526cc25.

At b4bd0e9 the lead's strict Windows GCC 15.2 Release suite passed 49/49
including `session_lifecycle`. See [shared
verification](prompt_6.md#shared-verification) for Debug and source
equivalence.

### History at 2026-12-26 (526cc25)

Reopened 2026-12-26 during the review of stages 13 and 14 at 2c74a01.
Prior acceptance at 37d4639 is retained below.
Recheck reservation, borrowed setup and cleanup after interlock changes.
Revalidated at 526cc25 in the [integrated checks](prompt_14.md#integrated-recheck).
Passed `session_lifecycle`, `master_conformance`.

Reopened 2026-12-26 during the review of stages 11 and 12 at a201a2d.
Prior acceptance at ab4c3ab is retained below.
Lease return and recovery depend on the revised power checks.
Revalidated at 37d4639 in the [integrated checks](prompt_12.md#integrated-recheck).
Passed `session_lifecycle`, `master_conformance`.

Reopened 2026-12-26 during [stage 13](prompt_13.md) at 577b30f.
Previous acceptance at dd59cb3 is retained below.
Acquired and borrowed sessions depend on safe release.
Revalidated on ab4c3ab in the [clean native and consumer runs](prompt_13.md#checks).
`session_lifecycle` passed. Both lease types retained unsafe reservations
until explicit recovery and no foreign reservation was released.

Started at `a71d16d` on clean main. Resumed the interrupted checkpoint
`23fc8f6` manually. Verified main and origin/main at `dd59cb3` after repairs.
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

### Local acceptance on 2026-12-26

On Windows with Python 3.12.10, CMake 4.0.1, Ninja 1.12.1 and GCC 15.1.0,
used fresh directories under `build/p8-close`.

- Configured tests and examples with C++17 extensions off and the
  [strict workflow flags](../../.github/workflows/ci.yml). Ran
  `cmake --build <dir> --parallel 2`, `python -B scripts/run_host_tests.py <dir> -C <config>`
  and `rom_crc_example`. Release and Debug with `-fanalyzer` each passed
  6/6 and reported a valid family 02 ROM. Repeated on the pushed revision.
  `ar t` showed only Crc, RomId, Types, Transport and Bus in the core.
- `python -B scripts/check_package.py build/p8-close/package` passed the
  PlatformIO 6.1.19 CLI pack and all 21 member comparisons. Built only
  from the extracted archive with strict Release flags and examples.
  `ctest --test-dir build/p8-close/packed -C Release --output-on-failure --no-tests=error`
  passed packed_client 1/1 and the packed ROM example passed.
- `python -B scripts/check_doxygen.py` with Doxygen 1.13.2 on a fresh
  input copy passed seven headers, 291 declarations, both links and
  nine negative cases. Compared documentation inputs, scripts and all
  extracted members with the committed bytes.
- `python -B scripts/test_check_promptset.py` passed host registration,
  checkout, packaging, production and reference checks and 269 prompt
  cases. Ran `scripts/check_repository.py`, `scripts/check_promptset.py --next`
  and `git diff --check` including the full stage diff.
- Local sanitizer configuration blocked by missing MinGW libasan and
  libubsan. Repeat the workflow sanitizer build on Linux with both
  runtimes. Remote native, native-debug, sanitizer, package and doxygen
  jobs NOT RUN under D052. Host evidence only.

## Review

2026-12-31. Rechecked the full prompt against the revised inputs and the
cases above. The earlier evidence below remains specific to its original
revision.

### History at 2026-12-26 (526cc25)

Reread the [full prompt](../prompts/8_session-lifecycle.md) and reviewed
the integrated changes from `a71d16d`. Two independent reviewers checked
`23fc8f6` concurrently and repeated their probes on the repairs in `dd59cb3`.

- Binding and consumer review found that a stale replacement could clear
  the old claim. Reproduced in `binding`. `Bus::replace` now checks the
  incoming configuration against the passive owner snapshot before
  retiring slots. The old configuration can still be retired safely.
  `claims` covers failed moves, slot reuse and stale release. Recheck passed.
- Both reviewers reproduced callback reentry during `Session::current`.
  The lease reviewer also found that time spent in the owner query could
  hide a clock reversal. Reproduced both in `checkpoints`. The new private
  [TransportCall::checkSession](../../src/Transport.cpp) wraps the existing
  checkpoint in the transport guard and samples time on both sides.
  Nested reset and finish now return Busy. A reversed clock stops dispatch
  under acquired and borrowed leases. Both independent retests passed.
- `releaseFaults` checks failed unlock, retained recovery and possible
  copies. The independent probe preserved cancellation and cleanup errors
  across failed recovery and a subsequent safe retry. `generations` checks
  both channels after a bridge reset. A changed owner configuration during
  a lost release still requires [backend intervention](../architecture.md#session-ownership).
  No producer behavior changed. The original transport and fake clients pass.

## Next action

Use the refreshed host handoff for stage 9. Hardware qualification remains
open.

### History at 2026-12-26 (526cc25)

Stage 15 integrates claims and targeted driver recovery.
The [audit](prompt_13.md) closes the host review only.

### Previous handoff at dd59cb3

[Stage 9](../prompts/9_reset-slots.md) should route `Bus::recover` through
the envelope-checked reset on the same `Session`. Extend `Session::reset`
and reuse `openSession`, `finishSession`, `stamp` and `current`. Retest
both lease paths and the packed client. Stage 15 integrates real driver
claims and targeted recovery. No target, hardware or interoperability result.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"7": "b4bd0e9f1ad6269057181af49ab778d1cbbb7b3f"},
  "reopened": null,
  "evidence": [
    {"reference": "b4bd0e9 strict Release host 49/49 including session_lifecycle", "result": "PASS"},
    {"reference": "Teardown after transient power at 0b135fe and lost interlock under contention at c84198c", "result": "FAIL"},
    {"reference": "2026-12-26 integrated retest at 526cc25 including session_lifecycle master_conformance", "result": "PASS"},
    {"reference": "2026-12-26 integrated retest at 37d4639 including session_lifecycle master_conformance", "result": "PASS"},
    {"reference": "2026-12-26 stage 13 clean retest and independent checks at ab4c3ab", "result": "PASS"},
    {"reference": "Stage 6 and 7 input fingerprints", "result": "PASS"},
    {"reference": "Initial strict Release, six host suites", "result": "PASS"},
    {"reference": "Stale rebind, nested callbacks and clock reversal before repair", "result": "FAIL"},
    {"reference": "binding, checkpoints, releaseFaults and independent rechecks at dd59cb3", "result": "PASS"},
    {"reference": "Strict Release and analysis Debug, six host suites each and ROM examples", "result": "PASS"},
    {"reference": "PlatformIO CLI, isolated client, Doxygen and prompt regressions", "result": "PASS"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
