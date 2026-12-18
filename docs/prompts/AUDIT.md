# OneWireEEPROM promptset review

Reviewed the [62-stage baseline](https://github.com/janhavelka/OneWireEEPROM/tree/81d48a46a24c7c6f2df46c765806524ddcbdaafd/docs/prompts)
on 15 December 2026. Independent passes examined the manufacturer protocols,
sibling memory APIs, firmware integration, execution order and the validator.
The review changed the instructions, evidence rules and checks. It did not
execute a numbered stage.

## Corrections and regression cases

| Finding | Resolution | What must fail |
| --- | --- | --- |
| A second device can answer reset after the target disappears. | [Selection](11_rom-selection.md), reads 16 and 22, and 25 require fresh target evidence, generation checks and a sourced erased value or unknown under [D029](../consumer-integration.md#blank-state-and-bench-ownership). | Idle-high data or a changed configuration accepted as target evidence, driver classifying logical blank state or authorizing initialization |
| Row and page writes need different evidence. | [Silicon notes](SILICON.md) and 17–24 cover row preservation, control transitions, final-slot timing, interrupted copies, completion signals and full readback. | A lost completion pattern, mismatched neighbor, wrong authorization or failed cleanup reported as verified |
| Progress could hide wear and uncertain outcomes. | 5, 6, 12, 19, 24–27 and [owner handoff](35_consumer-handoff.md) distinguish attempts, skipped bytes, verified extents and uncertain effects. | Counting a skipped span as a copy, accepting impossible counts or replaying an uncertain copy |
| Sibling APIs and diagnostics differed in ownership and timing. | [Conventions](CONVENTIONS.md) and [console contract](CLI_CONTRACT.md) define passive binding, generation boundaries, optional presence hints, status, command correlation and example parity. | A stale operation or duplicated command can change data |
| The first native consumer depended on unrelated SDK results. | 26 provides a reusable test transport. 29 and 34–35 use native checks. 31–32 and 36–37 own target evidence. | Blocking a clean host or the TEDS simulation on unavailable embedded tools |
| Electrical checks lacked concurrent acquisition evidence. | 55–59 require actual rail measurements, cable and load conditions, guard-window admission, ADC disturbance and timing traces. | Qualification from a synthetic trace or an idle fixture alone |
| Product readiness could suppress independent review. | Hardware requires a matching reviewed backend. Either campaign can reach 59. Reviews 39 and 62 can issue a limited local verdict while CI remains open. | Qualifying untested hardware or a release from local checks alone |

The [protocol evidence](EVIDENCE.md) and device prompts also cover
DS2430A volatile versus locked register reads, special DS28E04-100 ROM CRC
handling and the limits of each optional profile. The [source map](SOURCE_MAP.md)
identifies the exact comparison files.

## Automated checks

The [validator](../../scripts/check_promptset.py) checks the sequence,
alternatives, handoffs, requirements, nonempty prompt sections and linked report
metadata. [Regression tests](../../scripts/test_check_promptset.py) exercise
failed reports, corrupted indexes, inaccessible stages, independent branches,
alternative prerequisites and package omissions in disposable fixtures.
The [report format](../reports/index.md) explains how to resume.

The [16 December 2026 audit](../audit-2026-12-16.md) rechecked this baseline
against datasheets, sibling libraries and consumers. Its
[pre-promptset](pre/README.md) implements the [accepted decisions](../decisions.md#p1-engineering-decisions) and tracks remaining corrections.

These tests verify planning and scheduling. They cannot establish that a report
is truthful, that the chip implementation works, or that a physical fixture
meets its limits. Verify the actual evidence at each handoff.
