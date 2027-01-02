# Shared driver console

Keep parsing and formatting in `examples/common`. Arduino and ESP-IDF own only
resource setup, byte I/O and callback binding. The production library has no
terminal, pins or logging dependency.

| Command group | Required behavior |
| --- | --- |
| Help, build identity, status, last result | Passive snapshot with no wire traffic |
| Discover, probe, select, read, verify | Explicit bounded operation. Distinguish selection from observed response. |
| Update and scratch test | Explicit target and expected generation. Both the caller span and the [whole physical-risk span](EVIDENCE.md#mutation-evidence-by-physical-unit) must lie within ordinary memory. Require maintenance authority, cycle budget, backup and readback for every exposed unit. |
| Bus recovery | Explicit owner action with a fresh binding check under [D028](CONVENTIONS.md#ownership-and-hot-plug-behavior). No memory mutation, including D036 interrupted-copy recovery. |

Follow the 24Cxx and MB85RC help layout. Use a cyan title, green section
headings and a 32-character command column in ANSI mode. Provide plain output
for transcript comparison and machine capture. Support `help`, `?`, topic help
and per-command help. Keep one command table and reject ambiguous aliases.
Match AT21CS11's single-device bring-up shell and separate multi-device example.

Cap input length, parse integers with range checks, drain malformed lines and
reject ambiguous commands. A reconnect invalidates stale requests. Log build,
session, operation, status, phase, counts and uncertainty without exposing
secrets. Keep raw destructive commands, OTP and lock changes off the normal
console. A bench runner must distinguish replay, observation and authorized
programming. Bound output and make incomplete captures distinguishable.

## Common command protocol

Stage 30 owns a single command table shared by help, dispatch and native tests.
Record canonical spellings, exact aliases, argument counts and units, valid
ranges, single-wire or multi-wire routing, effects and required permissions.
Keep a connector hint, bus-wide reset presence and targeted ROM response
distinct. Never infer the write target from enumeration order.

Freeze a versioned machine format for stage 33. A handshake identifies the
firmware build, boot, session, capabilities and protocol version. Include
the [version and source commit](CONVENTIONS.md#version-and-source-identity),
the [compiled selection](CONVENTIONS.md#static-profile-selection) and
the supported operations per exact profile, backend and speed. For
memory requests require the exact combination in both the runner and
command processor. Reject missing or stale combinations before reset.
Keep ROM inventory available under profile ambiguity. Never infer
authority from an advertised capability.

Each request carries a sequence number. Each accepted request has one terminal record tied
to that session and sequence. Use these identifiers for the framing role of
24Cxx `hilmark`. Echoed user text cannot establish completion.
Include the following where applicable.

- Route, ROM, exact profile, backend, speed, connection and configuration generations.
- Requested range, exposed physical units, status, protocol phase, original detail and cleanup outcome.
- Accepted, completed, verified and skipped counts, physical copy attempts,
  first mismatch and uncertain range. Mark unavailable evidence explicitly.

Reject unknown versions, malformed commands, duplicate or stale mutation IDs
and changed identities before dispatch. Reset session state on reconnect or
sequence exhaustion. Require a fresh handshake and authority. If a command
may have reached the device but its reply is lost, mark it unresolved. Never
infer failure without effect, replay the command or silently restore a backup.

Stage 33 tests the compiled native command engine against the runner using
the test-only transport. Cover two ROMs sharing a wire, two independent lines
and one device removed while the other still answers. Stages 36 and 37 check
the firmware shells separately. Keep permission, backup persistence and per-unit
wear accounting with the owner or host.

## Diagnostic commands

Stage 30 shares these semantics across plain, ANSI and machine modes.
Record units, bounds, availability and counter epochs in the catalogue.

- `xfer_stats` reports physical attempts by operation (including reads,
  probes and programming attempts), byte counts, failures and elapsed
  time separately from logical calls and health. `xfer_assert` compares
  exact totals and per-kind counts with no bus I/O or state change. Report
  mismatches as failures. `xfer_reset` resets only a local display
  baseline while idle, outside a campaign. Never clear health, wear or
  evidence. Mark counter saturation and refuse assertions across counter
  epochs, saturation or missing observations.
- `console` reports connection, RX and TX byte counts, observable RX
  overflows, dropped TX bytes, write timeouts, formatting truncation,
  queue occupancy and high-water mark. Distinguish an unobservable
  receive loss from a measured zero. Bound work under backpressure.
  Never let blocked output extend a deadline or delay safe release. `heap`
  reports free, minimum-ever free and largest free block in bytes for a
  named memory pool. Use shell callbacks only. Missing measurements are
  unavailable, never synthesized zeros. Keep these commands bus-silent.
- Expose passive settings, geometry, limits, health, progress and last
  errors. Include active and staged settings, ROM and supported profile
  and speed listings. Offer private raw ROM and decoded fields with CRC
  status. Distinguish configured identity from observed bytes. Never
  infer a manufacturer or exact part from a family code.
  Bind configuration changes to an idle owner, invalidate stale
  generations and require explicit initialization. Allow checked timeout,
  transfer limit and health threshold settings within the reviewed bounds.
  Reject unbounded deadlines and overrides of profile timing. Include discover,
  targeted probe, shutdown and cancellation. Escape untrusted bytes in
  bounded hex, text and printable-string searches. Keep raw text out of
  machine framing. Support bounded verbosity and color in human mode.
- Support automatic polling and explicit `job` steps by request ID.
  A step admits at most one complete unit after whole-request preflight.
  Pause only at a safe boundary with bounded lease retention. Continue
  enforcing the original deadline, cancellation and authorization while
  paused. Never pause a hold, retry a copy or let a late step revive a
  terminal job. Retain its result for passive inspection.
- `crc` reads one checked range through stage 27 CRC32. `selftest` reads
  **all ordinary memory** in address order, reports coverage, byte count,
  health and CRC32. Refuse an incomplete map or insufficient permission.
  Exclude control, reserved and secret regions. A partial read, changed
  generation or cleanup failure cannot yield a valid checksum or pass.
  For [soak samples](ASSURANCE.md#read-only-soak) request the public
  driver's corroborated reads and report their integrity and counts.
  Compute CRC32 over those bytes once. A checksum alone cannot attest
  to the acquisitions.
- `protection` and `lock` are read-only queries using only documented safe
  status fields and [control evidence](EVIDENCE.md#read-integrity-and-preservation).
  Require the exact supported target. Refuse unsupported queries before
  traffic and report inconclusive state explicitly. No security dumps.
- `stress` rotates paired comparisons through approved ordinary ranges.
  `watch` samples one fixed range. Require finite positive count and
  interval, bounded total bytes and output, one absolute deadline and
  cancellation. Stop on first fault, disagreement in stress, target
  change or loss of authority. Report rounds, bytes, timing and first
  failure. Neither command can program, recover or restore. Keep the
  MB85RC write/read stress and destructive self-test cases in the
  separate maintenance suite. Never alias them to `stress` or `selftest`.
- Restrict write, fill, verified update, typed and transfer demos, mixed
  stress, read/write pattern suites and seeded random benchmarks to
  explicit maintenance requests. Report per-operation counts, timings,
  verification and retained backup state. Separate primary and restore outcomes.
  Predeclare a finite operation list, intended bytes, deadline and maximum
  attempts. Apply the update and scratch gates above at **both** endpoints
  for every mutation, including any independently authorized restoration.
  Require a durable verified backup and per-unit reservation before dispatch.
  Bind each step to the complete expected unit from that backup or the
  last verified step on that unit. Keep this expectation across pauses.
  Use [conditional `writeOnce`](27_memory-convenience.md) after admission.
  For restoration the backup supplies the intended bytes and the last
  verified state supplies the expected bytes. On drift stop before a
  skip or staging and retain the backup. Never rebase a job on new reads.
  Recheck authority before each possible mutation. Stop on any fault,
  changed identity or exhausted budget. Preserve uncertain results.
  No interactive confirmation, benchmark or alias supplies authority.

## Protocol 1 grammar

Machine input is ASCII with one LF or CRLF-terminated request per line.
The frame is `1 session sequence command [arguments]`. Spaces and tabs
separate tokens. A frame fits 192 bytes before LF and 16 tokens, including
the envelope. CR is legal only before LF. Control bytes, receive loss and
overlong input invalidate the whole line. The parser drains through LF.
Numbers are unsigned decimal or hexadecimal with a lowercase `0x`
prefix. ROMs are 16 hexadecimal digits in wire byte order with valid
CRC. The first frame can use session zero with `version`. It returns
the session for subsequent frames. Sequences increase strictly through
the session, including control and rejected commands with valid envelopes.
Sequence zero is invalid. The largest unsigned 64-bit sequence is
reserved for exhaustion. It is rejected, cancels remaining work at a
safe boundary and requires a higher session and a new handshake. A
reconnect retires the old request and its queued or undelivered output.
The host must treat a lost mutating reply as unresolved.

The [compiled catalogue](../../examples/common/Protocol.cpp) fixes the
aliases, arities and risk used by parsing, help and dispatch. Its machine
help rows contain `[name,aliases,min,max,risk,usage,available]`. Aliases
are space-separated. Availability is 1 or 0 for a selected target,
and null for route-independent commands or an unresolved target. Risk values are
`0` passive, `1` owner control, `2` observation and `3` maintenance.
Human plain and ANSI shells also accept unframed commands and assign
sequences. ANSI is available only for human output.

| Commands | Arguments and effect |
| --- | --- |
| `help`, `version`, `profile`, `status`, `last`, `settings`, `diag` | `help [topic-or-command]`. The others take no operands. All are passive. `diag` includes status, console and transfer snapshots. |
| `preview` | `command` names a maintenance entry. Show the selected owner's proposed steps without payloads, reservation, grant or traffic. |
| `discover`, `select` | `discover port` inventories up to eight ROM observations. `select port rom` chooses an owner-listed route and ROM without traffic. Port IDs are 0–7. |
| `probe` | `[ROM]` on the selected route. With no operand probe the selected driver as before. With a full CRC-valid operand pass it to the observation owner in `Route::probeRom` and use one `Bus::checkTarget` pass. Keep the selected ROM and both drivers' health unchanged, including on absence. |
| `page` | `offset` in the selected ordinary partition. Use `nextUnit` with the programming boundary. A byte must exist at that offset. No traffic on success or refusal. |
| `timeout` | `[callback_us]` while idle. Query or stage and apply a positive per-route callback budget within the backend ceiling and qualified waveform bounds. Success on a change retires the binding. Select and initialize again. The original job deadline remains independent. |
| `stats` | `[reset]` while idle. Reset only the local display baselines for completed jobs and available transfer counters outside campaigns. Preserve health, the last result, wear, durable records and the independent `xfer_stats` baseline. |
| `init`, `recover`, `shutdown` | No operands. Use the selected route. Recovery uses the fresh owner admission and retires the selection. Shutdown is an explicit owner action. |
| `set` | `deadline_us max_bytes offline_threshold`, with ranges 1–2³¹−1, 1–512 and 1–255 respectively. The byte limit covers the sum of all requested steps, including repeats, verification and the whole selftest. Control queries require one byte for DS2430A lock status, 32 for DS28EC20/A and eight for row controls. The owner applies the change and retires the binding. |
| `read`, `text`, `crc` | `target offset length`. The console uses checked data. The byte limit bounds length independently of the starting address. `crc` calls the stage 27 range helper. Read returns hex. Text returns a JSON-escaped ASCII representation. |
| `verify`, `find` | Append `expected_hex` or `hex_pattern` to `target offset length`. Verify compares each requested slice. Find returns the first matching chip offset. |
| `strings` | `target offset length`. Report chip offsets and lengths of printable ASCII runs of at least four bytes, including runs across adjacent slices. |
| `selftest`, `protection`, `lock` | `target` only. Selftest reads the whole ordinary region. The control queries report decoded protection or unsupported and accept no setter. |
| `stress`, `watch` | `target offset length rounds interval_us`. Counts are positive. The interval of 1–2³¹−1 µs is the minimum between consecutive step starts, even after a late poll. Stress traverses approved programming-unit slices. Watch repeats one slice within a unit. A job admits at most 64 steps and 512 total requested bytes, including repeats. |
| `update`, `fill`, `scratch`, `typed_demo`, `rw_suite`, `xfer_demo`, `stress_mix`, `randbench`, `restore` | `target ticket connection configuration master`. The owner must provide a private immutable plan keyed by the exact frame, target and finite reservation. The ticket alone grants nothing. Restoration uses a separate command, reservation and plan. |
| `job` | `auto 0\|1`, `step id`, `cancel id` or `take id`. Stage at most one unit per step. A terminal result blocks new jobs until the matching take. The step/cancel/take acknowledgement has its own sequence. |
| `xfer_stats`, `xfer_assert`, `xfer_reset` | Stats and reset take no operands. Compare `epoch calls probes reads copies tx rx failures elapsed_us` exactly. Reset saves an idle local baseline outside campaigns. |
| `console`, `heap`, `color`, `verbose` | Telemetry takes no operands. Color and verbosity accept 0 or 1. Machine output stays plain JSON. |

`target` expands to `profile speed backend` in that order. Profile IDs
are the stable [registry IDs](../../include/OneWireEEPROM/Profile.h).
Speed zero is Standard. Backend IDs come from the owner. Offsets are
partition-relative at admission and chip-relative in result ranges and
mismatches. Byte payloads are hexadecimal pairs. The line size also
bounds literal comparisons and search patterns.

The new operands and commands extend protocol 1. Discover them with
`help`. Existing valid frames retain their grammar, including the three
operands of `set`. The original diagnostics and handshake retain their
field sets. Mixed plans need an updated reader for the additional probe
action and its count. The owner defines the plan and the generic framing
is unchanged, so there is no version bump. Inspect `preview stress_mix`
before using that demo. A reader limited to actions 0 through 4 must
decline the mixed plan.

## Protocol 1 terminal JSON

Each accepted input has one newline-terminated object. Frames with a
decodable envelope rejected by version, session, sequence, command spelling
or arity checks carry `request_accepted:0`. Lines that cannot be framed
or decoded increment the rejection counter without a terminal object. `protocol`,
`session`, `sequence` and `boot` correlate the result. `build`, `version`
and `source` come from shell-supplied identity. Checkout replays use synthetic
revisions. The [packed host check](../distribution.md#verify-fixtures-and-source-selection)
uses the linked library's version and revision.
`command` is the canonical command or null for a rejected
spelling. Route fields are `port`, `backend`, `speed`, `rom`, `profile`,
`epoch`, `connection`, `configuration` and `master`. A resolved request
records the selected generations even if authority subsequently expires.
A failed lookup for `select` or `discover` reports an unresolved route
(zero identifiers and null ROM). It leaves the prior selection intact.

- Handshake and profile replies include `max_line`, `max_job_bytes`, active `limit`,
  `max_units`, `ports` and `profiles`. Port rows are
  `[port,backend,speed,operations]`. Profile rows are
  `[profile,speed,operations,capacity,unit_bytes]`. Intersect the two
  operation masks, using the public `MemoryOp` bit positions for Read,
  Corroborate, ReadControls and Edit (bits 0–3), plus ReadLock (bit 11)
  for DS2430A. The mask is capability, independent of session authority.
  For ID 10, `lock` requires ReadLock on that route and reports
  `application_locked` as 0 for FFh or 1 for FCh. A failed driver call
  reports null, even after both acquisitions if cleanup failed. Count
  only status frames with successful target checks on both sides.
  The one-byte lock range starts at zero in its own region. No register
  bytes, lock changes or DS2431 `copy_locked` field accompany this query.
  For IDs 8 and 24, both `lock` and `protection` use ReadControls.
  Each reports `copy_locked` (0 or 1) and four `protection` values in
  page order (2 open, 3 protected, 4 emulated). A failed control read
  reports null for `copy_locked` and omits the page values. A cleanup
  error after a corroborated pair preserves the eight-byte count and
  both acquisitions. Neither query publishes the raw bytes.
  For IDs 11 and 12 both queries read the 32-byte register page twice.
  They report `block_locked` and `register_locked` (0 or 1) and ten
  `protection` modes in block order using the same numeric values.
  A failed driver call reports both locks as null and omits the modes.
  Whole-device `selftest` exceeds one job. Paired `stress` is unavailable
  because each ordinary page uses one A5h frame. Both refuse before I/O.
- `status` names the first error. `primary`, `cleanup`, `release`,
  `edit_status` and `restore_status` are `[status,detail]` or null.
  `phase` and `index` retain the first failing transfer position.
  `tx` and `rx` are actual bytes including framing. Their overflow
  flags prevent exact attribution. `bytes`, `raw_bytes`,
  `corroborated_bytes`, `reads` and `acquisitions` distinguish output
  coverage from physical acquisitions. A positive `page_crc_bytes` count
  appears only for bytes checked by a complete page CRC. These bytes are
  excluded from the raw and paired counts. `crc32` is eight lowercase hex
  digits or null. Failed checksums publish null.
- `requested`, `exposed`, `failed` and `uncertain` are
  `[chip_offset,length]` or null. `mismatch` is
  `[chip_offset,expected,actual]` when conclusive. `accepted`,
  `completed`, `verified` and `skipped` count requested edit bytes.
  `confirmed` and `possible` count physical copies. `units` lists
  `[chip_offset,length,copy_state,action,staged_bytes,skipped]`.
  `step_evidence` lists `[action,elapsed_us,tx,rx,acquisitions,status_code]`
  in dispatch order. Actions are raw read, corroborated read, verify,
  edit and restore, numbered 0–4. `backup_retained` reflects the
  admitted owner backup. A mixed plan adds action 5, a targeted probe
  with zero span and no memory acquisition. Its terminal includes
  `probes` when dispatched. Count its step, elapsed time and wire bytes
  even on failure. It runs between whole operations on the same lease
  and never updates health. Maintenance `requested` and `exposed` are
  bounding spans of the admitted edits and may include gaps between units.
  `rounds` counts read sweeps in which every step succeeded.
- `last` returns the last operation summary with its original
  `result_sequence` in the current session. A missing result gives
  `Protocol` and null. `preview` names the canonical operation in
  `preview` and lists `plan` rows as `[action,relative_offset,length]`.
  An unavailable plan gives `Protocol`.
- `status`, `settings`, `diag` and terminal selftest jobs include the cached `last_status` and
  `last_error`, plus `health_success` and `health_failures` as logical
  call counts. `health_success_percent` is a whole percent rounded down,
  or null before a tracked call or after either health counter saturates.
  On a bound target, `status`, `settings` and `diag` report its active
  `offline_threshold`. The console keeps the last staged value separately
  in `staged_offline_threshold` across port changes.
  A connector hint requires a current selection. Report `connector` as
  null before selection, after the route expires or when no hint is
  available. Otherwise report 0 or 1 independently of ROM presence.
  Selected status snapshots decode the configured `family`, six-byte
  wire-order `serial` and `rom_crc_valid` separately from
  `observed_present`. Profile timing uses `startup_us` and
  `copy_hold_us`. An unavailable copy interval gives null.
- An addressed probe adds `probe_rom` in wire order. The base `rom`
  stays selected. Check the status before using `target_responded`.
  `page` returns `page` as [physical unit start, offset within unit,
  bytes to unit end] in bytes, independent of partition permissions.
  `timeout` returns `callback_us`, `callback_max_us`, the last staged
  `staged_callback_us` (zero when unset), and `deadline_us`. All are
  microseconds. The route and its owner supply the active and maximum
  budgets. Rebinding validates timing before the new budget takes effect.
- `stats` returns `jobs` as [successful, failed, total] since the display
  baseline, or null at saturation. Count each admitted job once on
  termination, including cancellation and release failure, independent
  of output delivery and take. Immediate commands and refusals before
  admission do not count. Adapter measurements use the telemetry format
  below, relative to their own saved snapshot. If a reset misses the
  adapter sample, show null until a new reset captures one.
- `telemetry` contains the eight values after the epoch in
  `xfer_assert`, or null. The fake counts admitted requests, Search
  ROM commands, memory read blocks, triggered copies, actual TX and
  RX bytes, failed callbacks and accumulated callback microseconds.
  Polling gaps and terminal output do not advance transfer time.
  `counter_epoch` and `counter_saturated` qualify it. `console`
  returns `[connected,rx_bytes,tx_bytes,rx_overflow,dropped_tx,write_timeouts,format_truncations,queued,high_water]`.
  Null overflow means receive losses are unobservable. `rejected_lines`
  counts invalid input framing separately. `heap` returns
  `[pool,free,minimum,largest]` in bytes or null.

A record with `truncated:1` retains its base outcome and signals incomplete
output. Observation runners must treat it as incomplete evidence.

Use [console_host.cpp](../../tests/console_host.cpp) for offline process
replay. It binds fakes only and starts without maintenance authority.
`--fake-plan COMMAND SEQUENCE` installs one fixture authority before
replay. The example uses ticket 19, session 1 and the DS2431 on port 0.
The application remains responsible for actual admission, durability,
safe lease release and clocks. It must observe telemetry loss separately
from device failures.

Keep the owner and its immovable driver, buffers, step descriptions,
payloads, expected images and control evidence alive through result
collection. Mutable outputs must be disjoint from every step's inputs.
Use the same clock for input, polling, `JobOwner::now` and the transport.
Poll even while manual advancement is disabled or TX is blocked. The
owner must keep validating each reservation, including the time needed
to finish and release safely. The native replay advances simulated time
to the next eligible step. Firmware supplies its own polling cadence.
