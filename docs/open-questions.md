# Open questions

These items do not block the current foundation or independent implementation work.

| ID | Choice or evidence | Next useful action |
| --- | --- | --- |
| OWE-Q001 | Closed for the portable standard-speed API on 2026-12-28. | [Stage 26](reports/prompt_26.md) checked both profiles, the [callback matrix](master-mapping.md#callback-matrix) and bounded final-slot handoff through cleanup. Requalify each backend separately. Q002, Q010 and Q023 remain open. |
| OWE-Q002 | Which exact board, cable and switched assist meet OWE-D023? | Measure far-end voltage and timing on the ESP32-S3 candidate, including worst-case load and caller stalls. Keep pins out of the core. |
| OWE-Q003 | Referred to TEDS under TEDS-D056. | TEDS tracks normative access and template rights in its [acquisition and release gates](https://github.com/janhavelka/TEDS/blob/b4ef8dcf364088f1d353530f66a6d3352cd159ad/docs/teds-standards-catalog.md#acquisition-and-release-gates). |
| OWE-Q004 | Independent TEDS integration and release policy. | The [TEDS repository](https://github.com/janhavelka/TEDS) exists. Keep both cores independent and adopt a reviewed exact version when the optional adapter and required codecs are implemented and qualified. |
| OWE-Q005 | Independent commercial readers and versioned sample images. | Acquire explicit fixtures for read and write interoperability, with redistribution permission for images. |
| OWE-Q006 | ROM-only identification of revisions and alternative silicon. | Under OWE-D031 require a caller-declared exact profile before any memory command if ROM evidence is inconclusive. |
| OWE-Q007 | Full authenticated-memory command documentation. | Review the full DS2432/DS28E54 material and its access terms before implementing security/provisioning. |
| OWE-Q008 | Class 1 analog/digital switching hardware. | Choose and characterize an electrical binding separately from the portable format codec. |
| OWE-Q009 | Additional-vendor guaranteed limits and command compatibility. | Obtain current full datasheets and specimens; never alias a clone from a marketing description. |
| OWE-Q010 | Verified builds for the [OWE-D024 matrix](prompts/VERIFICATION.md#backend-builds). | Record the exact board, SDK, dependency revisions and isolated consumer results for each combination. Leave untested combinations open. |
| OWE-Q011 | Full GX2431 V7.4 limits and supplied-silicon applicability. | Reconcile the full V7.3 comparison with the current complete manufacturer revision; resolve programming-power conditions and qualify GX2431D's own footprint. |
| OWE-Q012 | Referred to TEDS under TEDS-D056. | TEDS tracks template branches and capacity limits in its [memory budget](https://github.com/janhavelka/TEDS/blob/b4ef8dcf364088f1d353530f66a6d3352cd159ad/docs/teds-memory-budget.md). This driver reports physical geometry. |

## Silicon questions

Each row stays open until the named stage owner records the applicable
manufacturer revision or written clarification, pages and regression traces.
See the [source inventory](device-protocol-reference.md#datasheet-inventory),
[discrepancies](prompts/SILICON.md#source-discrepancies) and
[pulse limits](prompts/SILICON.md#add-only-programming). A successful sample
cannot settle a missing guarantee.

| ID | Owner and unresolved evidence | Document required and behavior withheld |
| --- | --- | --- |
| OWE-Q013 | Stage 42, DS28E07 Rev 7 pp. 8, 13 vs Fig. 7b p. 12 | ADI corrected Read Memory map and flow through 00FFh. No revision read, probe or inference from FFh |
| OWE-Q014 | Stage 48, TI TMF0008 SLVSIV3, TMF0020 SLVSJQ4 and TMF0064 SLVSJQ6A pp. 10–11, 16, 20–21 | TI per-part terminal A5 framing, CRC coverage and address rules, including 1FC4h vs 1FC6h and the TMF0020 gap. No final partial-page A5, holes or alias assumptions. Use corroborated F0 for documented status fields |
| OWE-Q015 | Stages 9 and 48, same three TI revisions pp. 6, 27–28 | TI startup timing or erratum specifying when the >5 ms low is safe, its upper bound, release, presence, recovery and peer constraints. No hard reset or dependent startup, including fallback after missing presence |
| OWE-Q016 | Stage 52, GX2431 V7.3 pp. 7, 13 | Full applicable GXCAS revision and correction defining protected-page copy, refresh and AA. Disable these paths |
| OWE-Q017 | Stage 52, GX2431 V7.3 pp. 6, 13, 22 | GXCAS timing diagram identifying the tWR reference edge, maximum hold and guaranteed current at the chosen supply. No timed programming or inferred ADI offset |
| OWE-Q018 | Stages 3 and 18, DS2431 Rev 16 pp. 10, 12 vs 19–21 | ADI corrected Read Scratchpad diagram or erratum locating CRC for a short or misaligned transfer. Use only a complete aligned row |
| OWE-Q019 | Stages 50 and 53, GX2505 V2.0 pp. 1, 4, 18–19, 21, 23–24 and DS2505 071107 pp. 2, 23–24 | Authenticate the full GXCAS sheet and confirm pulse waveform, limits, variants and cumulative exposure. The GXCAS extract has only pp. 1 and 33. Withhold both 0x0B programming paths despite the retrieved ADI document |
| OWE-Q020 | Stage 50, DS2505 071107 pp. 18–19, 23–24 and DS2506 062100 pp. 20, 24–25 | Obtain each ADI part's maximum permitted pulse and cumulative time per address from ADI. Neither gets a pulse or inherits the DS2502 limit |
| OWE-Q021 | Stage 42, DS28E07 Rev 7 pp. 2–4, note 20 | Obtain a standard-speed tREHMAX from ADI. Page 2 lists 1.3 µs in the typical column and gives no maximum. Withhold standard-speed copy |
| OWE-Q022 | Stages 3, 9 and 45, DS24B33 Rev 6 pp. 2–3 vs 14 | ADI corrected legacy-rate threshold and applicable timing rows for 4.5 V vs 4.75 V. Disable legacy shortcuts, retain only full-range rows |
| OWE-Q023 | Stages 31, 32, 57, 58, 64 and 65, DS24B33 Rev 6 p. 4 notes 18–19, DS2431 Rev 16 p. 4 notes 19–20 and the other zero origins in the [power table](prompts/SILICON.md#programming-power) | ADI's longest permitted time from release of the last E/S slot until IO must hold VPUPMIN where the offset is zero. An owner decision that names a limit and its basis can also close it. Withhold every switched-assist copy with a zero or unstated offset on hardware, including original DS24B33 at both speeds and DS2431 in overdrive |
| OWE-Q053A | Stage 53, GXE00 April 2023 V2.0 pp. 7-9, 21-23 and V2.1 extract | Obtain GXCAS confirmation of the validation-key timing reference for EEPROM and permanent copy, plus complete V2.1 command and electrical tables. No copies, application or lock route. No transfer of the earlier note 19 |
| OWE-Q053B | Stage 53, GX28E07 V6.3 | Obtain the complete GXCAS revision with family, register and reserved map, control semantics, command and CRC diagrams, startup, timing, load and copy bounds. No profile |
| OWE-Q053C | Stage 53, GX28EC20 V1.5 | Obtain the complete GXCAS revision with family, page and block map, status and protection semantics, read and scratchpad CRC coverage, supply tables, timing, load and copy conditions. No profile |

No blanket TEDS certification, universal reader compatibility, maximum cable length
or guaranteed transaction latency is established by this repository.
