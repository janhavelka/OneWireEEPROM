# Requirement ownership

The [requirements](../requirements.md) control acceptance. Each row identifies
implementation, verification or review stages. Track actual results in their
reports. A stage ID in this table conveys no evidence by itself.

| Requirement | Stage IDs | Obligation and evidence |
| --- | --- | --- |
| OWE-R001 | 1, 2, 4, 5, 6, 7, 8, 13, 15, 16, 21, 25, 26, 28, 29, 31, 32, 34, 35, 36, 37, 38, 39, 54, 60, 61, 62 | Core code is independent of Arduino, ESP-IDF, RTOS and product types; requires no heap or exceptions. Header/source review, native build, selected target builds. |
| OWE-R002 | 7, 9, 10, 11, 13, 15, 25, 26, 28, 30, 31, 33, 39, 45, 47, 56, 62 | Validate ROM CRC and enumerate devices with bounded search state and caller-owned results. Published ROM vectors; fake-bus search, duplicates, disappearance and capacity-exhaustion tests. |
| OWE-R003 | 3, 4, 9, 14, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 58, 60, 62 | Exact profiles define distinct data/control regions, geometry, commands, CRC coverage, timing, power and protection. Datasheet traceability and per-profile command tests. |
| OWE-R004 | 14, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 34, 39, 40, 41, 42, 43, 44, 46, 47, 48, 49, 50, 52, 57, 62 | Read/write bounds use overflow-safe checks; writes split at actual programming boundaries and preserve unaffected bytes. Boundary, zero-length, overflow, unaligned and cross-page cases. |
| OWE-R005 | 3, 18, 19, 20, 21, 23, 24, 25, 26, 27, 28, 39, 40, 41, 42, 43, 44, 47, 48, 52, 57, 62 | Before EEPROM copy, verify scratchpad data, target address and applicable E/S flags. Failure-injection traces; rejected authorization never initiates copy. |
| OWE-R006 | 1, 3, 4, 6, 7, 8, 12, 13, 19, 20, 21, 24, 25, 26, 27, 28, 31, 32, 33, 34, 36, 37, 39, 40, 41, 42, 43, 44, 45, 46, 48, 50, 51, 52, 54, 55, 57, 58, 59, 62 | Hold required power and bus exclusivity through each non-interruptible programming interval, including caller cancellation. Fake transport phase tests, then measured physical timing/current. |
| OWE-R007 | 1, 4, 5, 7, 12, 13, 15, 18, 19, 20, 21, 23, 24, 25, 26, 27, 28, 30, 33, 34, 35, 37, 39, 40, 43, 44, 46, 48, 50, 51, 53, 54, 57, 58, 59, 60, 62 | Report verified completion separately from initiated, unverified, partial and uncertain changes. Timeout, unplug, power-loss and readback-mismatch tests. |
| OWE-R008 | 9, 10, 11, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 24, 25, 26, 27, 28, 30, 31, 32, 33, 34, 36, 37, 39, 40, 42, 43, 44, 45, 46, 47, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 62 | Discovery and normal read APIs cannot alter data, protection, OTP or secrets. Command traces and explicit destructive-operation capability tests. |
| OWE-R009 | 1, 3, 4, 10, 11, 13, 14, 15, 16, 17, 19, 20, 21, 22, 24, 25, 26, 28, 30, 33, 39, 41, 42, 43, 44, 45, 47, 48, 49, 50, 51, 52, 53, 54, 56, 58, 59, 60, 62 | A family byte alone cannot select a destructive profile. Unknown variants require an exact profile or a documented safe read-only path. Ambiguous-family and wrong-profile tests. |
| OWE-R010 | 1, 26, 29, 34, 35, 38, 39, 60, 61, 62 | TEDS stays outside the chip core; the storage adapter preserves region and failure semantics. Offline codec build without the memory driver; adapter contract tests. |
| OWE-R011 | 2, 3, 14, 22, 26, 29, 31, 32, 33, 35, 36, 37, 38, 39, 41, 42, 44, 48, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62 | Device support and consumer hardware qualification remain separately selectable. Explicit selected-product profiles and support matrix. |
| OWE-R012 | 1, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 30, 31, 32, 33, 34, 35, 36, 37, 39, 45, 46, 49, 50, 54, 56, 60, 62 | Failures, timeouts, retries and buffer/instance lifetimes are documented and bounded. API review and cancellation/deadline/ownership tests. |
| OWE-R013 | 2, 3, 4, 26, 29, 34, 35, 38, 39, 51, 53, 54, 55, 58, 59, 60, 61, 62 | Standards, template, platform and reader claims name editions/revisions and evidence. Reviewed conformance and interoperability records. |
