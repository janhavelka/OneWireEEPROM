# P3 — Fit the transport contract to real masters and backends

Apply the [pre-promptset rules](README.md). Requires: [P1](P1_decisions.md).
Resolves: OWE-A040, A041, A042, A043, A044 (CI part), A045, A049, A061, A062
and A120.

## Why

The transport contract was designed against a simulator. Real masters differ:
I²C bridges keep a strong pull-up until the next host command and search with a
triplet, a DS2482-800 shares one master and its configuration across eight
channels, the Espressif RMT component has no power hook and fixed internal
waits, and ESP32 timing depends on cache, interrupt and clock configuration.
The API is settled at stage 26 before any of them is mapped onto it. Overdrive
and optional profiles also have no stage that integrates them into backends,
CLI and builds.

## Read first

Stages 6–13, 25, 26, 29–33, 36, 37, 45 and 54–58, [CONVENTIONS](../CONVENTIONS.md),
[ENGINEERING](../ENGINEERING.md), [architecture](../../architecture.md), the
P1 decisions 4–6, and AN126, AN187, DS2482-100, DS2482-800, DS2484 and DS2480B
in the [source register](../../references/sources.json). Read the AT21CS11
ESP32 transport and its CI checks through the [source map](../SOURCE_MAP.md).

## Work

1. **Master mapping before settlement (A043).** Add a stage before 26 that maps
   every callback, power state and failure of stage 6 onto GPIO bit-bang, RMT,
   UART, DS2482-100/-800, DS2484 and DS2480B from their primary documents.
   Record unsupported capabilities. An unresolved mandatory requirement blocks
   settlement at 26. Recheck stage 56's prerequisites at the same time.
2. **Bridge capabilities (A042).** Add optional capability flags and states to
   stage 6: search triplet (sampled bits and taken direction), armed versus
   active assist that must be disarmed before any reset, a shared-master
   relation between lines with arbitration, and bridge-reset invalidation of
   speed, APU and assist. Add a bridge-shaped fake profile to stage 7.
3. **Assist release (A040).** Apply P1 decision 4 to stage 12: minimum hold
   from the backend's own clock, declared autonomous or host-commanded release,
   bounded termination and no reset or slot while the assist is armed, active
   or unknown.
4. **Programming-capable backend (A041).** Name the master and assist chosen
   in P1 in stages 31 and 32, gate stage 57 on an audited programming-capable
   backend, and state the read-only outcome otherwise.
5. A045, A049, A119. Implement [OWE-D024 and D025](../../decisions.md#p1-engineering-decisions)
   in stages 29, 31, 32, 36 and 38. Pin the SDK and Arduino matrix,
   backend location, dependency policy and component registration. Keep
   machine-specific commands out of public docs. In this package migrate
   the current library.json export inventory, checker, tests and shared
   instructions together, including COMMON.md, VERIFICATION.md and the
   report index. Separate repository completeness from packed
   contents. Test missing source and leaked private or developer files,
   packed membership and an isolated client. Keep core builds SDK-free.
   Apply the boundary to present files and specify the remaining backend
   build checks in the stages that introduce those backends.
6. **ESP32 structural checks (A044).** Add CI checks for the placement of
   timing-critical code, a build with power management enabled and the
   interrupt configuration of the pinned SDK, following AT21CS11's checks
   where they apply. Require an equivalent proven bound for other backends.
7. **Overdrive integration (A061).** Add a stage after 45 that enables
   overdrive per supported profile and backend, with negative tests, and an
   independent review before stage 58 may qualify it. Unsupported combinations
   stay disabled; one completed alternative does not authorize another profile.
8. **Optional-profile selection (A062).** Define a static selection contract at
   or right after 26 (build options and a profile registry), and assign the
   CLI, runner, example and package integration of each optional profile, plus
   the baseline-only and disabled-feature builds that stages 54 and 61 test.
9. **Backend conformance (A120).** Make the read-path waveform and the
   SDK-wait conformance checks added to stages 31 and 36 part of the stage 13
   mapping: a candidate master is admitted only when its reset and slot bounds
   intersect every supported device's conditional limits.

## Verify and exit

- The sequence, index, handoffs, progress, coverage and package list include
  the new stages. Promptset, regression and repository checks pass, with new
  regression scenarios for the added dependencies.
- No backend is described as programming-capable without a named assist and a
  gated qualification path.
