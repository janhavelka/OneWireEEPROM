# Promptset regression checks

Use these cases when reviewing changes to the numbered plan. The
[audit history](../audit-2026-12-16.md) records the completed preparation.
Only [progress](PROGRESS.md) and [stage reports](../reports/index.md)
track implementation work.

| Finding | Resolution | What must fail |
| --- | --- | --- |
| A second device can answer reset after the target disappears. | [Selection](11_rom-selection.md), reads 16 and 22, and 25 require fresh target evidence, generation checks and a sourced erased value or unknown under [D029](../consumer-integration.md#blank-state-and-bench-ownership). | Idle-high data or a changed configuration accepted as target evidence, driver classifying logical blank state or authorizing initialization |
| Row and page writes need different evidence. | [Silicon notes](SILICON.md) and 17–24 cover row preservation, control transitions, final-slot timing, interrupted copies, completion signals and full readback. | A lost completion pattern, mismatched neighbor, wrong authorization or failed cleanup reported as verified |
| Progress could hide wear and uncertain outcomes. | 5, 6, 12, 19, 24–27 and [owner handoff](35_consumer-handoff.md) distinguish attempts, skipped bytes, verified extents and uncertain effects. | Counting a skipped span as a copy, accepting impossible counts or replaying an uncertain copy |
| Sibling APIs and diagnostics differed in ownership and timing. | [Conventions](CONVENTIONS.md) and [console contract](CLI_CONTRACT.md) define passive binding, generation boundaries, optional presence hints, status, command correlation and example parity. | A stale operation or duplicated command can change data |
| The first native consumer depended on unrelated SDK results. | 26 provides a reusable test transport. 29 and 34–35 use native checks. 31–32 and 36–37 own target evidence. | Blocking a clean host or the TEDS simulation on unavailable embedded tools |
| Electrical checks lacked concurrent acquisition evidence. | 55–59 require actual rail measurements, cable and load conditions, guard-window admission, ADC disturbance and timing traces. | Qualification from a synthetic trace or an idle fixture alone |
| Stages waited for CI that cannot run before their push. | [CI ownership](VERIFICATION.md#ci-ownership) names who waits and which audit verifies the rest. | A failed producer job left open behind a completed audit |
| A claim could precede its review or measurement. | [Claim rules](../reports/index.md#conditional-scope) apply from 60. A programming claim needs its 57 or 58 row. Every delivered SDK row needs a job at 61. | An unreviewed row, unmeasured programming or an omitted SDK job in completed 60 or 61 |
| New routes restamped measured rows and each commit changed the image. | Rows keep their own revision. Reviews and measurements carry only through the [image comparison](VERIFICATION.md#ci-ownership). | A campaign citing a row revision its producer never recorded |
| A zero programming offset left the switched assist without a stated limit. | [Copy admission](SILICON.md#copy-admission) requires a recorded handoff limit. | A switched hardware copy without one, or one tick beyond it |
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

These tests verify planning and scheduling. They cannot establish that a report
is truthful, that the chip implementation works, or that a physical fixture
meets its limits. Verify the actual evidence at each handoff.
