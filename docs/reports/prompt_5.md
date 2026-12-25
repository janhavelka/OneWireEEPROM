# Prompt 5 — Define synchronous status and memory results

| Field | Value |
| --- | --- |
| Stage | 5 |
| Status | PARTIAL |
| Revision | 5924fe8d031d7edce4f8bd10b672db9c8ac0e5ae |
| Outputs | `status-results` |
| Checks | PASS |

## Evidence

### 2026-12-25 · Phase b

Focused checks cover the working diff on the base above. The wrapper
verified main against origin/main. [Stage 4](prompt_4.md) supplied
`audit-foundations` at `93f5ec6` with eight passing acceptance checks.
Only its closing report, index and progress changed up to this base.
No alternative input. Rechecked the [producer prompt](../prompts/4_audit-foundations.md),
the two client traces, [profile contract](../device-profile-contract.md)
and [unit evidence rules](../prompts/EVIDENCE.md). The existing path is
src/RomId.cpp `romCrcValid` → src/Crc.cpp `crc8`. The offline example,
[fixed vectors](../../tests/test_crc_rom.cpp) and packed client use the
same umbrella. There was no prior status or result implementation.

### Source comparison and OWE-R014

Inspected Git objects read-only at the [source map pins](../prompts/SOURCE_MAP.md)
and compared local tracking refs. Used only the pinned objects for the
API comparison. No imported code, dependency or redistribution assumed.

- [A, E and M](../peer-api.md#source-key) at `7c94004`, `104dd7e`
  and `af1aba7`. A/E matched origin/main. M's Status.h was unchanged
  at `cd95ada`. A derives text in its detail-only factory (Status.h
  lines 110–120). E lines 78–114 and M lines 50–86 match D032.
  TMP1x2 `0d5b1ab` agrees (lines 53–54). TMP11x `922cc94` adds
  `noexcept` (lines 89–91), unchanged at `2e9861a`. Keep the E/M function types and
  explicit predicates. No implicit success from counts or busy state.
- E Types.h lines 109–151 and 264–306 separate physical transfer,
  accepted, completed, verified and skipped counts. Here a confirmed
  copy requires profile completion evidence. Scratchpad acceptance alone
  cannot establish a copy. [Native cases](../../tests/test_status_results.cpp)
  `diagnostics` and `reads` preserve independent phase, index, detail,
  primary failure and cleanup. `attempts`, `writes` and `multiUnit`
  adapt the three [peer failure paths](../peer-api.md) to failed
  staging, second-unit uncertainty and timeout despite full counts.
  No I²C acknowledgement or busy polling is assumed. The dispositions
  stand. Callback and hold traces remain for 6–12, passive last-error
  history for 15, profile tests for 19 and 24, whole-call helpers for
  27, console names for 30 and owner request IDs for 35.

### Reader handoff

Checked [TEDS at b4ef8dc](../prompts/SOURCE_MAP.md#consumer-comparison)
using docs/reader-api.md, include/TEDS/ReadSource.h, src/ReadSource.cpp
and the storage and maintenance prompts. Local HEAD `99f5b05` and
local edits were excluded. The two code files match the local tracking
ref `ea33194`. Its [updated storage plan](https://github.com/janhavelka/TEDS/blob/ea331942370be7abae6189ad5cc043495fda6d84/docs/prompts/39_storage-contract.md#L82-L100)
also specifies cleanup-only failure and conflicting captures.

| Driver read outcome | Proposed adapter ReadStatus |
| --- | --- |
| Ok, InvalidArgument, OutOfRange, BufferTooSmall, NoDevice, UnsupportedProfile, Timeout, Cancelled | Same name |
| LineFault, Transport, Protocol, Busy, unknown cause or cleanup failure alone | TransportError |
| Crc, ConflictingReads | IntegrityError |
| StaleBinding | SourceChanged |

Keep the primary cause first and retain cleanup and backend detail in
diagnostics. Busy has no reader equivalent and supplies no retry authority.
Pass the actual callback byte count separately from repeated physical
acquisitions. For successful callbacks `readSnapshot` maps short and excess
counts to ShortRead and TransportError. On any failure discard dirty scratch
and withhold publication. No codec or adapter executed here.

### Delivered paths

- [Status.h](../../include/OneWireEEPROM/Status.h) supplies scoped
  `Err` and `Status`. Only static message text may be passed. Both
  null forms retain the error code. [Types.h](../../include/OneWireEEPROM/Types.h)
  and [Types.cpp](../../src/Types.cpp) supply `toString`, `Transfer`
  and the result accounting. `ReadResult::recordChunk` credits one
  checked caller slice across all acquisitions. Only bytes before
  `validPrefix` are valid. No write records enter a read.
- `checkUnits` checks the ordered records for one contiguous exposure in
  one region. `summarizeWrite` retains caller and planned spans even on
  refusal. Unknown exposure differs from known empty. The caller owns
  fresh `UnitResult` slots and retains them beside the value snapshot.
  Use separate plans for disjoint regions. Profile geometry, collateral
  effects, physical verification and admission remain with later producers.
- `UnitResult::recordAttempt` refines a single slot. `WriteResult::wear`
  charges confirmed plus still possible copies. A separate recovery,
  correction or restoration uses a new slot and never repairs prior
  evidence. `recordReadback` compares a supplied corroborated image
  with the intended unit. It retains the first difference only for
  explicitly permitted ordinary bytes. The region offset can locate
  a preserved neighbor. Stale preimages fail before skipping or staging.
- [CMake](../../CMakeLists.txt), the umbrella, library.json and
  scripts/check_package.py include the new core. The host runner
  requires both registered tests. Updated the repository inventory,
  [Doxygen inventory](../../scripts/check_doxygen.py), runner regressions,
  [packed client](../../tests/package_client/main.cpp), README, changelog,
  test notes and current architecture, requirements and verification guides.

### Focused checks on Windows

- GCC 15.1.0 compiled and ran `tests/test_status_results.cpp` with
  `src/Types.cpp`, `-std=c++17 -Iinclude` and the [strict flags](../../.github/workflows/ci.yml)
  including no exceptions or RTTI. Both `-O2 -DNDEBUG` and a separate
  `-fanalyzer` run passed. A standalone `-fsyntax-only` client rejected
  `Error(Err::Busy, 7)` for invalid conversion to a message pointer.
  The registered client checks both null forms and exact signatures.
- Python 3.12.10 ran `check_host_runner` in a fresh directory. The
  two-suite control and seven negative cases passed. Doxygen 1.13.2
  via `python scripts/check_doxygen.py` in a fresh byte-checked input
  copy passed five headers, 108 declarations, both links and eight
  negative cases.
- Managed PlatformIO 6.1.19 via `python scripts/check_package.py <pack> --offline`
  matched all 16 members byte for byte. Used the [isolated client procedure](../prompts/VERIFICATION.md#plan-documentation-and-package-inventory)
  with strict C++17 Release, extensions off and examples on. CMake 4.0.1
  and Ninja 1.12.1 built the extracted client. CTest passed packed_client
  1/1 and the packed example reported valid ROM, family 02. Online CLI
  manifest validation NOT RUN.
- `python scripts/check_promptset.py --next` passed with candidate 5.
  `git diff --check` passed and the cached diff was empty.

## Review

Reread the [full prompt](../prompts/5_status-results.md) and reviewed
the integrated diff. The first focused run lost accepted bytes while
a copy was possible and the write outcome still absent. The fix counts
the intersection with the staged physical prefix independently. Also checked
that an earlier successful preflight comparison cannot mask a later stale
unit and that an aliased readback cannot verify itself. Retests above
passed. The two-row edit at 7 retains one verified byte after a lost
second copy. The one-byte edit at 35 exposes all of bytes 32–63.

These are synthetic observations only. No transport, target, hardware
or interoperability evidence. Remote native, native-debug, sanitizer,
package and doxygen jobs NOT RUN under OWE-D052. No stage 5 wrapper
receipt or independent review yet. The public API remains provisional
under D014. Q018, Q022 and Q023 remain open.

## Next action

The wrapper owns Git and the registered native and repository checks.
In phase c verify the checkpoint and receipt, then independently review
the entire stage from the base above. Phase d requires acceptance on
committed source. After closure, 6 consumes these outcomes and checks
callback counts and effects. Rerun both host suites and the isolated
client when extending the shared types.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {"4": "93f5ec69efdd8e68f61a521148230696f74f2e61"},
  "reopened": null,
  "evidence": [
    {"reference": "D032 pinned signatures and TEDS ReadSource comparison", "result": "PASS"},
    {"reference": "Strict focused status_results, GCC analysis and integer rejection", "result": "PASS"},
    {"reference": "Host runner controls and Doxygen 1.13.2 inventory and warning regressions", "result": "PASS"},
    {"reference": "Offline 16-member pack, isolated packed_client and ROM example", "result": "PASS"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
