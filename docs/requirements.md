# Requirements

The core implements CRC and ROM helpers
and provisional result accounting, transport callbacks, bus sessions,
reset, ordered transfers, ROM inventory, targeted selection and
programming power control with synthetic timing requests. Exact silicon
records, passive operation bounds and synchronous driver lifecycle checks
are available for the two originals. Host tests exercise ordinary
DS2431 reads, control inspection, verified ordinary writes and
[separately authorized protection changes](irreversible-operations.md)
on simulated original DS2431 A1 and A2+ parts. Original DS24B33
ordinary reads and verified full-page edits have host coverage through
byte 511. Separate interrupted-page recovery also has simulator coverage.
Requirement status follows the [verification](verification.md)
record and the [device catalogue](device-support.md).

| ID | Requirement | Acceptance evidence |
| --- | --- | --- |
| OWE-R001 | Core code is independent of Arduino, ESP-IDF, RTOS and product types; requires no heap or exceptions. | Header/source review, native build, selected target builds. |
| OWE-R002 | Validate ROM CRC and enumerate devices with bounded search state and caller-owned results. | Published ROM vectors; fake-bus search, duplicates, disappearance and capacity-exhaustion tests. |
| OWE-R003 | Exact profiles define distinct data/control regions, geometry, commands, CRC coverage, timing, power and protection. | Datasheet traceability and per-profile command tests. |
| OWE-R004 | Read/write bounds use overflow-safe checks; writes split at actual programming boundaries and preserve unaffected bytes. | Boundary, zero-length, overflow, unaligned and cross-page cases. |
| OWE-R005 | Before EEPROM copy, verify scratchpad data, target address and applicable E/S flags. | Failure-injection traces; rejected authorization never initiates copy. |
| OWE-R006 | Hold required power and bus exclusivity through each non-interruptible programming interval, including caller cancellation. | Fake transport phase tests, then measured physical timing/current. |
| OWE-R007 | Report verified completion separately from initiated, unverified, partial and uncertain changes. | Timeout, unplug, power-loss and readback-mismatch tests. |
| OWE-R008 | Discovery and normal read APIs cannot alter data, protection, OTP or secrets. | Command traces and explicit destructive-operation capability tests. |
| OWE-R009 | Permit ROM inventory under ambiguity. Require an exact profile before memory reads or writes. | Ambiguous-family and wrong-profile tests with no memory commands. |
| OWE-R010 | TEDS stays outside the chip core; the driver contract preserves the region and failure semantics the separate TEDS adapter needs. | Driver builds and tests with no TEDS header, target or source; the stage 35 driver-side contract and owner example. Codec and adapter tests are TEDS evidence, recorded by repository revision and never a gate for a stage here; end-to-end claims stay open without them. |
| OWE-R011 | Device support and consumer hardware qualification remain separately selectable. | Explicit selected-product profiles and support matrix. |
| OWE-R012 | Failures, timeouts, retries and buffer/instance lifetimes are documented and bounded. | API review and cancellation/deadline/ownership tests. |
| OWE-R013 | Standards, template, platform and reader claims name editions/revisions and evidence. | Reviewed conformance and interoperability records. |
| OWE-R014 | Cover every AT21CS11, 24Cxx and MB85RC feature under OWE-D019, adapting it to 1-Wire. Omit only for documented protocol or safety reasons. | Stage 1 inventories each pinned feature, disposition, reason, owner and test. Independent reviews at 26, 39 and 62 reconcile each row with candidate evidence and open gaps. |

Do not treat CRC validity as calibration validity, sensor authenticity, silicon
identification or evidence of presence. Do not infer bus power capability from a
successful ordinary read.
