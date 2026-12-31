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
| OWE-D005 | Accepted, clarified by OWE-D031 | Select exact silicon profiles. Family-code collisions, revision changes and alternative manufacturers prevent choosing memory behavior from the family byte alone. Unresolved identification permits ROM inventory only. |
| OWE-D006 | Accepted | The caller owns the physical bus, resources, scheduling, buffers and programming power. Use a bus-specific transport contract and bounded operations; no global singleton or driver-owned task. |
| OWE-D007 | Accepted | Keep ordinary memory, control/protection, OTP, secrets and reserved regions separate. Irreversible operations require an explicit separate API and application authorization. |
| OWE-D008 | Accepted | Verify scratchpad/address/status and programmed bytes according to each chip. Report partial or uncertain outcomes; a timeout after programming begins cannot imply that nothing changed. No generic whole-image atomicity claim. |
| OWE-D009 | Accepted boundary; separate repository recommended | TEDS owns standard data formats, validation, templates and physical storage mapping. OneWireEEPROM owns chip protocols. An optional adapter connects them; neither portable core requires the other. The future TEDS repository/package is not created by this foundation. |
| OWE-D010 | Accepted; implementation owned by TEDS (OWE-D018) | Design TEDS coverage by standard, edition, setup and feature. Start with full published mixed-mode TEDS scope, then independent dialect modules for other IEEE 1451 formats. Do not equate a TEDS codec with the whole IEEE 1451 network stack. |
| OWE-D011 | Accepted | Keep source, implementation, host tests, target builds, physical tests and independent-reader interoperability as distinct evidence. Claim conformance only for explicitly evidenced editions and features. |
| OWE-D012 | Accepted | Use native CMake, core-only ESP-IDF component registration and PlatformIO package metadata. Consumers adopt exact reviewed revisions; builds do not download moving upstream dependencies. |
| OWE-D013 | Accepted | Use MIT for original code and notes, with THYMOS/Jan attribution. Referenced documents retain their own terms; restricted standards and private consumer code stay outside this public repository. |
| OWE-D014 | Accepted, portable API settled at [26](reports/prompt_26.md) | Establish a tested CRC/ROM foundation before chip I/O. The standard-speed transport and synchronous driver fit original DS2431 and DS24B33 in native success and fault traces. Rebuild clients for the appended selection fields. Qualification remains per backend and setup. |
| OWE-D015 | Accepted; codec side owned by TEDS (OWE-D018) | Make TEDS capacity planning explicit: logical bit count, byte rounding, physical checksum/mapping overhead and free capacity are different quantities. Do not impose a universal 128/512-byte codec limit or claim a universal maximum from one sensor template. |
| OWE-D016 | Recommended name; realized by OWE-D018 | Use TEDS for the future independent repository/package, namespace teds and optional OneWireEEPROM adapter target. The separate repository is not created by this documentation change. |
| OWE-D017 | Accepted | Track GX2431D as an explicit GXCAS candidate. V7.3 minimum lifetime specifications justify evaluation; current full revision, timing, power and different footprint require separate qualification. Product component acceptance does not follow from a matching family code. |
| OWE-D018 | Accepted; refines OWE-D009/OWE-D016 | The independent public [TEDS](https://github.com/janhavelka/TEDS) repository exists. Its [foundation commit](https://github.com/janhavelka/TEDS/tree/91757c72292a19f108c0f9104b54a87430b32120) implements raw packed-bit, Basic TEDS, checksum, page mapping and capacity primitives. The TEDS repository owns subsequent standard/template research and codecs. The optional storage adapter is planned inside TEDS; neither portable core requires the other. No production dependency or physical qualification follows from the foundation. |
| OWE-D019 | Accepted (owner instruction, 2026-12-16) | Provide every feature of the sibling memory libraries AT21CS11, 24Cxx and MB85RC (public API, helpers, CLI diagnostics, examples, tests, documentation, tooling, CI and packaging), adapted to 1-Wire. Omit a feature only when the protocol makes it inapplicable or it would weaken a safety rule, and record the reason. Parity never enables a write, lock or OTP path without the exact-profile evidence OWE-D005 and OWE-D007 require. Use the [OWE-R014 matrix](prompts/PARITY.md) for the comparison and reviews. |
| OWE-D020 | Accepted (owner instruction, 2026-12-17); resolves OWE-A076 | Use the Git workflow of the sibling libraries 24Cxx, AT21CS11, MB85RC, TMP1x2 and TMP11x, recorded in [AGENTS.md](../AGENTS.md#git-workflow): after relevant checks pass, stage only your own files or hunks, then commit and push each meaningful completed chunk on the existing branch without further permission. Never force-push or rewrite shared history; tags and releases still need explicit publication authorization. Sibling repositories stay read-only. |

## P1 engineering decisions

On 2026-12-17 the owner delegated selection and adoption of the recommended
setup. The following decisions govern the plan. They confer no access to
hardware and make no claim of implementation or qualification. See the
[audit history](audit-2026-12-16.md#audit-history) for the original reviews.

| ID | Status | Decision | Rationale and limits |
| --- | --- | --- | --- |
| OWE-D021 | Accepted | For a numbered audit, use two or more concurrent, read-only reviewers independent of the change and of each other. Each may be a person or a fresh agent session. Collect separate conclusions before comparison. | [Review procedure](prompts/DELEGATION.md). One routine runner audit or two passes by the author cannot close both scopes. |
| OWE-D022 | Accepted | Require a private, scoped and revocable grant for bench work. Check identity, operation, expiry and remaining per-unit budget before access and before each possible mutation. | Follow the [bench rules](verification.md#bench-authorization) and [TMP11x precedent][peer-grant]. Neither an old report nor a new connection carries permission forward. |
| OWE-D023 | Accepted | First programming target for the original DS2431 and DS24B33 is ESP32-S3 with a 3.3 V open-drain bus and a separately switched board PFET bypass. Require final-slot timing and bounded autonomous release. | [DS2431 Rev 16, pp. 3–4][ds2431-power] and [DS24B33 Rev 6, pp. 3–4][ds24b33-power] set different timing origins. [Power qualification](prompts/SILICON.md) is required per setup. A read-capable backend alone cannot program. |
| OWE-D024 | Accepted | Target [ESP-IDF v6.1.1][idf-consumer] for consumers and [v6.0.1][idf-peer] for compatibility. Start with S3, cover S2 and P4 where supported, and track S31, which v6.0.1 lacks, separately. Pin PlatformIO Core 6.1.19 and [pioarduino 55.03.311][pio-pin] for esp32-s3-devkitc-1 and esp32-s2-saola-1. | [Peer CI][peer-ci] and [board configuration][peer-pio]. The Arduino build uses its bundled SDK. Any optional onewire_bus dependency needs an exact reviewed revision, provenance, license and timing review before adoption. No automatic dependency fetch. |
| OWE-D025 | Accepted | Keep default registration portable. Ship supported ESP32 backends as separate opt-in targets outside auto-built core sources. Distribute sources, public headers, build files, manifests, license, user docs and examples. Keep developer tooling, prompts, reports and tests out of consumer packages. | Compare [AT21CS11][peer-backend], [24Cxx][peer-24] and [MB85RC][peer-mb]. [Stage 29](prompts/29_distribution.md) packages the reusable fake separately for native tests. Verify the developer checkout and consumer inventory independently. |
| OWE-D026 | Accepted | For original DS24B33 edits, corroborate the preimage, merge and authorize the full 32-byte page, stage and verify it, and require alternating completion plus full readback. Refuse insufficient authority. | [Rev 6, pp. 9–10, 20][ds24b33-crc] permits shorter writes. Ending at offset 31 supplies write CRC. A consistent full-page policy covers [unreliable links][adi-migration] at the cost of exposing neighbor bytes. Budget the whole page and never retry a possible copy automatically. |
| OWE-D027 | Accepted | Withhold DS2431 EPROM emulation without evidence of prior programming of the entire page to FFh. Require a separate, authorized preparation operation, fresh verification and independent permission for the permanent change. | [Rev 16, pp. 7–8][ds2431-eprom]. A read showing FFh alone cannot establish programming history. Never prepare or lock as a side effect of another operation. |
| OWE-D028 | Accepted | Owner-scheduled targeted probes leave driver health unchanged. OFFLINE refuses ordinary traffic. Explicit recovery under a bus lease verifies safe release, resets the line, invalidates selections and rechecks the target and generations. | The [lifecycle contract](prompts/CONVENTIONS.md#ownership-and-hot-plug-behavior) tightens [MB85RC diagnostic policy][peer-health] because a reset affects all participants. See [DS2431 pp. 13–16][ds2431-reset] and [DS24B33 pp. 14–18][ds24b33-reset]. Recovery never resolves an uncertain write by replay. |
| OWE-D029 | Accepted | Report profile-specific erased-value evidence or unknown and the actual read evidence. The optional TEDS adapter compares reads and decides logical blank state. The product owner decides initialization. | [TEDS-D054][teds-p1]. An idle-high line, erased bytes and a blank image have different meanings. |
| OWE-D030 | Accepted | Qualify only the exact OneWireEEPROM bench setup tested. TEDS and SensorCore own their workloads, fixtures and qualification. | [TEDS-D056][teds-p1] places adapter bench firmware in TEDS. A driver measurement alone cannot qualify a consumer. |
| OWE-D031 | Accepted | Permit ROM inventory under ambiguity. Require an exact profile before memory access. Omit a common-subset memory read API. | [Profile contract](device-profile-contract.md). Shared family codes cannot establish opcode safety, capacity or read side effects. |
| OWE-D032 | Accepted | Adopt `Status::Ok()`, `Status::Error(Err, const char* message, int32_t detail = 0)`, `ok()`, `is()` and a passive `SettingsSnapshot getSettings() const` by value. | [24Cxx][peer-status] and [MB85RC][peer-health] use this convention. [AT21CS11](prompts/CONVENTIONS.md#status-and-settings) derives the message internally and uses `snapshot()`. The [two-profile client](../tests/core_client.cpp) checks the signatures, lifetime and absence of traffic. |

[peer-grant]: https://github.com/janhavelka/TMP11x/blob/c34476c35cea26ea13027cfcaaef3bdaedc6ace0/docs/testing.md#L141-L160
[peer-status]: https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/include/EEPROM24Cxx/Status.h#L108-L114
[peer-health]: https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/include/MB85RC/MB85RC.h
[idf-consumer]: https://github.com/espressif/esp-idf/tree/051e4c4eb20346e043cdd47bc388fde75ff8af63
[idf-peer]: https://github.com/espressif/esp-idf/tree/8c19b156084a0753687347cca1f5355782893533
[pio-pin]: https://github.com/pioarduino/platform-espressif32/releases/tag/55.03.311
[ds2431-power]: https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=4
[ds2431-eprom]: https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=7
[ds2431-reset]: https://www.analog.com/media/en/technical-documentation/data-sheets/DS2431.pdf#page=13
[ds24b33-power]: https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=4
[ds24b33-crc]: https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=10
[ds24b33-reset]: https://www.analog.com/media/en/technical-documentation/data-sheets/DS24B33.pdf#page=14
[adi-migration]: https://www.analog.com/en/resources/design-notes/transitioning-from-the-ds2433-to-the-ds24b33-4kb-1wirereg-eeprom.html
[peer-backend]: https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/include/AT21CS/platform/esp32/Esp32Transport.h
[peer-24]: https://github.com/janhavelka/24Cxx/blob/104dd7e3cd680a298f1118130307446060bab8ff/examples/common/IdfTransportHelpers.h
[peer-mb]: https://github.com/janhavelka/MB85RC/blob/af1aba71d72eb39742d0beac8a0cc5ed73a462d9/examples/common/IdfI2cTransport.h
[peer-ci]: https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/.github/workflows/ci.yml
[peer-pio]: https://github.com/janhavelka/AT21CS11/blob/7c940041a16d85d68128a1c33f4e931a13fc22d5/platformio.ini
[teds-p1]: https://github.com/janhavelka/TEDS/blob/2779d8ee62ebaf9fee71341602e74aa1eab4cbd9/docs/decisions.md

## P2 contract rules

These are engineering rules for the plan. The linked contracts distinguish
manufacturer limits from project policy. They grant no physical permissions.

| ID | Status | Decision and basis |
| --- | --- | --- |
| OWE-D033 | Planned contract | Bind admission to one [line envelope](prompts/SILICON.md#line-envelope) and prove [programming power](prompts/SILICON.md#copy-admission) under worst load, latency and error. OWE-D023 names the first candidate only. |
| OWE-D034 | Planned contract | Apply the [profile read counts and physical-risk rules](prompts/EVIDENCE.md) before preservation, equal skips and verification. Authorize and report whole exposed units independently of caller progress under D008, D022, D026, D027 and D031. |
| OWE-D035 | Planned contract | Require [dedicated per-part EPROM admission](prompts/SILICON.md#add-only-programming), durable per-address limits and at most one separately authorized correction after a confirmed recoverable mismatch. Unknown exposure blocks programming. |
| OWE-D036 | Planned contract | For an interrupted original DS24B33 copy, limit [explicit recovery](device-profile-contract.md#interrupted-copy-recovery) to two fresh same-image attempts with early stop on joint success per [Rev 6 p. 10][ds24b33-crc]. Preserve the earlier uncertainty. This operation is outside D028 bus recovery and ordinary update. |

## P3 integration rules

| ID | Status | Decision and basis |
| --- | --- | --- |
| OWE-D037 | Baseline settled at [26](reports/prompt_26.md) | Use [static profile selection](prompts/CONVENTIONS.md#static-profile-selection). Both binds compare the client value with the immutable library registry. Keep optional IDs stable and off by default. Compile-time inclusion, backend support, electrical qualification and authorization are independent. |
| OWE-D038 | Planned contract | Require [master conformance](prompts/ENGINEERING.md#master-conformance) before API settlement and repeat it for each actual backend and mode. Serialize shared masters. D023 and D033 require autonomous release. D035 needs its own pulse interface. |

## P4 assurance rules

| ID | Status | Decision and basis |
| --- | --- | --- |
| OWE-D039 | Planned contract | Advance [capability states](prompts/ASSURANCE.md#capability-ledger) per exact configuration. A backend link does not confer electrical evidence or authority. Require correlated [captures](prompts/ASSURANCE.md#capture-and-replay) before using measured results. |
| OWE-D040 | Accepted | Use [structured reports](reports/index.md#structured-evidence) to bind inputs, selected alternatives, archive identity and advertised claims to their producers and independent reviews. Stage 44 can reconcile a retired extension as a disposition. |
| OWE-D041 | Accepted | Assign [CI ownership](prompts/VERIFICATION.md#ci-ownership) to producers. Use strict conversion warnings, GCC analysis and native sanitizers. Reconcile all applicable jobs and archive identity on the release candidate before any release-ready verdict. |

## P5 parity rules

| ID | Status | Decision and basis |
| --- | --- | --- |
| OWE-D042 | Planned contract | Apply D019 through the [OWE-R014 matrix](prompts/PARITY.md). Ship [typed and range helpers](prompts/27_memory-convenience.md) on the verified path. Keep [diagnostics](prompts/CLI_CONTRACT.md#diagnostic-commands) and [soak](prompts/ASSURANCE.md#read-only-soak) in examples and host tools. |
| OWE-D043 | Planned contract | Pin [Doxygen 1.13.2](prompts/VERIFICATION.md#public-api-documentation) following 24Cxx. Keep the [manifest prerelease and full package source revision](prompts/CONVENTIONS.md#version-and-source-identity) separate so two candidates remain distinguishable without consumer Git access. |

## Evidence and conditional writes

| ID | Status | Decision and basis |
| --- | --- | --- |
| OWE-D044 | Reporting rule | Under D040 match [conditional evidence](reports/index.md#conditional-scope) by exact profile, setup, speed and operation. Require one source row per producer, the applicable transition and all supporting integrations for advertised claims. Keep simulator evidence separate. |
| OWE-D045 | Planned contract | Under D034 compare the expected unit with the final corroborated preimage inside [conditional writeOnce](prompts/27_memory-convenience.md) before either skipping or staging. Expose one [D036 recovery attempt](device-profile-contract.md#interrupted-copy-recovery) per call so the owner can persist each outcome and reservation outside the protected interval. |

## Consumer fit and simplicity

| ID | Status | Decision |
| --- | --- | --- |
| OWE-D046 | Planned contract | Use one [checked calculation](consumer-integration.md#bounded-operations) for passive costs, storage, physical units and execution. Distinguish a source callback, a synchronous call and an entire job. The owner admits the work and publishes only after final checks. |
| OWE-D047 | Planned contract | Keep [one synchronous driver](architecture.md#portable-core). Reuse its range reads and verified unit writes across convenience methods. Keep polling in a small shared example, persistence in the owner and format translation in the optional TEDS adapter. Preserve [D019 parity](prompts/PARITY.md). |
| OWE-D048 | Implementation convention | Use the [reuse guide](prompts/REUSE.md) and producer reports to find the existing implementation before adding a path. Share identical behavior, retain exact protocol differences and test both callers. The guide suggests private names. D014 still governs public API settlement. |

## Dispatch and evidence rules

| ID | Status | Decision and basis |
| --- | --- | --- |
| OWE-D049 | Reporting rule | Under D041 a stage that adds or changes a CI job waits for it on the pushed SHA. Other producers finish on local checks and the [next covering audit](prompts/VERIFICATION.md#ci-ownership) verifies their jobs. A runner pushes only after a session ends, so waiting everywhere would stop each stage. |
| OWE-D050 | Planned contract | Carry a backend review or measurement to a later candidate only through a [reproducible image comparison](prompts/VERIFICATION.md#ci-ownership). D043 embeds the source revision, so the image digest changes with every commit. |
| OWE-D051 | Planned contract | Under D033 require a recorded [handoff limit](prompts/SILICON.md#copy-admission) wherever a switched assist serves a zero programming offset. Until OWE-Q023 closes, withhold those switched copies on hardware, including original DS24B33 and overdrive DS2431. Host simulation, reads, standard-speed DS2431 copies and lines whose ordinary pull-up holds the floor proceed. |
| OWE-D052 | Temporary owner direction, 2026-12-22, extended 2026-12-31 | [Defer remote CI](prompts/VERIFICATION.md#development-with-ci-deferred) during initial development while both CI prompts are archived in the sequence. The workflow is disabled in GitHub until [67](prompts/67_hil.md) restores it. This defers D049 timing only. Keep local verification, test registration and exact-candidate merge and release requirements. |

## Foundation audit

| ID | Status | Decision |
| --- | --- | --- |
| OWE-D053 | Planned contract | Under D006, D028 and D031 keep [software claims](prompts/8_session-lifecycle.md) for a route and ROM separate from physical uniqueness and [operation authority](prompts/14_exact-profiles.md). A failed move preserves the old claim. Neither a claim nor matching generation numbers can transfer a grant. [Driver recovery](prompts/15_driver-lifecycle.md) keeps one reservation through safe release, targeted search and identity checks so a competing client cannot change the route between them. |

## Hardware qualification

| ID | Status | Decision |
| --- | --- | --- |
| OWE-D054 | Accepted | Finish runner development and negative tests in 33, 55 and [66](prompts/66_hil-rehearsal.md). Use one attended [campaign](prompts/67_hil.md) with 56–59 as per-case evidence and independent review records. Preserve separate operation grants and D044 scope checks. A failed trial returns to offline work before any retest. |

## Consequences

There is no dependency on ADS1261, SensorCore, FieldCore or MachineCore. Those
projects can consume the library behind their own owners and product profiles.
The initial 0.1.0-dev.1 package is a development foundation, not a hardware release.
The [roadmap](roadmap.md) defines the next implementation and evidence steps.
