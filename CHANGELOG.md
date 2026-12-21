# Changelog

## Unreleased

- Document the public helpers and [private reporting route](SECURITY.md).
  Check generated API pages, registered host tests and offline source integrity.

- Add portable C++17 CRC-8, raw CRC-16 and ROM-ID helpers, native tests and
  an offline example. Provide CMake, core-only ESP-IDF component registration
  and PlatformIO metadata.
- Limit the consumer package to portable sources, build inputs, license,
  user documentation and the example. Check the packed contents, line
  endings and an isolated client. Run strict native, analysis and sanitizer CI.
- Document exact device profiles, electrical limits, programming risks,
  GX2431D compatibility and ownership of firmware integration. Link format
  and standards work to the independent [TEDS library](https://github.com/janhavelka/TEDS).
- Complete the [promptset review](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/audit-2026-12-16.md).
  The [numbered plan](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/prompts/README.md)
  covers sibling parity, backend checks, durable writes and verification
  of advertised capabilities.

Chip I/O, embedded transports and hardware qualification remain planned.
