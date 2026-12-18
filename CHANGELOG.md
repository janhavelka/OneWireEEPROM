# Changelog

## Unreleased

- Limit the consumer package to the portable foundation, build files, license,
  user documentation and host example. Add packed-client checks and plan the
  master, optional-profile and overdrive reviews.

- Record the [promptset audit](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/audit-2026-12-16.md) against datasheets,
  sibling libraries and consumers, with independent verification, and add a
  [pre-promptset](https://github.com/janhavelka/OneWireEEPROM/blob/main/docs/prompts/pre/README.md) for the findings that need
  decisions or new stages. Record the owner's sibling-parity decision OWE-D019.
- Adopt the sibling libraries' CI, Git and attribution instructions in AGENTS.md
  and CLAUDE.md: commit and push each verified chunk on the existing branch
  without further permission, never force-push, and keep tags and releases
  behind explicit authorization (OWE-D020).
- Correct silicon, transport and plan statements the audit confirmed: per-part
  programming power, DS2433, DS28E05, DS28E07, TMF, EPROM and GXCAS facts,
  the `0x0B` programming-voltage collision, reset windows, search state, ESP32
  and Arduino backend hazards, and the TEDS and version-generator references.
- Ignore ESP-IDF build output repo-wide, fail CI when no test runs, read the
  registers as UTF-8 and remove a fallback branch from the checker tests.

- Add GX2431D compatibility assessment, command/layout reference, TEDS memory budgets and a versioned standards catalogue.
- Expand the source register with chip datasheets, manufacturer application notes and standards acquisition requirements.
- Recommend TEDS as the independent format-library name and require explicit logical/physical capacity planning.
- Establish OneWireEEPROM architecture, decisions, device catalogue and standards plan.
- Add portable CRC-8, raw CRC-16 and ROM-ID helpers with native tests.
- Add native CMake and core-only ESP-IDF component registration, PlatformIO package metadata and repository checks.
- Define independent TEDS scope and consumer integration boundaries.

No chip I/O, TEDS codec, embedded hardware support or production release is claimed.
