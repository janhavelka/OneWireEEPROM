# Offline bench runner

Use [hil.py](../scripts/hil.py) from a full checkout. The command line never
opens a serial device. `--plan` lists the remaining software and case
dependencies. `--check-software` also exits 2 while that handoff is pending.
Neither evaluates a private grant.

For the complete case matrix, private owner interface and independent
offline audit see [the stage 66 handoff](hil-rehearsal.md).

For version 1 electrical replay use the [synthetic worksheet and
capture procedure](bench-protocol.md). Freeze it before the native run
and supply the same worksheet on replay. A plain transcript cannot
establish electrical coverage.

## Try a simulated soak

Use console Python 3.10 or later. These commands use a single-configuration
CMake build. On Windows use `python` and the matching path to
`console_host.exe`. Use a fresh private destination for each acquisition.

~~~sh
cmake -S . -B build -DONEWIRE_EEPROM_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --target console_host --config Release
python3 scripts/hil.py --template page > build/page.json
python3 scripts/hil.py --dry-run build/page.json
python3 scripts/hil.py --native build/page.json --console build/console_host --evidence build/page-run
python3 scripts/hil.py --replay build/page.json --evidence build/page-run
~~~

Save the template as ASCII or UTF-8 without a BOM. Windows PowerShell 5
users can pipe it to `Set-Content -Encoding ascii build/page.json`.
Only pass a trusted, locally built fake to `--console`. The process
accepts test-owner setup separately from [protocol 1](prompts/CLI_CONTRACT.md).
The three baseline fixtures share the default compiled registry.

| Template | Public ID | Selection |
| --- | --- | --- |
| `row` | R1 | DS2431 A2+ on simulated port 0 with another responder |
| `shared` | P2 | Original DS24B33 on that same wire |
| `page` | P1 | Original DS24B33 on the independent port 1 |

For an optional observation fixture, start a fresh build with the option
below. Substitute its template name for `page` in the four Python commands.

| Template | Extra CMake option | Owner selection on simulated port 1 |
| --- | --- | --- |
| `ds24b33a` | `-DONEWIRE_EEPROM_PROFILE_DS24B33A=ON` | ID 6 with a DS2431 A2+ peer |
| `ds28e07` | `-DONEWIRE_EEPROM_PROFILE_DS28E07=ON` | ID 8 alone |
| `ds2433` | `-DONEWIRE_EEPROM_PROFILE_DS2433=ON` | ID 9 with a DS2431 A2+ peer |
| `ds2430a` | `-DONEWIRE_EEPROM_PROFILE_DS2430A=ON` | ID 10 alone |
| `ds28ec20` | `-DONEWIRE_EEPROM_PROFILE_DS28EC20=ON` | ID 11 alone |
| `ds28ec20a` | `-DONEWIRE_EEPROM_PROFILE_DS28EC20A=ON` | ID 12 alone |
| `gx2431` | `-DONEWIRE_EEPROM_PROFILE_GX2431=ON` | ID 24 alone, GX2431D V7.3 |
| `gxe00` | `-DONEWIRE_EEPROM_PROFILE_GXE00=ON` | ID 25 with a DS2431 A2+ peer |

Each template expects one additional profile. For a combined build, include
every compiled profile in registry order in `profiles`. The runner checks
the exact rows before discovery. The owner selects the exact part before
startup. Fixtures in the same family deliberately use the same synthetic
ROM. All eight plans require `observe` and the `synthetic-observe` grant.
They reject worksheets, programming authority and live endpoints.
None supplies a firmware route.

The `ds28ec20` and `ds28ec20a` plans cover all 2,560 ordinary bytes
in five 512-byte windows. Each page starts a new A5h frame with both
address bytes, 32 data bytes and the inverted CRC16. Each window has
its own CRC32 check during the benchmark. The runner compares each
window to the matching slice of the baseline. A failed or incomplete
page read leaves the observation inconclusive. The console refuses
whole-device `selftest` and paired `stress` for both variants.
`protection` and `lock` each use two F0h reads at 0A00h. ID 11 has the
block lock set, ID 12 the register lock. No write route is available.

The `ds28e07` and `gx2431` plans share the ROM used by `row`. Each reads
128 ordinary bytes in pairs of eight-byte rows. Both `protection` and
`lock` separately read 0080h through 0087h twice. The fixture checks
for a set copy lock on ID 8 and a clear copy lock on ID 24. Page modes
also differ. Neither query exposes raw register bytes or changes the part.
A clear copy lock grants no write authority.

On the native row and block control queries and the DS2430A lock query, a passive
refusal needs zero callbacks. A complete pair needs 275 callbacks.
The simulated buffer error at unlock adds a quarantine callback.
The runner treats contradictory results, partial traces and unverified
cleanup failures as inconclusive.

The `ds2433` and `ds24b33a` plans share the ROM used by `page`. On port 1,
each reads 16 pages twice with F0h and a two-byte address. Page data
vary across the high address boundary. DS2433 changes the target address
and preserves the scratchpad. DS24B33A reloads it. The latter advertises
edit support in the registry, but this port offers only reads. Its 6 ms
copy hold is checked as diagnostic metadata. No copy is attempted.

The `ds2430a` plan uses `observe` only. It replaces the simulated device
on port 1 with a 32-byte EEPROM and an unlocked application register.
The [lock query](prompts/CLI_CONTRACT.md#protocol-1-grammar) checks
two 66h/00h frames. Each EEPROM pair sends F0h with a one-byte address
twice. Both pairs require 26 transmitted bytes including ROM selection.
The native trace checks the key, offsets, target and absence of copies.

The `gxe00` plan observes the EEPROM only. It expects two devices during
discovery. Each corroborated read acquires all 32 bytes twice with F0h
and address 00h. The simulated page contains A0h through BFh. ID 25
has no lock query.

A completed dry run, simulation or replay exits 0 with `live_pass` false.
`--require-live` rejects all three. Exit 2 means rejected, 3 a failed
operation or limit, 4 inconclusive evidence. Never resume by sending a
pending command. Inspect the first failure and account for possible effects
before any separately admitted investigation.

## Plan and limits

Keep the template keys. Times are integer microseconds and ranges
are [offset, length] in bytes. Use the exact firmware version, commit,
framework and build token, session and boot, supported port and profile rows,
operation mask, target ROM, inventory and generations. Use the private setup
and grant references for that installation. The entire ordinary image in
`baseline` is lowercase hex. The runner requires current permission for
that image and telemetry. A ROM family or equal capacity cannot substitute
for an independently established profile.

- `soak` follows the [read-only schedule](prompts/ASSURANCE.md#read-only-soak).
  The default has three slots over 45 simulated seconds. Preflight and final
  image checks consume the total budget. Each slot rotates one unit, checks
  whole-image CRC32 and both F0 acquisitions per unit, and checks diagnostics
  and heap. No failed read, loss, missed slot, extra transfer or change in
  identity is tolerated. Heap floors, maximum free-byte drop, queue bounds
  and lateness are inclusive. Each command must still fit its slot.
  The runner checks the schedule and grant again after the input queue
  check, immediately before submitting bytes. One deadline runs from
  command entry through permission checks, journal preparation, any
  reservation, submission, receipt and trailing loss and grant checks.
  A pause cannot extend it. Final checks and endpoint close must finish
  by the total deadline.
  The reported queue high-water mark must cover all records queued
  together by any prior dispatch, counting one LF per record. Each record
  must fit the formatter's 6,143-byte output limit including that LF.
  The last two requests in every campaign are `heap` then `diag`, so
  the final loss counters cover the heap exchange. The diagnostic
  snapshot precedes its own reply. The preceding reply must
  have drained, and byte counts must cover all observed frames. A fresh
  native process starts with transfer epoch 1 and zero activity. Its byte
  totals and peak must match exactly. A persistent endpoint can have
  earlier traffic. Its initial peak cannot combine that traffic with the
  version reply or exceed the 12,288-byte console queue.
  The runner compares byte deltas with the actual protocol frames,
  checks the driver state and settings, and reconciles physical attempts
  and elapsed callback time. No retries, recovery, edits or restoration.
- `observe` runs one to eight benchmark rounds. It compares full reads,
  checksums, last-unit verification, text across a boundary, watch and
  optional read-only stress. `procedures` adds simulation-only rejection,
  explicit recovery and a timeout sweep with reinitialization and a check
  of the original setting. The out-of-range read fails during planning,
  before lease acquisition. It requires zero callbacks and null `release`
  and `cleanup`. Only a start that acquired a lease can report a rollback,
  with both the release result and the cleanup state.
- `program` requires an independent finite maintenance plan. See
  [programming](../scripts/test_hil.py) for synthetic examples. Each
  canonical command supplies the caller offset, intended hex and the full
  expected image of every touched unit. Use the verified backup initially
  and the last verified state thereafter. The runner expands crossings into
  separately admitted unit jobs. It retains both spans, checks all
  reservations first and charges before sending. Reserve one attempt per
  step even for equality, one restoration per exposed unit, and two
  recovery attempts per original DS24B33 page. Only an explicit restore
  with its own authority may put changed bytes back, even one at a time.
  Only a synced `resolved` record clears a pending step. Replay must match
  that record exactly. Equality and a proven stale preimage return the
  debit at that point. A confirmed copy keeps the charge. Missing or
  inconsistent resolution leaves the step and its debit pending.
  The timeout must cover at least the registered copy hold of 12,500 µs
  for DS2431 A1, 10,000 µs for A2+ or 5,000 µs for original DS24B33.
  The owner and driver must also allow for transfer and safe release.
  A manual step keeps the original command deadline. The native console
  queues its acknowledgement and the job result before draining either.
  If their combined size exceeds the limit, the runner stops with the
  debit pending and sends no restore.
  The native single-unit `stress_mix` grant adds a targeted probe before
  the conditional edit. The runner checks its separate manual step,
  callback trace and acknowledgement before advancing on the original
  deadline. Validate step timing in the terminal result.
- `program-timeouts` is a simulation-only maintenance sweep. See
  `timeout_program` in [the runner tests](../scripts/test_hil.py).
  Use the same backup, whole-unit authority, hold and cumulative wear
  rules as `program`. Supply three aligned, one-unit uniform `fill`
  steps. Each needs its own `ref`, full post-rebind `binding` and
  `deadline_us` of 100000000, 110000000 and 120000000 respectively.
  The last setting returns to the initial deadline. Each change advances
  connection, configuration and bus epoch once. Reselect, initialize,
  selftest, stress and check diagnostics before a fresh single-use grant.
  Check the expected unit, fill conditionally and verify the whole unit.
  Stop at the first discrepancy or missing reply. Keep the backup and
  unresolved debit without retry, automatic restore or further settings.
- `program-soak` exercises additional grant and cycle gates in dry run.
  Scheduled execution needs a separately admitted case in the stage 66
  matrix. A programming workload is never admitted by the read-only soak.

## Evidence and owner boundary

Keep plans and run directories outside Git and uploads. Use a private parent
with appropriate permissions, including its inherited Windows ACL. Keep
the original grants separately. `private.jsonl` contains the plan, runner
source digest, baseline digest, monotonic timestamps, exact frames, native
callback observations, pending and resolved debits, and final digest.
`backup.bin` contains the verified preimage for a programming run.
Replay requires the same runner sources, complete final record and matching
`summary.md`. The summary is the redacted review copy. Its SHA-256 covers
the private records preceding finalization, including the frozen options
and baseline digest. It reports per-command times and the slowest operation.
The digest detects drift. It does not authenticate a recorder. Keep the
original run intact. Do not edit an old transcript to match a new runner.
The fake host clock advances by the simulated terminal duration plus
1 ms per exchange and jumps to scheduled waits. Device times come from
the simulated transport. Neither measures board latency.

The send checkpoint's `at` and the exchange's `start` mark command entry.
The private journal times submission (`submitted`), terminal receipt
(`received`), trailing checks (`end`) and campaign closure (`closed`) from
the same monotonic origin. A timing refusal before submission records
`blocked`. A `failed_exchange` retains the reason, available timestamps
and up to 16,384 bytes in `raw_hex`, with a truncation flag. Late replies
and replies followed by loss are diagnostic only. A short write or
absent reply supplies no receipt time. Native framing and decoding failures
retain the reply prefix, including any acknowledgement and any oversized
or extra reply bytes up to the same cap. The simulated receipt time
is available only if the reply durations were decoded successfully.
Replay never interprets failed exchange bytes as a terminal result.

Host times in the summary cover submission through receipt. For live
records, device time may exceed that interval by at most 2 µs plus
200 ppm of the interval rounded up to whole microseconds. The owner
must verify those clock bounds. On capture and replay, both intervals
must also cover the minimum traffic time less the same allowance
calculated on that minimum. This lower bound applies to simulations too.
Each completed step must independently cover its own traffic with the
same allowance applied to its own minimum. Reads and verification require
one pair per step. An edit or restore requires a preimage pair and, on
DS2431, a control pair, even for equality or a proven stale preimage.
A changed unit also requires copy traffic, the hold and a readback pair.
Even on cancellation or failure, completed steps must fit. Two completed
acquisitions establish the pair's traffic even if the data conflicts.
An incomplete or unstarted step has no full-step minimum. Contradictory timing keeps
the terminal outcome in the evidence and makes the verdict inconclusive
before resolution or another command. The simulator reserves 1,000 µs
outside dispatch per automatic step or for the paused poll before a
manual edit. Firmware has no such fixed polling interval.

Each Search ROM costs 200 slots including the opcode. Each corroborated
pair requires four searches and two Match ROM frames. A changed unit
adds one search, three scratchpad frames and the profile hold. Count
each transmitted and received byte once and add the search triplets.
The hold can overlap the end of the last authorization slot, so count
only its minimum low time and programming offset before the hold.
For DS2431 this is 52 µs (rounded down) plus 5 µs on a DS2431-only
line. With original DS24B33 also present, the common zero low is 60 µs.
The mixed A2+ edit or restore therefore needs 293,200 µs before allowance.
Use the reviewed line population. ROMs alone cannot establish provenance.
Each search and matched frame needs a 480 µs reset low and at least
305 µs high (480 µs for mixed families). Both admitted standard-speed
profiles use 65 µs slots under the [full-range limits and Q022](first-profile-evidence.md).
See [DS2431 Rev 16, pp. 2–4, 16](https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=2)
and [DS24B33 Rev 6, pp. 2–4, 18](https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=3).

Between diagnostics the runner sums the resets and ordinary slots that
[TransportCall](../src/Transport.cpp) completes inside callbacks. It
excludes host waits, polling, pre-reset idle, the final powered slot
(the callback can return before the rising edge), the offset and the
autonomous hold. Allow one microsecond of quantization per reset and
ordinary slot, covering a master with separate bit callbacks. Apply the
clock allowance once to the accumulated minimum. The transfer counter
must grow by at least that much and at most the device time available.
The simulator must account for all device time outside its polling waits.
The runner accepts only the fields for the requested protocol 1 command.
ESP32 heap samples and transfer indices use unsigned 32-bit values.

Supply a closed [Live](../scripts/hil_io.py) adapter only through the
[attended campaign](hil-rehearsal.md#one-attended-invocation). Direct
calls to [execute](../scripts/hil_campaign.py) cannot admit Live.
The campaign supplies a single-use session after checking its pinned
inputs, operator checkpoints and private approvals. `require_live`
does not grant access. No simulated reply receives live credit.
Supply a monotonic microsecond clock with bounded waits, a closed byte
endpoint with loss detection, and a private owner implementing image
verification, pre-open modem policy, current grant checks and per-step
reservation. Bind the exact firmware image, SDK and configuration in
`verify_image`. The supplied IDF shell uses backend 1 and Arduino uses
backend 2. Grant and image checks must return the Boolean value true.
The runner passes copies to owner callbacks. A callback that changes
the plan or step invalidates the run.
The owner must enforce expiry and revocation during waits and holds,
install the full conditional step for its exact session and sequence and
persist wear across campaigns. The terminal ticket alone carries no grant.
The supplied firmware examples have no general maintenance hook.
No physical adapter, credentials, flashing, board reset or qualification
are supplied. Follow [bench authorization](verification.md#bench-authorization)
and the later capture and rehearsal gates before any bench use.
