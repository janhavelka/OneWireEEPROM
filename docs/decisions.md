# Decision register

Baseline: 2026-12-14. Accepted direction defines project intent. It is not evidence
that a driver, platform or standard is implemented. Preserve IDs and explicitly
supersede decisions when the design changes.

| ID | Status | Decision and reason |
| --- | --- | --- |
| OWE-D001 | Accepted | Use the public repository and package name OneWireEEPROM. Keep the library useful outside any one transducer, ADC or firmware project. |
| OWE-D002 | Accepted | Use original portable C++17 code with public headers in include/OneWireEEPROM and implementation in src. No mandatory MCU, SDK or RTOS dependency. |
| OWE-D003 | Accepted | Support a broad, extensible catalogue of documented 1-Wire memories. Begin with DS2431 and original DS24B33. Additional profiles require explicit implementation and evidence; catalogue membership is not support. |
| OWE-D004 | Accepted | Keep product hardware selection separate from library support. First-party qualification targets original DS2431/DS24B33 and their temperature-qualified endurance/retention. Short-retention devices may be supported for external sensors without entering that hardware selection. |
| OWE-D005 | Accepted | Select exact silicon profiles. Family-code collisions, revision changes and alternative manufacturers prohibit choosing write behavior from the family byte alone. Unresolved identification cannot authorize programming. |
| OWE-D006 | Accepted | The caller owns the physical bus, resources, scheduling, buffers and programming power. Use a bus-specific transport contract and bounded operations; no global singleton or driver-owned task. |
| OWE-D007 | Accepted | Keep ordinary memory, control/protection, OTP, secrets and reserved regions separate. Irreversible operations require an explicit separate API and application authorization. |
| OWE-D008 | Accepted | Verify scratchpad/address/status and programmed bytes according to each chip. Report partial or uncertain outcomes; a timeout after programming begins cannot imply that nothing changed. No generic whole-image atomicity claim. |
| OWE-D009 | Accepted boundary; separate repository recommended | TEDS owns standard data formats, validation, templates and physical storage mapping. OneWireEEPROM owns chip protocols. An optional adapter connects them; neither portable core requires the other. The future TEDS repository/package is not created by this foundation. |
| OWE-D010 | Accepted; implementation owned by TEDS (OWE-D018) | Design TEDS coverage by standard, edition, setup and feature. Start with full published mixed-mode TEDS scope, then independent dialect modules for other IEEE 1451 formats. Do not equate a TEDS codec with the whole IEEE 1451 network stack. |
| OWE-D011 | Accepted | Keep source, implementation, host tests, target builds, physical tests and independent-reader interoperability as distinct evidence. Claim conformance only for explicitly evidenced editions and features. |
| OWE-D012 | Accepted | Use native CMake, core-only ESP-IDF component registration and PlatformIO package metadata. Consumers adopt exact reviewed revisions; builds do not download moving upstream dependencies. |
| OWE-D013 | Accepted | Use MIT for original code and notes, with THYMOS/Jan attribution. Referenced documents retain their own terms; restricted standards and private consumer code stay outside this public repository. |
| OWE-D014 | Accepted | Establish a tested CRC/ROM foundation before chip I/O. Delay public transport/driver API commitment until the first two exact profiles and failure traces demonstrate that it fits both. |
| OWE-D015 | Accepted; codec side owned by TEDS (OWE-D018) | Make TEDS capacity planning explicit: logical bit count, byte rounding, physical checksum/mapping overhead and free capacity are different quantities. Do not impose a universal 128/512-byte codec limit or claim a universal maximum from one sensor template. |
| OWE-D016 | Recommended name; realized by OWE-D018 | Use TEDS for the future independent repository/package, namespace teds and optional OneWireEEPROM adapter target. The separate repository is not created by this documentation change. |
| OWE-D017 | Accepted | Track GX2431D as an explicit GXCAS candidate. V7.3 minimum lifetime specifications justify evaluation; current full revision, timing, power and different footprint require separate qualification. Product component acceptance does not follow from a matching family code. |
| OWE-D018 | Accepted; refines OWE-D009/OWE-D016 | The independent public [TEDS](https://github.com/janhavelka/TEDS) repository exists. Its [foundation commit](https://github.com/janhavelka/TEDS/tree/91757c72292a19f108c0f9104b54a87430b32120) implements raw packed-bit, Basic TEDS, checksum, page mapping and capacity primitives. The TEDS repository owns subsequent standard/template research and codecs. The optional storage adapter is planned inside TEDS; neither portable core requires the other. No production dependency or physical qualification follows from the foundation. |
| OWE-D019 | Accepted (owner instruction, 2026-12-16) | Provide every feature of the sibling memory libraries AT21CS11, 24Cxx and MB85RC (public API, helpers, CLI diagnostics, examples, tests, documentation, tooling, CI and packaging), adapted to 1-Wire. Omit a feature only when the protocol makes it inapplicable or it would weaken a safety rule, and record the reason. Parity never enables a write, lock or OTP path without the exact-profile evidence OWE-D005 and OWE-D007 require. The [pre-promptset](prompts/pre/README.md) package P5 turns this into a requirement and a parity matrix. |
| OWE-D020 | Accepted (owner instruction, 2026-12-17); resolves OWE-A076 | Use the Git workflow of the sibling libraries 24Cxx, AT21CS11, MB85RC, TMP1x2 and TMP11x, recorded in [AGENTS.md](../AGENTS.md#git-workflow): after relevant checks pass, stage only your own files or hunks, then commit and push each meaningful completed chunk on the existing branch without further permission. Never force-push or rewrite shared history; tags and releases still need explicit publication authorization. Sibling repositories stay read-only. |

## Consequences

There is no dependency on ADS1261, SensorCore, FieldCore or MachineCore. Those
projects can consume the library behind their own owners and product profiles.
The initial 0.1.0-dev.1 package is a development foundation, not a hardware release.
The [roadmap](roadmap.md) defines the next implementation and evidence steps.
