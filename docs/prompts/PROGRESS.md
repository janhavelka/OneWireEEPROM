# OneWireEEPROM progress

This ledger tracks numbered work only. The existing foundation and
[promptset review](AUDIT.md) are separate. Use the exact
[report format](../reports/index.md) when a stage starts. The stage ID is
stable even where a later addition appears earlier in the sequence.

The [stage 26 review](../reports/prompt_26.md#independent-checkpoint-review)
settles the native standard-speed API for both original parts.
[Stage 27](../reports/prompt_27.md#independent-checkpoint-review) verifies
the memory helpers on both fakes, including physical ranges on refused
scalar writes. [Stage 28](../reports/prompt_28.md#independent-review)
verifies the external client, full callback sweeps and three-library link.
[Stage 29](../reports/prompt_29.md#committed-candidate) verifies the
consumer and separate fake archives at `12335b1`, including standalone
and relocated clients.

On 2026-12-31 the [Arduino audit](../reports/prompt_37.md) reopened
30-34 and 36 for console framing, replay, loss accounting and build
verification. Resume at 30. The prior results below remain historical
until the affected checks and independent reviews pass again.

Both reviewers retested `4b87adc`. They found 30, 33 and 34 acceptable
once the named lead checks pass. The shared PM rollback and build
verification findings keep 31, 32, 36 and 37 open for repair and
independent retest. Of the read rows, 48 IDF and 16 Arduino remain
conditional. The eight 6.0.1 P4 reads were withheld for a missing
RISC-V compiler. That compiler subsequently passed a preprocessing
probe. Stage 36 is PARTIAL until the builds and retests pass.
All 12 programming rows lack D023 evidence. No rows have been
restored. See the [repair record](../reports/prompt_37.md#third-repair).

[Stage 30](../reports/prompt_30.md#independent-checkpoint-review) verified
the shared console on host fakes, including paused authority, retained
copy evidence, paced replies and replay from the extracted examples.
[Stage 31](../reports/prompt_31.md) adds the ESP-IDF GPIO component,
passive console and [48 build records](../reports/idf-31.csv) at `e7cdbd7`.
The [core regression](../reports/prompt_31.md#esp-transport-regression)
verifies the checkout and package on Xtensa and RISC-V. The repaired
shell passed the retained-lease replay. All 14 example configurations
reproduced their images. No wire pins are assigned. Stage 36 owns backend review.
The [stage 32 review](../reports/prompt_32.md#committed-repair-verification)
verified the buffered UART loss repair at `72a2151`. The
[20 build records](../reports/arduino-32.csv) cover both Arduino shells
and client controls on S3 and S2. All routes stop at target linked.
Stage 37 owns independent review of the metadata differences and
conditional S3 programming callbacks.
The [stage 33 review](../reports/prompt_33.md#independent-checkpoint-review)
verified the [offline runner](../bench-runner.md) on both geometries and
three simulated routes. It checks read-only soak limits, frozen maintenance
steps, per-unit wear and replay. Stages 55 and 66 own capture integration
and rehearsal. The software handoff grants no hardware access.
The [stage 34 audit](../reports/prompt_34.md#final-independent-review)
verified the paired reply queue, serialized diagnostics and connector
lifetime. Both archives at `c9c24b4`, the isolated clients and the
same-version identity controls passed. Stage 35 owns consumer handoff.
The [stage 36 audit](../reports/prompt_36.md) rechecked all
[48 target builds](../reports/idf-36.csv) at `68a4f6d` and the
corrected runner. Its 56 conditional standard-speed read
acceptances are suspended. All eight programming candidates still need physical proof.
Hardware qualification and hosted runtime sanitizers remain open.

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
| [30](30_shared-console.md) | Build one bounded CLI for diagnostics and maintenance | PARTIAL [report](../reports/prompt_30.md) |
| [31](31_idf-backend.md) | Implement a borrowed ESP-IDF transport and example | PARTIAL [report](../reports/prompt_31.md) |
| [32](32_arduino-backend.md) | Build the PlatformIO and Arduino integration | PARTIAL [report](../reports/prompt_32.md) |
| [33](33_bench-runner.md) | Implement a reproducible host runner and trace replay | PARTIAL [report](../reports/prompt_33.md) |
| [34](34_audit-software.md) | Review public API consistency and host evidence | PARTIAL [report](../reports/prompt_34.md) |
| [35](35_consumer-handoff.md) | Document the reviewed memory interface for firmware and TEDS | PARTIAL [report](../reports/prompt_35.md) |
| [36](36_audit-idf.md) | Review ESP-IDF callback timing and shutdown | PARTIAL [report](../reports/prompt_36.md) |
| [37](37_audit-arduino.md) | Review Arduino adapter parity and resource lifetimes | PARTIAL [report](../reports/prompt_37.md) |
| [38](38_ci-foundation.md) | Run the first two profile CI matrix | NOT_STARTED |
| [39](39_baseline-review.md) | Audit readiness of the initial memory driver | NOT_STARTED |
| [40](40_ds2430a.md) | Implement DS2430A EEPROM and application register access | NOT_STARTED |
| [41](41_family-23-eeprom.md) | Distinguish DS2433 and DS24B33A from original DS24B33 | NOT_STARTED |
| [42](42_ds28e07.md) | Implement DS28E07 data and protection rules | NOT_STARTED |
| [43](43_ds28ec20.md) | Implement DS28EC20 and DS28EC20A block protection and extended reads | NOT_STARTED |
| [44](44_audit-conventional.md) | Audit conventional EEPROM extensions against the original profiles | NOT_STARTED |
| [45](45_overdrive.md) | Implement bounded overdrive entry and recovery | NOT_STARTED |
| [46](46_ds28e05.md) | Implement DS28E05 overdrive segment programming | NOT_STARTED |
| [47](47_ds28e04-100.md) | Handle DS28E04-100 address inputs and isolate PIO commands | NOT_STARTED |
| [48](48_tmf-fram.md) | Add TI TMF0008, TMF0020 and TMF0064 FRAM profiles | NOT_STARTED |
| [49](49_eprom-read.md) | Read DS2502, DS2505 and DS2506 data and redirection maps | NOT_STARTED |
| [50](50_eprom-program.md) | Isolate add-only EPROM programming and test its failure states | NOT_STARTED |
| [51](51_authenticated-memory.md) | Separate DS2432 and DS28E54 memory and authentication capabilities | NOT_STARTED |
| [52](52_gx2431d.md) | Implement a revision-specific GXCAS GX2431 profile | NOT_STARTED |
| [53](53_gxcas-candidates.md) | Evaluate GXE00, GX28E07, GX28EC20 and GX2505 independently | NOT_STARTED |
| [64](64_profile-integration.md) | Integrate each selected optional profile into consumers | NOT_STARTED |
| [65](65_overdrive-integration.md) | Integrate overdrive by exact profile and backend | NOT_STARTED |
| [54](54_audit-extensions.md) | Audit optional profiles and unresolved capabilities | NOT_STARTED |
| [55](55_bench-protocol.md) | Prepare the electrical qualification procedure | NOT_STARTED |
| [66](66_hil-rehearsal.md) | Implement and rehearse the complete HIL campaign offline | NOT_STARTED |
| [56](56_hil-observation.md) | Observe DS2431 and original DS24B33 without programming | NOT_STARTED |
| [57](57_hil-programming.md) | Measure verified writes and safe recovery on scratch parts | NOT_STARTED |
| [58](58_hil-extended.md) | Qualify additional profiles independently | NOT_STARTED |
| [59](59_audit-hardware.md) | Reconcile traces with advertised capabilities | NOT_STARTED |
| [60](60_documentation.md) | Finish the integration guide and capability ledger | NOT_STARTED |
| [61](61_ci-final.md) | Verify the integrated driver and distribution | NOT_STARTED |
| [62](62_final-independent-audit.md) | Audit release readiness and remaining work | NOT_STARTED |
| [67](67_hil.md) | Run the frozen HIL campaign and review the measurements | NOT_STARTED |
