# Capability and assurance contracts

## Capability ledger

Use one row per exact silicon revision, operation, speed, backend, board,
firmware build configuration and electrical setup. Record the evidence and
revision for each transition. A changed input reopens affected rows and their
consumers under [COMMON](COMMON.md#checkpoint-and-resume-rules).

| State | Evidence required |
| --- | --- |
| Code path bounded | Reviewed callback, resource, timing, power and failure bounds for the operation plus native refusal regressions |
| Target linked | Exact configured target links and the matching structural checks pass |
| Bench admitted | Matching backend review, applicable electrical and power guarantees, setup worksheet and current private [OWE-D022 grant](../verification.md#bench-authorization) for this exact scope |
| Measured | Complete, correlated captures and evaluated uncertainty against the procedure |
| Qualified | Independent review accepts the measurements and margins for the exact advertised scope |

Keep read and programming rows separate. Stage 31 can reach at most target
linked for programming. Stage 57 checks bench admission before traffic and
revalidates permission, identity and budget before each possible mutation.
Record only a permitted reference to the [private authorization record](../verification.md#bench-authorization).
Refuse programming if any [power guarantee](SILICON.md#copy-admission) is
missing. Build options and command flags cannot override runtime admission.

## Capture and replay

Stage 55 owns electrical capture schema version 1 and the offline replay
validator. Capture metadata records the runner session and boot generation,
operation sequence and exact selected profile/operation, firmware build
digest, fixture ID and revision, instrument and channel mappings, trigger
and clock correlation to the runner, and capture payload SHA-256. Each
channel records units, sample period or timestamps, resolution, uncertainty
and its basis, measured span and acquisition limits. Record required start
and stop markers, expected channels, sample counts, dropped samples and
clipping or overrange. Use a defined unit and time origin per field with
explicit conversion to the stage 6 timing units. Reject unknown schema
versions and specify bounded sizes and sample counts before parsing.

Bind a capture to one operation in the stage 33 replay transcript. Validate
identity, payload digest, signal ranges, monotonic sample times, synchronization
uncertainty and complete coverage of the required interval before evaluating a
margin. A valid trace covers dispatch through line recovery when the operation
requires it. Preserve raw capture and derived evidence separately. Stage 55
registers synthetic tests that independently clip a channel, change firmware
or fixture identity, drop a capture/channel or interval, and replay a capture
from an earlier boot or operation. Include one valid round trip and a
timing decision that fails once uncertainty is included. Stages 56–59 use
this interface for measurement and review.

## Read-only soak

Stage 33 implements a bounded observation mode using the [diagnostic
commands](CLI_CONTRACT.md#diagnostic-commands). Freeze the plan before
dispatch. Include exact build, setup, target, grants by private reference,
approved ordinary ranges and expected fixture contents, duration, cadence,
sample count, per-command timeout, total deadline, byte and storage caps.
Require finite positive bounds, enough time for final checks and a
monotonic clock. Schedule sample `i` at `start + i * cadence` for every
integer `i >= 0` with `i * cadence < duration`. Keep monitoring through
the end of the interval even if the last sample finishes early.
Reject inconsistent counts, infeasible plans and unsafe arithmetic
offline. Preflight and final checks consume the overall budget but do
not count toward the soak duration.

1. Require a passing functional preflight and current authority for all
   ordinary memory and the telemetry workload. Compare the complete
   ordinary-memory image with the reference before and after the soak.
   Allow only the negotiated ordinary reads, necessary target checks
   and passive diagnostics at both endpoints. Revalidate the grant and
   generations for every sample and final check. Require [profile
   evidence](EVIDENCE.md#read-integrity-and-preservation) for the reads.
   Each scheduled sample compares a rotating addressed read and whole
   ordinary-memory CRC32 to that baseline. Capture timestamps, identity,
   sequence, transfer counts, status, heap and console telemetry before,
   during and after. Keep raw bytes private. Never retry a missed sample.
2. Set lower bounds in bytes for free heap and the largest free block,
   plus a maximum drop from initial free bytes for this build and load.
   Check free and low-water readings against the floor in the same pool.
   Bound queue occupancy and high-water mark. Reconcile physical attempt
   deltas with the trace and expected workload. Compare cumulative loss
   and transfer failure counters with the preflight baseline, including
   final checks. Reject resets, wrap, saturation and unobservable
   intervals. Declare maximum sample lateness and acceptable timing
   margins. Equality at an inclusive limit passes. Missing,
   inconsistent or unobservable required telemetry prevents a pass.
3. Allow zero failed reads, mismatches, missed samples, deadline breaches,
   lost or truncated console data, unexpected attempts, reboots, reconnects
   or mutations. Stop on the first violation, cancellation, stale identity,
   expiry or revocation. Never reconnect to finish a run. Require the full
   declared duration, workload, trace coverage and final checks for PASS.
   Preserve the first failure and distinguish rejection, failed limits and
   inconclusive or incomplete evidence in records and exit codes. A dry
   run or replay cannot return a live PASS.

Dry-run the plan without opening a port at 55. Execute only an admitted
observation at 56 or its independent extension at 58. Review each at 59.
A write soak needs a separate programming campaign under 57
or 58 with explicit soak authority, bounded workload and per-unit cycle
budget including backup, recovery and restoration provisions.

## Parser and build assurance

Stages 30, 33 and 49 own bounded fuzz regressions for the CLI, runner
frame/replay and EPROM redirection parsers. Use deterministic seeds,
documented limits on iterations, input length and storage, and a per-test
timeout. Include truncated, oversized, malformed and well-formed inputs.
Assert no traffic or mutation on rejected requests. Check redirection
cycles and length bounds and runner session/sequence validation. Store
minimized failures as named regressions and register the tests in the
owning suite and sanitizer job. Stage 38 verifies CLI and runner registration.
Stage 61 checks all applicable selections, including redirection.

The `native-debug` job uses GCC `-fanalyzer` with diagnostics treated as
errors. Record the compiler and analysis scope. Review any suppression
with its specific reason and a regression. The sanitizer job covers
AddressSanitizer and UndefinedBehaviorSanitizer on the native suite.

For each producing SDK target in 31 and 32, keep the exact SDK/compiler,
board, options, enabled profiles, ELF and link-map identity and tool output.
Record text, read-only data, initialized data, BSS and image size in bytes,
plus task/stack reservations where configured. Keep like-for-like baseline
and opt-in deltas. Stages 38 and 61 reconcile the records against their
target matrix. Document a missing build as a gap.

Stage 61 produces release-candidate metadata for stage 62 to review.
Record version and license, exact commit and archive identities, supported
scope and qualification limits, pinned toolchains and terminal job outcomes.
Track unavailable checks separately. Keep the metadata in the repository
with the CI evidence. Tagging and publication remain owner actions.
