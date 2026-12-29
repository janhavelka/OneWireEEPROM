# Prompt 31 — Implement a borrowed ESP-IDF transport and example

| Field | Value |
| --- | --- |
| Stage | 31 |
| Status | PARTIAL |
| Revision | 10701de37103af6d20d5ed204b5ff485d57f49dd |
| Outputs | `idf-backend` |
| Checks | BLOCKED |

## Evidence

2026-12-29. The full change starts at reviewed `7f6d12c`. The table
identifies the committed checkpoint under the current working diff.
AgentCore owns Git writes. Local images embed `unverified`. The
[candidate rule](../prompts/VERIFICATION.md#candidate-archive-identity)
keeps firmware identity open until the repaired source is committed.

### Inputs and checkpoints

- [26](prompt_26.md) supplied the standard profiles. Rechecked
  `fitsProfile`, `Driver::bind` and the profile tests. Subsequent memory
  helpers and versioning preserve that timing gate. An explicit
  `std::max<std::uint32_t>` in [Transport.cpp](../../src/Transport.cpp)
  resolves the target typedef mismatch in minimum wire time.
- [29](prompt_29.md) supplied `prepare_client`, package member checks,
  CMake lists and [consumer](../../tests/package_client/main.cpp).
  Retained the console additions from [30](prompt_30.md) including
  the review fixes between `217a832` and `7f6d12c` to route revalidation,
  grant checks, polling and release. The example uses these current hooks.
- The first checkpoint's `build/p31/read.log` records linking only.
  `probe.log` lists six translation units. Repeated the actual search
  and read tests and replaced syntax-only evidence with application builds.
  No intervening commits or untracked edits were present on resume.
- [Master.cpp](../../backends/esp32/idf/Master.cpp) supplies the borrowed
  callbacks. [Gpio.cpp](../../backends/esp32/idf/Gpio.cpp) implements the
  SDK boundary. [Owner.h](../../examples/esp_idf/main/Owner.h) binds the
  bus, driver, live policy and lease. [main.cpp](../../examples/esp_idf/main/main.cpp)
  feeds the shared engine and drains complete or partial output to the
  available UART FIFO. The [packed guide](../esp-idf.md) covers setup.

### Source and bound checks

The local SDK trees match [6.0.1](https://github.com/espressif/esp-idf/tree/8c19b156084a0753687347cca1f5355782893533)
and [6.1.1](https://github.com/espressif/esp-idf/tree/051e4c4eb20346e043cdd47bc388fde75ff8af63).
Checked tracked state, submodule pins, build-system.rst component
requirements and the [stage 63 mapping](../master-mapping.md).
Compared AT21CS11 `7c940041` IDF checks read-only. No managed components.

| Boundary | Evidence and admission |
| --- | --- |
| Lease and PM | Serialized owner, no mutex or queue. In both pins `esp_pm/pm_locks.c` acquire/release (96/122 and 97/123) use a spinlock and enter `esp_pm_impl_switch_mode`. Keep both outside wire calls. Require an exclusive handle and bounded setup under owner control. Check actual CPU frequency at bind via `esp_hw_support/esp_clk.c:81`. Retain resources on failed teardown. |
| Wire | `esp_cpu.h` lines 181/187 and `esp_hal_gpio/<target>/include/hal/gpio_ll.h` (S3 310/340 and 324/354). Preload scalar arguments. Require internal stack, an advancing cycle counter, exclusion of cache/flash activity on both CPUs and bounded higher-priority service. The FreeRTOS Xtensa port masks through level 3. RISC-V `port.c` 485/498 and 487/500 select the CLIC threshold for `RVHAL_EXCM_LEVEL` 4 and restore the old level. No ISR allocation, RMT refill, upstream contention, kernel wait or DMA. |
| Deadline | A 1 µs owner clock, 1500 µs per callback plus explicit delay or power time. Reset uses 12 + 520 + 500 µs with a 1100 µs reservation. An 85 µs bit uses 150 µs. Reserve the balance for prechecks, pending interrupts, owner service and return. A 1 kHz scheduler tick can be deferred across reset. It never schedules a wire edge. No clock progress for 1024 delay polls or exhausted cycle guards fails closed. GPIO is released before returning. Only scalar bits enter the platform. |
| Console | UART LL bounded read/write loops on S3 361/377 and 456/472, S2 329/347 and 410/428, P4 700/716 and 843/859, S31 845/861 in 6.1.1. Up to 64 input bytes per iteration. Heap sampling, console work and a one-tick yield run outside wire callbacks. |

Rechecked cached [DS2431 Rev 16](../references/sources.json) pp. 2–4
and original DS24B33 Rev 6 pp. 2–4 against both registered hashes.
DS28E04-100 Rev 12/11 p. 3 supplies the 4.5 V boundary.
The [master comparison](../master-conformance.md) records the primary
locators. The RMT 1.1.2 source matches [63](prompt_63.md)'s SHA-256.
Lines 49, 102, 140–145, 261–265 and 473–501 give the refused 500 µs
reset and 2 µs read and write-one lows. Lines 407, 432, 453, 522 and
540 also take an indefinite mutex. No such path is selected.

For at most 1 µs combined receiver error, the GPIO low ranges in µs
are 519–521 for reset, 64–66 for zero and 6–8 for one and read.
Presence samples at 69–71 fit even 67–75. Read samples at 11–13
follow the latest low plus 1 µs rise. At least 84 µs per bit leaves
at least 17 µs after the latest zero and rise. Require reviewed
population recovery of 5–8 µs, at least 10 before reset and 480
after release. These are conditional bounds. The shipped board hook
provides no such guarantee and enables no traffic.

### Assist checkpoint

The S3-only [Bypass](../../backends/esp32/idf/include/OneWireIdf.h)
borrows a board sequencer. `TransportCall::poweredBit` owns admission
and cleanup. The timer test uses a 100 µs expiring ticket, 3 µs
activation, 1 µs latest rise and 1 µs timer error. For A2+ the
10007 µs programmed interval covers the 5 µs offset plus 10000 µs,
rise and early cutoff. The 10013 µs release bound also covers late
cutoff and recovery. No host instruction is needed to shut off.
A1 requires a longer guarantee. Missing assist or the original B
zero-offset handoff limit (D051) precludes staging. The model tests
the interface only. No external circuit, PFET timing, loaded voltage
or programming route has board evidence.

## Review

Rechecked OWE-R014 connector and recovery rows in [peer-api](../peer-api.md).
The [native fixture](../../tests/test_idf.cpp) checks disabled, failed,
absent and present detection, both polarities, conflicting pads,
explicit probe, recovery with retained ownership and no I²C clocks.
The passive shell no longer exposes an unset clock. The register
model exercises PM failure and mask restoration even when the cycle
counter stops. The sequencer tests expiry, failed disarm, lost reply,
mandatory cleanup after timeout and failed release.

## Next action

Finish structural and repeat checks. After AgentCore records the
working diff, repack the exact clean HEAD with `--offline --candidate SHA`
and repeat [the pinned matrix](../tooling-plan.md#separate-target-and-physical-evidence)
with that SHA before closing scope. Stage 36 independently reviews the
exact images. Keep 56–57, overdrive through 65/54/58 and the physical
audit open. No live access or remote CI in this session.

## Evidence record

~~~json
{
  "alternative": null,
  "inputs": {
    "26": "612d98c48da7320d881361e37b03f6e1886b83c3",
    "29": "12335b1f7c5add1c364b06b810e20fffc6626962",
    "30": "217a83233e8b99f36f47c6dc468ade7c81d0ea32"
  },
  "reopened": null,
  "evidence": [
    {"reference": "build/p31/native-final.log and full.log, registered native suites and full sweep", "result": "PASS"},
    {"reference": "Exact candidate firmware requires the runner commit for the repaired inputs", "result": "BLOCKED"},
    {"reference": "idf matrix and hosted foundation jobs deferred under OWE-D052", "result": "NOT RUN"}
  ],
  "scope": {},
  "archive": null,
  "ci": {},
  "verdict": null
}
~~~
