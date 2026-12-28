# OneWireEEPROM implementation and audit promptset

Portable 1-Wire memory drivers, DS2431 and original DS24B33 first, optional profiles and firmware evidence.

Begin with [START_HERE.md](START_HERE.md). Dispatch the `prompts` array in
[SEQUENCE.json](SEQUENCE.json). Keep [67](67_hil.md) for attended HIL.
The table and [progress](PROGRESS.md) also retain 56–59 in evidence
order, before the claims that cite them. These four `hil_cases` belong
to 67 and never dispatch separately. Finish all software and rehearse
the full plan in [66](66_hil-rehearsal.md) before bench access.

Use the [reuse guide](REUSE.md) to find which stage introduces each shared
function. Follow a read through 6–16, then compare the second profile at 22. Stage 26
settles the portable API, 27 adds convenience calls, 29 packages it and
35 exercises the external owner. This is a reading guide. Use the sequence
below for execution and all required reviews.

## Shared contracts

| File | Purpose |
| --- | --- |
| [START_HERE.md](START_HERE.md) | Copyable instructions for one stage, preparation or a full run |
| [COMMON.md](COMMON.md) | Execution, resumption and checkpoints |
| [SEQUENCE.json](SEQUENCE.json) | Version 2 order, dependencies and outputs |
| [PROGRESS.md](PROGRESS.md) | Current execution status |
| [HANDOFFS.md](HANDOFFS.md) | Outputs and boundaries |
| [REUSE.md](REUSE.md) | Code locations, producers, shared functions and tests to extend |
| [SOURCE_MAP.md](SOURCE_MAP.md) | Pinned peer files and design precedents |
| [PARITY.md](PARITY.md) | OWE-R014 minimum inventory, omissions and review gates |
| [CONVENTIONS.md](CONVENTIONS.md) | Public API and build conventions |
| [SILICON.md](SILICON.md) | Device profiles and physical storage boundaries |
| [ENGINEERING.md](ENGINEERING.md) | Behavior and failure handling |
| [EVIDENCE.md](EVIDENCE.md) | Primary sources and independent fixtures |
| [COVERAGE.md](COVERAGE.md) | Implementation paths |
| [FULL_COVERAGE.md](FULL_COVERAGE.md) | Requirement ownership |
| [VERIFICATION.md](VERIFICATION.md) | Commands and evidence levels |
| [ASSURANCE.md](ASSURANCE.md) | Capability states, capture replay and build assurance |
| [CLI_CONTRACT.md](CLI_CONTRACT.md) | Command behavior and side effects |
| [DELEGATION.md](DELEGATION.md) | Ownership and independent review |

## Ordered prompts

Use array order, including inserted IDs. The Requires column lists mandatory
predecessors. A “one of” group needs one completed alternative **in addition**
to the mandatory entries. Check the actual selected capability, evidence and
external conditions in the prompt. The resolved inputs at 44 require a
completed report or an owner retirement for each extension. See the
[audit record](AUDIT.md).

| # | Complete task | Requires | Type |
| ---: | --- | --- | --- |
| 1 | [Compare memory APIs and single-wire ownership](1_ecosystem-core-audit.md) | — | software |
| 2 | [Map build and test conventions to this package](2_tooling-peer-audit.md) | 1 | software |
| 3 | [Pin DS2431 and original DS24B33 protocol evidence](3_first-profile-evidence.md) | 1 | software |
| 4 | [Audit peer alignment and first-profile evidence](4_audit-foundations.md) | 1, 2, 3 | audit |
| 5 | [Define synchronous status and memory results](5_status-results.md) | 4 | software |
| 6 | [Specify bounded 1-Wire callbacks and deadlines](6_transport-contract.md) | 5 | software |
| 7 | [Build a deterministic native bus simulator](7_fake-bus.md) | 6 | software |
| 8 | [Implement caller-owned bus sessions and teardown](8_session-lifecycle.md) | 7 | software |
| 9 | [Implement reset, presence and ordered bit transfers](9_reset-slots.md) | 8 | software |
| 10 | [Enumerate multidrop ROMs with bounded search](10_rom-search.md) | 9 | software |
| 11 | [Select a specific ROM and reject stale bindings](11_rom-selection.md) | 10 | software |
| 12 | [Protect the programming interval through cancellation](12_programming-power.md) | 11 | software |
| 13 | [Audit transport, discovery and power handling](13_audit-bus.md) | 5, 6, 7, 8, 9, 10, 11, 12 | audit |
| 14 | [Encode exact DS2431 and original DS24B33 profiles](14_exact-profiles.md) | 13 | software |
| 15 | [Bind synchronous device instances and track health](15_driver-lifecycle.md) | 14 | software |
| 16 | [Read ordinary DS2431 memory with exact bounds](16_ds2431-read.md) | 15 | software |
| 17 | [Read DS2431 controls and evaluate protection](17_ds2431-controls.md) | 16 | software |
| 18 | [Stage and verify complete DS2431 rows](18_ds2431-scratchpad.md) | 17 | software |
| 19 | [Program and verify DS2431 data across rows](19_ds2431-program.md) | 18 | software |
| 20 | [Isolate DS2431 permanent protection operations](20_ds2431-protection.md) | 19 | software |
| 21 | [Audit DS2431 data and protection boundaries](21_audit-ds2431.md) | 14, 15, 16, 17, 18, 19, 20 | audit |
| 22 | [Read original DS24B33 memory independently](22_ds24b33-read.md) | 21 | software |
| 23 | [Verify DS24B33 scratchpad ranges and copy prerequisites](23_ds24b33-scratchpad.md) | 22 | software |
| 24 | [Program and verify original DS24B33 pages](24_ds24b33-program.md) | 23 | software |
| 25 | [Exercise both profiles under bus and power faults](25_cross-profile-faults.md) | 24 | software |
| 63 | [Map the portable contract to real 1-Wire masters](63_master-mapping.md) | 6, 13, 25 | software |
| 26 | [Review both profiles and settle the portable API](26_audit-core.md) | 13, 21, 22, 23, 24, 25, 63 | audit |
| 27 | [Provide familiar byte and block memory helpers](27_memory-convenience.md) | 26 | software |
| 28 | [Exercise public API and fault handling from an external client](28_native-qualification.md) | 26, 27 | software |
| 29 | [Verify version and standalone package consumers](29_distribution.md) | 26 | software |
| 30 | [Build one bounded CLI for diagnostics and maintenance](30_shared-console.md) | 27 | software |
| 31 | [Implement a borrowed ESP-IDF transport and example](31_idf-backend.md) | 26, 29, 30 | software |
| 32 | [Build the PlatformIO and Arduino integration](32_arduino-backend.md) | 26, 29, 30 | software |
| 33 | [Implement a reproducible host runner and trace replay](33_bench-runner.md) | 28, 30 | software |
| 34 | [Review public API consistency and host evidence](34_audit-software.md) | 27, 28, 29, 30, 33 | audit |
| 35 | [Document the reviewed memory interface for firmware and TEDS](35_consumer-handoff.md) | 34 | software |
| 36 | [Review ESP-IDF callback timing and shutdown](36_audit-idf.md) | 31, 33 | audit |
| 37 | [Review Arduino adapter parity and resource lifetimes](37_audit-arduino.md) | 32, 33 | audit |
| 38 | [Run the first two profile CI matrix](38_ci-foundation.md) | 34, 35 | ci |
| 39 | [Audit readiness of the initial memory driver](39_baseline-review.md) | 34, 35 | audit |
| 40 | [Implement DS2430A EEPROM and application register access](40_ds2430a.md) | 26 | software |
| 41 | [Distinguish DS2433 and DS24B33A from original DS24B33](41_family-23-eeprom.md) | 26 | software |
| 42 | [Implement DS28E07 data and protection rules](42_ds28e07.md) | 26 | software |
| 43 | [Implement DS28EC20 and DS28EC20A block protection and extended reads](43_ds28ec20.md) | 26 | software |
| 44 | [Audit conventional EEPROM extensions against the original profiles](44_audit-conventional.md) | 26 + resolved 40, 41, 42, 43 | audit |
| 45 | [Implement bounded overdrive entry and recovery](45_overdrive.md) | 26 | software |
| 46 | [Implement DS28E05 overdrive segment programming](46_ds28e05.md) | 45 | software |
| 47 | [Handle DS28E04-100 address inputs and isolate PIO commands](47_ds28e04-100.md) | 26 | software |
| 48 | [Add TI TMF0008, TMF0020 and TMF0064 FRAM profiles](48_tmf-fram.md) | 26 | software |
| 49 | [Read DS2502, DS2505 and DS2506 data and redirection maps](49_eprom-read.md) | 26 | software |
| 50 | [Isolate add-only EPROM programming and test its failure states](50_eprom-program.md) | 49 | software |
| 51 | [Separate DS2432 and DS28E54 memory and authentication capabilities](51_authenticated-memory.md) | 26 | software |
| 52 | [Implement a revision-specific GXCAS GX2431 profile](52_gx2431d.md) | 26 | software |
| 53 | [Evaluate GXE00, GX28E07, GX28EC20 and GX2505 independently](53_gxcas-candidates.md) | 26 | software |
| 64 | [Integrate each selected optional profile into consumers](64_profile-integration.md) | 26, 29, 30, 33 + one of 40, 41, 42, 43, 46, 47, 48, 49, 50, 51, 52, 53 | software |
| 65 | [Integrate overdrive by exact profile and backend](65_overdrive-integration.md) | 26, 29, 30, 33, 45 + one of 31, 32 | software |
| 54 | [Audit optional profiles and unresolved capabilities](54_audit-extensions.md) | 26 + one of 40, 41, 42, 43, 45, 46, 47, 48, 49, 50, 51, 52, 53, 64, 65 | audit |
| 55 | [Prepare the electrical qualification procedure](55_bench-protocol.md) | 33, 35 | software |
| 66 | [Implement and rehearse the complete HIL campaign offline](66_hil-rehearsal.md) | 55 | software |
| 56 | [Observe DS2431 and original DS24B33 without programming](56_hil-observation.md) | 63, 55, 66 + one of 36, 37 | physical |
| 57 | [Measure verified writes and safe recovery on scratch parts](57_hil-programming.md) | 56 + one of 36, 37 | physical |
| 58 | [Qualify additional profiles independently](58_hil-extended.md) | 54, 55, 66 + one of 36, 37 | physical |
| 59 | [Reconcile traces with advertised capabilities](59_audit-hardware.md) | 55, 66 + one of 56, 57, 58 | audit |
| 60 | [Finish the integration guide and capability ledger](60_documentation.md) | 35 | software |
| 61 | [Verify the integrated driver and distribution](61_ci-final.md) | 38, 60 | ci |
| 62 | [Audit release readiness and remaining work](62_final-independent-audit.md) | 39, 60 | audit |
| 67 | [Run the frozen HIL campaign and review the measurements](67_hil.md) | 66 + one of 36, 37 | physical |
