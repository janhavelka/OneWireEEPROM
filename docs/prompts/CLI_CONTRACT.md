# Shared driver console

Keep parsing and formatting in `examples/common`. Arduino and ESP-IDF own only
resource setup, byte I/O and callback binding. The production library has no
terminal, pins or logging dependency.

| Command group | Required behavior |
| --- | --- |
| Help, build identity, status, last result | Passive snapshot with no wire traffic |
| Discover, probe, select, read, verify | Explicit bounded operation. Distinguish selection from observed response. |
| Update and scratch test | Explicit target, expected generation, exact ordinary extent, maintenance authority, cycle budget, backup and readback |
| Recovery | Explicit owner action with a fresh binding check. Never auto-replay a copy. |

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
