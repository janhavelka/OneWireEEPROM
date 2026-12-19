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
