# 31 — Implement a borrowed ESP-IDF transport and example

Apply [COMMON.md](COMMON.md) and root [AGENTS.md](../../AGENTS.md). Phase: **Firmware and consumers**. Type: **software**.
Prerequisites: [26](26_audit-core.md), [29](29_distribution.md), [30](30_shared-console.md).
Produces: `idf-backend`.
Consumes: `audit-core`, `distribution`, `shared-console`.

## Objective and boundaries

Deliver the first target backend outside portable sources, using an application-selected
board.

[Requirements](FULL_COVERAGE.md) · OWE-R001, OWE-R002, OWE-R006, OWE-R008, OWE-R011, OWE-R012, OWE-R014

## Source audit

Check the actual pinned ESP-IDF driver and peripheral implementation, the profile timing
evidence, examples/README.md and docs/tooling-plan.md.

## Complete implementation work

- First reproduce the ESP compile failure in `TransportCall::command`
  (`src/Transport.cpp`). The literal `1u` is `unsigned int`, while
  `minimumWireUs` returns `std::uint32_t`, an `unsigned long` on the
  affected targets. Use `std::max<std::uint32_t>` or a matching typed
  constant. Preserve the one-microsecond floor and the full calculated
  duration. Keep the fix in the portable core.
- Write and pack `docs/esp-idf.md` with the reviewed SDK matrix, local
  component paths, opt-in build, resource ownership, board configuration,
  timing and power limits and safe bring-up. Build the documented client
  from the unpacked distribution. Bind the [heap and console callbacks](CLI_CONTRACT.md#diagnostic-commands)
  in the ESP-IDF shell and test unavailable metrics and output loss.

- Own the pinned ESP-IDF jobs and per-target [size records](ASSURANCE.md#parser-and-build-assurance).
  Record each delivered read and programming route in the [capability ledger](ASSURANCE.md#capability-ledger)
  and [report scope](../reports/index.md#conditional-scope) as
  `31:setup/profile/speed/operation`. Bind the exact image and configuration
  to the setup. Programming reaches at most target linked here.

- Follow the [build matrix](VERIFICATION.md#backend-builds) and
  [programming target](SILICON.md#programming-master). Add [structural CI](VERIFICATION.md#structural-ci)
  for ESP-IDF v6.0.1 and v6.1.1, including PM-on and interrupt checks.
  Register and pack `backends/esp32/idf` separately. Verify core-only
  and opt-in clients with offline dependencies. Reuse stage 29's direct,
  shared and absent consumers as IDF components. Check source and link
  maps for a single matching provider when selected and none when omitted.
  Build one more client whose own component, under another name, compiles
  the core and backend from their shipped source lists with options given
  as plain definitions.
- Deliver and check the read path first, then the switched assist, as
  [separate checkpoints](COMMON.md#deliver-and-review).
- First candidate for DS2431 and original DS24B33 is the ESP32-S3
  open-drain GPIO master with a separately switched board PFET bypass
  at 3.3 V. Implement the opt-in board hook and [stage 12 state machine](12_programming-power.md)
  where the backend can guarantee independent timed shutoff. Test with
  the hook absent, a stalled caller and a failed disarm. Without evidence
  for the assist or a [continuous supply](SILICON.md#copy-admission) remain
  read-only where reads pass. Refuse original DS24B33 programming through
  the switch before staging while its handoff limit is open. Require 36
  review, then 56–57 for baseline standard-speed qualification. Route overdrive through 65, independent review in 54 and qualification in 58.
- Bind the stage 6 callbacks outside the portable sources. Provide reset,
  presence, bidirectional slots, cancellation, bounded waits and line
  recovery. Run the driver's ROM search over those slots. Keep the
  line idle after setup until requested. Board profiles own pins,
  electrical limits and pull-ups. In `examples/esp_idf` feed bytes to
  the [shared stage 30 engine](REUSE.md#clients-and-backends) and bind
  its output sink. Keep parsing, job steps and formatting in `examples/common`.
- Support an optional, caller-configured connector hint where fitted. Check both polarities
  and reject conflicting pins. Treat disabled, logical absence and callback failure as
  distinct. Supply explicit probing when no hint exists. Leave debouncing and any periodic
  checks in the example owner.
- Derive the stage 6 timing bounds from pinned SDK paths, including scheduler ticks, interrupt
  masking, upstream contention, timeout and terminal buffer cleanup. Prove the final-slot
  handoff and uninterrupted hold for each advertised programming capability. Disable
  programming wherever that guarantee is missing.
- Bound the ESP32 timing hazards on every slot, reset and hold path: placement of
  timing-critical code and data while the flash cache is disabled, the interrupt and ISR
  cache-safety configuration of the pinned SDK, RMT symbol refill latency where RMT is used,
  CPU frequency changes under power management and flash activity on any other CPU core.
  Option names differ between ESP-IDF versions, so use the pinned SDK's names. Inspect the
  build objects wherever placement is relied on. IRAM placement and a power-management lock
  are not mandatory where an equivalent bound is proven. Loaded timing remains a separate
  measurement.
- Before accepting even a read-only backend, derive guaranteed reset and slot
  waveform bounds and intersect them with every admitted profile's conditional limits. Reject
  an incompatible combination before traffic, for example the 2 µs write-1 low reported for the
  `espressif/onewire_bus` 1.1.2 RMT path against the DS24B33's 5 µs minimum, or a reset
  shorter than 504 µs with a DS28E04-100 at `VPUP` ≤ 4.5 V. Recheck the pinned component and
  datasheets against the [stage 13 cases](ENGINEERING.md#master-conformance)
  before fixing numeric fixtures.
- Gate the backend on conformance for lock acquisition, every internal SDK wait, peripheral
  quiescence after a timeout, cancellation and terminal release of borrowed buffers. Never
  report a timeout or cancellation while hardware can still access caller storage. Reject SDK
  paths with unbounded internal waits, such as an indefinite semaphore take, unless their
  preconditions and termination are independently bounded.

## Verification and exit criteria

Keep a compile regression for the real `Transport.cpp` in the core-only
builds on both Xtensa and RISC-V. Show the original type deduction failure
and repeat with the fix using the same compilers. Verify the checkout and
unpacked package, and run the native transport tests. Record compiler
versions, targets and the verified source revision for downstream consumers.

Link the ESP32-S3 example and a separate application from the distributed component with one
provider. Check S2, P4 and S31 individually under supported pinned SDKs. Record unavailable
targets separately. Exercise missing power, failed detection and expired deadlines before
dispatch. Exhaust the budget after dispatch at lock acquisition and at each internal wait, and
check that borrowed buffers are released only after the peripheral is quiescent. Reject the
short RMT read clocks on both original profiles (including DS2431 alone),
write-1 low and DS28E04-100 reset mismatches before traffic. A clean link cannot
establish electrical timing or hardware qualification.

Run the [applicable checks](VERIFICATION.md).

## Documentation and delegation

[Document and review the integrated changes](COMMON.md#deliver-and-review).

## Checkpoint and report

List the delivered `idf-backend` artifacts in `docs/reports/prompt_31.md`.
[Update the index and progress](COMMON.md#checkpoint-and-resume-rules).
