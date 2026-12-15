# Public driver conventions

Use the [peer sources](SOURCE_MAP.md) to check signatures and behavior before
freezing interfaces. These are starting choices for prompts 1–26. Document the
reason and compatibility impact of deviations. Preserve the existing
`onewireeeprom` namespace, umbrella header, CRC helpers and `RomId`.

| Surface | Target convention | 1-Wire adaptation |
| --- | --- | --- |
| Headers | `Config.h`, `Status.h`, `Types.h`, `Transport.h`, `Bus.h`, `OneWireEEPROM.h` under `include/OneWireEEPROM` | Keep framework includes in optional backends. Split a header only for a real boundary. |
| Ownership | AT21CS non-copyable backend, bus and bound `Driver` | Borrow caller context. A bus can serve several ROMs. Invalidate bindings on generation change. |
| Lifecycle | `bind`, `initialize`, `begin`, `probe`, `recover`, `end` | Binding is bus-silent. Initialization is explicit. Document compound calls, presence limits and reverse teardown. |
| Diagnostics | `Err`, `Status{code, detail, msg}`, `ok()`, `is()`, `Ok()`, `Error()`, `toString`, `ProtocolPhase` | Static strings and stable numeric detail. Preserve the first failure, backend evidence and cleanup separately. |
| Health | Passive `state`, `lastStatus`, `lastError` and settings snapshot | Keep uninitialized, ready, degraded and offline states meaningful. A bad caller argument is separate from bus failure. |
| Memory | MB85RC and 24Cxx `read`, `write`, byte access, `verify`, `update` and detailed results | Use explicit bounds, exact profile and verified programming. Preserve ambiguous progress through convenience methods. |
| Scheduling | Synchronous operations in one serialized owner | The consumer may queue requests. A 24Cxx-style cooperative facade would require separate evidence and cannot split a mandatory hold. |
| Packaging | C++17, portable CMake, PlatformIO, ESP-IDF, shared `examples/common`, version from `library.json` | Demonstrate a clean external client, framework-free native tests and per-board resources. |

Use scoped enums, explicit units, fixed-width protocol values, checked conversions,
caller-owned buffers and concise Doxygen for lifetime and failure guarantees.
At stage 26 test two actual device profiles against the proposal before treating
the API as settled. No existing public API is replaced by this plan.
