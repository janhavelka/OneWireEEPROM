# Implementation paths

| Stages | What they deliver |
| --- | --- |
| 1–4 | Peer API and tooling comparison, original chip evidence and review |
| 5–13 | Status, bus contract, deterministic simulator, reset, search, selection, power and audit |
| 14–21 | Exact profiles, lifecycle and DS2431 read, control, staging, programming and review |
| 22–26 | Original DS24B33, cross-profile failure tests and API review |
| 27–39 | Memory helpers, package, shared console, SDK adapters, replay runner and first handoff |
| 40–44 | DS2430A, DS2433, DS24B33A, DS28E07, DS28EC20 and A revision |
| 45–54 | Overdrive, further EEPROMs, FRAM, EPROM, authenticated and alternate silicon |
| 55–59 | Fixture protocol, observation, authorized programming and trace review |
| 60–62 | Documentation, CI and release readiness for the verified subset |

The first consumer interface is documented in 35. TEDS owns its optional adapter.
A missing SDK, optional device or physical fixture leaves that claim open.
Review [requirement ownership](FULL_COVERAGE.md) before closing any stage.
