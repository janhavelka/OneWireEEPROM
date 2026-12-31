# Offline bench runner

Use [hil.py](../scripts/hil.py) from a full checkout. The command line never
opens a serial device. `--plan` lists the remaining software and case
dependencies. `--check-software` also exits 2 while that handoff is pending.
Neither evaluates a private grant.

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
The three synthetic fixtures share the compiled registry.

| Template | Public ID | Selection |
| --- | --- | --- |
| `row` | R1 | DS2431 A2+ on simulated port 0 with another responder |
| `shared` | P2 | Original DS24B33 on that same wire |
| `page` | P1 | Original DS24B33 on the independent port 1 |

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
  check, immediately before submitting bytes. Preparation and trailing
  loss checks consume the original command timeout.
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
  of the original setting.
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
  The timeout must cover at least the registered copy hold of 12,500 µs
  for DS2431 A1, 10,000 µs for A2+ or 5,000 µs for original DS24B33.
  The owner and driver must also allow for transfer and safe release.
  A manual step keeps the original command deadline. The native console
  queues its acknowledgement and the job result before draining either.
  If their combined size exceeds the limit, the runner stops with the
  debit pending and sends no restore.
  `program-soak` exercises the additional grant and cycle gates in dry
  run only. A programming workload is never admitted by the read-only soak.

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
The fake host clock advances in 1 ms increments between
replies and jumps to scheduled waits. Device times come from the simulated
transport. Neither measures board latency.

The private exchange record timestamps preparation (`start`), submission
to the endpoint (`submitted`), terminal line receipt (`received`) and
completion of the loss check (`end`) relative to the campaign start.
Replay uses the same submission limit. Host times in the summary cover
submission through receipt. For live-origin records, including replay,
device elapsed time may exceed this interval by at most 2 µs for combined
clock quantization plus 200 ppm of the host interval rounded up to whole
microseconds. The owner must verify these clock bounds before use. They
are admission limits. Native simulation uses independent
virtual clocks and skips only this comparison.

For later integration the owner can pass a [Live](../scripts/hil_io.py)
adapter to [execute](../scripts/hil_campaign.py) with `require_live=True`.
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
