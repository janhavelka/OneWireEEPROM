# Driver electrical worksheet and offline replay

Stage 55 exercises the [stage 33 runner](bench-runner.md) with synthetic
inputs. [Stage 66](hil-rehearsal.md) adds private owner worksheets and
the single attended invocation. Only simulated runs have been tested.
A worksheet grants no access. There is no selected board, pin, port, fixture,
approved cable or measured limit. Under [D030](decisions.md#p1-engineering-decisions)
the campaign is OneWireEEPROM only. Reject TEDS and SensorCore firmware,
grants, backups, workloads and captures. The independent consumer tests stay
with their owners. No optional profile is qualified.

## Stage 66 handoff

From a default Release test build in `build/host`, use a fresh destination.
PowerShell example with a trusted local simulation executable follows.

~~~powershell
python scripts/hil.py --template page --worksheet build/sheet.json --console build/host/console_host.exe | Set-Content -Encoding ascii build/page.json
python scripts/hil.py --dry-run build/page.json --worksheet build/sheet.json
python scripts/hil.py --native build/page.json --worksheet build/sheet.json --console build/host/console_host.exe --evidence build/page-run
python scripts/hil.py --replay build/page.json --worksheet build/sheet.json --evidence build/page-run
~~~

On Linux omit `.exe` and redirect template stdout to `build/page.json`.
Use `row` or `shared` for the two mixed-line targets. The executable
[fixtures](../scripts/test_hil.py) include `test_capture_round_trip`,
`test_program_capture` (synthetic A2+ crossing and restoration),
`test_capture_limits` and `test_power_limits`. Regenerate after runner changes.
Use the same validator in [66](prompts/66_hil-rehearsal.md). It needs no
executable, SDK, port or grant to replay. Ordinary stage 33 records lack
electrical evidence. The worksheet digest is required in both directions.

| Exit | Meaning |
| --- | --- |
| 0 | Requested offline check completed. Require `evidence=synthetic` and the complete capture count on electrical replay. Always `live_pass=false`. |
| 2 | Refused plan, CLI input, image, permission or live request |
| 3 | Operation or measured limit failed |
| 4 | Inconclusive, including incomplete, stale or malformed replay evidence or an unresolved attempt |

### Frozen observation

[fixture](../scripts/hil_plan.py) supplies the following synthetic plan.
[worksheet](../scripts/hil_bench.py) fixes the whole plan and console image
by SHA-256. Session 1, boot 21, connection, configuration, master and epoch
1, standard speed, native fake, version and synthetic source must match.
P1 is original DS24B33 alone, P2 that profile beside DS2431 A2+, R1 the
A2+ beside original DS24B33. Use the existing synthetic ROM vectors and
ascending byte image modulo 256. Neither is a product identifier.

- Compare the complete 128 or 512 ordinary bytes before and after. Require
  functional selftest and independently bracketed F0 pairs throughout.
  At 0, 15 and 30 s read the next 8 or 32 bytes and compare whole-image
  CRC32. Monitor through 45 s. Five requests per sample include job
  retrieval, diagnostics and heap. Three samples and 11 wire operations
  including discovery, initialization, preflight and final checks.
- Freeze stage 33's 10,000 µs inclusive lateness, 2,500,000 µs per command,
  300,000,000 µs overall, 65,536 logical bytes and 8 MiB journal.
  Five timeouts plus lateness use 12,510,000 µs per 15 s slot. The plan
  reserves 20 other requests. The resulting 35-command bound needs
  17,920 bytes at 512 bytes each and 131,072 + 35 × 36,864 journal bytes.
  Capture storage is bounded separately below.
- In the fixture pool require free and low-water ≥900 bytes, largest
  block ≥512, drop from initial free ≤124, occupancy and high-water ≤8192
  bytes and empty queue at diagnostic snapshots. These are the existing
  fake workload settings. The initial 1024 minus 900 gives 124.
  Reconcile each timestamp, generation, counter epoch, byte total,
  callback time, transfer attempt, status and queue peak before, during
  and after. Zero loss, missed samples, retries, counter saturation,
  resets, reconnects, changes, failed reads or mismatches. Stop at first
  violation. No edit, recovery or restoration command is allowed.
- These limits exercise [read-only soak](prompts/ASSURANCE.md#read-only-soak).
  The firmware owner must supply the actual pool, timing, storage,
  workload and limits for each image before rehearsal. Keep all unchosen
  values open. A write soak always needs a separate plan and grant.

## Owner worksheet

Make one private row per board, master, channel, mode, population, load
corner, profile, firmware and operation. All fields below are **open for
the named owner**. Empty, unknown or inherited entries block use. Record
explicit absence with evidence where applicable. Keep actual observations
separate. For each quantity use the [stage 9 worksheet](../tests/support/LineWorksheet.h)
columns below. For choices record actual and independently approved values.
Every quantity must fit its reviewed interval after subtracting and adding
tolerance plus uncertainty at the respective corners. Use adverse rounding.

| Quantity and unit | Min / max | Tolerance | Instrument error and basis | Reviewed floor / ceiling | Source and approval reference | Actual extrema and capture |
| --- | --- | --- | --- | --- | --- | --- |
| Owner entry | open | open | open | open | open | open |

| Owner | Required entries per row |
| --- | --- |
| Bench | Driver campaign, private fixture and physical unit references and revisions, board revision, GPIO map, power and return routing, exact manufacturer, ordering part, package marking, provenance, isolation, insertion policy and permitted operations |
| Firmware | Source, SDK, configuration and binary digests, matching 36 or 37 scope, backend, master model and revision, clock Hz, tick µs, worst error ns, channel, switches, bus epoch, configuration and connection generations, envelope ID, speed, mode, APU setting and behavior |
| Electrical | Temperature mK, supply and pull-up source corners mV, resistor Ω and tolerance, sink mV, release ns, current limit µA, startup and concurrent µA, other loads and separate programming circuit |
| Harness | Topology, each branch cable and stub mm, total and longest path mm, pF/m, cable, pins, fixture, probes and total pF, loop mΩ, every peer group including silent devices, part and revision, branch, power mode, count, branch and total maxima |
| Timing | Worst rise ns per receiver and master, fall, propagation and reserved sampling margin ns, startup µs, recovery above threshold, idle after slots and before reset, reset low and high, presence delay, width, end and sample, write-zero, write-one, read initiation and sample, whole slot windows ns |
| Instrument | Calibration and expiry, bandwidth, input impedance and loading, channel mapping, thresholds, valid span, sample period or timestamps, trigger, timebase correlation, drift, precision, uncertainty budget and original private payload location |
| Acquisition | Fixed baseline and loaded conversion workload, period, start/end offsets, quiet windows, maximum latency, jitter and deadline µs, allowed noise and deviation with units, sample count and error budget. Derive from the board's conversion schedule and noise specification. No board values are supplied here. |
| Maintenance | Scratch partition, caller and expanded risk ranges, backup digest, grant references by action, wear ledger per physical unit, charged and reserved attempts, restore decision, copy circuit, supply and release calculations |

Use [LineTiming.h](../tests/support/LineTiming.h) and the [original part
tables](first-profile-evidence.md#electrical-boundaries). Total path includes
stubs. Require cable pF ≥ total mm × pF/m ÷ 1000 and loaded pF ≥ cable +
pins + fixture + probes. Intersect all participant windows, including
silent loads. For each of resistor and recovery require separate coverage
of the full count and both startup and simultaneous loads. The 2.2 kΩ
and 5 µs single-device entries alone cannot cover multidrop. AN148
distances supply no rating. Changing any input retires the row.

Use the ordering tables on page 1 of
[DS2431 Rev 16](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=1)
and [DS24B33 Rev 6](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=1).
Enter the exact `ordering` code and separate `unit_revision` in both identity
records. The normalized `marking` is the documented A1 or A2+ class for
DS2431, or the exact original ordering code for DS24B33. Require the same
revision class (A1, A2+ or original) on every population group of that
profile. Keep private package observations and the owner's basis for the
mapping under provenance. Unresolved markings and DS24B33A are excluded.

| Phase | Current and timing checks |
| --- | --- |
| Startup | `startup_ua` covers the whole startup peak. Use the smallest `current_limit_ua` across the line and both full-load reviews as the source ceiling for startup, other loads, programming and the dummy test. |
| Ordinary slots and reset | `driver_limit_ua` rates the weakest low driver, including presence and data lows. Check (maximum supply − minimum low) / minimum pull-up resistance. Use zero for the minimum low because `sink_mv` is an upper bound. The simulated row needs 3337 µA at 3300 mV / 989 Ω and page/shared need 17500 µA at 5250 mV / 300 Ω. `recovery` covers slot recovery and `reset_recovery` covers the high interval immediately before each reset. Both must meet the reviewed idle minus rise and clock error. If reset low can exceed 640 µs, require the latter's measured lower bound to reach 10 µs. |
| Programming | `other_ua` is the concurrent non-target load during copy. Add the target maximum to obtain required source capacity. Require that much guaranteed `available_ua` within the ceiling. Gate measured specimen `current` against that capacity. |
| Dummy load | `capacity_ua` is the imposed total current during the separate load test. Its lower bound must cover required capacity and its upper bound must stay within the line and review ceilings. In the switched vector the 2500 µA requirement and ±2 count error give a 2502 µA reading and a synthetic 2504 µA ceiling. |
| All rises | Master and group `rise_ns` bound loaded release to receiver threshold. Record the worst path in `rise`, including the final E/S edge at the same threshold. Reserve time for the slowest path. The final timestamp difference must intersect the counter interval after error and meet the addressed chip’s own rise limit. |

For an ordinary passive rise use the fastest declared resistor R, maximum
supply V, total capacitance C and minimum probe input Z. The loaded high
H = VZ/(R+Z) must exceed the required high and receiver threshold T.
The design must allow at least `(R || Z) C ln((H − sink_mv)/(H − T))`
at maximum C. To judge a capture, use minimum C and the measured low’s
upper endpoint in place of `sink_mv`. Allow uncertainty when comparing a
reading with the physical model. Reject a high entirely above H, or a rise entirely below the physical minimum.
A light-load capture cannot qualify the heavy corner.

For an active pull-up supply a reviewed `load_curve` with `loaded_pf`,
`impedance_ohm`, `high_mv` and `rise_ns` covering the installed load.
The complete measured high and rise intervals must fit the curve.
A separate programming switch can shorten the final rise on an otherwise
passive line. When the switch precedes the edge and the timestamps explain
the shortest rise, use the other end of the range for ordinary passive
feasibility. The final edge still has to meet the receiver and power limits.

The validator enforces the reviewed limits and checks physical plausibility, but it cannot detect every possible contradiction in a capture.

The synthetic worksheet accepts only the frozen equivalents.
The `independent-vectors` instrument model uses the console's operation
identity and dispatch interval. The waveform values are separate test
inputs. [ConsoleFake](../tests/support/ConsoleFake.h) itself uses continuous
power, 3600–5250 mV, 300 Ω and mixed timing on both routes. The simulated
switch and single-device timing below exercise the validator independently.
No waveform was acquired from the C++ fake.
The approved point inputs are `syntheticWorksheet` with `TestLine.h` nominal
timings. Use a 1 µs error as in the [stage 9 boundary](prompts/9_reset-slots.md).
Reserve that extra tick on reset high and both idle intervals. Thus 900 +
100 mm at 50 pF/m gives 50 pF and 130 or 180 pF including the other loads.
The two-load review is simulated separately. The R1 1 kΩ resistor includes
10 Ω tolerance and 1 Ω uncertainty. Exact comparisons reject added peers,
incomplete rows, modified bounds and unknown fields. No interpolation
to another fixture is allowed.

### Procedure and limits

1. Reconcile image, review, worksheet, [grant](verification.md#bench-authorization)
   and route without traffic. With the owner keep private originals and
   digest pins, expiry, revocation channel and independent live identity.
   Use separate discovery, observation, scratch and restoration grants.
   Check all reservations before starting, then identity and permission at
   entry, immediately before dispatch and after receipt. The fake owner
   uses a private snapshot per action and a monotonic clock. For real
   work the owner must supervise waits, changes and final triggers too.
   Stop on loss, replacement or cancellation. Preserve mandatory holds,
   quarantine unsafe release and charge any possible dispatch.
2. With no wire work establish acquisition baseline, then repeat with
   read activity and separately with any admitted programming workload
   across conversion boundaries. Compare deadline slack (deadline minus
   latest completion including error), jitter, latency and noise at
   every declared corner. Require nonnegative slack, no missed conversions
   and all owner limits met. Correlate CPU masking and bridge occupancy.
3. At both supply and temperature extremes use the longest path and
   heaviest load. Correlate master and far-end DQ logic with differential
   voltage at memory relative to its return, source, assist gate and
   current probe. Include startup, full reset/presence and both slot
   values. Logic alone cannot establish voltage or current capacity.
   Compare against the actual master guarantee, including its error.
   Check the [IDF](esp-idf.md#admission) or [Arduino](arduino.md#timing-and-copy-limits)
   constraints separately. Neither shell enables programming.
4. For originals at standard speed use 2.8–5.25 V and ≥300 Ω.
   Require startup ≥2 ms, reset low 480–640 µs (original DS24B33 alone
   can reach 960 after ≥10 µs preceding recovery), allow 60 + 240 µs plus
   final rise and recovery after the reset threshold crossing. For
   1 µs rise and 5 µs recovery this requires ≥306 µs, hence 307 ±1 µs
   for the single fixture. Mixed requires ≥480 µs (481 ±1 µs).
   The C++ callback adds the final rise separately to `resetHighNs`. Presence delay 15–60, width 60–240, sample 60–75
   µs. A mixed pulse can extend from 15 to 300. Include loaded rise and
   both sample margins. Use the common zero 60–120, one 5–15, read low
   ≥5, sample after low plus rise and by 15, slot ≥65 µs and enough
   time for recovery after worst rise. The replay intersects these with
   the narrower synthetic windows. No legacy shortcuts.
5. Before any scratch trial test an independently controlled dummy load
   without programming. Apply the [copy calculation](prompts/SILICON.md#copy-admission)
   to each speed, path and phase. Check normal resistor drive, sink and
   release separately. Include maximum target + peers + charging + board
   µA, guaranteed source current, source, switch or pull-up and loop mΩ,
   fixed and transient losses and overshoot mV. Round resistive loss
   upward after dividing µA × mΩ by 1,000,000. Subtract it and other
   losses from minimum supply. Add overshoot to maximum supply. Reject
   missing limits or negative margins. Recheck far-end power through
   the entire handoff, hold, cutoff and first later slot.
6. Apply [stage 57](prompts/57_hil-programming.md) independently per speed.
   [DS2431 Rev 16 pp. 2–4](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=4)
   needs 800 µA and 12.5 ms A1 or 10 ms A2+, starting 5 µs after
   the last E/S rising edge at standard speed and zero in overdrive.
   [Original DS24B33 Rev 6 pp. 2–4](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=4)
   needs 2000 µA and 5 ms from the edge. For zero offset take the
   floor crossing as the edge. No switched zero-offset trial without
   the manufacturer's maximum release-to-floor interval (OWE-Q023).
   Require floor by earliest edge + offset through latest edge + offset
   + duration. Confirm no overlap with low drive, autonomous cutoff,
   bounded release including recovery before the next slot even on stall.
7. For the synthetic A2+ switch, [copy vectors](../tests/test_copy_limits.cpp)
   with the stage 9 loop give 2500 µA × 150200 mΩ rounded up to 376 mV.
   Subtract 20 + 30 mV more from 3300 for 2874 mV. Add 50 mV for
   3350 mV maximum. Require this narrower loaded interval after error
   for both the specimen and dummy load. Ordinary high is bounded by the
   3300 mV source and the synthetic master low by its 200 mV sink bound.
   The synthetic release bound is the vector's
   10009 µs timer + 2 µs error + 6 µs recovery allowance. These extra
   simultaneous loads apply during assisted programming. Capture the
   controlled load separately from specimen current. Require confirmed
   release before further traffic.
8. Reserve every touched whole 8-byte row or 32-byte page including
   neighbors and repeated requests, even for an eventual equal skip.
   Keep the full corroborated expected unit, verified backup and separate
   restoration grant. Add one restore reserve per unit and two recovery
   reserves per original DS24B33 page. Reservation grants no recovery
   permission. Record attempted, uncertain, verified and restored units
   separately. Stop on mismatch or lost evidence. Never retry or restore
   after uncertainty. Exclude protection, OTP and permanent changes.

The other [stage 57 boundary vectors](../scripts/test_hil.py) use the
continuous paths in `test_copy_limits.cpp`. Zero peer, charging and board
load, zero additional impedance, loss and overshoot. Available µA equals
target µA. Minimum source less resistor drop equals 2800 mV and maximum
source is 5250 mV. Each current and voltage margin is zero. Release
limits below include 1000 ns rise, offset, hold and 5000 / 2000 ns
standard / overdrive recovery. The separate timestamp test adds 6 ns
for two adverse edges. These calculations grant no speed or copy access.

| Synthetic profile | Source min mV | Max Ω | Load µA | Release ns standard / overdrive |
| --- | --- | --- | --- | --- |
| DS2431 A1 | 3300 | 625 | 800 | 12511000 / 12503000 |
| DS2431 A2+ | 3300 | 625 | 800 | 10011000 / 10003000 |
| Original DS24B33 | 3400 | 300 | 2000 | 5006000 / 5003000 |

### Capture schema 1

[hil_capture.py](../scripts/hil_capture.py) defines closed integer JSON
records. Reject unknown versions, duplicate keys, extra fields or channels.
Limit each worksheet, load, metadata and raw file to 32 KiB before decoding.
Allow at most 256 wire operations with 16 ordinary channels plus two
powered channels. Synthetic channels have two contiguous bins. The owner
specifies 1–256 bins per channel subject to the same file limit. At most 16 MiB for the
pairs. Reject dropped, clipped, overrange or partial intervals. Keep the
original private upload separate from any derived result. Synthetic
counters exercise the interface. Physical instrument adapters and
corner-specific calibrations belong to 66.

- `captures/N.json` binds exactly one parsed terminal to session, boot,
  sequence N, command, profile, workload, route, identity generations,
  image and worksheet digests, caller and exposure, timestamps and
  payload SHA-256. Its `bounds` store the derived adverse channel spans.
  Finalization binds the ordered canonical metadata (one LF each) by
  SHA-256. Include every wire operation with tx or rx, including
  discovery. A manually stepped job retains its original sequence and
  submission. Require the exact set with no extras.
- `captures/N.raw` is separate instrument JSON. Include
  `evidence`, `operation_sha256` over the canonical identity and operation,
  `samples` and `markers_ns`. Each channel gives consecutive
  `[start_ns,end_ns,min,max]` gated extrema records. Time zero is
  submission. Multiply the runner's integer µs interval through receipt
  after recovery by 1000. For ordinary channels extend both ends
  by synchronization error plus drift (1 ns total in the simulation).
  For powered voltage and current cover exactly floor through first loss.
  Adjacent endpoints must agree. Timing counters cover the whole named
  event class. High, low and powered probes gate on their respective
  states. A powered record also reports low release, device edge, assist,
  floor, first loss of guaranteed power, confirmed release and next slot
  on that same timeline. `load.json` records the prior dummy-load control.
  The final device edge must allow the measured minimum zero after
  all prior resets and slots including
  preimages, selection, staging, inspection and copy authorization. After
  release and recovery allow the completion byte and verification pair.
  The A2+ fixture needs 16 resets and 2903 whole slots before the last
  zero, then 6 resets and 1128 slots. Original B needs 10 and 2535,
  then 6 and 1512 respectively. Use the captured lower intervals.
  Charge each reset and whole slot once. Replace the last authorization
  slot by the measured zero and edge-to-next-slot time, including offset,
  hold, release and recovery. Fit that sum within host and device time,
  and each step within its own device time. The first reset recovery can
  predate the interval. For each later reset count any minimum recovery
  beyond a full preceding slot, including on both sides of a copy.
  Compare the longest effective low with the shortest recovery. A 75 µs
  slot can contain a 62 µs low and 13 µs high or a 7 µs low and 68 µs
  high. No recovery may exceed a whole slot. Pair delay and presence width
  in aligned bins. Otherwise use the independent maxima.
- Metadata fixes input, instrument, unit, acquisition range, resolution,
  uncertainty and basis, clipping, overrange, count and drops. Synthetic
  20-bit ns, 13-bit mV and 12-bit µA counters use one unit per count.
  Widen each extreme by one quantization count plus one calibration count
  and timestamps by one further ns of clock alignment. Use adverse ends
  independently and accept equality. These are simulated equipment
  settings. Map each input on an instrument to a single quantity.
  Require a bin at least one sample period wide. Timing resolution
  cannot be finer than that period. Both the period and 0.35/bandwidth
  must fit the measured rise and fall after uncertainty. SHA-256 binds
  bytes for comparison and provides no recorder authentication.

### Separate flash rehearsal

The [24Cxx standalone separation](prompts/SOURCE_MAP.md#tooling-and-project-files)
is implemented by `flash_plan` and `rehearse_flash` in the worksheet module.
Use [the pinned tool](../scripts/check_arduino.py) for the fake plan,
pioarduino 55.03.311 and esptool 5.3.0. Require an explicit simulated port,
target, reset policy, board and fixture revisions, driver campaign and
digest of the supplied image. Pin the complete request under a separate
flash grant. Recheck before and after the fake executor, stop on any
nonzero result and never invoke it during observation. No tool discovery,
installation, board reset, automatic target or real command is provided.
The owner must freeze the actual tool, image layout, reset behavior and
independent permission before a separate attended installation.
