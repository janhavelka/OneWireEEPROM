# Public driver conventions

Use the [peer sources](SOURCE_MAP.md) to check signatures and behavior before
freezing interfaces. These are starting choices for prompts 1–26. Document the
reason and compatibility impact of deviations. Preserve the existing
`onewireeeprom` namespace, umbrella header, CRC helpers and `RomId`.

| Surface | Target convention | 1-Wire adaptation |
| --- | --- | --- |
| Headers | `Config.h`, `Status.h`, `Types.h`, `Transport.h`, `Bus.h`, `OneWireEEPROM.h` under `include/OneWireEEPROM` | Keep framework includes in optional backends. Split a header only for a real boundary. |
| Ownership | AT21CS non-copyable backend, bus and bound `Driver` | Borrow caller context. A bus can serve several ROMs. Invalidate old bindings on successful bus replacement or teardown. |
| Lifecycle | `bind`, `initialize`, `begin`, `probe`, `recover`, `end` | Binding is bus-silent. Initialization is explicit. Document compound calls, presence limits and reverse teardown. |
| Diagnostics | `Err`, `Status{code, detail, msg}`, `ok()`, `is()`, `Ok()`, `Error()`, `toString`, `ProtocolPhase` | Static strings and stable numeric detail. Preserve the first failure, backend evidence and cleanup separately. |
| Health | Passive `state`, `lastStatus`, `lastError` and settings snapshot | Keep uninitialized, ready, degraded and offline states meaningful. A bad caller argument is separate from bus failure. |
| Memory | 24Cxx `read`, `write`, byte access, `verify`, `update` and detailed results (synchronous through its `BlockingMemory` facade); MB85RC `read`, `write`, `fill` and detailed results | Use explicit bounds, exact profile and verified programming. Preserve ambiguous progress through convenience methods. |
| Scheduling | Synchronous operations in one serialized owner | The consumer may queue requests. A cooperative core like the one behind 24Cxx's blocking facade would require separate evidence and cannot split a mandatory hold. |
| Packaging | C++17, portable CMake, PlatformIO, ESP-IDF, shared `examples/common`, version from `library.json` and a generated `Version.h` (stage 29) | Demonstrate a clean external client, framework-free native tests and per-board resources. |

Use scoped enums, explicit units, fixed-width protocol values, checked conversions,
caller-owned buffers and concise Doxygen for lifetime and failure guarantees.
At stage 26 test both exact profiles against native fixtures before treating
the API as settled. Preserve the existing public helpers.

## Implementation shape

Apply [D047](../decisions.md#consumer-fit-and-simplicity) as features land.
Use plain C++17 values, scoped enums and direct functions. Give a helper a
single job and a name that states its effect. Use explicit units in bounds
and timestamps. Check invalid inputs early. After acquisition, make the
path to cleanup visible on success and failure.

| Where | Keep together | Leave elsewhere |
| --- | --- | --- |
| Bus session | A borrowed or acquired lease, deadline, selection and cleanup | Hardware state in the backend, connection policy in the owner |
| Profile | Immutable facts and direct functions for the exact wire protocol | Reusable byte, range and integrity operations shared where traces agree |
| Ordinary memory | One checked range traversal and one verified write path per physical unit | Typed conversions, fills and checksums outside wire framing |
| Examples | One small job step shared by the console and owner example | Parsing in the console, persistence and scheduling in the owner |
| Tests | One reusable fake and named cases with independent expected results | Qualification records in reports |

Build the first concrete path directly. Extract common steps when another
caller needs the same behavior. Keep genuine protocol differences visible.
Avoid a generic wire command interpreter, a class hierarchy per part or
a second asynchronous driver. Expose one spelling per operation except where
compatibility requires more. Forward those names to the same implementation.

## Status and settings

OWE-D032 selects the [24Cxx status factory](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/include/EEPROM24Cxx/Status.h#L108-L114)
and the passive snapshot convention of MB85RC and TMP1x2. Use
`Status::Ok()` and `Status::Error(Err, const char* message, int32_t detail = 0)`.
Use messages with static lifetime. Preserve phase, counts and uncertain
effects in the detailed result. Return `SettingsSnapshot getSettings() const`
by value, including availability and the relevant generations. No bus
traffic, health change or mutable borrowed state. Check both profiles
before freezing these choices at stage 26.

At the [source map pins](SOURCE_MAP.md), 24Cxx, MB85RC and TMP1x2 also
offer `Status getSettings(SettingsSnapshot& out) const`. 24Cxx has
`settingsSnapshot()` and `getSettingsSnapshot()`. TMP1x2 forwards `getSettings()` to
`getSettingsSnapshot()`. TMP11x uses `getSettingsSnapshot() const noexcept`
and marks the message-first factory `noexcept`. AT21CS11 instead uses
`Error(Err, int32_t detail = 0)`, derives the message with `toString`
and calls its passive getter `snapshot() const`. Check the chosen
signatures at 5 and 15 without importing these alternate spellings.

## Ownership and hot-plug behavior

OWE-D028 separates a probe result from the driver's health. The owner
schedules bounded, target-specific probes and distinguishes confirmed
absence from a line fault or an inconclusive observation. On absence or
replacement advance the connection generation, invalidate old results
and permissions and retain the configured ROM for a later explicit check.
An inconclusive result cannot authorize use. A probe changes no health
counter and cannot restore READY.

OFFLINE rejects ordinary reads and writes before bus traffic. Passive
diagnostics and teardown remain available. Allow explicit probe and
recovery only when safe. Under a bounded exclusive wire lease, confirm
programming power is released, invalidate selections across that wire
before attempting a reset, and account for speed changes. Recheck the
binding, targeted ROM, profile and generations before restoring READY.
A failed or ambiguous reset leaves selections invalid. A presence pulse
alone is insufficient. Preserve outstanding write uncertainty across
recovery and never replay a mutation.

- Keep one physical bus binding epoch. A wire reset clears transient selection
  for that wire. An absent device can retain its configured ROM and profile.
  A rebind that fails validation leaves the current binding intact.
- The owner tracks connection and configuration generations independently.
  Invalidate stale results and authorizations on changes. Never infer identity
  from a bus-wide presence pulse or an optional connector detect pin. A missed
  replacement between polls is possible.
- Follow the [AT21CS11 hot-plug example](https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/README.md#hot-plug-behavior)
  for optional detection and owner-managed probing. Distinguish unsupported,
  absent and failed samples. Default to one owner for shared timing resources
  until simultaneous operation is qualified.

## Transfer evidence

Use the [24Cxx result model](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/include/EEPROM24Cxx/Types.h)
as a comparison for byte counts, verification and uncertainty. A scratchpad
transfer and an EEPROM copy have different effects. Report per-unit copy
attempts separately from unchanged data. State exactly which read bytes are
valid on failure. Only complete, validated chunks may contribute to a published
prefix. Preserve the primary and cleanup results even when byte counts are full.

## Tooling

Adopt the command names of the [24Cxx version generator](https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/scripts/generate_version.py).
Its parser accepts only `X.Y.Z` and emits another namespace. Apply the
[version contract](#version-and-source-identity) instead. Follow the
[TMP11x Windows wrapper](https://github.com/janhavelka/TMP11x/blob/922cc94d9bb517f137aa8f408d4b7b57686f5c08/scripts/pio.cmd), which uses the managed PlatformIO
installation that `PLATFORMIO_CORE_DIR` selects and otherwise the user-profile
default. Record the executable and version. Report an unavailable installation
for the affected build. Native checks can proceed independently.

## Version and source identity

Stage 29 uses `library.json` as the only version authority. Accept
`MAJOR.MINOR.PATCH` with an optional `-PRERELEASE`. Core numbers are
ASCII decimal. Prerelease identifiers are nonempty dot-separated
strings of ASCII letters, digits and hyphens. No numeric component or
numeric identifier has a leading zero except `0`. Reject whitespace,
prefixes, empty identifiers and `+` build metadata. Preserve every byte
of `0.1.0-dev.1` in the generated `onewireeeprom` version string, package,
build metadata, CLI and runner. Check that release and prerelease differ.
Keep `sync` and `check` version-preserving. Allow explicit maintainer
`set` with the full grammar and `bump patch|minor|major` with lower
numbers reset to zero. Retain the prerelease on bump. Require explicit
`set` to remove it. Builds and packaging never edit the version.

Use package-time source identity. Keep `Version.h` deterministic and
committed without a self-referential hash. When packing a candidate,
derive the full 40-hex lowercase source commit from the verified producer checkout
and check every selected input against it. Generate a separate
`SourceRevision.h` in the disposable package tree only, replacing an
explicit `unverified` checkout placeholder. Independently validate the
exact expected bytes of that member against the producer commit. Include
it in member, content and install checks. Ignore untracked sentinels.
Never label modified consumer inputs with a clean commit. Keep a local
diff build unverified and ineligible for qualification. No timestamps,
branch names or consumer-side Git lookup. Include both version and
revision in the compiled client and firmware handshake. Use the same
staged identity for native, ESP-IDF and PlatformIO packages. Reject a stale
or unverified identity for a bench campaign. Check the exact firmware
image and configuration separately, since builds can share a source commit.

## Static profile selection

OWE-D037. Stage 25 supplies the baseline and 26 settles the contract.
Keep original DS2431 and original DS24B33 in the default build. Assign
stable, explicit IDs to exact manufacturer, part and revision profiles.
Never renumber IDs when one is omitted. Each producer in 40–43 and
46–53 owns its entries, source list, refusal tests and dependencies.
Keep undocumented candidates absent. A family byte cannot select a row.

- Use default-off `ONEWIRE_EEPROM_PROFILE_<ID>` options, one per optional
  exact ID, and independent default-off feature switches such as
  `ONEWIRE_EEPROM_OVERDRIVE`. Use the same names in CMake, IDF component
  configuration and explicit PlatformIO build definitions. Stage 29 owns
  the source lists and guards for auto-compiled trees. Reject conflicting
  definitions, duplicate IDs and missing dependencies at build time.
  Require overdrive for DS28E05. Keep stage 50 simulation test-only.
- Build one immutable, allocation-free registry in the library. Expose a
  bounded passive query for compiled IDs, supported modes, operations and
  selection identity. Keep public layouts independent of flags. Reject a
  mismatched consumer selection before I/O. Exclude disabled implementations,
  table entries and command routes. Return unsupported on explicit requests
  with no fallback profile, speed change or traffic.
- Stage 30 exposes that selection to the console, 33 checks it in the
  handshake. [64](64_profile-integration.md) integrates each optional
  profile into clients and packages. [65](65_overdrive-integration.md)
  integrates fast modes, including for the baseline. Intersect compiled
  support with reviewed backend, line, current generation and authority
  on every operation. A build flag confers no physical permission.

Stages 54 and 61 repeat the selection matrix from clean builds. A
core-only review at 54 runs the portable checks and records missing
integrations. Reopen it for the full matrix as integrations arrive. Test the
baseline alone, each available addition with its prerequisites, all
compatible entries, then remove each in turn. Include overdrive off with
dual-speed profiles retained and reject an overdrive-only dependency
without that mode. Compare compiler inputs and linked symbols, registry,
isolated package client, help, negotiation, example output and replay.
Exercise disabled requests and prove zero wire activity. Keep unsupported
target combinations explicit.
