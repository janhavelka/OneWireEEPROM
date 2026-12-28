# Implementation paths

| Stages | What they deliver |
| --- | --- |
| 1–4 | Sibling feature inventory, tooling comparison, original chip evidence and review |
| 5–13 | Status, bus contract, deterministic simulator, reset, search, selection, power and audit |
| 14–21 | Exact profiles, lifecycle and DS2431 read, control, staging, programming and review |
| 22–25 | Original DS24B33 and cross-profile failure tests |
| 63 | Map real masters to transport requirements before settlement |
| 26 | Independent API review and static profile selection |
| 27–39 | Memory helpers, package, shared console, SDK adapters, replay runner and first handoff |
| 40–44 | DS2430A, DS2433, DS24B33A, DS28E07, DS28EC20 and A revision, with review of completed and owner-retired scope |
| 45–53 | Overdrive primitives, further EEPROMs, FRAM, EPROM, authenticated and alternate silicon |
| 64 | Integrate each optional profile into builds, examples, console, runner and packages |
| 65 | Integrate overdrive for each supported profile and backend |
| 54 | Review exact extensions and integrated modes independently before 58 |
| 55 | Fixture protocol, soak, electrical limits and trace replay |
| 66 | Implement and rehearse the full campaign using fake hardware |
| 56–59 | Evidence records inside 67 for observation, programming, extensions and independent review |
| 60–62 | Documentation, CI and release readiness for the verified subset |
| 67 | One attended campaign on the frozen build with independent evidence review |

The packaged owner example is documented in 35. TEDS owns its optional adapter.
A missing SDK, optional device or physical fixture leaves that claim open.
Review [requirement ownership](FULL_COVERAGE.md) before closing any stage.
Maintain the [parity matrix](PARITY.md) through reviews 26, 39 and 62.

Host-only consumers can use the native test kit at 26 and the packaged example
at 35. Backends 31 and 32 are independent. Hardware needs a matching reviewed
backend. An optional-device observation can reach audit 59 on its own.
Reviews 39 and 62 can issue local findings while remote CI is pending. A
release-ready verdict requires the exact remote jobs and all applicable evidence.
