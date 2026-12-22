# 32 — Build the PlatformIO and Arduino integration

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Firmware and consumers**. Type: **software**.
Prerequisites: [26](26_audit-core.md), [29](29_distribution.md), [30](30_shared-console.md).
Produces: `arduino-backend`.
Consumes: `audit-core`, `distribution`, `shared-console`.

## Objective and boundaries

Deliver an independent PlatformIO path with the same public commands and results.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R006, OWE-R008, OWE-R011, OWE-R012, OWE-R014

## Source audit

Audit the peer PlatformIO definitions, the [TMP11x wrapper](CONVENTIONS.md#tooling)
and the selected Arduino-ESP32 transport source. Check whether an existing
backend can be shared privately.

## Complete implementation work

- Bind the [heap and console callbacks](CLI_CONTRACT.md#diagnostic-commands)
  in both Arduino shells. Test unavailable metrics, queue pressure and
  dropped output with the same machine records as the native engine.

- Own the pinned PlatformIO/Arduino jobs and per-target [size records](ASSURANCE.md#parser-and-build-assurance).
  Record each delivered read and programming route in the [capability ledger](ASSURANCE.md#capability-ledger)
  and [report scope](../reports/index.md#conditional-scope) as
  `32:setup/profile/speed/operation`. Bind the exact image and configuration
  to the setup. This stage reaches at most target linked.

- Follow the [build matrix](VERIFICATION.md#backend-builds) and
  [programming target](SILICON.md#programming-master). Add [structural CI](VERIFICATION.md#structural-ci)
  for PlatformIO Core 6.1.19, pioarduino 55.03.311 and both board IDs.
  Register and pack `backends/esp32/arduino` separately. Check bundled
  SDK configuration, core-only and opt-in clients with offline dependencies.
  Document and test the `platformio.ini` lines that select the backend from
  a packed archive and from a Git reference. Compare effective source
  filters, including inherited ones, with actual compiler inputs for
  each board and shell. Reject a second main, native IDF entry or
  backend in the core-only build. Repeat at 37.
- Evaluate the ESP32-S3 open-drain GPIO master with a separately switched
  3.3 V board PFET bypass for DS2431 and original DS24B33. Repeat both
  [master conformance tests](ENGINEERING.md#master-conformance) on this
  SDK even for reads. Implement the opt-in board hook and [stage 12
  state machine](12_programming-power.md) where the backend can guarantee
  autonomous cutoff. Exercise an absent hook, caller stall and failed
  disarm. Without evidence for the assist or a [continuous supply](SILICON.md#copy-admission)
  remain read-only where reads pass. Refuse original DS24B33 programming
  through the switch before staging while its handoff limit is open.
  Require 37 review, then 56–57 for baseline
  standard-speed qualification. Route overdrive through 65, independent
  review in 54 and qualification in 58.
- Provide `examples/01_basic_bringup_cli` and `examples/02_multi_device_cli`.
  Bind serial I/O and board resources to the [same stage 30 engine](REUSE.md#clients-and-backends).
  Vary the port and device bindings. Exercise two ROMs sharing a wire and
  two independent lines under one owner.
- Reuse an existing optional backend where compatible. If both SDK paths
  exist, share slot or timer code in `backends/esp32/common` only after
  proving common behavior and each SDK's own bounds. Package shared sources
  explicitly and compile once per selected image. Keep the Arduino build
  independent of the IDF example. Record dependencies, versions and licensing.
- If PaulStoffregen/OneWire is reused, pin its exact revision and check it at source level and
  with injected faults. As reviewed at master 800f26f3 (2.3.8), `write_bytes(..., true)` does
  not keep power between bytes, `reset()` returns 0 both for absence and for a line that never
  returns high, the reset low runs with interrupts enabled, and its ESP32 direct read handles
  only pins below 46, so ESP32-S3 GPIO46–48 read as 0. `write(lastByte, 1)` alone is not
  electrical or release evidence, and one pre-sample does not prove the line cannot stick
  during reset. Reject unsupported pins. Wrap reset paths only where their bounds and
  observations can be established independently.
- Keep optional active-high or active-low connector detection independent from reset presence
  and targeted ROM verification. Cover disabled and faulty detection, reconnection and
  owner-controlled polling without an internal worker.
- Map errors, contention and cleanup to the stage 6 bounds. Check tick conversion at zero,
  sub-tick, wrap and maximum values. Include every sequential wait, critical section and
  mandatory hold. Refuse programming where the uninterrupted transition or hold cannot be
  guaranteed.
- Bound the ESP32 timing hazards of the Arduino-ESP32 core: placement of timing-critical code
  and data while the flash cache is disabled, interrupt and ISR cache safety in the core's
  pinned ESP-IDF configuration, RMT symbol refill latency where RMT is used, CPU frequency
  changes under power management and flash activity on any other CPU core. Use the pinned
  SDK's option names. Inspect the build objects wherever placement is relied on. IRAM
  placement and a power-management lock are not mandatory where an equivalent bound is
  proven. Loaded timing remains a separate measurement.

## Verification and exit criteria

Pack a dirty disposable copy with the managed PlatformIO installation. Compare every member to
the intended export list and build a separate client using only the unpacked package. Link
both examples for S3, then S2 where supported, with separate target results. Check the Windows
wrapper on Windows and report unavailable tools. Compare compiled console transcripts under
the same injected failures. Do not count a native build as an Arduino link. Through any reused
OneWire path, inject absence, a line that never returns high, an interrupt during the reset
low, a multi-byte powered write and an unsupported pin.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

[Document and review the integrated changes](COMMON.md#deliver-and-review).

## Checkpoint and report

List the delivered `arduino-backend` artifacts in `docs/reports/prompt_32.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
