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
secrets. Keep raw destructive commands, OTP and lock operations off the normal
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
the [compiled selection](CONVENTIONS.md#static-profile-selection) and
the supported operations per exact profile, backend and speed. For
memory requests require the exact combination in both the runner and
command processor. Reject missing or stale combinations before reset.
Keep ROM inventory available under profile ambiguity. Never infer
authority from an advertised capability.

Each request carries a sequence number. Each accepted request has one terminal record tied
to that session and sequence. Include the following where applicable.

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
