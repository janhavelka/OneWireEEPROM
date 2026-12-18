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
| Bench admitted | Matching backend review, applicable electrical and power guarantees, setup worksheet and current private P1 grant for this exact scope |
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
