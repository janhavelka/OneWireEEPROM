# OneWireEEPROM progress

This ledger tracks numbered work only. The existing foundation and
[promptset review](AUDIT.md) are separate. Use the exact
[report format](../reports/index.md) when a stage starts. The stage ID is
stable even where a later addition appears earlier in the sequence.

On 2026-12-31 the [host review](../reports/prompt_34.md) and
[consumer handoff](../reports/prompt_35.md) passed at `2c77ef9`.
Stages 42 and 45 cover optional DS28E07 reads and control inspection,
and host-only overdrive simulation respectively.
The [baseline review](../reports/prompt_39.md) accepted the two original
profiles on the host at `efe2458` on 2027-01-01.

ESP-IDF links at `fde20b8` replace earlier runs that masked component
discovery failures. Arduino links passed at `2c77ef9`. The image ledgers
cover 48 and 20 links respectively. On 2027-01-01 reviews
[36](../reports/prompt_36.md) and [37](../reports/prompt_37.md) accepted
56 and 16 read rows after a second build series. All 12 programming
rows stay rejected without D023 power measurements. Hardware
qualification remains open and hosted development CI is deferred
under D052.

Stages 40-44, 46-53, 55 and 66 were accepted on 2027-01-01 at the
joined commit `ab221ee`. The
[lead checks](../reports/prompt_40.md#acceptance) list the suites and
builds. Programming of optional parts and the bench campaign ran in
simulation only.

On 2027-01-02 [64](../reports/prompt_64.md) added DS28EC20 and DS28EC20A
reads and block control queries to the simulated console and runner.
The package at `3f9f06a` passed 38 standard selections and a separate
EC pair build. Eight optional fixtures check exact owner identities in
families 14h, 23h, 2Dh and 43h. Other profiles, operations and firmware
routes remain open.

| Stage | Objective | Current state and evidence |
| --- | --- | --- |
| [1](1_ecosystem-core-audit.md) | Compare memory APIs and single-wire ownership | COMPLETE [report](../reports/prompt_1.md) |
| [2](2_tooling-peer-audit.md) | Map build and test conventions to this package | COMPLETE [report](../reports/prompt_2.md) |
| [3](3_first-profile-evidence.md) | Pin DS2431 and original DS24B33 protocol evidence | COMPLETE [report](../reports/prompt_3.md) |
| [4](4_audit-foundations.md) | Audit peer alignment and first-profile evidence | COMPLETE [report](../reports/prompt_4.md) |
| [5](5_status-results.md) | Define synchronous status and memory results | COMPLETE [report](../reports/prompt_5.md) |
| [6](6_transport-contract.md) | Specify bounded 1-Wire callbacks and deadlines | COMPLETE [report](../reports/prompt_6.md) |
| [7](7_fake-bus.md) | Build a deterministic native bus simulator | COMPLETE [report](../reports/prompt_7.md) |
| [8](8_session-lifecycle.md) | Implement caller-owned bus sessions and teardown | COMPLETE [report](../reports/prompt_8.md) |
| [9](9_reset-slots.md) | Implement reset, presence and ordered bit transfers | COMPLETE [report](../reports/prompt_9.md) |
| [10](10_rom-search.md) | Enumerate multidrop ROMs with bounded search | COMPLETE [report](../reports/prompt_10.md) |
| [11](11_rom-selection.md) | Select a specific ROM and reject stale bindings | COMPLETE [report](../reports/prompt_11.md) |
| [12](12_programming-power.md) | Protect the programming interval through cancellation | COMPLETE [report](../reports/prompt_12.md) |
| [13](13_audit-bus.md) | Audit transport, discovery and power handling | COMPLETE [report](../reports/prompt_13.md) |
| [14](14_exact-profiles.md) | Encode exact DS2431 and original DS24B33 profiles | COMPLETE [report](../reports/prompt_14.md) |
| [15](15_driver-lifecycle.md) | Bind synchronous device instances and track health | COMPLETE [report](../reports/prompt_15.md) |
| [16](16_ds2431-read.md) | Read ordinary DS2431 memory with exact bounds | COMPLETE [report](../reports/prompt_16.md) |
| [17](17_ds2431-controls.md) | Read DS2431 controls and evaluate protection | COMPLETE [report](../reports/prompt_17.md) |
| [18](18_ds2431-scratchpad.md) | Stage and verify complete DS2431 rows | COMPLETE [report](../reports/prompt_18.md) |
| [19](19_ds2431-program.md) | Program and verify DS2431 data across rows | COMPLETE [report](../reports/prompt_19.md) |
| [20](20_ds2431-protection.md) | Isolate DS2431 permanent protection operations | COMPLETE [report](../reports/prompt_20.md) |
| [21](21_audit-ds2431.md) | Audit DS2431 data and protection boundaries | COMPLETE [report](../reports/prompt_21.md) |
| [22](22_ds24b33-read.md) | Read original DS24B33 memory independently | COMPLETE [report](../reports/prompt_22.md) |
| [23](23_ds24b33-scratchpad.md) | Verify DS24B33 scratchpad ranges and copy prerequisites | COMPLETE [report](../reports/prompt_23.md) |
| [24](24_ds24b33-program.md) | Program and verify original DS24B33 pages | COMPLETE [report](../reports/prompt_24.md) |
| [25](25_cross-profile-faults.md) | Exercise both profiles under bus and power faults | COMPLETE [report](../reports/prompt_25.md) |
| [63](63_master-mapping.md) | Map the portable contract to real 1-Wire masters | COMPLETE [report](../reports/prompt_63.md) |
| [26](26_audit-core.md) | Review both profiles and settle the portable API | COMPLETE [report](../reports/prompt_26.md) |
| [27](27_memory-convenience.md) | Provide familiar byte and block memory helpers | COMPLETE [report](../reports/prompt_27.md) |
| [28](28_native-qualification.md) | Exercise public API and fault handling from an external client | COMPLETE [report](../reports/prompt_28.md) |
| [29](29_distribution.md) | Verify version and standalone package consumers | COMPLETE [report](../reports/prompt_29.md) |
| [30](30_shared-console.md) | Build one bounded CLI for diagnostics and maintenance | COMPLETE [report](../reports/prompt_30.md) |
| [31](31_idf-backend.md) | Implement a borrowed ESP-IDF transport and example | COMPLETE [report](../reports/prompt_31.md) |
| [32](32_arduino-backend.md) | Build the PlatformIO and Arduino integration | COMPLETE [report](../reports/prompt_32.md) |
| [33](33_bench-runner.md) | Implement a reproducible host runner and trace replay | COMPLETE [report](../reports/prompt_33.md) |
| [34](34_audit-software.md) | Review public API consistency and host evidence | COMPLETE [report](../reports/prompt_34.md) |
| [35](35_consumer-handoff.md) | Document the reviewed memory interface for firmware and TEDS | COMPLETE [report](../reports/prompt_35.md) |
| [36](36_audit-idf.md) | Review ESP-IDF callback timing and shutdown | COMPLETE [report](../reports/prompt_36.md) |
| [37](37_audit-arduino.md) | Review Arduino adapter parity and resource lifetimes | COMPLETE [report](../reports/prompt_37.md) |
| [38](38_ci-foundation.md) | Run the first two profile CI matrix | NOT_STARTED |
| [39](39_baseline-review.md) | Audit readiness of the initial memory driver | COMPLETE [report](../reports/prompt_39.md) |
| [40](40_ds2430a.md) | Implement DS2430A EEPROM and application register access | COMPLETE [report](../reports/prompt_40.md) |
| [41](41_family-23-eeprom.md) | Distinguish DS2433 and DS24B33A from original DS24B33 | COMPLETE [report](../reports/prompt_41.md) |
| [42](42_ds28e07.md) | Implement DS28E07 data and protection rules | COMPLETE [report](../reports/prompt_42.md) |
| [43](43_ds28ec20.md) | Implement DS28EC20 and DS28EC20A block protection and extended reads | COMPLETE [report](../reports/prompt_43.md) |
| [44](44_audit-conventional.md) | Audit conventional EEPROM extensions against the original profiles | COMPLETE [report](../reports/prompt_44.md) |
| [45](45_overdrive.md) | Implement bounded overdrive entry and recovery | COMPLETE [report](../reports/prompt_45.md) |
| [46](46_ds28e05.md) | Implement DS28E05 overdrive segment programming | COMPLETE [report](../reports/prompt_46.md) |
| [47](47_ds28e04-100.md) | Handle DS28E04-100 address inputs and isolate PIO commands | COMPLETE [report](../reports/prompt_47.md) |
| [48](48_tmf-fram.md) | Add TI TMF0008, TMF0020 and TMF0064 FRAM profiles | COMPLETE [report](../reports/prompt_48.md) |
| [49](49_eprom-read.md) | Read DS2502, DS2505 and DS2506 data and redirection maps | COMPLETE [report](../reports/prompt_49.md) |
| [50](50_eprom-program.md) | Isolate add-only EPROM programming and test its failure states | COMPLETE [report](../reports/prompt_50.md) |
| [51](51_authenticated-memory.md) | Separate DS2432 and DS28E54 memory and authentication capabilities | COMPLETE [report](../reports/prompt_51.md) |
| [52](52_gx2431d.md) | Implement a revision-specific GXCAS GX2431 profile | COMPLETE [report](../reports/prompt_52.md) |
| [53](53_gxcas-candidates.md) | Evaluate GXE00, GX28E07, GX28EC20 and GX2505 independently | COMPLETE [report](../reports/prompt_53.md) |
| [64](64_profile-integration.md) | Integrate each selected optional profile into consumers | PARTIAL [report](../reports/prompt_64.md) |
| [65](65_overdrive-integration.md) | Integrate overdrive by exact profile and backend | NOT_STARTED |
| [54](54_audit-extensions.md) | Audit optional profiles and unresolved capabilities | NOT_STARTED |
| [55](55_bench-protocol.md) | Prepare the electrical qualification procedure | COMPLETE [report](../reports/prompt_55.md) |
| [66](66_hil-rehearsal.md) | Implement and rehearse the complete HIL campaign offline | COMPLETE [report](../reports/prompt_66.md) |
| [56](56_hil-observation.md) | Observe DS2431 and original DS24B33 without programming | NOT_STARTED |
| [57](57_hil-programming.md) | Measure verified writes and safe recovery on scratch parts | NOT_STARTED |
| [58](58_hil-extended.md) | Qualify additional profiles independently | NOT_STARTED |
| [59](59_audit-hardware.md) | Reconcile traces with advertised capabilities | NOT_STARTED |
| [60](60_documentation.md) | Finish the integration guide and capability ledger | NOT_STARTED |
| [61](61_ci-final.md) | Verify the integrated driver and distribution | NOT_STARTED |
| [62](62_final-independent-audit.md) | Audit release readiness and remaining work | NOT_STARTED |
| [67](67_hil.md) | Run the frozen HIL campaign and review the measurements | NOT_STARTED |
