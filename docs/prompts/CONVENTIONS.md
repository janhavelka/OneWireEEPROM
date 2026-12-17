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

## Ownership and hot-plug behavior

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
Its parser accepts only `X.Y.Z` and emits another namespace, so stage 29 defines
the version grammar for the prerelease `library.json` version. Follow the
[TMP11x Windows wrapper](https://github.com/janhavelka/TMP11x/blob/922cc94d9bb517f137aa8f408d4b7b57686f5c08/scripts/pio.cmd), which uses the managed PlatformIO
installation that `PLATFORMIO_CORE_DIR` selects and otherwise the user-profile
default. Record the executable and version. Report an unavailable installation
for the affected build. Native checks can proceed independently.
